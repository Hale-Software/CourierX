#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QVector>
#include <QUrl>
#include <QStringList>

#include "../models/account.h"
#include "../models/contact-card.h"


class QNetworkReply;
class QNetworkRequest;
class QDebug;

class CardDavClient : public QObject
{
    Q_OBJECT
public:
    explicit CardDavClient(QObject *parent = nullptr);

    void fetchContacts(const Account &account);

signals:
    void contactsReady(const QVector<ContactCard> &contacts);
    void errorOccurred(const QString &message);

private:
    void startICloudDiscovery();
    void resolveWellKnown();
    void findCurrentUserPrincipal(const QUrl &baseUrl);
    void findAddressbookHomeSet(const QUrl &baseUrl, const QString &principalPath);
    void findFirstAddressbookCollection(const QUrl &baseUrl, const QString &homeSetPath);
    void listCardHrefs(const QUrl &collectionUrl);
    void fetchCards(const QUrl &collectionUrl, const QStringList &hrefs);

    QNetworkAccessManager m_network;
    Account m_account;

};
