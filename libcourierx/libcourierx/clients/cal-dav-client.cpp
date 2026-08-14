#include <QNetworkRequest>
#include <QNetworkReply>
#include <QDateTime>
#include <algorithm>

#include "cal-dav-client.h"
#include "../logger.h"
#include "../util/dav-xml.h"
#include "../util/dav-common.h"
#include "../parsers/icalendar-parser.h"


namespace {

const QByteArray kPrincipalPropfindBody = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
    "<D:propfind xmlns:D=\"DAV:\">"
    "<D:prop><D:current-user-principal/></D:prop>"
    "</D:propfind>");

const QByteArray kHomeSetPropfindBody = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
    "<D:propfind xmlns:D=\"DAV:\" xmlns:C=\"urn:ietf:params:xml:ns:caldav\">"
    "<D:prop><C:calendar-home-set/></D:prop>"
    "</D:propfind>");

const QByteArray kCalendarListPropfindBody = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
    "<D:propfind xmlns:D=\"DAV:\">"
    "<D:prop><D:resourcetype/><D:displayname/></D:prop>"
    "</D:propfind>");

// Requests VEVENTs in a fixed window (now .. now+30 days). A real client
// would let the caller pick the range; fixed here to keep
// fetchUpcomingEvents() a simple no-argument-beyond-account call, matching
// how MainWindow uses it.
QByteArray buildCalendarQueryBody()
{
    const QDateTime start = QDateTime::currentDateTimeUtc();
    const QDateTime end = start.addDays(30);
    const QString fmt = QStringLiteral("yyyyMMdd'T'HHmmss'Z'");

    return QStringLiteral(
               "<?xml version=\"1.0\" encoding=\"utf-8\" ?>"
               "<C:calendar-query xmlns:D=\"DAV:\" xmlns:C=\"urn:ietf:params:xml:ns:caldav\">"
               "<D:prop><D:getetag/><C:calendar-data/></D:prop>"
               "<C:filter>"
               "<C:comp-filter name=\"VCALENDAR\">"
               "<C:comp-filter name=\"VEVENT\">"
               "<C:time-range start=\"%1\" end=\"%2\"/>"
               "</C:comp-filter>"
               "</C:comp-filter>"
               "</C:filter>"
               "</C:calendar-query>")
        .arg(start.toString(fmt), end.toString(fmt))
        .toUtf8();
}

} // namespace

CalDavClient::CalDavClient(QObject *parent) : QObject(parent) {}

void CalDavClient::fetchUpcomingEvents(const Account &account)
{
    m_account = account;
    m_baseUrl = QUrl(account.caldavWellKnownUrl);
    m_aggregatedEvents.clear();
    m_pendingCalendarRequests = 0;
    m_hadError = false;

    qCDebug(logCalDav) << "Starting CalDAV discovery for" << account.emailAddress << "at" << m_baseUrl.toString();

    if (!m_baseUrl.isValid() || m_baseUrl.host().isEmpty()) {
        qCWarning(logCalDav) << "No valid CalDAV well-known URL configured for" << account.emailAddress;
        emit errorOccurred(QStringLiteral("No CalDAV server configured for this account."));
        return;
    }

    discoverPrincipal();
}

QNetworkReply *CalDavClient::sendPropfind(const QUrl &url, const QByteArray &body, int depth)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/xml; charset=utf-8"));
    request.setRawHeader("Depth", QByteArray::number(depth));
    DavCommon::applyAuth(request, m_account);
    return m_network.sendCustomRequest(request, "PROPFIND", body);
}

QNetworkReply *CalDavClient::sendReport(const QUrl &url, const QByteArray &body, int depth)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/xml; charset=utf-8"));
    request.setRawHeader("Depth", QByteArray::number(depth));
    DavCommon::applyAuth(request, m_account);
    return m_network.sendCustomRequest(request, "REPORT", body);
}

void CalDavClient::discoverPrincipal()
{
    QNetworkReply *reply = sendPropfind(m_baseUrl, kPrincipalPropfindBody, 0);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            qCWarning(logCalDav) << "PROPFIND for current-user-principal failed:" << reply->errorString();
            emit errorOccurred(
                QStringLiteral("Could not reach CalDAV server: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray body = reply->readAll();
        const QString principalHref =
            DavXml::firstElementText(body, QStringLiteral("current-user-principal"));
        if (principalHref.isEmpty()) {
            qCWarning(logCalDav) << "Server response had no current-user-principal element";
            emit errorOccurred(QStringLiteral("CalDAV server did not report a principal URL."));
            return;
        }

        qCDebug(logCalDav) << "Resolved principal:" << principalHref;
        discoverCalendarHomeSet(m_baseUrl.resolved(QUrl(principalHref)));
    });
}

