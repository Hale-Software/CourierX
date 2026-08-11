#pragma once

#include <QObject>
#include <QSslSocket>
#include <QVector>
#include <QByteArray>
#include <QMap>

#include <functional>

#include "../logger.h"
#include "../models/account.h"
#include "../models/email-message.h"
#include "../io/database-manager.h"
#include "../parsers/mime-parser.h"
#include "../util/oauth-utils.h"


class QRegularExpression;
class QDebug;

class ImapClient : public QObject
{
    Q_OBJECT
public:
    explicit ImapClient(DatabaseManager *dbManager, QObject *parent = nullptr);

    void connectAndLogin(const Account &account);
    void fetchMessageList(const QString &folder = QStringLiteral("INBOX"), int maxCount = 50);
    void fetchMessageBody(quint32 uid);
    void disconnectFromHost();
    void fetchNewMail(int accountId, const QString &folderName);
    void enterIdleState(int accountId, const QString &folderName);
    void exitIdleState();

signals:
    void connected();
    void loginSucceeded();
    void loginFailed(const QString &reason);
    void messageListReady(const QVector<EmailMessage> &messages);
    void messageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments);
    void errorOccurred(const QString &message);
    void newMailArrived(int totalEmails);

private slots:
    void onEncrypted();
    void onReadyRead();
    void onSslErrors(const QList<QSslError> &errors);
    void onSocketError(QAbstractSocket::SocketError error);

private:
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

    QString nextTag();
    void sendCommand(const QString &command);
    void sendRawLine(const QString &line);
    void beginLogin();
    void processBuffer();
    void processLine(const QByteArray &line, const QVector<QByteArray> &literals);
    void parseFetchListLine(const QByteArray &line, const QVector<QByteArray> &literals);
    void parseFetchBodyLine(const QByteArray &line, const QByteArray &bodyLiteral);
    void handleCommandComplete(bool ok, const QByteArray &statusLine);
    void handleIdleUntagged(const QByteArray &line);
    void maybeResumeIdle();

    QSslSocket m_socket;
    Account m_account;
    State m_state = State::Disconnected;
    MimeParser m_mimeParser;

    int m_tagCounter = 0;
    QString m_currentTag;
    QByteArray m_buffer;

    bool m_isIdling = false;

    QByteArray m_pendingLineText;
    QByteArray m_pendingLiteralPayload;
    QVector<int> m_pendingLiteralLengths;
    int m_literalBytesRemaining = 0;

    QVector<EmailMessage> m_pendingMessages;
    QMap<quint32, EmailMessage> m_cache;
    quint32 m_pendingBodyUid = 0;
    int m_requestedMaxCount = 50;

    int m_newMailAccountId = -1;
    QString m_newMailFolder;
    int m_newMailLastUid = 0;

    DatabaseManager *m_dbManager;

    bool m_idleModeEnabled = false;
    int m_idleAccountId = -1;
    QString m_idleFolder;
    bool m_idleRefreshPending = false;
    std::function<void()> m_pendingIdleAction;

};
