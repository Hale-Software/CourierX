#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QVariant>
#include <QDebug>

#include "database-manager.h"


DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initializeCache()
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);

    QString dbPath = dataDir + "/courierx_cache.sqlite";

    if (QSqlDatabase::contains(QSqlDatabase::defaultConnection)) {
        m_db = QSqlDatabase::database(QSqlDatabase::defaultConnection);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE");
        m_db.setDatabaseName(dbPath);
    }

    if (!m_db.open()) {
        qDebug() << "Failed to open cache database:" << m_db.lastError().text();
        return false;
    }

    return createTables();
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_db);

    QString createAccountsTable = R"(
        CREATE TABLE IF NOT EXISTS accounts (
            account_id INTEGER PRIMARY KEY AUTOINCREMENT,
            email_address TEXT UNIQUE
        )
    )";

    if (!query.exec(createAccountsTable)) {
        qDebug() << "Failed to create accounts table:" << query.lastError().text();
        return false;
    }

    QString createEmailsTable = R"(
        CREATE TABLE IF NOT EXISTS emails (
            email_id INTEGER PRIMARY KEY AUTOINCREMENT,
            account_id INTEGER,
            folder_name TEXT,
            imap_uid INTEGER,
            sender TEXT,
            subject TEXT,
            date_received TEXT,
            is_read BOOLEAN,
            FOREIGN KEY(account_id) REFERENCES accounts(account_id)
        )
    )";

    if (!query.exec(createEmailsTable)) {
        qDebug() << "Failed to create emails table:" << query.lastError().text();
        return false;
    }

    return true;
}

int DatabaseManager::getLastUid(int accountId, const QString &folderName)
{
    QSqlQuery query(m_db);

    query.prepare("SELECT MAX(imap_uid) FROM emails WHERE account_id = :accId AND folder_name = :folder");
    query.bindValue(":accId", accountId);
    query.bindValue(":folder", folderName);

    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }

    return 0;
}

bool DatabaseManager::insertEmail(const EmailRecord &email)
{
    QSqlQuery query(m_db);

    query.prepare(R"(
        INSERT INTO emails (account_id, folder_name, imap_uid, sender, subject, date_received, is_read)
        VALUES (:accId, :folder, :uid, :sender, :subject, :date, :isRead)
    )");

    query.bindValue(":accId", email.accountId);
    query.bindValue(":folder", email.folderName);
    query.bindValue(":uid", email.imapUid);
    query.bindValue(":sender", email.sender);
    query.bindValue(":subject", email.subject);

    query.bindValue(":date", email.dateReceived.toString(Qt::ISODate));
    query.bindValue(":isRead", email.isRead);

    if (!query.exec()) {
        qDebug() << "Failed to insert email:" << query.lastError().text();
        return false;
    }

    emit databaseUpdated();

    return true;
}
