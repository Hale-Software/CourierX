#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QVector>
#include <QUrl>

#include "Account.h"
#include "CalendarEvent.h"

// CalDAV client for fetching a read-only list of upcoming events.
//
// iCloud needs the standard CalDAV discovery dance: resolve the
// well-known URL, PROPFIND for current-user-principal, PROPFIND that for
// calendar-home-set, then PROPFIND the home set (Depth: 1) to find an
// actual calendar collection. Google's CalDAV bridge exposes a
// deterministic URL per account (his primary calendar keyed by email),
// so that path skips discovery entirely.
//
// Both providers then get a REPORT calendar-query with a time-range
// filter, returning inline iCalendar data per matching event, which is
// parsed with ICalendarParser.
class CalDavClient : public QObject
{
    Q_OBJECT
public:
    explicit CalDavClient(QObject *parent = nullptr);

    // Fetches events between now and `daysAhead` days from now.
    void fetchUpcomingEvents(const Account &account, int daysAhead = 90);

signals:
    void eventsReady(const QVector<CalendarEvent> &events);
    void errorOccurred(const QString &message);

private:
    void startICloudDiscovery();
    void resolveWellKnown();
    void findCurrentUserPrincipal(const QUrl &baseUrl);
    void findCalendarHomeSet(const QUrl &baseUrl, const QString &principalPath);
    void findFirstCalendarCollection(const QUrl &baseUrl, const QString &homeSetPath);
    void queryEvents(const QUrl &collectionUrl);

    QNetworkAccessManager m_network;
    Account m_account;
    int m_daysAhead = 90;
};
