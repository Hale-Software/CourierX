#include <QNetworkReply>
#include <QNetworkRequest>
#include <QDateTime>
#include <QDebug>

#include "cal-dav-client.h"
#include "../logger.h"
#include "../util/dav-common.h"
#include "../util/dav-xml.h"
#include "../parsers/icalendar-parser.h"


CalDavClient::CalDavClient(QObject *parent) : QObject(parent) {}

void CalDavClient::fetchUpcomingEvents(const Account &account, const int daysAhead)
{
    qCDebug(logCalDav) << "Fetching upcoming events for account" << account.emailAddress << "in" << daysAhead << "days";

    m_account = account;
    m_daysAhead = daysAhead;

    if (account.provider == MailProvider::Gmail) {
        queryEvents(googlePrimaryCalendarUrl(account.emailAddress));
    } else {
        startICloudDiscovery();
    }
}

void CalDavClient::startICloudDiscovery()
{
    resolveWellKnown();
}

void CalDavClient::resolveWellKnown()
{
    QNetworkRequest request(QUrl(m_account.caldavWellKnownUrl));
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
        if (target.isEmpty()) {
            target = QUrl(m_account.caldavWellKnownUrl).resolved(QUrl(QStringLiteral("/")));
        }
        if (target.isRelative())
            target = QUrl(m_account.caldavWellKnownUrl).resolved(target);

        findCurrentUserPrincipal(target);
    });
}

void CalDavClient::findCurrentUserPrincipal(const QUrl &baseUrl)
{
    static const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<D:propfind xmlns:D=\"DAV:\">"
        "  <D:prop><D:current-user-principal/></D:prop>"
        "</D:propfind>";

    const QNetworkRequest request = buildDavRequest(baseUrl, m_account, /*depth=*/0);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "PROPFIND", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply, baseUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            qCCritical(logCalDav) << "CalDAV principal lookup failed: " << reply->errorString();
            emit errorOccurred(QStringLiteral("CalDAV principal lookup failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const QString principalHref = DavXml::firstElementText(data, QStringLiteral("href"));
        if (principalHref.isEmpty()) {
            qCCritical(logCalDav) << "CalDAV: no current-user-principal in response";
            emit errorOccurred(QStringLiteral("CalDAV: no current-user-principal in response"));
            return;
        }

        findCalendarHomeSet(baseUrl, principalHref);
    });
}

void CalDavClient::findCalendarHomeSet(const QUrl &baseUrl, const QString &principalPath)
{
    static const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<D:propfind xmlns:D=\"DAV:\" xmlns:C=\"urn:ietf:params:xml:ns:caldav\">"
        "  <D:prop><C:calendar-home-set/></D:prop>"
        "</D:propfind>";

    const QUrl principalUrl = baseUrl.resolved(QUrl(principalPath));
    const QNetworkRequest request = buildDavRequest(principalUrl, m_account, /*depth=*/0);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "PROPFIND", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply, baseUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            qCCritical(logCalDav) << "CalDAV home-set lookup failed: " << reply->errorString();
            emit errorOccurred(QStringLiteral("CalDAV home-set lookup failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const QString homeSetHref = DavXml::firstElementText(data, QStringLiteral("href"));
        if (homeSetHref.isEmpty()) {
            qCCritical(logCalDav) << "CalDAV: no calendar-home-set in response";
            emit errorOccurred(QStringLiteral("CalDAV: no calendar-home-set in response"));
            return;
        }

        findFirstCalendarCollection(baseUrl, homeSetHref);
    });
}

void CalDavClient::findFirstCalendarCollection(const QUrl &baseUrl, const QString &homeSetPath)
{
    static const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<D:propfind xmlns:D=\"DAV:\">"
        "  <D:prop><D:resourcetype/><D:displayname/></D:prop>"
        "</D:propfind>";

    const QUrl homeSetUrl = baseUrl.resolved(QUrl(homeSetPath));
    const QNetworkRequest request = buildDavRequest(homeSetUrl, m_account, /*depth=*/1);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "PROPFIND", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply, baseUrl, homeSetUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            qCCritical(logCalDav) << "CalDAV collection listing failed: " << reply->errorString();
            emit errorOccurred(QStringLiteral("CalDAV collection listing failed: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray data = reply->readAll();
        const auto items = DavXml::parseMultistatus(data, QStringLiteral("calendar"), QString());

        for (const auto &item : items) {
            if (!item.matchesResourceType)
                continue;
            const QUrl collectionUrl = homeSetUrl.resolved(QUrl(item.href));
            if (collectionUrl == homeSetUrl)
                continue;
            queryEvents(collectionUrl);
            return;
        }

        qCCritical(logCalDav) << "CalDAV: no calendar collection found under home set";
        emit errorOccurred(QStringLiteral("CalDAV: no calendar collection found under home set"));
    });
}

void CalDavClient::queryEvents(const QUrl &collectionUrl)
{
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QDateTime until = now.addDays(m_daysAhead);
    const QString isoFormat = QStringLiteral("yyyyMMdd'T'HHmmss'Z'");

    const QByteArray body =
        "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
        "<C:calendar-query xmlns:D=\"DAV:\" xmlns:C=\"urn:ietf:params:xml:ns:caldav\">"
        "  <D:prop><D:getetag/><C:calendar-data/></D:prop>"
        "  <C:filter>"
        "    <C:comp-filter name=\"VCALENDAR\">"
        "      <C:comp-filter name=\"VEVENT\">"
        "        <C:time-range start=\"" + now.toString(isoFormat).toUtf8() + "\""
        "                      end=\"" + until.toString(isoFormat).toUtf8() + "\"/>"
        "      </C:comp-filter>"
        "    </C:comp-filter>"
        "  </C:filter>"
        "</C:calendar-query>";

    const QNetworkRequest request = buildDavRequest(collectionUrl, m_account, /*depth=*/1);
    QNetworkReply *reply = m_network.sendCustomRequest(request, "REPORT", body);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            qCCritical(logCalDav) << "CalDAV event query failed: " << reply->errorString() << "\n" << reply->readAll().left(300);
            emit errorOccurred(QStringLiteral("CalDAV event query failed: %1 (%2)")
                                    .arg(reply->errorString())
                                    .arg(QString::fromUtf8(reply->readAll().left(300))));
            return;
        }

        const QByteArray data = reply->readAll();
        const auto items = DavXml::parseMultistatus(data, QString(), QStringLiteral("calendar-data"));

        QVector<CalendarEvent> allEvents;
        for (const auto &item : items) {
            if (item.dataText.isEmpty())
                continue;
            allEvents += ICalendarParser::parseEvents(item.dataText);
        }

        std::sort(allEvents.begin(), allEvents.end(),
                  [](const CalendarEvent &a, const CalendarEvent &b) { return a.start < b.start; });

        emit eventsReady(allEvents);
    });
}

QNetworkRequest CalDavClient::buildDavRequest(const QUrl &url, const Account &account, const int depth)
{
    QNetworkRequest request(url);
    DavCommon::applyAuth(request, account);
    request.setRawHeader("Content-Type", "application/xml; charset=utf-8");
    if (depth >= 0)
        request.setRawHeader("Depth", QByteArray::number(depth));
    return request;
}

QUrl CalDavClient::googlePrimaryCalendarUrl(const QString &email)
{
    return QUrl(QStringLiteral("https://apidata.googleusercontent.com/caldav/v2/%1/events")
                    .arg(QString::fromUtf8(QUrl::toPercentEncoding(email))));
}
