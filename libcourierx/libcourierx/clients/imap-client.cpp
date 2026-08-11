#include <QRegularExpression>
#include <QDebug>

#include "imap-client.h"


ImapClient::ImapClient(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent),
      m_dbManager(dbManager)
{
    connect(&m_socket, &QSslSocket::encrypted, this, &ImapClient::onEncrypted);
    connect(&m_socket, &QSslSocket::readyRead, this, &ImapClient::onReadyRead);
    connect(&m_socket, &QSslSocket::sslErrors, this, &ImapClient::onSslErrors);
    connect(&m_socket, &QSslSocket::errorOccurred, this, &ImapClient::onSocketError);
}

void ImapClient::connectAndLogin(const Account &account)
{
    m_account = account;
    m_state = State::Connecting;
    m_buffer.clear();
    m_isIdling = false;
    m_socket.connectToHostEncrypted(account.imapHost, account.imapPort);
}

void ImapClient::fetchNewMail(int accountId, const QString &folderName)
{
    if (m_state != State::Idle) {
        emit errorOccurred(QStringLiteral("IMAP client busy"));
        return;
    }

    m_newMailAccountId = accountId;
    m_newMailFolder = folderName;
    m_newMailLastUid = m_dbManager->getLastUid(accountId, folderName);

    m_state = State::SelectingForNewMail;
    sendCommand(QStringLiteral("SELECT %1").arg(folderName));
}

void ImapClient::enterIdleState(int accountId, const QString &folderName)
{
    m_idleModeEnabled = true;
    m_idleAccountId = accountId;
    m_idleFolder = folderName;

    if (!m_socket.isOpen() || m_state != State::Idle || m_isIdling)
        return;

    m_currentTag = nextTag();
    sendRawLine(m_currentTag + QStringLiteral(" IDLE"));
    m_state = State::Idling;
    m_isIdling = true;
    qCDebug(logIMAP) << "Sent IDLE command to IMAP server";
}

void ImapClient::exitIdleState()
{
    if (!m_isIdling)
        return;

    // No tag on DONE -- it terminates the still-open IDLE command, whose
    // tagged completion (matching m_currentTag from enterIdleState) will
    // arrive shortly after.
    sendRawLine(QStringLiteral("DONE"));
    m_isIdling = false;
    qCDebug(logIMAP) << "Sent DONE to end IMAP IDLE";
}

void ImapClient::onEncrypted()
{
    // Server sends an untagged greeting ("* OK ...") once the TLS
    // handshake completes; wait for it before logging in.
    m_state = State::AwaitingGreeting;
    emit connected();
}

QString ImapClient::nextTag()
{
    return QStringLiteral("A%1").arg(++m_tagCounter, 4, 10, QChar('0'));
}

void ImapClient::sendCommand(const QString &command)
{
    m_currentTag = nextTag();
    const QString line = m_currentTag + QLatin1Char(' ') + command + QStringLiteral("\r\n");
    m_socket.write(line.toUtf8());
}

void ImapClient::sendRawLine(const QString &line)
{
    m_socket.write((line + QStringLiteral("\r\n")).toUtf8());
}

void ImapClient::beginLogin()
{
    if (m_account.provider == MailProvider::Gmail) {
        const QByteArray token =
            OAuthUtils::buildXOAuth2Token(m_account.emailAddress, m_account.oauthAccessToken);
        m_currentTag = nextTag();
        // SASL-IR: append the initial response directly to AUTHENTICATE so
        // this is normally a single round trip; we still handle "+"
        // continuations above in case the server asks for one anyway
        // (e.g. to report an error as a base64 JSON blob).
        sendRawLine(m_currentTag + QStringLiteral(" AUTHENTICATE XOAUTH2 ") + QString::fromLatin1(token));
    } else {
        sendCommand(QStringLiteral("LOGIN %1 %2")
                        .arg(m_account.emailAddress, m_account.appSpecificPassword));
    }
}

void ImapClient::onReadyRead()
{
    m_buffer += m_socket.readAll();
    processBuffer();
}

