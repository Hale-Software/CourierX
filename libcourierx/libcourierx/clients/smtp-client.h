#pragma once

#include <QObject>
#include <QSslSocket>
#include <QStringList>

#include "../models/account.h"
#include "../util/oauth-utils.h"


class QDateTime;
class QDebug;

// Minimal SMTP client (STARTTLS on port 587) for sending mail through
// iCloud. Like ImapClient, this talks the wire protocol directly since
// Qt has no built-in SMTP support.
class SmtpClient : public QObject
{
    Q_OBJECT
public:
    explicit SmtpClient(QObject *parent = nullptr);

    void sendMessage(const Account &account,
                      const QString &to,
                      const QString &subject,
                      const QString &plainTextBody);

signals:
    void sent();
    void failed(const QString &reason);

private slots:
    void onReadyRead();
    void onSocketError(QAbstractSocket::SocketError error);
    void onEncrypted();

private:
    enum class State
    {
        Idle,
        Connected,      // TCP connected, waiting for 220 greeting
        Ehlo1,          // EHLO before STARTTLS
        StartTls,
        Ehlo2,          // EHLO again after TLS is up
        AuthLogin,
        AuthUser,
        AuthPass,
        AuthXOAuth2,    // Gmail: single AUTH XOAUTH2 <token> command
        MailFrom,
        RcptTo,
        Data,
        SendingBody,
        Quit
    };

    void writeLine(const QString &line);
    void handleLine(const QByteArray &line);
    QByteArray buildMessageSource() const;

    QSslSocket m_socket;
    Account m_account;
    State m_state = State::Idle;

    QString m_to;
    QString m_subject;
    QString m_body;
    QByteArray m_readBuffer;
};
