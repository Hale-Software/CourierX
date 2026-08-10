#include <QRegularExpression>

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
