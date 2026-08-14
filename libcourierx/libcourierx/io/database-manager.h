#pragma once

#include <QObject>
#include <QSqlDatabase>

#include "../models/account.h"
#include "../models/email-record.h"


class QSqlQuery;
class QSqlError;
class QStandardPaths;
class QDir;
class QVariant;
class QDebug;

/**
 * @class DatabaseManager
 * @brief Handles interactions with a database including connection, queries, and transactions.
 *
 * The DatabaseManager class provides a set of functions to manage a database system,
 * allowing execution of SQL queries, starting and committing transactions,
 * and handling database connections. This class aims to abstract the low-level
 * database operations, providing a simpler interface for managing persistent data storage.
 *
 * Responsibilities of this class include:
 * - Establishing and terminating connections with the database.
 * - Executing SQL queries and returning results.
 * - Managing transactions, including commit and rollback operations.
 * - Handling database errors and exceptions.
 */
class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool initializeCache();
    int getLastUid(int accountId, const QString &folderName) const;
    bool insertEmail(const EmailRecord &email);
    int insertEmails(const QList<EmailRecord> &emails);
    bool markEmailRead(int accountId, const QString &folderName, int imapUid, bool isRead = true);
    bool markEmailFlagged(int accountId, const QString &folderName, int imapUid, bool isFlagged = true);   // NEW
    bool deleteEmail(int accountId, const QString &folderName, int imapUid);
    bool saveAccountMetadata(const Account &account) const;
    bool loadAccountMetadata(Account &outAccount) const;
    int findAccountId(const QString &emailAddress) const;
    bool clearAccountMetadata() const;

signals:
    void databaseUpdated();

private:
    bool createTables() const;
    bool migrateAccountsTable() const;
    bool migrateEmailsTable() const;

    QSqlDatabase m_db;

};
