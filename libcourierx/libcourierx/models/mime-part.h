#pragma once

#include <QString>
#include <QByteArray>
#include <QList>
#include <QMap>

struct MimePart {
    QString contentType;
    QString contentDisposition;
    QString filename;
    QByteArray payload;
    QList<MimePart> subParts;

    bool isAttachment() const {
        return contentDisposition.contains("attachment", Qt::CaseInsensitive);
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
