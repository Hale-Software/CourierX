#pragma once

#include <QObject>
#include <QSslSocket>
#include <QVector>
#include <QByteArray>
#include <QMap>
#include <QQueue>
#include <QTimer>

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
     * @param accountId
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
     */
    void fetchFolderList(int accountId);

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

    void setMessageFlag(int accountId, const QString &folderName, quint32 uid, const QString &flag, bool add);   // NEW
    void deleteMessage(int accountId, const QString &folderName, quint32 uid);

signals:
    void connected();
    void loginSucceeded();
    void loginFailed(const QString &reason);
    void messageListReady(const QVector<EmailMessage> &messages, int accountId, const QString &folder);
    void messageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments);
    void folderListReady(const QStringList &folders, const QString &delimiter);
    void errorOccurred(const QString &message);
    void newMailArrived(int totalEmails);
    void newMailFetchFinished();
    void fetchProgress(int current, int total);
    void flagUpdateFinished(quint32 uid, bool ok);         // NEW
    void messageDeleted(quint32 uid, bool ok);

    /**
     * @brief Fired whenever the internal state machine transitions.
     *
     * Human-readable (stateToString()) so it can be dropped straight
     * into a status bar label without the UI needing to know about
     * the State enum.
     */
    void stateChanged(const QString &stateText);

    /**
     * @brief Fired while a literal payload (e.g. a message body) is
     * being accumulated out of the socket buffer.
     *
     * @param bytesReceived bytes of the current literal received so far
     * @param bytesTotal total announced length of the current literal
     */
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);

