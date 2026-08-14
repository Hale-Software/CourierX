#include <QDateTime>
#include <QDebug>

#include "smtp-client.h"
#include "../logger.h"


SmtpClient::SmtpClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QSslSocket::readyRead, this, &SmtpClient::onReadyRead);
    connect(&m_socket, &QSslSocket::errorOccurred, this, &SmtpClient::onSocketError);
    connect(&m_socket, &QSslSocket::encrypted, this, &SmtpClient::onEncrypted);
}

void SmtpClient::sendMessage(const Account &account, const QString &to,
                              const QString &subject, const QString &plainTextBody)
{
    qCDebug(logNetwork) << "Sending mail from" << account.emailAddress << "to" << to
                        << "- subject:" << subject << "(" << plainTextBody.size() << "byte body )";

    m_account = account;
    m_to = to;
    m_subject = subject;
    m_body = plainTextBody;
    m_readBuffer.clear();

    m_state = State::Connected;
    qCDebug(logNetwork) << "Connecting to SMTP server" << account.smtpHost << ":" << account.smtpPort;
    m_socket.connectToHost(account.smtpHost, account.smtpPort);
}

void SmtpClient::writeLine(const QString &line)
{
    m_socket.write((line + QStringLiteral("\r\n")).toUtf8());
}

void SmtpClient::onEncrypted()
{
    qCDebug(logNetwork) << "SMTP TLS handshake complete";
    m_state = State::Ehlo2;
    writeLine(QStringLiteral("EHLO icloudmailclient.local"));
}

void SmtpClient::onReadyRead()
{
    m_readBuffer += m_socket.readAll();

    int idx;
    while ((idx = m_readBuffer.indexOf("\r\n")) != -1) {
        const QByteArray line = m_readBuffer.left(idx);
        m_readBuffer.remove(0, idx + 2);
        handleLine(line);
    }
}

