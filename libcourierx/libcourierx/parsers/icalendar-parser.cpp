#include <QStringList>
#include <QDateTime>
#include <QDate>

#include "icalendar-parser.h"


namespace {

// RFC 5545 line folding: a continuation line starts with a single space
// or tab and should be joined to the previous line with the whitespace
// stripped.
QStringList unfoldLines(const QString &icsText)
{
    QStringList rawLines = icsText.split(QStringLiteral("\r\n"));
    if (rawLines.size() <= 1)
        rawLines = icsText.split(QLatin1Char('\n')); // tolerate bare LF input too

    QStringList unfolded;
    for (const QString &line : std::as_const(rawLines)) {
        if (!line.isEmpty() && (line.at(0) == QLatin1Char(' ') || line.at(0) == QLatin1Char('\t')) &&
            !unfolded.isEmpty()) {
            unfolded.last() += line.mid(1);
        } else {
            unfolded.append(line);
        }
    }
    return unfolded;
}

// Splits "NAME;PARAM=VAL:VALUE" into name and value, ignoring parameters.
// TODO: TZID parameters are currently ignored, so DTSTART/DTEND values
// that use a named timezone rather than trailing "Z" (UTC) or a bare
// floating time are treated as UTC. Proper handling needs a VTIMEZONE
// table lookup.
bool splitProperty(const QString &line, QString &name, QString &value)
{
    const int colon = line.indexOf(QLatin1Char(':'));
    if (colon < 0)
        return false;

    QString namePart = line.left(colon);
    const int semicolon = namePart.indexOf(QLatin1Char(';'));
    if (semicolon >= 0)
        namePart = namePart.left(semicolon);

    name = namePart.trimmed().toUpper();
    value = line.mid(colon + 1);
    return true;
}

QDateTime parseIcalDateTime(const QString &value, bool *outAllDay)
{
    *outAllDay = false;

    // All-day / date-only value: "YYYYMMDD"
    if (value.size() == 8) {
        *outAllDay = true;
        const QDate date = QDate::fromString(value, QStringLiteral("yyyyMMdd"));
        return QDateTime(date, QTime(0, 0));
    }

    // "YYYYMMDDTHHMMSSZ" (UTC) or "YYYYMMDDTHHMMSS" (floating/local, treated
    // as UTC here for simplicity -- see TODO above).
    QString cleaned = value;
    const bool isUtc = cleaned.endsWith(QLatin1Char('Z'));
    if (isUtc)
        cleaned.chop(1);

    QDateTime dt = QDateTime::fromString(cleaned, QStringLiteral("yyyyMMdd'T'HHmmss"));
    if (isUtc)
        dt.setTimeSpec(Qt::UTC);
    return dt;
}

QString unescapeText(const QString &value)
{
    QString out = value;
    out.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
    out.replace(QStringLiteral("\\N"), QStringLiteral("\n"));
    out.replace(QStringLiteral("\\,"), QStringLiteral(","));
    out.replace(QStringLiteral("\\;"), QStringLiteral(";"));
    out.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
    return out;
}

} // namespace

QVector<CalendarEvent> ICalendarParser::parseEvents(const QString &icsText)
{
    QVector<CalendarEvent> events;
    const QStringList lines = unfoldLines(icsText);

    bool inEvent = false;
    CalendarEvent current;

    for (const QString &line : lines) {
        const QString trimmedLine = line.trimmed();

        if (trimmedLine.compare(QStringLiteral("BEGIN:VEVENT"), Qt::CaseInsensitive) == 0) {
            inEvent = true;
            current = CalendarEvent();
            continue;
        }
        if (trimmedLine.compare(QStringLiteral("END:VEVENT"), Qt::CaseInsensitive) == 0) {
            if (inEvent && !current.uid.isEmpty())
                events.push_back(current);
            inEvent = false;
            continue;
        }
        if (!inEvent)
            continue;

        QString name, value;
        if (!splitProperty(trimmedLine, name, value))
            continue;

        if (name == QStringLiteral("UID")) {
            current.uid = value;
        } else if (name == QStringLiteral("SUMMARY")) {
            current.summary = unescapeText(value);
        } else if (name == QStringLiteral("LOCATION")) {
            current.location = unescapeText(value);
        } else if (name == QStringLiteral("DESCRIPTION")) {
            current.description = unescapeText(value);
        } else if (name == QStringLiteral("DTSTART")) {
            bool allDay = false;
            current.start = parseIcalDateTime(value, &allDay);
            current.allDay = allDay;
        } else if (name == QStringLiteral("DTEND")) {
            bool allDay = false;
            current.end = parseIcalDateTime(value, &allDay);
        }
        // TODO: RRULE (recurrence), EXDATE, VALARM, ATTENDEE/ORGANIZER are
        // not parsed -- recurring events will only show their first
        // occurrence as returned by the server.
    }

    return events;
}
