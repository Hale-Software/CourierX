#pragma once

#include <QString>
#include <QByteArray>
#include <QList>
#include <QMap>


// Pulls a "key=value" parameter out of a header value like
// "attachment; filename=\"report.pdf\"" -> "report.pdf". Strips
// surrounding quotes if present. Does not handle RFC 2231 extended
// parameters (filename*=UTF-8''...), which some mailers use for
// non-ASCII filenames -- those fall through to the unnamed-attachment
// fallback in the UI instead of decoding correctly.
inline QString mimeHeaderParam(const QByteArray &headerValue, const QByteArray &paramName)
{
    const QByteArray needle = paramName + "=";
    const int idx = headerValue.indexOf(needle);
    if (idx == -1)
        return {};

    QByteArray value = headerValue.mid(idx + needle.size());
    const int end = value.indexOf(';');
    if (end != -1)
        value = value.left(end);
    value = value.trimmed();
    if (value.startsWith('"') && value.endsWith('"') && value.size() >= 2)
        value = value.mid(1, value.size() - 2);

    return QString::fromUtf8(value);
}

struct MimePart {
    QMap<QByteArray, QByteArray> headers;
    QByteArray body;
    QList<MimePart> subParts;

    bool isMultipart() const {
        return headers.value("Content-Type").toLower().startsWith("multipart/");
    }

    QByteArray getBoundary() const {
        QByteArray contentType = headers.value("Content-Type");
        int boundaryIdx = contentType.indexOf("boundary=");
        if (boundaryIdx != -1) {
            QByteArray boundary = contentType.mid(boundaryIdx + 9);
            if (boundary.startsWith('"')) {
                boundary = boundary.mid(1, boundary.length() - 2);
            }
            return boundary;
        }
        return QByteArray();
    }

    // "type/subtype" only, parameters stripped -- e.g. "application/pdf".
    QByteArray mimeType() const {
        QByteArray ct = headers.value("Content-Type");
        const int semi = ct.indexOf(';');
        if (semi != -1)
            ct = ct.left(semi);
        return ct.trimmed().toLower();
    }

    // Content-Disposition's filename takes priority over Content-Type's
    // name per RFC 2183; falls back to empty if neither is present, which
    // callers should handle with a generated placeholder name.
    QString filename() const {
        QString name = mimeHeaderParam(headers.value("Content-Disposition"), "filename");
        if (name.isEmpty())
            name = mimeHeaderParam(headers.value("Content-Type"), "name");
        return name;
    }
};

struct ParsedEmail {
    QString subject;
    QString from;
    QString date;
    QString plainTextBody;
    QString htmlBody;
    QList<MimePart> attachments;
};
