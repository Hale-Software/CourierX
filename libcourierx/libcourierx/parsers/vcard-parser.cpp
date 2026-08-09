#include <QStringList>

#include "vcard-parser.h"


namespace {

// Same folding rule as iCalendar: a line beginning with a space or tab
// continues the previous line.
QStringList unfoldLines(const QString &vcfText)
{
    QStringList rawLines = vcfText.split(QStringLiteral("\r\n"));
    if (rawLines.size() <= 1)
        rawLines = vcfText.split(QLatin1Char('\n'));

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

// "EMAIL;TYPE=HOME:jane@example.com" -> name="EMAIL", value="jane@example.com"
// Parameters (TYPE=, PREF=, etc.) are dropped rather than tracked.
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
    value = line.mid(colon + 1).trimmed();
    return true;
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

QVector<ContactCard> VCardParser::parseContacts(const QString &vcfText)
{
    QVector<ContactCard> contacts;
    const QStringList lines = unfoldLines(vcfText);

    bool inCard = false;
    ContactCard current;

    for (const QString &line : lines) {
        const QString trimmedLine = line.trimmed();

        if (trimmedLine.compare(QStringLiteral("BEGIN:VCARD"), Qt::CaseInsensitive) == 0) {
            inCard = true;
            current = ContactCard();
            continue;
        }
        if (trimmedLine.compare(QStringLiteral("END:VCARD"), Qt::CaseInsensitive) == 0) {
            if (inCard && (!current.fullName.isEmpty() || !current.emails.isEmpty()))
                contacts.push_back(current);
            inCard = false;
            continue;
        }
        if (!inCard)
            continue;

        QString name, value;
        if (!splitProperty(trimmedLine, name, value))
            continue;

        if (name == QStringLiteral("UID")) {
            current.uid = value;
        } else if (name == QStringLiteral("FN")) {
            current.fullName = unescapeText(value);
        } else if (name == QStringLiteral("ORG")) {
            current.organization = unescapeText(value).replace(QLatin1Char(';'), QStringLiteral(", "));
        } else if (name == QStringLiteral("EMAIL")) {
            current.emails.append(value);
        } else if (name == QStringLiteral("TEL")) {
            current.phones.append(value);
        }
        // TODO: N (structured name), PHOTO, ADR, NOTE, and multiple
        // vCard groups (e.g. "item1.EMAIL") are not handled.

        if (current.uid.isEmpty())
            current.uid = current.fullName; // fallback identity for de-duping in the model
    }

    return contacts;
}