void ImapClient::processBuffer()
{
    for (;;) {
        // Mid-literal: consume raw bytes regardless of their content (a
        // header block or message body can itself contain "\r\n", so this
        // must NOT be treated as line-oriented data).
        if (m_literalBytesRemaining > 0) {
            const int take = qMin(m_literalBytesRemaining, m_buffer.size());
            if (take == 0)
                return; // no data yet
            m_pendingLiteralPayload += m_buffer.left(take);
            m_buffer.remove(0, take);
            m_literalBytesRemaining -= take;
            if (m_literalBytesRemaining > 0)
                return; // need more data before the literal is complete
            continue;   // literal done; keep scanning the same logical line
        }

        const int idx = m_buffer.indexOf("\r\n");
        if (idx == -1)
            return; // incomplete line, wait for more data

        const QByteArray segment = m_buffer.left(idx);
        m_buffer.remove(0, idx + 2);

        // A segment ending in "{N}" or "{N+}" means N bytes of literal
        // data immediately follow (RFC 3501 section 4.3) -- not another
        // CRLF-terminated line.
        static const QRegularExpression literalRe(QStringLiteral("\\{(\\d+)\\+?\\}$"));
        const auto match = literalRe.match(QString::fromLatin1(segment));
        if (match.hasMatch()) {
            m_pendingLineText += segment;
            m_literalBytesRemaining = match.captured(1).toInt();
            continue;
        }

        // Plain end of a logical line.
        m_pendingLineText += segment;
        const QByteArray text = m_pendingLineText;
        const QByteArray literal = m_pendingLiteralPayload;
        m_pendingLineText.clear();
        m_pendingLiteralPayload.clear();
        processLine(text, literal);
    }
}

void ImapClient::processLine(const QByteArray &line, const QByteArray &literalPayload)
{
    // Untagged greeting -> proceed to authentication.
    if (m_state == State::AwaitingGreeting && line.startsWith("* OK")) {
        m_state = State::LoggingIn;
        beginLogin();
        return;
    }

    // SASL continuation request during XOAUTH2, e.g. "+ " (success -- server
    // is ready for the next step) or "+ <base64 error json>" (failure --
    // server wants us to send an empty line to get the tagged NO/BAD).
    if (m_state == State::LoggingIn && line.startsWith("+")) {
        sendRawLine(QString());
        return;
    }

    // IDLE has its own response shape: a "+" continuation right after we
    // send IDLE, then any number of untagged pushes until we send DONE,
    // then a normal tagged completion for the original IDLE tag.
    if (m_state == State::Idling) {
        if (line.startsWith("+")) {
            return; // "+ idling" -- nothing to do, server is now pushing updates
        }
        if (line.startsWith("* ")) {
            handleIdleUntagged(line);
            return;
        }
        if (line.startsWith(m_currentTag.toUtf8() + " ")) {
            m_state = State::Idle;

            if (m_pendingIdleAction) {
                auto action = m_pendingIdleAction;
                m_pendingIdleAction = nullptr;
                action();
            } else if (m_idleRefreshPending) {
                m_idleRefreshPending = false;
                fetchNewMail(m_idleAccountId, m_idleFolder);
            }
        }
        return;
    }

    // Untagged data during a FETCH (message list or body).
    if (line.startsWith("* ")) {
        if (m_state == State::FetchingList || m_state == State::FetchingNewMail)
            parseFetchListLine(line, literalPayload);
        else if (m_state == State::FetchingBody)
            parseFetchBodyLine(line, literalPayload);
        return;
    }

    // Tagged completion response, e.g. "A0002 OK LOGIN completed".
    if (line.startsWith(m_currentTag.toUtf8() + " ")) {
        const bool ok = line.contains(" OK ") || line.endsWith(" OK");
        handleCommandComplete(ok, line);
    }
}

void ImapClient::maybeResumeIdle()
{
    if (m_idleModeEnabled && m_state == State::Idle && !m_pendingIdleAction)
        enterIdleState(m_idleAccountId, m_idleFolder);
}

