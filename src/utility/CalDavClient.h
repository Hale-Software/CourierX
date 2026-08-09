#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QVector>
#include <QUrl>
#include <QDebug>

#include "Account.h"
#include "CalendarEvent.h"


class CalDavClient : public QObject
{
    Q_OBJECT
public:
    explicit CalDavClient(QObject *parent = nullptr);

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
