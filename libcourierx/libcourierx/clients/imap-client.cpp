#include <QRegularExpression>
#include <QDebug>

#include "imap-client.h"
#include "../libcourierx.h"


ImapClient::ImapClient(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent),
      m_dbManager(dbManager)
{
    connect(&m_socket, &QSslSocket::encrypted, this, &ImapClient::onEncrypted);
    connect(&m_socket, &QSslSocket::readyRead, this, &ImapClient::onReadyRead);
    connect(&m_socket, &QSslSocket::sslErrors, this, &ImapClient::onSslErrors);
    connect(&m_socket, &QSslSocket::errorOccurred, this, &ImapClient::onSocketError);

    m_watchdogTimer.setSingleShot(true);
    connect(&m_watchdogTimer, &QTimer::timeout, this, &ImapClient::onWatchdogTimeout);

    m_idleRefreshTimer.setSingleShot(true);
    connect(&m_idleRefreshTimer, &QTimer::timeout, this, &ImapClient::onIdleRefreshTimer);
}

void ImapClient::sendCommand(const QString &command)
{
    m_currentTag = nextTag();
    const QString line = m_currentTag + QLatin1Char(' ') + command + QStringLiteral("\r\n");
    m_socket.write(line.toUtf8());
    armWatchdog(kCommandTimeoutMs);
}

void ImapClient::armWatchdog(const int timeoutMs)
{
    m_watchdogTimer.start(timeoutMs);
}

void ImapClient::disarmWatchdog()
{
    m_watchdogTimer.stop();
}

void ImapClient::onWatchdogTimeout()
{
    qCWarning(logIMAP) << "IMAP operation timed out in state" << stateToString(m_state);
    resetConnection(QStringLiteral("Timed out waiting for a respone from the server"));
}

void ImapClient::setState(const State newState)
{
    m_state = newState;
    qCDebug(logIMAP) << "IMAP Client state changed to " << stateToString(m_state);
    emit stateChanged(stateToString(newState));
}

void ImapClient::onIdleRefreshTimer()
{
    if (!m_isIdling)
        return;

    qCDebug(logIMAP) << "Proactively refreshing IDLE before the servers idle timeout";
    exitIdleState();
}

void ImapClient::resetConnection(const QString &reason)
{
    disarmWatchdog();
    m_idleRefreshTimer.stop();

    m_socket.abort();

    setState(State::Disconnected);
    m_isIdling = false;
    m_idleModeEnabled = false;
    m_idleAccountId = -1;
    m_idleFolder.clear();
    m_pendingIdleAction = nullptr;
    m_idleRefreshPending = false;

    m_buffer.clear();
    m_pendingLineText.clear();
    m_pendingLiteralPayload.clear();
    m_pendingLiteralLengths.clear();
    m_literalBytesRemaining = 0;
    m_pendingLiteralTotalBytes = 0;
    m_currentLiteralTotalBytes = 0;
    m_pendingMessages.clear();
    m_pendingFolders.clear();
    m_folderDelimiter.clear();
    m_selectedExists = 0;

    emit errorOccurred(reason);
}

void ImapClient::connectAndLogin(const Account &account)
{
    qCDebug(logIMAP) << "Connecting to IMAP server " << account.imapHost << account.imapPort << "...";

    m_account = account;
    setState(State::Connecting);
    m_buffer.clear();
    m_isIdling = false;
    m_selectedExists = 0;
    m_socket.connectToHostEncrypted(account.imapHost, account.imapPort);
    armWatchdog(kConnectTimeoutMs);
}

void ImapClient::fetchNewMail(const int accountId, const QString &folderName)
{
    qCDebug(logIMAP) << "Fetching new mail for account " << accountId << " in folder " << folderName << "...";

    if (m_state != State::Idle) {
        qCWarning(logIMAP) << "Failed to fetch new mail for account " << accountId << " in folder " << folderName << "IMAP client is busy.";
        emit errorOccurred("IMAP client busy");
        return;
    }

    if (hasImapControlChars(folderName)) {
        emit errorOccurred(QStringLiteral("Invalid folder name"));
        return;
    }

    m_newMailAccountId = accountId;
    m_newMailFolder = folderName;
    m_newMailLastUid = m_dbManager->getLastUid(accountId, folderName);
    qCDebug(logIMAP) << "Last UID: " << m_newMailLastUid;
    setState(State::SelectingForNewMail);
    sendCommand(QStringLiteral("SELECT %1").arg(imapQuoteString(folderName)));
}