void ImapClient::handleIdleUntagged(const QByteArray &line)
{
    static const QRegularExpression existsRe(QStringLiteral("^\\*\\s+(\\d+)\\s+EXISTS"));
    if (existsRe.match(QString::fromLatin1(line)).hasMatch()) {
        m_idleRefreshPending = true;
        exitIdleState();
    }
}

void ImapClient::handleCommandComplete(bool ok, const QByteArray &statusLine)
{
    switch (m_state) {
        case State::LoggingIn:
            if (ok) {
                m_state = State::Idle;
                emit loginSucceeded();
            } else {
                m_state = State::Idle;
                emit loginFailed(QString::fromUtf8(statusLine));
            }
            break;

        case State::Selecting:
            if (ok) {
                // Now that the mailbox is selected, request the most recent
                // messages. Real code should track EXISTS/UIDNEXT from the
                // SELECT response instead of hardcoding a UID range.
                m_state = State::FetchingList;
                m_pendingMessages.clear();
                const QString range = QStringLiteral("1:*");
                sendCommand(QStringLiteral(
                            "UID FETCH %1 (FLAGS BODY.PEEK[HEADER.FIELDS (SUBJECT FROM TO DATE)])")
                            .arg(range));
            } else {
                m_state = State::Idle;
                emit errorOccurred(QStringLiteral("SELECT failed: %1").arg(QString::fromUtf8(statusLine)));
            }
            break;

        case State::SelectingForNewMail:
            if (ok) {
                m_state = State::FetchingNewMail;
                m_pendingMessages.clear();
                const quint32 startUid = static_cast<quint32>(m_newMailLastUid) + 1;
                sendCommand(QStringLiteral(
                            "UID FETCH %1:* (FLAGS BODY.PEEK[HEADER.FIELDS (SUBJECT FROM TO DATE)])")
                            .arg(startUid));
            } else {
                m_state = State::Idle;
                emit errorOccurred(QStringLiteral("SELECT failed: %1").arg(QString::fromUtf8(statusLine)));
            }
            break;

        case State::FetchingList: {
            m_state = State::Idle;
            // Keep only the most recent N messages.
            QVector<EmailMessage> result = m_pendingMessages;
            if (result.size() > m_requestedMaxCount)
                result = result.mid(result.size() - m_requestedMaxCount);
            for (const auto &msg : result)
                m_cache.insert(msg.uid, msg);
            emit messageListReady(result);
            break;
        }

        case State::FetchingNewMail: {
            m_state = State::Idle;

            // A UID FETCH for "lastUid+1:*" can legitimately return nothing,
            // but some servers echo the highest existing UID even when it
            // doesn't satisfy the range; guard against re-inserting anything
            // we've already recorded.
            int insertedCount = 0;
            for (const EmailMessage &msg : std::as_const(m_pendingMessages)) {
                if (msg.uid == 0 || msg.uid <= static_cast<quint32>(m_newMailLastUid))
                    continue;

                EmailRecord record;
                record.accountId = m_newMailAccountId;
                record.folderName = m_newMailFolder;
                record.imapUid = static_cast<int>(msg.uid);
                record.sender = msg.from;
                record.subject = msg.subject;
                record.dateReceived = msg.date;
                record.isRead = msg.seen;

                if (m_dbManager->insertEmail(record))
                    ++insertedCount;

                m_cache.insert(msg.uid, msg);
            }

            m_pendingMessages.clear();
            if (insertedCount > 0)
                emit newMailArrived(insertedCount);
            break;
        }

        case State::FetchingBody: {
            m_state = State::Idle;
            auto it = m_cache.find(m_pendingBodyUid);
            const QString plain = (it != m_cache.end()) ? it->bodyPlain : QString();
            const QString html  = (it != m_cache.end()) ? it->bodyHtml  : QString();
            const QList<MimePart> attachments = (it != m_cache.end()) ? it->attachments : QList<MimePart>();
            emit messageBodyReady(m_pendingBodyUid, plain, html, attachments);
            maybeResumeIdle();
            break;
        }

        default:
            break;
    }
}

