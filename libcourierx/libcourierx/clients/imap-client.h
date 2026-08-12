#pragma once

#include <QObject>
#include <QSslSocket>
#include <QVector>
#include <QByteArray>
#include <QMap>

#include <functional>

#include "../models/account.h"
#include "../models/email-message.h"
#include "../io/database-manager.h"
#include "../parsers/mime-parser.h"
#include "../util/oauth-utils.h"


/**
 * @class ImapClient
 * @brief A client for interacting with an IMAP (Internet Message Access Protocol) server.
 *
 * The ImapClient class provides functionality to connect to an IMAP server,
 * authenticate the user, fetch messages, and perform operations on mail folders.
 */
class ImapClient : public QObject
{
    Q_OBJECT
public:
    /**
     *
     * @param dbManager
     * @param parent
     */
    explicit ImapClient(DatabaseManager *dbManager, QObject *parent = nullptr);

    /**
     *
     * @param account Account object to attempt connection and login
     */
    void connectAndLogin(const Account &account);

    /**
     *
     * @param accountId Account ID in database to fetch new mail.
     * @param folderName Name of mail folder to fetch.
     */
    void fetchNewMail(int accountId, const QString &folderName);

    /**
     *
     * @param folder
     * @param maxCount
     */
    void fetchMessageList(int accountId, const QString &folder = QStringLiteral("INBOX"), int maxCount = 50);

    /**
     *
     * @param uid
     */
    void fetchMessageBody(quint32 uid);

    /**
     *
     * @param accountId
     * @param folderName
     */
    void enterIdleState(int accountId, const QString &folderName);

    /**
     *
     */
    void exitIdleState();

    /**
     *
     */
    void disconnectFromHost();

signals:
    /**
     *
     */
    void connected();

    /**
     *
     */
    void loginSucceeded();

    /**
     *
     * @param reason
     */
    void loginFailed(const QString &reason);

    /**
     *
     * @param messages
     */
    void messageListReady(const QVector<EmailMessage> &messages);

    /**
     *
     * @param uid
     * @param plainTextBody
     * @param htmlBody
     * @param attachments
     */
    void messageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments);

    /**
     *
     * @param message
     */
    void errorOccurred(const QString &message);

    /**
     *
     * @param totalEmails
     */
    void newMailArrived(int totalEmails);

private slots:
    /**
     *
     */
    void onEncrypted();

    /**
     *
     */
    void onReadyRead();

    /**
     *
     * @param errors
     */
    void onSslErrors(const QList<QSslError> &errors);

    /**
     *
     * @param error
     */
    void onSocketError(QAbstractSocket::SocketError error);

private:
    /**
     *
     */
    enum class State
    {
        Disconnected,
        Connecting,
        AwaitingGreeting,
        LoggingIn,
        Idle,
        Selecting,
        FetchingList,
        FetchingBody,
        SelectingForNewMail,
        FetchingNewMail,
        Idling
    };

    /**
     *
     * @return
     */
    QString nextTag();

    /**
     *
     * @param command
     */
    void sendCommand(const QString &command);

    /**
     *
     * @param line
     */
    void sendRawLine(const QString &line);

    /**
     *
     */
    void beginLogin();

    /**
     *
     */
    void processBuffer();

    /**
     *
     * @param line
     * @param literals
     */
    void processLine(const QByteArray &line, const QVector<QByteArray> &literals);

    /**
     *
     * @param line
     * @param literals
     */
    void parseFetchListLine(const QByteArray &line, const QVector<QByteArray> &literals);

    /**
     *
     * @param line
     * @param bodyLiteral
     */
    void parseFetchBodyLine(const QByteArray &line, const QByteArray &bodyLiteral);

    /**
     *
     * @param ok
     * @param statusLine
     */
    void handleCommandComplete(bool ok, const QByteArray &statusLine);

    /**
     *
     * @param line
     */
    void handleIdleUntagged(const QByteArray &line);

    /**
     *
     */
    void maybeResumeIdle();


    QSslSocket m_socket;
    Account m_account;
    State m_state = State::Disconnected;
    MimeParser m_mimeParser;
    DatabaseManager *m_dbManager;

    int m_tagCounter = 0;
    int m_literalBytesRemaining = 0;
    int m_requestedMaxCount = 50;
    int m_newMailAccountId = -1;
    int m_newMailLastUid = 0;
    int m_idleAccountId = -1;
    int m_listAccountId = -1;
    int m_listFolder = -1;

    bool m_isIdling = false;
    bool m_idleModeEnabled = false;
    bool m_idleRefreshPending = false;

    QString m_currentTag;
    QString m_newMailFolder;
    QString m_idleFolder;

    QByteArray m_buffer;
    QByteArray m_pendingLineText;
    QByteArray m_pendingLiteralPayload;

    QVector<int> m_pendingLiteralLengths;
    QVector<EmailMessage> m_pendingMessages;
    QMap<quint32, EmailMessage> m_cache;

    quint32 m_pendingBodyUid = 0;
    std::function<void()> m_pendingIdleAction;

};
