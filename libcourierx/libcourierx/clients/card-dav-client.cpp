#include <QNetworkRequest>
#include <QNetworkReply>

#include "card-dav-client.h"
#include "../util/dav-xml.h"
#include "../util/dav-common.h"
#include "../parsers/vcard-parser.h"


namespace {

const QByteArray kPrincipalPropfindBody = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
    "<D:propfind xmlns:D=\"DAV:\">"
    "<D:prop><D:current-user-principal/></D:prop>"
    "</D:propfind>");

const QByteArray kHomeSetPropfindBody = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
    "<D:propfind xmlns:D=\"DAV:\" xmlns:CARD=\"urn:ietf:params:xml:ns:carddav\">"
    "<D:prop><CARD:addressbook-home-set/></D:prop>"
    "</D:propfind>");

const QByteArray kAddressbookListPropfindBody = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
    "<D:propfind xmlns:D=\"DAV:\">"
    "<D:prop><D:resourcetype/><D:displayname/></D:prop>"
    "</D:propfind>");

// A prop-filter naming a property with no test children matches any vCard
// that has that property at all (RFC 6352 §10.5.1) -- used here as a
// simple "match everything" filter, since addressbook-query requires a
// filter element but has no dedicated "no filter" shorthand.
const QByteArray kAddressbookQueryBody = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
    "<CARD:addressbook-query xmlns:D=\"DAV:\" xmlns:CARD=\"urn:ietf:params:xml:ns:carddav\">"
    "<D:prop><D:getetag/><CARD:address-data/></D:prop>"
    "<CARD:filter>"
    "<CARD:prop-filter name=\"FN\"/>"
    "</CARD:filter>"
    "</CARD:addressbook-query>");

} // namespace

CardDavClient::CardDavClient(QObject *parent) : QObject(parent) {}

void CardDavClient::fetchContacts(const Account &account)
{
    m_account = account;
    m_baseUrl = QUrl(account.carddavWellKnownUrl);
    m_aggregatedContacts.clear();
    m_pendingAddressbookRequests = 0;
    m_hadError = false;

    if (!m_baseUrl.isValid() || m_baseUrl.host().isEmpty()) {
        emit errorOccurred(QStringLiteral("No CardDAV server configured for this account."));
        return;
    }

    discoverPrincipal();
}

QNetworkReply *CardDavClient::sendPropfind(const QUrl &url, const QByteArray &body, int depth)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/xml; charset=utf-8"));
    request.setRawHeader("Depth", QByteArray::number(depth));
    DavCommon::applyAuth(request, m_account);
    return m_network.sendCustomRequest(request, "PROPFIND", body);
}

QNetworkReply *CardDavClient::sendReport(const QUrl &url, const QByteArray &body, int depth)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/xml; charset=utf-8"));
    request.setRawHeader("Depth", QByteArray::number(depth));
    DavCommon::applyAuth(request, m_account);
    return m_network.sendCustomRequest(request, "REPORT", body);
}

void CardDavClient::discoverPrincipal()
{
    QNetworkReply *reply = sendPropfind(m_baseUrl, kPrincipalPropfindBody, 0);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(
                QStringLiteral("Could not reach CardDAV server: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray body = reply->readAll();
        const QString principalHref =
            DavXml::firstElementText(body, QStringLiteral("current-user-principal"));
        if (principalHref.isEmpty()) {
            emit errorOccurred(QStringLiteral("CardDAV server did not report a principal URL."));
            return;
        }

        discoverAddressbookHomeSet(m_baseUrl.resolved(QUrl(principalHref)));
    });
}

void CardDavClient::discoverAddressbookHomeSet(const QUrl &principalUrl)
{
    QNetworkReply *reply = sendPropfind(principalUrl, kHomeSetPropfindBody, 0);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(
                QStringLiteral("Could not resolve addressbook home: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray body = reply->readAll();
        const QString homeHref =
            DavXml::firstElementText(body, QStringLiteral("addressbook-home-set"));
        if (homeHref.isEmpty()) {
            emit errorOccurred(
                QStringLiteral("CardDAV server did not report an addressbook-home-set."));
            return;
        }

        discoverAddressbooks(m_baseUrl.resolved(QUrl(homeHref)));
    });
}

void CardDavClient::discoverAddressbooks(const QUrl &homeSetUrl)
{
    QNetworkReply *reply = sendPropfind(homeSetUrl, kAddressbookListPropfindBody, 1);
    connect(reply, &QNetworkReply::finished, this, [this, reply, homeSetUrl]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(
                QStringLiteral("Could not list addressbooks: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray body = reply->readAll();
        const auto items = DavXml::parseMultistatus(body, QStringLiteral("addressbook"), QString());

        QVector<QUrl> addressbookUrls;
        for (const auto &item : items) {
            if (!item.matchesResourceType || item.href.isEmpty())
                continue;
            addressbookUrls.push_back(homeSetUrl.resolved(QUrl(item.href)));
        }

        if (addressbookUrls.isEmpty()) {
            // No addressbooks is a valid (if unusual) state, not an error.
            emit contactsReady({});
            return;
        }

        m_pendingAddressbookRequests = addressbookUrls.size();
        for (const QUrl &addressbookUrl : std::as_const(addressbookUrls))
            fetchContactsForAddressbook(addressbookUrl);
    });
}

void CardDavClient::fetchContactsForAddressbook(const QUrl &addressbookUrl)
{
    QNetworkReply *reply = sendReport(addressbookUrl, kAddressbookQueryBody, 1);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray body = reply->readAll();
            const auto items =
                DavXml::parseMultistatus(body, QString(), QStringLiteral("address-data"));
            for (const auto &item : items) {
                if (item.dataText.isEmpty())
                    continue;
                m_aggregatedContacts += VCardParser::parseContacts(item.dataText);
            }
        } else {
            // Best-effort aggregation: one addressbook failing to load
            // shouldn't blank out contacts successfully fetched from others.
            m_hadError = true;
        }

        finishAddressbookFetch();
    });
}

void CardDavClient::finishAddressbookFetch()
{
    if (--m_pendingAddressbookRequests > 0)
        return;

    if (m_aggregatedContacts.isEmpty() && m_hadError) {
        emit errorOccurred(QStringLiteral("Failed to load any addressbooks."));
        return;
    }

    emit contactsReady(m_aggregatedContacts);
}