void ImapClient::fetchMessageList(int accountId, const QString &folder, int maxCount)
{
    qCDebug(logIMAP) << "Fetching message list for folder " << folder << " (max " << maxCount << ")...";

    if (m_isIdling) {
        qCDebug(logIMAP) << "IMAP client is IDLE, queuing fetch";
        m_pendingIdleAction = [this, accountId, folder, maxCount]() { fetchMessageList(accountId, folder, maxCount); };
        exitIdleState();
        return;
    }
    if (m_state != State::Idle) {
        qCWarning(logIMAP) << "IMAP client busy";
        emit errorOccurred("IMAP client busy");
        return;
    }

    if (hasImapControlChars(folder)) {
        emit errorOccurred(QStringLiteral("Invalid folder name"));
        return;
    }

    m_requestedMaxCount = maxCount;
    m_selectedExists = 0;
    m_listAccountId = accountId;
    m_listFolder = folder;
    setState(State::Selecting);
    sendCommand(QStringLiteral("SELECT %1").arg(imapQuoteString(folder)));
}

void ImapClient::fetchMessageBody(quint32 uid)
{
    qCDebug(logIMAP) << "Fetching message body for UID " << uid << "...";

    if (m_isIdling) {
        qCDebug(logIMAP) << "IMAP client is IDLE, queuing fetch";
        m_pendingIdleAction = [this, uid]() { fetchMessageBody(uid); };
        exitIdleState();
        return;
    }
    if (m_state != State::Idle) {
        qCWarning(logIMAP) << "IMAP client busy";
        emit errorOccurred(QStringLiteral("IMAP client busy"));
        return;
    }

    m_pendingBodyUid = uid;
    setState(State::FetchingBody);
    // TODO
    // BODY.PEEK[] (not BODY.PEEK[TEXT]) fetches the full raw message
    // including headers -- MimeParser needs the headers to find
    // Content-Type/boundary for multipart messages. Costs more bytes on
    // the wire than fetching just the text part; a BODYSTRUCTURE-driven
    // fetch of only the needed part(s) would be the "proper" way, but
    // that's real added complexity for a later pass.
    sendCommand(QStringLiteral("UID FETCH %1 (BODY.PEEK[])").arg(uid));
}

void ImapClient::fetchFolderList(const int accountId)
{
    qCDebug(logIMAP) << "Fetching folder list for account " << accountId << "...";

    if (m_state != State::Idle) {
        qCWarning(logIMAP) << "IMAP client busy";
        emit errorOccurred(QStringLiteral("IMAP client busy"));
        return;
    }

    m_pendingFolders.clear();
    m_folderDelimiter.clear();
    setState(State::FetchingFolders);
    sendCommand(QStringLiteral("LIST \"\" \"*\""));
}

void ImapClient::enterIdleState(const int accountId, const QString &folderName)
{
    qCDebug(logIMAP) << "Entering IMAP IDLE mode for account " << accountId << " in folder " << folderName << "...";

    m_idleModeEnabled = true;
    m_idleAccountId = accountId;
    m_idleFolder = folderName;

    if (!m_socket.isOpen() || m_state != State::Idle || m_isIdling) {
        qCWarning(logIMAP) << "Failed to enter IDLE mode";
        return;
    }

    m_currentTag = nextTag();
    sendRawLine(m_currentTag + QStringLiteral(" IDLE"));
    setState(State::Idling);
    m_isIdling = true;
    disarmWatchdog();
    m_idleRefreshTimer.start(kIdleRefreshIntervalMs);
    qCDebug(logIMAP) << "Sent IDLE command to IMAP server";
}

void ImapClient::exitIdleState()
{
    qCDebug(logIMAP) << "Exiting IMAP IDLE mode...";

    if (!m_isIdling)
        return;

    m_idleRefreshTimer.stop();

    // No tag on DONE -- it terminates the still-open IDLE command, whose
    // tagged completion (matching m_currentTag from enterIdleState) will
    // arrive shortly after.
    sendRawLine(QStringLiteral("DONE"));
    armWatchdog(kCommandTimeoutMs);
    m_isIdling = false;
    qCDebug(logIMAP) << "Sent DONE to end IMAP IDLE";
}