namespace {

// RFC 2822 §2.2.3 header folding: a continuation line starts with a space
// or tab and is logically part of the previous field's value. Long
// Subject/From lines are folded like this in practice (Gmail does this
// routinely), and without unfolding first, a field regex anchored on ^/$
// only ever sees the first physical line.
QString unfoldHeaders(const QString &text)
{
    static const QRegularExpression foldRe(QStringLiteral("\r\n[ \t]+"));
    QString unfolded = text;
    unfolded.replace(foldRe, QStringLiteral(" "));
    return unfolded;
}

// Minimal RFC 2047 MIME "encoded-word" decoder for header values like
// "=?UTF-8?B?SGVsbG8=?=" or "=?UTF-8?Q?Hello?=". Only handles UTF-8/ASCII
// charsets (the overwhelming majority in practice) and does not attempt
// to merge adjacent encoded-words the way a fully compliant decoder
// would -- good enough for display, not a general MIME header parser.
QString decodeMimeHeaderWord(const QString &raw)
{
    static const QRegularExpression wordRe(
        QStringLiteral("=\\?([^?]+)\\?([bBqQ])\\?([^?]*)\\?="));

    QString result = raw;
    QRegularExpressionMatchIterator it = wordRe.globalMatch(raw);
    // Replace matches back-to-front so earlier match offsets stay valid.
    QVector<QRegularExpressionMatch> matches;
    while (it.hasNext())
        matches.push_back(it.next());

    for (auto matchIt = matches.rbegin(); matchIt != matches.rend(); ++matchIt) {
        const auto &m = *matchIt;
        const QString encoding = m.captured(2).toUpper();
        const QString payload = m.captured(3);
        QByteArray decodedBytes;

        if (encoding == QStringLiteral("B")) {
            decodedBytes = QByteArray::fromBase64(payload.toUtf8());
        } else { // "Q" (quoted-printable-ish, header variant: '_' means space)
            QByteArray raw8 = payload.toUtf8();
            for (int i = 0; i < raw8.size(); ++i) {
                if (raw8[i] == '_') {
                    decodedBytes += ' ';
                } else if (raw8[i] == '=' && i + 2 < raw8.size()) {
                    bool ok = false;
                    const int byte = raw8.mid(i + 1, 2).toInt(&ok, 16);
                    if (ok) {
                        decodedBytes += static_cast<char>(byte);
                        i += 2;
                    } else {
                        decodedBytes += raw8[i];
                    }
                } else {
                    decodedBytes += raw8[i];
                }
            }
        }

        result.replace(m.capturedStart(), m.capturedLength(), QString::fromUtf8(decodedBytes));
    }
    return result;
}

} // namespace

void ImapClient::parseFetchListLine(const QByteArray &line, const QByteArray &headerLiteral)
{
    // Example wire data (unfolded across the literal-aware buffer):
    // "* 12 FETCH (UID 145 FLAGS (\Seen) BODY[HEADER.FIELDS (SUBJECT FROM
    //  TO DATE)] {87}" followed by 87 literal bytes of raw RFC 822 header
    // text, then ")" to close the FETCH response. UID/FLAGS are parsed
    // from `line`; Subject/From/Date come from `headerLiteral` since that
    // is where the server actually put them.
    //
    // This is a heuristic parser sufficient for a scaffold, not a full
    // IMAP response grammar parser -- it unfolds continuation lines and
    // decodes RFC 2047 encoded-words, but doesn't handle every edge case
    // (e.g. an encoded-word split across a fold boundary).
    static const QRegularExpression uidRe(QStringLiteral("UID (\\d+)"));
    static const QRegularExpression subjectRe(QStringLiteral("^Subject:\\s*(.*)$"),
                                               QRegularExpression::CaseInsensitiveOption
                                                   | QRegularExpression::MultilineOption);
    static const QRegularExpression fromRe(QStringLiteral("^From:\\s*(.*)$"),
                                            QRegularExpression::CaseInsensitiveOption
                                                | QRegularExpression::MultilineOption);
    static const QRegularExpression dateRe(QStringLiteral("^Date:\\s*(.*)$"),
                                            QRegularExpression::CaseInsensitiveOption
                                                | QRegularExpression::MultilineOption);

    const QString text = QString::fromUtf8(line);

    EmailMessage msg;
    auto uidMatch = uidRe.match(text);
    if (uidMatch.hasMatch())
        msg.uid = uidMatch.captured(1).toUInt();

    if (msg.uid == 0)
        return; // not a FETCH data line we recognize

    msg.seen = text.contains(QStringLiteral("\\Seen"));

    const QString headerText = unfoldHeaders(QString::fromUtf8(headerLiteral));

    auto subjMatch = subjectRe.match(headerText);
    if (subjMatch.hasMatch())
        msg.subject = decodeMimeHeaderWord(subjMatch.captured(1).trimmed());

    auto fromMatch = fromRe.match(headerText);
    if (fromMatch.hasMatch())
        msg.from = decodeMimeHeaderWord(fromMatch.captured(1).trimmed());

    auto dateMatch = dateRe.match(headerText);
    if (dateMatch.hasMatch())
        msg.date = QDateTime::fromString(dateMatch.captured(1).trimmed(), Qt::RFC2822Date);

    m_pendingMessages.push_back(msg);
}

