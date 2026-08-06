#include "SmtpClient.h"
#include "OAuthUtils.h"

#include <QDateTime>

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
    m_account = account;
    m_to = to;
    m_subject = subject;
    m_body = plainTextBody;
    m_readBuffer.clear();

    m_state = State::Connected;
    m_socket.connectToHost(account.smtpHost, account.smtpPort);
}

void SmtpClient::writeLine(const QString &line)
{
    m_socket.write((line + QStringLiteral("\r\n")).toUtf8());
}

void SmtpClient::onEncrypted()
{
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
            emit failed(QStringLiteral("Unexpected greeting: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::Ehlo1:
        if (code == 250) {
            m_state = State::StartTls;
            writeLine(QStringLiteral("STARTTLS"));
        } else {
            emit failed(QStringLiteral("EHLO failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::StartTls:
        if (code == 220) {
            m_socket.startClientEncryption(); // -> onEncrypted() sends EHLO again
        } else {
            emit failed(QStringLiteral("STARTTLS failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::Ehlo2:
        if (code == 250) {
            if (m_account.provider == MailProvider::Gmail) {
                m_state = State::AuthXOAuth2;
                const QByteArray token = OAuthUtils::buildXOAuth2Token(
                    m_account.emailAddress, m_account.oauthAccessToken);
                writeLine(QStringLiteral("AUTH XOAUTH2 ") + QString::fromLatin1(token));
            } else {
                m_state = State::AuthLogin;
                writeLine(QStringLiteral("AUTH LOGIN"));
            }
        } else {
            emit failed(QStringLiteral("EHLO (post-TLS) failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthXOAuth2:
        if (code == 235) {
            m_state = State::MailFrom;
            writeLine(QStringLiteral("MAIL FROM:<%1>").arg(m_account.emailAddress));
        } else if (code == 334) {
            // Server returned a base64 JSON error and is waiting for us to
            // acknowledge with an empty line before it sends the final
            // failure code.
            writeLine(QString());
        } else {
            emit failed(QStringLiteral("XOAUTH2 authentication failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthLogin:
        if (code == 334) {
            m_state = State::AuthUser;
            writeLine(QString::fromUtf8(m_account.emailAddress.toUtf8().toBase64()));
        } else {
            emit failed(QStringLiteral("AUTH LOGIN rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthUser:
        if (code == 334) {
            m_state = State::AuthPass;
            writeLine(QString::fromUtf8(m_account.appSpecificPassword.toUtf8().toBase64()));
        } else {
            emit failed(QStringLiteral("Username rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::AuthPass:
        if (code == 235) {
            m_state = State::MailFrom;
            writeLine(QStringLiteral("MAIL FROM:<%1>").arg(m_account.emailAddress));
        } else {
            emit failed(QStringLiteral("Authentication failed: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::MailFrom:
        if (code == 250) {
            m_state = State::RcptTo;
            writeLine(QStringLiteral("RCPT TO:<%1>").arg(m_to));
        } else {
            emit failed(QStringLiteral("MAIL FROM rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::RcptTo:
        if (code == 250) {
            m_state = State::Data;
            writeLine(QStringLiteral("DATA"));
        } else {
            emit failed(QStringLiteral("RCPT TO rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::Data:
        if (code == 354) {
            m_state = State::SendingBody;
            m_socket.write(buildMessageSource());
            m_socket.write("\r\n.\r\n");
        } else {
            emit failed(QStringLiteral("DATA rejected: %1").arg(QString::fromUtf8(line)));
        }
        break;

    case State::SendingBody:
        if (code == 250) {
            m_state = State::Quit;
            writeLine(QStringLiteral("QUIT"));
            emit sent();
        } else {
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

void SmtpClient::onSocketError(QAbstractSocket::SocketError)
{
    emit failed(m_socket.errorString());
}