void ImapClient::disconnectFromHost()
{
    if (m_state != State::Disconnected) {
        if (m_isIdling)
            exitIdleState();
        sendCommand(QStringLiteral("LOGOUT"));
        m_socket.disconnectFromHost();
        disarmWatchdog();
        m_idleRefreshTimer.stop();
        setState(State::Disconnected);
        m_isIdling = false;
        m_idleModeEnabled = false;
        m_idleAccountId = -1;
        m_pendingIdleAction = nullptr;
    }
}

void ImapClient::onEncrypted()
{
    // Server sends an untagged greeting ("* OK ...") once the TLS
    // handshake completes; wait for it before logging in.
    setState(State::AwaitingGreeting);
    armWatchdog(kCommandTimeoutMs);
    emit connected();
}

QString ImapClient::nextTag()
{
    return QStringLiteral("A%1").arg(++m_tagCounter, 4, 10, QChar('0'));
}

void ImapClient::sendRawLine(const QString &line)
{
    m_socket.write((line + QStringLiteral("\r\n")).toUtf8());
}

void ImapClient::beginLogin()
{
    qCDebug(logIMAP) << "Logging in to IMAP server...";

    if (m_account.provider == MailProvider::Gmail) {
        const QByteArray token = OAuthUtils::buildXOAuth2Token(m_account.emailAddress, m_account.oauthAccessToken);
        m_currentTag = nextTag();
        // SASL-IR: append the initial response directly to AUTHENTICATE so
        // this is normally a single round trip; we still handle "+"
        // continuations above in case the server asks for one anyway
        // (e.g. to report an error as a base64 JSON blob).
        sendRawLine(m_currentTag + QStringLiteral(" AUTHENTICATE XOAUTH2 ") + QString::fromLatin1(token));
        armWatchdog(kCommandTimeoutMs);
    } else {
        if (hasImapControlChars(m_account.emailAddress) || hasImapControlChars(m_account.appSpecificPassword)) {
            qCWarning(logIMAP) << "Refusing to log in: credentials contain CR/LF";
            setState(State::Idle);
            emit loginFailed(QStringLiteral("Invalid credentials"));
            return;
        }
        sendCommand(QStringLiteral("LOGIN %1 %2").arg(imapQuoteString(m_account.emailAddress), imapQuoteString(m_account.appSpecificPassword)));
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
        if (m_literalBytesRemaining > 0) {
            const int take = qMin(m_literalBytesRemaining, m_buffer.size());
            if (take == 0)
                return;
            m_pendingLiteralPayload += m_buffer.left(take);
            m_buffer.remove(0, take);
            m_literalBytesRemaining -= take;

            if (m_currentLiteralTotalBytes > 0) {
                const qint64 received = m_currentLiteralTotalBytes - m_literalBytesRemaining;
                emit downloadProgress(received, m_currentLiteralTotalBytes);
            }

            if (m_literalBytesRemaining > 0)
                return;
            m_currentLiteralTotalBytes = 0;
            continue;
        }

        const int idx = m_buffer.indexOf("\r\n");
        if (idx == -1) {
            if (m_buffer.size() > kMaxLineBytes) {
                resetConnection(QStringLiteral("Server sent an unterminated line exceeding %1 bytes").arg(kMaxLineBytes));
            }
            return;
        }

        const QByteArray segment = m_buffer.left(idx);
        m_buffer.remove(0, idx + 2);

        static const QRegularExpression literalRe(QStringLiteral("\\{(\\d+)\\+?\\}$"));
        const auto match = literalRe.match(QString::fromLatin1(segment));
        if (match.hasMatch()) {
            const qint64 literalLen = match.captured(1).toLongLong();
            m_pendingLiteralTotalBytes += literalLen;
            if (literalLen > kMaxLiteralBytes || m_pendingLiteralTotalBytes > kMaxLiteralBytes) {
                resetConnection(QStringLiteral("Server announced an oversized literal (%1 bytes)")
                                     .arg(literalLen));
                return;
            }
            m_pendingLineText += segment;
            m_literalBytesRemaining = static_cast<int>(literalLen);
            m_currentLiteralTotalBytes = literalLen;
            m_pendingLiteralLengths.push_back(m_literalBytesRemaining);
            continue;
        }

        m_pendingLineText += segment;
        const QByteArray text = m_pendingLineText;

        // Split the concatenated literal payload back into per-literal
        // chunks using the lengths recorded as each {N} marker was seen.
        QVector<QByteArray> literals;
        int offset = 0;
        for (int len : std::as_const(m_pendingLiteralLengths)) {
            literals.push_back(m_pendingLiteralPayload.mid(offset, len));
            offset += len;
        }

        m_pendingLineText.clear();
        m_pendingLiteralPayload.clear();
        m_pendingLiteralLengths.clear();
        m_pendingLiteralTotalBytes = 0;
        processLine(text, literals);
    }
}

