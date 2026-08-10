#pragma once

#include <QString>


enum NotificationType
{
    NewMail,
    NetworkWarning,
    NetworkConnectivityChange
};

struct DesktopNotification
{
    QString title;
    QString message;
    NotificationType type;
    int timeout = 5000;
};
