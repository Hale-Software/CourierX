#pragma once

#include <QString>
#include <QDateTime>

struct CalendarEvent
{
    QString uid;
    QString summary;
    QString location;
    QString description;
    QDateTime start;
    QDateTime end;
    bool allDay = false;
};
