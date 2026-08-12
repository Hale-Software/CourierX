#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QVector>
#include <QUrl>
#include <QDebug>

#include "../models/account.h"
#include "../models/calendar-event.h"


class QNetworkReply;

/**
 *  @class CalDavClient
 *  @brief Minimal CalDAV client
 *
 *  Discovers a user's calendars starting from the account's well-known
 *  CalDAV URL and fetches upcoming VEVENTs out of each one.
 *
 *  Discovery follows the standard chain (RFC 4791 / RFC 6764):
 *    1. PROPFIND the well-known URL for current-user-principal.
 *    2. PROPFIND the principal for calendar-home-set.
 *    3. PROPFIND the home set (Depth: 1) to enumerate calendar collections.
 *    4. REPORT (calendar-query) each calendar collection for VEVENTs in a
 *       time-range, one request per calendar, fanned out in parallel.
 *
 *  TODO VTIMEZONE-aware conversion
 *  TODO Incremental sync  (ctag/sync-token)
 *  TODO caller-supplied time range (currently fixed next 30 days)
 */
class CalDavClient : public QObject
{
    Q_OBJECT
public:
    explicit CalDavClient(QObject *parent = nullptr);

    void fetchUpcomingEvents(const Account &account);

signals:
    void eventsReady(const QVector<CalendarEvent> &events);
    void errorOccurred(const QString &message);

private:
    void discoverPrincipal();
    void discoverCalendarHomeSet(const QUrl &principalUrl);
    void discoverCalendars(const QUrl &homeSetUrl);
    void fetchEventsForCalendar(const QUrl &calendarUrl);
    void finishCalendarFetch();

    QNetworkReply *sendPropfind(const QUrl &url, const QByteArray &body, int depth);
    QNetworkReply *sendReport(const QUrl &url, const QByteArray &body, int depth);

    QNetworkAccessManager m_network;
    Account m_account;
    QUrl m_baseUrl;

    QVector<CalendarEvent> m_aggregatedEvents;
    int m_pendingCalendarRequests = 0;
    bool m_hadError = false;

};