void ImapClient::processLine(const QByteArray &line, const QVector<QByteArray> &literals)
{
    if (m_state == State::AwaitingGreeting && line.startsWith("* OK")) {
        setState(State::LoggingIn);
        beginLogin();
        return;
    }

    if (m_state == State::LoggingIn && line.startsWith("+")) {
        sendRawLine(QString());
        armWatchdog(kCommandTimeoutMs);
        return;
    }

    if (m_state == State::Idling) {
        if (line.startsWith("+")) return;
        if (line.startsWith("* ")) { handleIdleUntagged(line); return; }
        if (line.startsWith(m_currentTag.toUtf8() + " ")) {
            disarmWatchdog();
            setState(State::Idle);
            if (m_pendingIdleAction) {
                auto action = m_pendingIdleAction;
                m_pendingIdleAction = nullptr;
                action();
            } else if (m_idleRefreshPending) {
                m_idleRefreshPending = false;
                fetchNewMail(m_idleAccountId, m_idleFolder);
            } else {
                maybeResumeIdle();
            }
        }
        return;
    }

    if (line.startsWith("* ")) {
        if (m_state == State::FetchingList || m_state == State::FetchingNewMail) {
            parseFetchListLine(line, literals);
        } else if (m_state == State::FetchingBody) {
            parseFetchBodyLine(line, literals.isEmpty() ? QByteArray() : literals.first());
        } else if (m_state == State::Selecting) {
            // Grab EXISTS off the SELECT response so the follow-up FETCH
            // can target just the most recent m_requestedMaxCount messages
            // by sequence number instead of pulling the whole mailbox.
            static const QRegularExpression existsRe(QStringLiteral("^\\*\\s+(\\d+)\\s+EXISTS"));
            const auto m = existsRe.match(QString::fromLatin1(line));
            if (m.hasMatch())
                m_selectedExists = m.captured(1).toLongLong();
        } else if (m_state == State::FetchingFolders) {
            parseListLine(line);
        }
        return;
    }

    if (line.startsWith(m_currentTag.toUtf8() + " ")) {
        const bool ok = line.contains(" OK ") || line.endsWith(" OK");
        handleCommandComplete(ok, line);
    }
}

