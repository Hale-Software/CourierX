#pragma once

#include <QString>


enum NotificationType
{
    Unknown,
    NewMail,
    Information,
    Warning,
    Error
};

struct DesktopNotification
{
    QString title;
    QString message;
    NotificationType type;
    int timeout = 5000;
};
