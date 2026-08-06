#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QVector>
#include <QUrl>
#include <QStringList>

#include "Account.h"
#include "ContactCard.h"

// CardDAV client for fetching a read-only contact list. Same discovery
// pattern as CalDavClient: iCloud needs the well-known -> principal ->
// addressbook-home-set -> collection chain, Google's endpoint is
// deterministic per account.
//
// Fetching itself is two steps: PROPFIND (Depth: 1) to enumerate the
// vCard hrefs in the collection, then an addressbook-multiget REPORT to
// pull their address-data in one batch.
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