void ImapClient::parseListLine(const QByteArray &line)
{
    // Response shape (RFC 3501 §7.2.2): * LIST (flags) "delimiter" name
    static const QRegularExpression re(
        R"re((^\* LIST \(([\s\S]*)\)\s+(?:"([^"]+)"|NIL)\s+(?:"((?:[^"\\]|\\.)*)"|(.+))))re");
    const auto m = re.match(QString::fromUtf8(line));
    if (!m.hasMatch()) {
        qCWarning(logIMAP) << "Failed to parse LIST response line:" << QString::fromUtf8(line);
        return;
    }

    const QString flags = m.captured(2);
    const QString delimiter = m.captured(3);
    QString mailboxName = m.captured(4);
    if (mailboxName.isEmpty())
        mailboxName = m.captured(5);

    mailboxName.replace(QStringLiteral("\\\""), QStringLiteral("\""));
    mailboxName.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));

    if (mailboxName.isEmpty()) {
        qCWarning(logIMAP) << "LIST response matched but mailbox name was empty:" << QString::fromUtf8(line);
        return;
    }

    if (flags.contains(QStringLiteral("\\Noselect")))
        return;

    // The delimiter is meant to be constant for the whole LIST response
    // (RFC 3501 doesn't actually guarantee this per-line, but in practice
    // every server sends the same one on every line) -- take the first
    // non-empty one seen and stick with it rather than overwriting on
    // every line, in case one line ever comes back NIL.
    if (m_folderDelimiter.isEmpty() && !delimiter.isEmpty())
        m_folderDelimiter = delimiter;

    qCDebug(logIMAP) << "LIST response line:" << QString::fromUtf8(line)
                      << "flags:" << flags << "delimiter:" << delimiter << "name:" << mailboxName;

    m_pendingFolders << mailboxName;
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
    qCDebug(logIMAP) << "Command complete:" << (ok ? "OK" : "NO") << QString::fromUtf8(statusLine);

    disarmWatchdog();

    switch (m_state) {
        case State::LoggingIn:
            if (ok) {
                setState(State::Idle);
                emit loginSucceeded();
            } else {
                setState(State::Idle);
                emit loginFailed(QString::fromUtf8(statusLine));
            }
            break;

        case State::Selecting:
            if (ok) {
                setState(State::FetchingList);
                m_pendingMessages.clear();
                emit fetchProgress(0, m_requestedMaxCount);
                // Use the EXISTS count captured off the SELECT response to
                // request only the most recent m_requestedMaxCount messages
                // by sequence number, rather than UID FETCH 1:* which pulls
                // headers for every message in the mailbox regardless of
                // its size. Falls back to fetching everything if EXISTS
                // wasn't seen for some reason (m_selectedExists == 0).
                // Note this is a plain FETCH by sequence number, not UID
                // FETCH, so UID is explicitly requested as a data item;
                // parseFetchListLine() reads it back out of the response
                // either way.
                const qint64 startSeq = (m_selectedExists > m_requestedMaxCount)
                                             ? (m_selectedExists - m_requestedMaxCount + 1)
                                             : 1;
                const QString range = (m_selectedExists > 0)
                                           ? QStringLiteral("%1:*").arg(startSeq)
                                           : QStringLiteral("1:*");
                sendCommand(QStringLiteral(
                            "FETCH %1 (UID FLAGS BODY.PEEK[HEADER.FIELDS (SUBJECT FROM TO DATE)] BODY.PEEK[TEXT]<0.200>)")
                            .arg(range));
            } else {
                setState(State::Idle);
                emit errorOccurred(QStringLiteral("SELECT failed: %1").arg(QString::fromUtf8(statusLine)));
            }
            break;

        case State::SelectingForNewMail:
            if (ok) {
                setState(State::FetchingNewMail);
                m_pendingMessages.clear();
                const quint32 startUid = static_cast<quint32>(m_newMailLastUid) + 1;
                sendCommand(QStringLiteral(
                            "UID FETCH %1:* (FLAGS BODY.PEEK[HEADER.FIELDS (SUBJECT FROM TO DATE)] BODY.PEEK[TEXT]<0.200>)")
                            .arg(startUid));
            } else {
                setState(State::Idle);
                emit errorOccurred(QStringLiteral("SELECT failed: %1").arg(QString::fromUtf8(statusLine)));
            }
            break;

        case State::FetchingList: {
            setState(State::Idle);
            // Keep only the most recent N messages.
            QVector<EmailMessage> result = m_pendingMessages;
            if (result.size() > m_requestedMaxCount)
                result = result.mid(result.size() - m_requestedMaxCount);
            for (const auto &msg : result)
                m_cache.insert(msg.uid, msg);
            emit messageListReady(result, m_listAccountId, m_listFolder);
            break;
        }

        case State::FetchingNewMail: {
            setState(State::Idle);
            QList<EmailRecord> newMessages;

            for (const EmailMessage &msg : std::as_const(m_pendingMessages)) {
                if (msg.uid == 0 || msg.uid <= static_cast<quint32>(m_newMailLastUid))
                    continue;

                EmailRecord record;
                record.accountId = m_newMailAccountId;
                record.folderName = m_newMailFolder;
                record.imapUid = static_cast<int>(msg.uid);
                record.sender = msg.from;
                record.subject = msg.subject;
                record.snippet = msg.snippet;
                record.dateReceived = msg.date;
                record.isRead = msg.seen;

                newMessages.append(record);
                m_cache.insert(msg.uid, msg);
            }

            int insertedCount = m_dbManager->insertEmails(newMessages);
            if (insertedCount > 0)
                emit newMailArrived(insertedCount);
            emit newMailFetchFinished();
            break;
        }

        case State::FetchingBody: {
            setState(State::Idle);
            auto it = m_cache.find(m_pendingBodyUid);
            const QString plain = (it != m_cache.end()) ? it->bodyPlain : QString();
            const QString html  = (it != m_cache.end()) ? it->bodyHtml  : QString();
            const QList<MimePart> attachments = (it != m_cache.end()) ? it->attachments : QList<MimePart>();
            emit messageBodyReady(m_pendingBodyUid, plain, html, attachments);
            break;
        }

        case State::FetchingFolders:
            setState(State::Idle);
            emit folderListReady(m_pendingFolders, m_folderDelimiter);
            break;

        case State::SettingFlags:
            if (!m_flagSelectDone) {
                if (!ok) {
                    setState(State::Idle);
                    m_flagSelectDone = false;
                    emit flagUpdateFinished(m_pendingFlagUid, false);
                    break;
                }
                m_flagSelectDone = true;
                const QString flagArg = QStringLiteral("(\\Flagged)"); // caller passes "\\Flagged"; STORE syntax needs parens
                sendCommand(QStringLiteral("UID STORE %1 %2FLAGS %3")
                            .arg(m_pendingFlagUid)
                            .arg(m_pendingFlagAdd ? QStringLiteral("+") : QStringLiteral("-"))
                            .arg(flagArg));
            } else {
                m_flagSelectDone = false;
                setState(State::Idle);
                emit flagUpdateFinished(m_pendingFlagUid, ok);
            }
            break;

        case State::SelectingForDelete:
            if (!ok) {
                setState(State::Idle);
                emit messageDeleted(m_pendingDeleteUid, false);
                break;
            }
            setState(State::Deleting);
            sendCommand(QStringLiteral("UID STORE %1 +FLAGS (\\Deleted)").arg(m_pendingDeleteUid));
            break;

        case State::Deleting:
            if (!ok) {
                setState(State::Idle);
                emit messageDeleted(m_pendingDeleteUid, false);
                break;
            }
            setState(State::Expunging);
            sendCommand(QStringLiteral("EXPUNGE"));
            break;

        case State::Expunging:
            setState(State::Idle);
            emit messageDeleted(m_pendingDeleteUid, ok);
            break;

        default:
            break;
    }

    if (m_state == State::Idle)
        maybeResumeIdle();
}

