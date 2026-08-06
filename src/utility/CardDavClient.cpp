#include "CardDavClient.h"
#include "DavCommon.h"
#include "DavXml.h"
#include "VCardParser.h"

#include <QNetworkRequest>
#include <QUrl>

namespace {

QNetworkRequest buildDavRequest(const QUrl &url, const Account &account, int depth = -1)
{
    QNetworkRequest request(url);
    DavCommon::applyAuth(request, account);
    request.setRawHeader("Content-Type", "application/xml; charset=utf-8");
    if (depth >= 0)
        request.setRawHeader("Depth", QByteArray::number(depth));
    return request;
}

QUrl googleDefaultAddressBookUrl(const QString &email)
{
    return QUrl(QStringLiteral("https://www.googleapis.com/carddav/v1/principals/%1/lists/default/")
                    .arg(QString::fromUtf8(QUrl::toPercentEncoding(email))));
}

} // namespace

CardDavClient::CardDavClient(QObject *parent)
    : QObject(parent)
{
}

void CardDavClient::fetchContacts(const Account &account)
{
    m_account = account;

    if (account.provider == MailProvider::Gmail) {
        listCardHrefs(googleDefaultAddressBookUrl(account.emailAddress));
    } else {
        startICloudDiscovery();
    }
}

void CardDavClient::startICloudDiscovery()
{
    resolveWellKnown();
}

void CardDavClient::resolveWellKnown()
{
    QNetworkRequest request(QUrl(m_account.carddavWellKnownUrl));
    DavCommon::applyAuth(request, m_account);

    QNetworkReply *reply = m_network.head(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        QUrl target = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
        if (target.isEmpty()) {
            const QByteArray location = reply->rawHeader("Location");
            if (!location.isEmpty())
                target = QUrl(QString::fromUtf8(location));
        }
        if (target.isEmpty())
            target = QUrl(m_account.carddavWellKnownUrl).resolved(QUrl(QStringLiteral("/")));
        if (target.isRelative())
            target = QUrl(m_account.carddavWellKnownUrl).resolved(target);

        findCurrentUserPrincipal(target);
    });
}

void CardDavClient::findCurrentUserPrincipal(const QUrl &baseUrl)
{
    static const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<D:propfind xmlns:D=\"DAV:\">"
        "  <D:prop><D:current-user-principal/></D:prop>"
        "</D:propfind>";

    QNetworkRequest request = buildDavRequest(baseUrl, m_account, /*depth=*/0);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "PROPFIND", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply, baseUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(QStringLiteral("CardDAV principal lookup failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const QString principalHref = DavXml::firstElementText(data, QStringLiteral("href"));
        if (principalHref.isEmpty()) {
            emit errorOccurred(QStringLiteral("CardDAV: no current-user-principal in response"));
            return;
        }

        findAddressbookHomeSet(baseUrl, principalHref);
    });
}

void CardDavClient::findAddressbookHomeSet(const QUrl &baseUrl, const QString &principalPath)
{
    static const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<D:propfind xmlns:D=\"DAV:\" xmlns:C=\"urn:ietf:params:xml:ns:carddav\">"
        "  <D:prop><C:addressbook-home-set/></D:prop>"
        "</D:propfind>";

    const QUrl principalUrl = baseUrl.resolved(QUrl(principalPath));
    QNetworkRequest request = buildDavRequest(principalUrl, m_account, /*depth=*/0);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "PROPFIND", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply, baseUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(QStringLiteral("CardDAV home-set lookup failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const QString homeSetHref = DavXml::firstElementText(data, QStringLiteral("href"));
        if (homeSetHref.isEmpty()) {
            emit errorOccurred(QStringLiteral("CardDAV: no addressbook-home-set in response"));
            return;
        }

        findFirstAddressbookCollection(baseUrl, homeSetHref);
    });
}

void CardDavClient::findFirstAddressbookCollection(const QUrl &baseUrl, const QString &homeSetPath)
{
    static const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<D:propfind xmlns:D=\"DAV:\">"
        "  <D:prop><D:resourcetype/><D:displayname/></D:prop>"
        "</D:propfind>";

    const QUrl homeSetUrl = baseUrl.resolved(QUrl(homeSetPath));
    QNetworkRequest request = buildDavRequest(homeSetUrl, m_account, /*depth=*/1);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "PROPFIND", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply, homeSetUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(QStringLiteral("CardDAV collection listing failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const auto items = DavXml::parseMultistatus(data, QStringLiteral("addressbook"), QString());

        // TODO: picks the first addressbook found rather than letting the
        // user choose among multiple address books.
        for (const auto &item : items) {
            if (!item.matchesResourceType)
                continue;
            const QUrl collectionUrl = homeSetUrl.resolved(QUrl(item.href));
            if (collectionUrl == homeSetUrl)
                continue;
            listCardHrefs(collectionUrl);
            return;
        }

        emit errorOccurred(QStringLiteral("CardDAV: no addressbook collection found under home set"));
    });
}

void CardDavClient::listCardHrefs(const QUrl &collectionUrl)
{
    static const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<D:propfind xmlns:D=\"DAV:\">"
        "  <D:prop><D:getetag/></D:prop>"
        "</D:propfind>";

    QNetworkRequest request = buildDavRequest(collectionUrl, m_account, /*depth=*/1);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "PROPFIND", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply, collectionUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(QStringLiteral("CardDAV card listing failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const auto items = DavXml::parseMultistatus(data, QString(), QString());

        QStringList hrefs;
        for (const auto &item : items) {
            const QUrl href = collectionUrl.resolved(QUrl(item.href));
            // Skip the collection resource itself (its own href shows up
            // in the Depth:1 listing alongside its members).
            if (href == collectionUrl || item.href.isEmpty())
                continue;
            hrefs << item.href;
        }

        if (hrefs.isEmpty()) {
            emit contactsReady({});
            return;
        }

        fetchCards(collectionUrl, hrefs);
    });
}

void CardDavClient::fetchCards(const QUrl &collectionUrl, const QStringList &hrefs)
{
    QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<C:addressbook-multiget xmlns:D=\"DAV:\" xmlns:C=\"urn:ietf:params:xml:ns:carddav\">"
        "  <D:prop><D:getetag/><C:address-data/></D:prop>";
    for (const QString &href : hrefs)
        body += "  <D:href>" + href.toUtf8() + "</D:href>";
    body += "</C:addressbook-multiget>";

    QNetworkRequest request = buildDavRequest(collectionUrl, m_account, /*depth=*/1);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "REPORT", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(QStringLiteral("CardDAV card fetch failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const auto items = DavXml::parseMultistatus(data, QString(), QStringLiteral("address-data"));

        QVector<ContactCard> allContacts;
        for (const auto &item : items) {
            if (item.dataText.isEmpty())
                continue;
            allContacts += VCardParser::parseContacts(item.dataText);
        }

        std::sort(allContacts.begin(), allContacts.end(),
                  [](const ContactCard &a, const ContactCard &b) { return a.fullName < b.fullName; });

        emit contactsReady(allContacts);
    });
}