void CalDavClient::discoverCalendarHomeSet(const QUrl &principalUrl)
{
    QNetworkReply *reply = sendPropfind(principalUrl, kHomeSetPropfindBody, 0);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            qCWarning(logCalDav) << "PROPFIND for current-user-home failed:" << reply->errorString();
            emit errorOccurred(
                QStringLiteral("Could not resolve calendar home: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray body = reply->readAll();
        const QString homeHref = DavXml::firstElementText(body, QStringLiteral("calendar-home-set"));
        if (homeHref.isEmpty()) {
            qCWarning(logCalDav) << "Server response has no current-user-home element";
            emit errorOccurred(QStringLiteral("CalDAV server did not report a calendar-home-set."));
            return;
        }

        qCDebug(logCalDav) << "Resolved calendar home set:" << homeHref;
        discoverCalendars(m_baseUrl.resolved(QUrl(homeHref)));
    });
}

void CalDavClient::discoverCalendars(const QUrl &homeSetUrl)
{
    QNetworkReply *reply = sendPropfind(homeSetUrl, kCalendarListPropfindBody, 1);
    connect(reply, &QNetworkReply::finished, this, [this, reply, homeSetUrl]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            qCWarning(logCalDav) << "PROPFIND for current-user-calendar failed:" << reply->errorString();
            emit errorOccurred(QStringLiteral("Could not list calendars: %1").arg(reply->errorString()));
            return;
        }

        const QByteArray body = reply->readAll();
        const auto items = DavXml::parseMultistatus(body, QStringLiteral("calendar"), QString());

        QVector<QUrl> calendarUrls;
        for (const auto &item : items) {
            if (!item.matchesResourceType || item.href.isEmpty())
                continue;
            calendarUrls.push_back(homeSetUrl.resolved(QUrl(item.href)));
        }

        qCDebug(logCalDav) << "Resolved calendars:" << calendarUrls.count();
        if (calendarUrls.isEmpty()) {
            // No calendars is a valid (if unusual) state, not an error.
            emit eventsReady({});
            return;
        }

        m_pendingCalendarRequests = calendarUrls.size();
        for (const QUrl &calendarUrl : std::as_const(calendarUrls))
            fetchEventsForCalendar(calendarUrl);
    });
}

void CalDavClient::fetchEventsForCalendar(const QUrl &calendarUrl)
{
    QNetworkReply *reply = sendReport(calendarUrl, buildCalendarQueryBody(), 1);
    connect(reply, &QNetworkReply::finished, this, [this, reply, calendarUrl]() {
        reply->deleteLater();

        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray body = reply->readAll();
            const auto items =
                DavXml::parseMultistatus(body, QString(), QStringLiteral("calendar-data"));
            int parsedCount = 0;
            for (const auto &item : items) {
                if (item.dataText.isEmpty())
                    continue;
                const auto events = ICalendarParser::parseEvents(item.dataText);
                parsedCount += events.size();
                m_aggregatedEvents += events;
            }
            qCDebug(logCalDav) << "Fetched" << parsedCount << "events from" << calendarUrl.toString();
        } else {
            qCWarning(logCalDav) << "REPORT failed for calendar" << calendarUrl.toString() << ":" << reply->errorString();
            m_hadError = true;
        }

        finishCalendarFetch();
    });
}

void CalDavClient::finishCalendarFetch()
{
    if (--m_pendingCalendarRequests > 0)
        return;

    if (m_aggregatedEvents.isEmpty() && m_hadError) {
        qCWarning(logCalDav) << "All calendar fetches failed for" << m_account.emailAddress;
        emit errorOccurred(QStringLiteral("Failed to load any calendars."));
        return;
    }

    qCDebug(logCalDav) << "CalDAV sync complete:" << m_aggregatedEvents.size() << "events"
                       << (m_hadError ? "(some calendars failed and were skipped)" : "");

    std::sort(m_aggregatedEvents.begin(), m_aggregatedEvents.end(),
              [](const CalendarEvent &a, const CalendarEvent &b) { return a.start < b.start; });
    emit eventsReady(m_aggregatedEvents);
}