void ImapClient::parseFetchListLine(const QByteArray &line, const QVector<QByteArray> &literals)
{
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

    if (msg.uid == 0) {
        qCWarning(logIMAP) << "FETCH response line had no parseable UID, skipping:" << text.left(120);
        return;
    }

    msg.seen = text.contains(QStringLiteral("\\Seen"));

    // Match each {N} literal marker to the label immediately preceding it
    // in the raw line text ("BODY[HEADER.FIELDS...]" vs "BODY[TEXT...]")
    // to know which literal is the header block and which is the snippet.
    // NOTE: this assumes the server echoes response items in roughly the
    // order they were requested, which real servers aren't strictly
    // required to do (RFC 3501 doesn't mandate response ordering) -- true
    // for the common servers this scaffold targets, not guaranteed in
    // general.
    QByteArray headerLiteral, snippetLiteral;
    static const QRegularExpression markerRe(QStringLiteral("\\{(\\d+)\\+?\\}"));
    auto markerIt = markerRe.globalMatch(text);
    int literalIdx = 0;
    while (markerIt.hasNext() && literalIdx < literals.size()) {
        const auto m = markerIt.next();
        const QByteArray preceding = line.left(m.capturedStart());
        if (preceding.contains("HEADER.FIELDS"))
            headerLiteral = literals.at(literalIdx);
        else if (preceding.contains("BODY[TEXT"))
            snippetLiteral = literals.at(literalIdx);
        ++literalIdx;
    }

    const QString headerText = unfoldHeaders(QString::fromUtf8(headerLiteral));

    auto subjMatch = subjectRe.match(headerText);
    if (subjMatch.hasMatch())
        msg.subject = decodeMimeHeaderWord(subjMatch.captured(1).trimmed());

    auto fromMatch = fromRe.match(headerText);
    if (fromMatch.hasMatch())
        msg.from = decodeMimeHeaderWord(fromMatch.captured(1).trimmed());

    auto dateMatch = dateRe.match(headerText);
    if (dateMatch.hasMatch())
        msg.date = parseImapDate(dateMatch.captured(1));

    // Collapse to a single line for the Outlook-style preview -- this is
    // raw body text (no quoted-printable/charset decoding), fine for a
    // simple plain-text preview, not a general MIME reader.
    QString snippet = QString::fromUtf8(snippetLiteral);
    snippet.replace(QRegularExpression(QStringLiteral("[\\r\\n]+")), QStringLiteral(" "));
    msg.snippet = snippet.trimmed();

    m_pendingMessages.push_back(msg);
    qCDebug(logIMAP) << "Parsed message UID" << msg.uid << "subject:" << msg.subject.left(60);

    if (m_state == State::FetchingList) {
        emit fetchProgress(m_pendingMessages.size(), m_requestedMaxCount);
    } else if (m_state == State::FetchingNewMail) {
        emit fetchProgress(m_pendingMessages.size(), 0);
    }
}