void SmtpClient::handleLine(const QByteArray &line)
{
    // Multi-line SMTP replies use "250-" for continuation and "250 " for
    // the final line of the block; only act once we see the final line.
    if (line.size() >= 4 && line.at(3) == '-')
        return;

    const int code = line.left(3).toInt();

    switch (m_state) {
    case State::Connected:
        if (code == 220) {
            m_state = State::Ehlo1;
            writeLine(QStringLiteral("EHLO icloudmailclient.local"));
        } else {
            qCWarning(logNetwork) << "SMTP unexpected greeting from" << m_account.smtpHost << ":" << QString::fromUtf8(line);
            emit failed(QStringLiteral("Unexpected greeting: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::Ehlo1:
        if (code == 250) {
            m_state = State::StartTls;
            writeLine(QStringLiteral("STARTTLS"));
        } else {
            qCWarning(logNetwork) << "SMTP EHLO rejected:" << QString::fromUtf8(line);
            emit failed(QStringLiteral("EHLO failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::StartTls:
        if (code == 220) {
            qCDebug(logNetwork) << "STARTTLS accepted, beginning TLS handshake";
            m_socket.startClientEncryption(); // -> onEncrypted() sends EHLO again
        } else {
            qCWarning(logNetwork) << "SMTP STARTTLS rejected:" << QString::fromUtf8(line);
            emit failed(QStringLiteral("STARTTLS failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::Ehlo2:
        if (code == 250) {
            if (m_account.provider == MailProvider::Gmail) {
                m_state = State::AuthXOAuth2;
                qCDebug(logNetwork) << "Authenticating via XOAUTH2 as" << m_account.emailAddress;
                const QByteArray token = OAuthUtils::buildXOAuth2Token(
                    m_account.emailAddress, m_account.oauthAccessToken);
                writeLine(QStringLiteral("AUTH XOAUTH2 ") + QString::fromLatin1(token));
            } else {
                m_state = State::AuthLogin;
                qCDebug(logNetwork) << "Authenticating via AUTH LOGIN as" << m_account.emailAddress;
                writeLine(QStringLiteral("AUTH LOGIN"));
            }
        } else {
            qCWarning(logNetwork) << "SMTP post-TLS EHLO rejected:" << QString::fromUtf8(line);
            emit failed(QStringLiteral("EHLO (post-TLS) failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthXOAuth2:
        if (code == 235) {
            m_state = State::MailFrom;
            qCDebug(logNetwork) << "XOAUTH2 authentication succeeded";
            writeLine(QStringLiteral("MAIL FROM:<%1>").arg(m_account.emailAddress));
        } else if (code == 334) {
            // NOTE: intentionally not logging this line -- it's a base64
            // JSON error blob from the server, but the continuation
            // response could echo back attempted-credential context.
            writeLine(QString());
        } else {
            qCWarning(logNetwork) << "XOAUTH2 authentication failed for" << m_account.emailAddress << "- response code" << code;
            emit failed(QStringLiteral("XOAUTH2 authentication failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthLogin:
        if (code == 334) {
            m_state = State::AuthUser;
            writeLine(QString::fromUtf8(m_account.emailAddress.toUtf8().toBase64()));
        } else {
            qCWarning(logNetwork) << "SMTP Auth Login failed for" << m_account.emailAddress << "- response code" << code;
            emit failed(QStringLiteral("AUTH LOGIN rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthUser:
        if (code == 334) {
            m_state = State::AuthPass;
            writeLine(QString::fromUtf8(m_account.appSpecificPassword.toUtf8().toBase64()));
        } else {
            qCWarning(logNetwork) << "SMTP Auth User failed for" << m_account.emailAddress << "- response code" << code;
            emit failed(QStringLiteral("Username rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthPass:
        if (code == 235) {
            m_state = State::MailFrom;
            writeLine(QStringLiteral("MAIL FROM:<%1>").arg(m_account.emailAddress));
        } else {
            qCWarning(logNetwork) << "SMTP Auth Password failed for" << m_account.emailAddress << "- response code" << code;
            emit failed(QStringLiteral("Authentication failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::MailFrom:
        if (code == 250) {
            m_state = State::RcptTo;
            writeLine(QStringLiteral("RCPT TO:<%1>").arg(m_to));
        } else {
            qCWarning(logNetwork) << "SMTP Mail From failed for" << m_account.emailAddress << "- response code" << code;
            emit failed(QStringLiteral("MAIL FROM rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::RcptTo:
        if (code == 250) {
            m_state = State::Data;
            writeLine(QStringLiteral("DATA"));
        } else {
            qCWarning(logNetwork) << "SMTP RCPT To failed for" << m_account.emailAddress << "- response code" << code;
            emit failed(QStringLiteral("RCPT TO rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::Data:
        if (code == 354) {
            m_state = State::SendingBody;
            m_socket.write(buildMessageSource());
            m_socket.write("\r\n.\r\n");
        } else {
            qCWarning(logNetwork) << "SMTP Data failed for" << m_account.emailAddress << "- response code" << code;
            emit failed(QStringLiteral("DATA rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::SendingBody:
        if (code == 250) {
            m_state = State::Quit;
            qCDebug(logNetwork) << "Message accepted by" << m_account.smtpHost << "for" << m_to;
            writeLine(QStringLiteral("QUIT"));
            emit sent();
        } else {
            qCWarning(logNetwork) << "Message rejected by" << m_account.smtpHost << ":" << QString::fromUtf8(line);
            emit failed(QStringLiteral("Message rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    default:
        break;
    }
}

QByteArray SmtpClient::buildMessageSource() const
{
    // Bare-bones RFC 5322 message. Dot-stuffing (lines starting with '.')
    // and MIME/attachment support are not implemented yet.
    QString src;
    src += QStringLiteral("From: %1\r\n").arg(m_account.emailAddress);
    src += QStringLiteral("To: %1\r\n").arg(m_to);
    src += QStringLiteral("Subject: %1\r\n").arg(m_subject);
    src += QStringLiteral("Date: %1\r\n").arg(QDateTime::currentDateTimeUtc().toString(Qt::RFC2822Date));
    src += QStringLiteral("Content-Type: text/plain; charset=utf-8\r\n");
    src += QStringLiteral("\r\n");
    src += m_body;
    return src.toUtf8();
}

void SmtpClient::onSocketError(QAbstractSocket::SocketError error)
{
    qCWarning(logNetwork) << "SMTP socket error connecting to" << m_account.smtpHost << ":" << m_socket.errorString() << "(" << error << ")";
    emit failed(m_socket.errorString());
}