private slots:
    /**
     * Server sends an untagged greeting ("* OK ...") once the TLS
     * handshake completes; wait for it before logging in.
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
 ** @brief IMAP Client States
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
        Idling,
        FetchingFolders,
        SettingFlags,
        SelectingForDelete,
        Deleting,
        Expunging
    };

    /**
     *  @brief Connection Watchdog Time
     */
    static constexpr int kConnectTimeoutMs = 150000;

    /**
     *  @brief Command Watchdog Time
     */
    static constexpr int kCommandTimeoutMs = 300000;

    /**
     *  @brief Idle Refresh Interval
     *
     *  RFC 2177 does not mandate a server side IDLE timeout
     *  but servers commonly drop connections idle for ~30 minutes.
     *  re-issue IDLE a little before that so long lived sessions
     *  do not silently die.
     */
    static constexpr int kIdleRefreshIntervalMs = 29 * 60 * 1000;

    /**
     *  @brief
     *
     *  Guards against a server (malicious or just broken) announcing
     *  a literal length, or sending an unterminated line, large enough
     *  to exhaust memory before we ever get to parse it.
     */
    static constexpr qint64 kMaxLiteralBytes = 32LL * 1024 * 1024;
    static constexpr qint64 kMaxLineBytes = 1LL * 1024 * 1024;

    /**
     *
     * @param ok
     * @param statusLine
     */
    void handleCommandComplete(bool ok, const QByteArray &statusLine);

    static QString stateToString(State state);

    /**
     * @brief Sets m_state and emits stateChanged() with the new
     * state's human-readable name.
     *
     * Single choke point for state transitions so every assignment
     * to m_state is guaranteed to notify listeners (e.g. the status
     * bar) -- rather than relying on every call site to remember to
     * emit it manually.
     *
     * @param newState
     */
    void setState(State newState);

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
     * @param line
     */
    void parseListLine(const QByteArray &line);

    /**
     *
     * @param line
     */
    void handleIdleUntagged(const QByteArray &line);

    /**
     *
     */
    void maybeResumeIdle();

    /**
     * @brief Runs @p action immediately if the client is free, otherwise
     * queues it to run automatically once the client returns to Idle.
     *
     * This is the single choke point every public fetch/mutate entry
     * point (fetchFolderList, fetchNewMail, fetchMessageList,
     * fetchMessageBody, setMessageFlag, deleteMessage) routes through.
     * Without it, a caller invoked while another command is still in
     * flight -- e.g. the user clicking a different folder mid-fetch, or
     * one part of the app calling fetchNewMail() right after another
     * part called fetchFolderList() -- would just get an "IMAP client
     * busy" error and silently do nothing. Queuing means the command
     * runs as soon as the client is free instead of being dropped.
     *
     * If the client is currently IDLE-ing, this also sends DONE to
     * break out of IDLE so the queued command can run; the IDLE loop
     * resumes automatically (see maybeResumeIdle()) once the queue
     * drains.
     *
     * @param action
     */
    void enqueueOrRun(std::function<void()> action);

    /**
     * @brief Runs the next queued command, if any. If the queue is
     * empty and IDLE was exited because new mail was reported (or the
     * periodic pre-timeout refresh fired), services that refresh next.
     * Only once both are clear does it fall back to resuming IDLE
     * (maybeResumeIdle()).
     *
     * This ordering -- queued commands, then a pending refresh, then
     * IDLE -- is the single source of truth for "what happens once the
     * client is free," and both places that can return the client to
     * Idle (the tail of handleCommandComplete(), and IDLE's DONE
     * completion in processLine()) call this rather than each deciding
     * separately, so a refresh triggered while other commands are also
     * queued doesn't get silently dropped.
     */
    void processCommandQueue();

    /**
     * @brief Starts (or restarts) the command watchdog.
     *
     * @param timeoutMs
     */
    void armWatchdog(int timeoutMs);

    /**
     * @brief Stops the command watchdog.
     */
    void disarmWatchdog();

    /**
     * @brief Watchdog fired.
     *
     * The server did not respond in time. Tears down the
     * connection and reports it, rather than leaving the
     * client wedged.
     */
    void onWatchdogTimeout();

    /**
     * @brief Periodic IDLE Renewal
     *
     * Periodic IDLE renewal so long lived IDLE sessions survive
     * server-side idle timeouts.
     */
    void onIdleRefreshTimer();

    /**
     * @brief
     *
     * Single recovery path for "this connection is no longer usable"
     * timeouts, fatal TLS errors, and socket errors all funnel here
     * so state, buffers, and timers are reset consistently instead of
     * each error path doing its own partial cleanup.
     *
     * @param reason
     */
    void resetConnection(const QString &reason);

    /**
     * @brief
     *
     * Wraps a value as an IMAP quoted string, escaping backslash and
     * double-quote per RFC 3501. Used for anything (folder names,
     * credentials) that gets interpolated into a command line, so a
     * value containing a space, quote, or backslash can not corrupt
     * the commands framing.
     *
     * @param value
     * @return
     */
    static QString imapQuoteString(const QString &value);

    /**
     * @brief
     *
     * A quoted string can not represent a raw CR or LF (RFC 3501
     * does not allow bare CRLF inside one), and letting one through
     * would let a crafted folder name or password terminate our command
     * early and inject a second one. Reject rather than trying to work
     * around it.
     *
     * @param value
     * @return
     */
    static bool hasImapControlChars(const QString &value);

    /**
     * RFC 2822 §2.2.3 header folding: a continuation line starts with a space
     * or tab and is logically part of the previous field's value. Long
     * Subject/From lines are folded like this in practice (Gmail does this
     * routinely), and without unfolding first, a field regex anchored on ^/$
     * only ever sees the first physical line.
     *
     * @param text
     * @return
     */
    static QString unfoldHeaders(const QString &text);

    /**
     * Minimal RFC 2047 MIME "encoded-word" decoder for header values like
     * "=?UTF-8?B?SGVsbG=?=" or "=?UTF-8?Q?Hello?=". Only handles UTF-8/ASCII
     * charsets (the overwhelming majority in practice) and does not attempt
     * to merge adjacent encoded-words the way a fully compliant decoder
     * would -- good enough for display, not a general MIME header parser.
     *
     * @param raw
     * @return
     */
    static QString decodeMimeHeaderWord(const QString &raw);

    /**
     * Qt::RFC2822Date parsing is stricter than what real mail servers actually
     * send, so QDateTime::fromString(..., Qt::RFC2822Date) rejects a fair
     * number of otherwise-legible Date headers and leaves date_received null.
     * Three deviations account for most real-world failures:
     * 1. a trailing parenthetical zone comment, e.g. "+0000 (UTC)"
     * 2. a named zone abbreviation instead of a numeric offset, e.g. "EST"
     * 3. a missing seconds field, e.g. "10:15" instead of "10:15:00"
     * Normalize those and retry rather than giving up on the first failure.
     *
     *  @param raw
     *  @return
     */
    static QDateTime parseImapDate(const QString &raw);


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
    int m_pendingFlagAccountId = -1;
    int m_deleteStep = -1;

    bool m_isIdling = false;
    bool m_idleModeEnabled = false;
    bool m_idleRefreshPending = false;
    bool m_flagSelectDone = false;
    bool m_pendingFlagAdd = false;

    QString m_currentTag;
    QString m_newMailFolder;
    QString m_idleFolder;
    QString m_pendingFlagFolder;
    QString m_listFolder;
    QString m_folderDelimiter;

    QByteArray m_buffer;
    QByteArray m_pendingLineText;
    QByteArray m_pendingLiteralPayload;
    QStringList m_pendingFolders;\

    QVector<int> m_pendingLiteralLengths;
    qint64 m_currentLiteralTotalBytes = 0;
    QVector<EmailMessage> m_pendingMessages;
    QMap<quint32, EmailMessage> m_cache;

    quint32 m_pendingBodyUid = 0;
    quint32 m_pendingFlagUid = 0;
    quint32 m_pendingDeleteUid = 0;

    // FIFO of commands deferred while the client was busy (mid another
    // command, or IDLE-ing). Drained in order via processCommandQueue()
    // as soon as the client returns to Idle. See enqueueOrRun().
    QQueue<std::function<void()>> m_commandQueue;

    qint64 m_selectedExists = 0;
    qint64 m_pendingLiteralTotalBytes = 0;

    QTimer m_watchdogTimer;
    QTimer m_idleRefreshTimer;

};