void ImapClient::parseFetchBodyLine(const QByteArray &line, const QByteArray &rawMessageLiteral)
{
    static const QRegularExpression uidRe(QStringLiteral("UID (\\d+)"));
    const auto match = uidRe.match(QString::fromUtf8(line));
    if (!match.hasMatch()) {
        qCWarning(logIMAP) << "FETCH BODY response had no parseable UID, discarding" << rawMessageLiteral.size() << "byte literal";
        return;
    }

    const quint32 uid = match.captured(1).toUInt();
    const ParsedEmail parsed = m_mimeParser.parseMessage(rawMessageLiteral);

    EmailMessage &entry = m_cache[uid];
    entry.uid = uid;
    entry.bodyPlain = parsed.plainTextBody;
    entry.bodyHtml = parsed.htmlBody;
    entry.attachments = parsed.attachments;   // NEW
    entry.bodyLoaded = true;

    qCDebug(logIMAP) << "Loaded body for UID" << uid << "- plain:" << parsed.plainTextBody.size()
                     << "chars, html:" << parsed.htmlBody.size() << "chars, attachments:" << parsed.attachments.size();
}

void ImapClient::onSslErrors(const QList<QSslError> &errors)
{
    QStringList messages;
    for (const auto &e : errors)
        messages << e.errorString();

    // Treat every reported TLS error as fatal for this connection rather
    // than just logging it. Without an explicit abort() here, QSslSocket
    // can proceed with the handshake anyway in some configurations --
    // which would silently accept e.g. an expired or self-signed cert and
    // open the door to a MITM. A "trust this certificate anyway" flow
    // should be an explicit, user-driven opt-in elsewhere, not implied by
    // merely not crashing on this signal.
    resetConnection(QStringLiteral("TLS error: %1").arg(messages.join(QStringLiteral("; "))));
}

void ImapClient::onSocketError(QAbstractSocket::SocketError)
{
    if (m_state == State::Disconnected)
        return; // already torn down via resetConnection() or a deliberate disconnectFromHost()

    resetConnection(m_socket.errorString());
}

void ImapClient::setMessageFlag(const int accountId, const QString &folderName, const quint32 uid, const QString &flag, const bool add)
{
    qCDebug(logIMAP) << "Setting flag " << flag << " on UID " << uid << " (add=" << add << ")...";

    if (m_isIdling) {
        m_pendingIdleAction = [this, accountId, folderName, uid, flag, add]() {
            setMessageFlag(accountId, folderName, uid, flag, add);
        };
        exitIdleState();
        return;
    }
    if (m_state != State::Idle) {
        qCWarning(logIMAP) << "IMAP client busy";
        emit errorOccurred(QStringLiteral("IMAP client busy"));
        return;
    }
    if (hasImapControlChars(folderName)) {
        emit errorOccurred(QStringLiteral("Invalid folder name"));
        return;
    }

    m_pendingFlagAccountId = accountId;
    m_pendingFlagFolder = folderName;
    m_pendingFlagUid = uid;

    // Flag changes require the target mailbox to be SELECTed first --
    // reuse the existing Selecting-adjacent flow rather than assuming
    // the caller already has the right folder open, since IDLE may have
    // left a different mailbox selected.
    setState(State::SettingFlags);
    sendCommand(QStringLiteral("SELECT %1").arg(imapQuoteString(folderName)));
}

void ImapClient::deleteMessage(const int accountId, const QString &folderName, const quint32 uid)
{
    qCDebug(logIMAP) << "Deleting UID " << uid << " in folder " << folderName << "...";

    if (m_isIdling) {
        m_pendingIdleAction = [this, accountId, folderName, uid]() { deleteMessage(accountId, folderName, uid); };
        exitIdleState();
        return;
    }
    if (m_state != State::Idle) {
        qCWarning(logIMAP) << "IMAP client busy";
        emit errorOccurred(QStringLiteral("IMAP client busy"));
        return;
    }

    m_pendingDeleteUid = uid;
    m_deleteStep = 0; // 0 = need SELECT, 1 = need STORE, 2 = need EXPUNGE
    setState(State::SelectingForDelete);
    sendCommand(QStringLiteral("SELECT %1").arg(imapQuoteString(folderName)));
}