void ImapClient::parseFetchBodyLine(const QByteArray &line, const QByteArray &rawMessageLiteral)
{
    static const QRegularExpression uidRe(QStringLiteral("UID (\\d+)"));
    const auto match = uidRe.match(QString::fromUtf8(line));
    if (!match.hasMatch())
        return;

    const quint32 uid = match.captured(1).toUInt();
    const ParsedEmail parsed = m_mimeParser.parseMessage(rawMessageLiteral);

    EmailMessage &entry = m_cache[uid];
    entry.uid = uid;
    entry.bodyPlain = parsed.plainTextBody;
    entry.bodyHtml = parsed.htmlBody;
    entry.attachments = parsed.attachments;   // NEW
    entry.bodyLoaded = true;
}

void ImapClient::fetchMessageList(const QString &folder, int maxCount)
{
    if (m_isIdling) {
        m_pendingIdleAction = [this, folder, maxCount]() { fetchMessageList(folder, maxCount); };
        exitIdleState();
        return;
    }
    if (m_state != State::Idle) {
        emit errorOccurred(QStringLiteral("IMAP client busy"));
        return;
    }
    m_requestedMaxCount = maxCount;
    m_state = State::Selecting;
    sendCommand(QStringLiteral("SELECT %1").arg(folder));
}

void ImapClient::fetchMessageBody(quint32 uid)
{
    if (m_isIdling) {
        m_pendingIdleAction = [this, uid]() { fetchMessageBody(uid); };
        exitIdleState();
        return;
    }
    if (m_state != State::Idle) {
        emit errorOccurred(QStringLiteral("IMAP client busy"));
        return;
    }
    m_pendingBodyUid = uid;
    m_state = State::FetchingBody;
    // BODY.PEEK[] (not BODY.PEEK[TEXT]) fetches the full raw message
    // including headers -- MimeParser needs the headers to find
    // Content-Type/boundary for multipart messages. Costs more bytes on
    // the wire than fetching just the text part; a BODYSTRUCTURE-driven
    // fetch of only the needed part(s) would be the "proper" way, but
    // that's real added complexity for a later pass.
    sendCommand(QStringLiteral("UID FETCH %1 (BODY.PEEK[])").arg(uid));
}

void ImapClient::disconnectFromHost()
{
    if (m_state != State::Disconnected) {
        if (m_isIdling)
            exitIdleState();
        sendCommand(QStringLiteral("LOGOUT"));
        m_socket.disconnectFromHost();
        m_state = State::Disconnected;
        m_isIdling = false;
        m_idleModeEnabled = false;
        m_idleAccountId = -1;
        m_pendingIdleAction = nullptr;
    }
}

void ImapClient::onSslErrors(const QList<QSslError> &errors)
{
    QStringList messages;
    for (const auto &e : errors)
        messages << e.errorString();
    emit errorOccurred(QStringLiteral("TLS error: %1").arg(messages.join(QStringLiteral("; "))));
}

void ImapClient::onSocketError(QAbstractSocket::SocketError)
{
    emit errorOccurred(m_socket.errorString());
}
