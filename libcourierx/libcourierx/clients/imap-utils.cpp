#include "imap-utils.h"


QString stateToString(const State state)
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

bool hasImapControlChars(const QString &value)
{
    for (const QChar &c : value) {
        if (c == QLatin1Char('\r') || c == QLatin1Char('\n'))
            return true;
    }
    return false;
}

QString imapQuoteString(const QString &value)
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

// Qt::RFC2822Date parsing is stricter than what real mail servers actually
// send, so QDateTime::fromString(..., Qt::RFC2822Date) rejects a fair
// number of otherwise-legible Date headers and leaves date_received null.
// Three deviations account for most real-world failures:
//   - a trailing parenthetical zone comment, e.g. "+0000 (UTC)"
//   - a named zone abbreviation instead of a numeric offset, e.g. "EST"
//   - a missing seconds field, e.g. "10:15" instead of "10:15:00"
// Normalize those and retry rather than giving up on the first failure.
QDateTime parseImapDate(const QString &raw)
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
