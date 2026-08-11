#pragma once

#include <QString>
#include <QDateTime>
#include <QList>

#include "mime-part.h"


struct EmailMessage
{
    quint32 uid = 0;
    QString subject;
    QString from;
    QString to;
    QDateTime date;
    QString snippet;
    QString bodyPlain;
    QString bodyHtml;
    QList<MimePart> attachments;
    bool seen = false;
    bool bodyLoaded = false;
};
