#pragma once

#include <QDateTime>


struct EmailRecord {
    int id = 0;
    int accountId = 0;
    QString folderName;
    int imapUid = 0;
    QString sender;
    QString subject;
    QString snippet;
    QDateTime dateReceived;
    bool isRead = false;
    bool isFlagged = false;
};
