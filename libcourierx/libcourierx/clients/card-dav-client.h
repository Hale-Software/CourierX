#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QVector>
#include <QUrl>

#include "../models/account.h"
#include "../models/contact-card.h"


class QNetworkReply;

// Minimal CardDAV client, mirroring CalDavClient's discovery chain
// (RFC 6352 / RFC 6764) but for contacts:
//   1. PROPFIND the well-known URL for current-user-principal
//   2. PROPFIND the principal for addressbook-home-set
//   3. PROPFIND the home set (Depth: 1) to enumerate addressbook collections
//   4. REPORT (addressbook-query) each addressbook collection for vCards,
//      one request per addressbook, fanned out in parallel
//
// The addressbook-query filter matches on "FN exists" (a prop-filter with
// no test children matches any vCard that has the property at all, per
// RFC 6352 §10.5.1) as a simple stand-in for "give me everything" -- good
// enough for a scaffold, not a real incremental-sync client.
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
    void discoverPrincipal();
    void discoverAddressbookHomeSet(const QUrl &principalUrl);
    void discoverAddressbooks(const QUrl &homeSetUrl);
    void fetchContactsForAddressbook(const QUrl &addressbookUrl);
    void finishAddressbookFetch();

    QNetworkReply *sendPropfind(const QUrl &url, const QByteArray &body, int depth);
    QNetworkReply *sendReport(const QUrl &url, const QByteArray &body, int depth);

    QNetworkAccessManager m_network;
    Account m_account;
    QUrl m_baseUrl;

    QVector<ContactCard> m_aggregatedContacts;
    int m_pendingAddressbookRequests = 0;
    bool m_hadError = false;

};
