#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QVector>
#include <QUrl>

#include "../models/account.h"
#include "../models/calendar-event.h"


class QNetworkReply;

// Minimal CalDAV client: discovers a user's calendars starting from the
// account's well-known CalDAV URL and fetches upcoming VEVENTs out of
// each one.
//
// Discovery follows the standard chain (RFC 4791 / RFC 6764):
//   1. PROPFIND the well-known URL for current-user-principal
//   2. PROPFIND the principal for calendar-home-set
//   3. PROPFIND the home set (Depth: 1) to enumerate calendar collections
//   4. REPORT (calendar-query) each calendar collection for VEVENTs in a
//      time-range, one request per calendar, fanned out in parallel
//
// Like the rest of this codebase's DAV/MIME/ICS parsing, this favors a
// workable scaffold over full RFC coverage: no VTIMEZONE-aware conversion
// (see icalendar-parser.cpp), no incremental sync (ctag/sync-token), and
// a fixed "next 30 days" time-range rather than a caller-supplied range.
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
