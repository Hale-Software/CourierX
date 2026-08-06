#pragma once

#include <QObject>
#include <QSslSocket>
#include <QVector>
#include <QByteArray>
#include <QMap>

#include "Account.h"
#include "EmailMessage.h"

// Minimal hand-rolled IMAP4rev1 client. Qt has no built-in IMAP support,
// so this talks the wire protocol directly over QSslSocket: tagged
// commands out, tagged/untagged responses in.
//
// This is intentionally a starting scaffold, not a complete IMAP
// implementation -- header parsing is regex/heuristic based rather than a
// full RFC 2822 / IMAP envelope parser, and only a single connection /
// single outstanding command at a time is supported. It does correctly
// handle IMAP literals ({N} byte-count blocks), since real servers
// virtually always return header/body FETCH data that way.
class ImapClient : public QObject
{
    Q_OBJECT
public:
    explicit ImapClient(QObject *parent = nullptr);

    void connectAndLogin(const Account &account);
    void fetchMessageList(const QString &folder = QStringLiteral("INBOX"), int maxCount = 50);
    void fetchMessageBody(quint32 uid);
    void disconnectFromHost();

signals:
    void connected();
    void loginSucceeded();
    void loginFailed(const QString &reason);
    void messageListReady(const QVector<EmailMessage> &messages);
    void messageBodyReady(quint32 uid, const QString &plainTextBody);
    void errorOccurred(const QString &message);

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
        FetchingBody
    };

    QString nextTag();
    void sendCommand(const QString &command);
    void sendRawLine(const QString &line); // no tag prefix -- used for SASL continuations
    void beginLogin();

    // Consumes m_buffer, reassembling logical response lines and pulling
    // out any IMAP literal ({N}) payload that appears on them, then hands
    // each complete line + its (possibly empty) literal payload off to
    // processLine().
    void processBuffer();
    void processLine(const QByteArray &line, const QByteArray &literalPayload);
    void parseFetchListLine(const QByteArray &line, const QByteArray &headerLiteral);
    void parseFetchBodyLine(const QByteArray &line, const QByteArray &bodyLiteral);
    void handleCommandComplete(bool ok, const QByteArray &statusLine);

    QSslSocket m_socket;
    Account m_account;
    State m_state = State::Disconnected;

    int m_tagCounter = 0;
    QString m_currentTag;
    QByteArray m_buffer;

    // In-progress logical line reassembly (see processBuffer()).
    QByteArray m_pendingLineText;
    QByteArray m_pendingLiteralPayload;
    int m_literalBytesRemaining = 0;

    QVector<EmailMessage> m_pendingMessages;
    QMap<quint32, EmailMessage> m_cache;
    quint32 m_pendingBodyUid = 0;
    int m_requestedMaxCount = 50;
};
