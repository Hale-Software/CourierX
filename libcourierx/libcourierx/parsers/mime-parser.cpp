#include <QRegularExpression>
#include <QStringDecoder>

#include "mime-parser.h"


namespace {

// RFC 2045 §6.7 quoted-printable decoding:
//  - "=\r\n" or a bare "=\n" is a soft line break -- it's a literal
//    artifact of wrapping the encoded text at 76 columns and contributes
//    nothing to the decoded output, so it's dropped entirely.
//  - "=XX" (two hex digits) decodes to that single byte, e.g. "=3D" -> "=".
//  - Anything else passes through unchanged.
QByteArray decodeQuotedPrintable(const QByteArray &in)
{
    QByteArray out;
    out.reserve(in.size());

    for (int i = 0; i < in.size(); ++i) {
        const char c = in.at(i);
        if (c != '=') {
            out += c;
            continue;
        }

        // Trailing '=' with nothing after it -- malformed, pass through.
        if (i + 1 >= in.size()) {
            out += c;
            continue;
        }

        // Soft line break: "=\r\n" or bare "=\n".
        if (in.at(i + 1) == '\r' && i + 2 < in.size() && in.at(i + 2) == '\n') {
            i += 2;
            continue;
        }
        if (in.at(i + 1) == '\n') {
            i += 1;
            continue;
        }

        // "=XX" hex-encoded byte.
        if (i + 2 < in.size()) {
            bool ok = false;
            const int value = in.mid(i + 1, 2).toInt(&ok, 16);
            if (ok) {
                out += static_cast<char>(value);
                i += 2;
                continue;
            }
        }

        // Malformed escape (not two hex digits, not a line break) --
        // pass the '=' through rather than silently dropping data.
        out += c;
    }

    return out;
}

// Pulls "charset=..." out of a Content-Type header value, e.g.
// "text/html; charset=\"ISO-8859-1\"" -> "ISO-8859-1". Defaults to UTF-8
// when absent, which covers the large majority of modern mail.
QByteArray extractCharset(const QByteArray &contentType)
{
    const int idx = contentType.indexOf("charset=");
    if (idx == -1)
        return QByteArrayLiteral("UTF-8");

    QByteArray cs = contentType.mid(idx + 8);
    const int semicolon = cs.indexOf(';');
    if (semicolon != -1)
        cs = cs.left(semicolon);
    cs = cs.trimmed();
    if (cs.startsWith('"') && cs.endsWith('"') && cs.size() >= 2)
        cs = cs.mid(1, cs.size() - 2);

    return cs.isEmpty() ? QByteArrayLiteral("UTF-8") : cs;
}

// QStringDecoder replaces QTextCodec in Qt6. Falls back to UTF-8 for a
// charset name it doesn't recognize (e.g. an unusual or malformed
// declared charset) rather than dropping the part.
QString decodeText(const QByteArray &bytes, const QByteArray &charset)
{
    QStringDecoder decoder(charset.constData());
    if (!decoder.isValid())
        decoder = QStringDecoder(QStringDecoder::Utf8);
    return decoder(bytes);
}

} // namespace

MimeParser::MimeParser(QObject *parent) : QObject(parent) {}

QByteArray MimeParser::decodeBody(const QByteArray &rawBody, const QByteArray &encoding)
{
    if (encoding.toLower() == "base64") {
        return QByteArray::fromBase64(rawBody);
    }

    if (encoding.toLower() == "quoted-printable") {
        return decodeQuotedPrintable(rawBody);
    }
    return rawBody;
}

MimePart MimeParser::parseMimeNode(const QByteArray &rawData)
{
    MimePart part;

    // Separate Headers and Body
    int headerEnd = rawData.indexOf("\r\n\r\n");
    if (headerEnd == -1) {
        part.body = rawData; // Malformed part, assume all body
        return part;
    }

    QByteArray rawHeaders = rawData.left(headerEnd);
    QByteArray rawBody = rawData.mid(headerEnd + 4);

    // Parse Headers
    //
    // RFC 5322 header folding: a continuation line begins with a space or
    // tab and is logically part of the previous header's value (long
    // Subject/To/References lines are folded like this routinely). The
    // fold marker is leading whitespace, so it has to be detected BEFORE
    // trimming each line -- trimming first (as this used to do) strips
    // exactly the signal that identifies a continuation, and folded lines
    // end up parsed as their own bogus colon-less "headers" instead of
    // being appended to the previous value.
    QList<QByteArray> rawLines = rawHeaders.split('\n');
    QList<QByteArray> unfoldedLines;
    for (QByteArray line : std::as_const(rawLines)) {
        if (line.endsWith('\r'))
            line.chop(1);

        if (!line.isEmpty() && (line.at(0) == ' ' || line.at(0) == '\t') && !unfoldedLines.isEmpty()) {
            unfoldedLines.last() += ' ' + line.trimmed();
        } else {
            unfoldedLines.append(line);
        }
    }

    for (QByteArray line : std::as_const(unfoldedLines)) {
        line = line.trimmed();
        int colonIdx = line.indexOf(':');
        if (colonIdx > 0) {
            QByteArray key = line.left(colonIdx).trimmed();
            QByteArray value = line.mid(colonIdx + 1).trimmed();
            part.headers.insert(key, value);
        }
    }

    // Handle Multipart (Recursive Traversal)
    if (part.isMultipart()) {
        QByteArray boundary = "--" + part.getBoundary();
        QByteArray endBoundary = boundary + "--";

        // Split the body by the boundary
        QList<QByteArray> chunks = rawBody.split(*boundary);
        for (const QByteArray& chunk : chunks) {
            QByteArray trimmedChunk = chunk.trimmed();
            if (trimmedChunk.isEmpty() || trimmedChunk == "--")
                continue; // Skip preamble/epilogue

            // Recurse into the child part
            part.subParts.append(parseMimeNode(trimmedChunk));
        }
    } else {
        // Handle Single Part (Decode Payload)
        QByteArray encoding = part.headers.value("Content-Transfer-Encoding");
        part.body = decodeBody(rawBody, encoding);
    }

    return part;
}

void MimeParser::collectBodies(const MimePart &part, ParsedEmail &out)
{
    if (part.isMultipart()) {
        // multipart/alternative, multipart/mixed, multipart/related --
        // treated the same way here: just recurse into every child and
        // take the first text/plain and first text/html found anywhere
        // in the tree. Good enough for the common cases, but doesn't
        // respect multipart/alternative's "later parts are the preferred
        // rendering" ordering rule, and doesn't associate
        // multipart/related inline images with their cid: references.
        for (const MimePart &sub : part.subParts)
            collectBodies(sub, out);
        return;
    }

    const QByteArray contentType = part.headers.value("Content-Type").toLower();
    const QByteArray charset = extractCharset(part.headers.value("Content-Type"));

    if (contentType.startsWith("text/plain")) {
        if (out.plainTextBody.isEmpty())
            out.plainTextBody = decodeText(part.body, charset);
    } else if (contentType.startsWith("text/html")) {
        if (out.htmlBody.isEmpty())
            out.htmlBody = decodeText(part.body, charset);
    } else if (!contentType.isEmpty()) {
        // Anything else (images, PDFs, etc.) -- collected but not
        // otherwise handled; no download/save UI yet.
        out.attachments.append(part);
    }
}

ParsedEmail MimeParser::parseMessage(const QByteArray &rawMessage)
{
    ParsedEmail result;
    const MimePart root = parseMimeNode(rawMessage);
    collectBodies(root, result);
    return result;
}
