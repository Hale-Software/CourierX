#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QDateTime>

#include "../models/account.h"


class QSqlQuery;
class QSqlError;
class QStandardPaths;
class QDir;
class QVariant;
class QDebug;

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
};

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool initializeCache();
    int getLastUid(int accountId, const QString &folderName);
    bool insertEmail(const EmailRecord &email);

    bool saveAccountMetadata(const Account &account);
    bool loadAccountMetadata(Account &outAccount);
    int findAccountId(const QString &emailAddress);
    bool clearAccountMetadata();

signals:
    void databaseUpdated();

private:
    bool createTables();
    bool migrateAccountsTable();
    bool migrateEmailsTable();

    QSqlDatabase m_db;

};
