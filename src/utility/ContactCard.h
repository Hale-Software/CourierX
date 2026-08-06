#pragma once

#include <QString>
#include <QStringList>

struct ContactCard
{
    QString uid;
    QString fullName;
    QString organization;
    QStringList emails;
    QStringList phones;
};
