#pragma once

#include <QXmlStreamReader>
#include <QString>
#include <QByteArray>
#include <QVector>

// Small helpers for reading WebDAV "multistatus" responses (PROPFIND and
// REPORT both return this shape). Matching is done on the element's local
// name only, ignoring the "D:"/"dav:"/"C:"/"CARD:" namespace prefixes
// servers vary on, which keeps this workable without a full namespace
// map -- at the cost of being slightly looser than a strict XML/WebDAV
// parser would be.
namespace DavXml {

// Returns the text content of the first element anywhere in the document
// matching `localName` (e.g. "href", "calendar-home-set").
inline QString firstElementText(const QByteArray &xml, const QString &localName)
{
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && reader.name().compare(localName, Qt::CaseInsensitive) == 0) {
            return reader.readElementText(QXmlStreamReader::IncludeChildElements);
        }
    }
    return {};
}

struct ResponseItem
{
    QString href;
    bool matchesResourceType = false; // e.g. <resourcetype><calendar/></resourcetype>
    QString dataText;                 // e.g. <calendar-data> or <address-data> content
};

// Walks a <multistatus> body and, for each <response>, captures the href,
// whether its <resourcetype> contains `resourceTypeLocalName`, and the
// text of `dataElementLocalName` if present.
inline QVector<ResponseItem> parseMultistatus(const QByteArray &xml,
                                               const QString &resourceTypeLocalName,
                                               const QString &dataElementLocalName)
{
    QVector<ResponseItem> items;
    QXmlStreamReader reader(xml);

    ResponseItem current;
    bool inResponse = false;
    bool inResourceType = false;

    while (!reader.atEnd()) {
        reader.readNext();

        if (reader.isStartElement()) {
            const QString name = reader.name().toString();

            if (name.compare(QStringLiteral("response"), Qt::CaseInsensitive) == 0) {
                inResponse = true;
                current = ResponseItem();
            } else if (inResponse && name.compare(QStringLiteral("href"), Qt::CaseInsensitive) == 0) {
                current.href = reader.readElementText(QXmlStreamReader::IncludeChildElements);
            } else if (inResponse && name.compare(QStringLiteral("resourcetype"), Qt::CaseInsensitive) == 0) {
                inResourceType = true;
            } else if (inResponse && inResourceType &&
                       name.compare(resourceTypeLocalName, Qt::CaseInsensitive) == 0) {
                current.matchesResourceType = true;
            } else if (inResponse &&
                       name.compare(dataElementLocalName, Qt::CaseInsensitive) == 0) {
                current.dataText = reader.readElementText(QXmlStreamReader::IncludeChildElements);
            }
        } else if (reader.isEndElement()) {
            const QString name = reader.name().toString();
            if (name.compare(QStringLiteral("resourcetype"), Qt::CaseInsensitive) == 0) {
                inResourceType = false;
            } else if (name.compare(QStringLiteral("response"), Qt::CaseInsensitive) == 0) {
                if (inResponse)
                    items.push_back(current);
                inResponse = false;
            }
        }
    }

    return items;
}

} // namespace DavXml
