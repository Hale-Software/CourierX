#pragma once

#include <QString>
#include <QDateTime>

struct EmailMessage
{
    quint32 uid = 0;
    QString subject;
    QString from;
    QString to;
    QDateTime date;
    QString snippet;   // short preview text
    QString bodyPlain; // populated lazily when the message is opened
    bool seen = false;
    bool bodyLoaded = false;
};