QString ImapClient::stateToString(const State state)
{
    switch (state) {
        case State::Disconnected:           return QStringLiteral("Disconnected");
        case State::Connecting:             return QStringLiteral("Connecting");
        case State::AwaitingGreeting:       return QStringLiteral("AwaitingGreeting");
        case State::LoggingIn:              return QStringLiteral("LoggingIn");
        case State::Idle:                   return QStringLiteral("Idle");
        case State::FetchingFolders:        return QStringLiteral("FetchingFolderList");
        case State::FetchingList:           return QStringLiteral("FetchingMessageList");
        case State::FetchingNewMail:        return QStringLiteral("FetchingNewMail");
        case State::FetchingBody:           return QStringLiteral("FetchingMessageBody");
        case State::Selecting:              return QStringLiteral("SelectingMailbox");
        case State::SelectingForNewMail:    return QStringLiteral("SelectingMailboxForNew Mail");
        case State::Idling:                 return QStringLiteral("Idling");
        default:                            return QStringLiteral("Unknown");
    }
    return QStringLiteral("Unknown");
}

bool ImapClient::hasImapControlChars(const QString &value)
{
    for (const QChar &c : value) {
        if (c == QLatin1Char('\r') || c == QLatin1Char('\n'))
            return true;
    }
    return false;
}

QString ImapClient::imapQuoteString(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

// RFC 2822 §2.2.3 header folding: a continuation line starts with a space
// or tab and is logically part of the previous field's value. Long
// Subject/From lines are folded like this in practice (Gmail does this
// routinely), and without unfolding first, a field regex anchored on ^/$
// only ever sees the first physical line.
QString ImapClient::unfoldHeaders(const QString &text)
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
QString ImapClient::decodeMimeHeaderWord(const QString &raw)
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

// Qt::RFC2822Date parsing is stricter than what real mail servers actually
// send, so QDateTime::fromString(..., Qt::RFC2822Date) rejects a fair
// number of otherwise-legible Date headers and leaves date_received null.
// Three deviations account for most real-world failures:
//   - a trailing parenthetical zone comment, e.g. "+0000 (UTC)"
//   - a named zone abbreviation instead of a numeric offset, e.g. "EST"
//   - a missing seconds field, e.g. "10:15" instead of "10:15:00"
// Normalize those and retry rather than giving up on the first failure.
QDateTime ImapClient::parseImapDate(const QString &raw)
{
    static const QRegularExpression trailingComment(QStringLiteral("\\s*\\([^)]*\\)\\s*$"));
    static const QRegularExpression timeNoSecondsRe(QStringLiteral("\\b(\\d{1,2}:\\d{2})\\b(?!:)"));
    static const QMap<QString, QString> namedZones = {
        {QStringLiteral("UT"),  QStringLiteral("+0000")},
        {QStringLiteral("GMT"), QStringLiteral("+0000")},
        {QStringLiteral("UTC"), QStringLiteral("+0000")},
        {QStringLiteral("EST"), QStringLiteral("-0500")},
        {QStringLiteral("EDT"), QStringLiteral("-0400")},
        {QStringLiteral("CST"), QStringLiteral("-0600")},
        {QStringLiteral("CDT"), QStringLiteral("-0500")},
        {QStringLiteral("MST"), QStringLiteral("-0700")},
        {QStringLiteral("MDT"), QStringLiteral("-0600")},
        {QStringLiteral("PST"), QStringLiteral("-0800")},
        {QStringLiteral("PDT"), QStringLiteral("-0700")},
    };

    QString base = raw.trimmed();
    base.remove(trailingComment);
    base = base.simplified();

    QVector<QString> candidates;
    candidates << base;

    for (auto it = namedZones.constBegin(); it != namedZones.constEnd(); ++it) {
        if (base.endsWith(it.key()))
            candidates << (base.chopped(it.key().size()) + it.value()).simplified();
    }

    // For every candidate gathered so far, also try a version with ":00"
    // seconds inserted, in case both problems are present at once.
    const int existingCount = candidates.size();
    for (int i = 0; i < existingCount; ++i) {
        const auto m = timeNoSecondsRe.match(candidates.at(i));
        if (m.hasMatch()) {
            QString withSeconds = candidates.at(i);
            withSeconds.insert(m.capturedEnd(1), QStringLiteral(":00"));
            candidates << withSeconds;
        }
    }

    for (const QString &candidate : std::as_const(candidates)) {
        const QDateTime dt = QDateTime::fromString(candidate, Qt::RFC2822Date);
        if (dt.isValid())
            return dt;
    }

    return QDateTime();
}

