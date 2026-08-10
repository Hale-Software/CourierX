#pragma once

#include <QString>
#include <QByteArray>
#include <QList>
#include <QMap>

struct MimePart {
    QMap<QByteArray, QByteArray> headers;
    QByteArray body;
    QList<MimePart> subParts; // Child nodes for nested multiparts

    bool isMultipart() const {
        return headers.value("Content-Type").toLower().startsWith("multipart/");
    }

    QByteArray getBoundary() const {
        QByteArray contentType = headers.value("Content-Type");
        int boundaryIdx = contentType.indexOf("boundary=");
        if (boundaryIdx != -1) {
            QByteArray boundary = contentType.mid(boundaryIdx + 9);
            if (boundary.startsWith('"')) {
                boundary = boundary.mid(1, boundary.length() - 2); // Strip quotes
            }
            return boundary;
        }
        return QByteArray();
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
