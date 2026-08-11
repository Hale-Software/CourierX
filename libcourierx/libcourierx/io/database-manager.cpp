#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QVariant>
#include <QSet>
#include <QDebug>

#include "database-manager.h"
#include "../logger.h"
#include <libcourierx/config.h>


DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initializeCache()
{
    const QString dataDir = (QString(COURIERX_BUILD_TYPE) == "Debug") ? "debug" : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);

    QString dbPath = dataDir + "/courierx_cache.sqlite";

    if (QSqlDatabase::contains(QSqlDatabase::defaultConnection)) {
        m_db = QSqlDatabase::database(QSqlDatabase::defaultConnection);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE");
        m_db.setDatabaseName(dbPath);
    }

    if (!m_db.open()) {
        qCWarning(logFileSystem) << "Failed to open cache database: " << m_db.lastError().text();
        return false;
    }

    if (!createTables())
        return false;

    return migrateAccountsTable() && migrateEmailsTable();
}

int DatabaseManager::getLastUid(int accountId, const QString &folderName)
{
    QSqlQuery query(m_db);

    query.prepare("SELECT MAX(imap_uid) FROM emails WHERE account_id = :accId AND folder_name = :folder");
    query.bindValue(":accId", accountId);
    query.bindValue(":folder", folderName);

    if (query.exec() && query.next())
        return query.value(0).toInt();

    return 0;
}

bool DatabaseManager::insertEmail(const EmailRecord &email)
{
    QSqlQuery query(m_db);

    query.prepare(R"(
        INSERT INTO emails (account_id, folder_name, imap_uid, sender, subject, snippet, date_received, is_read)
        VALUES (:accId, :folder, :uid, :sender, :subject, :snippet, :date, :isRead)
    )");

    query.bindValue(":accId", email.accountId);
    query.bindValue(":folder", email.folderName);
    query.bindValue(":uid", email.imapUid);
    query.bindValue(":sender", email.sender);
    query.bindValue(":subject", email.subject);
    query.bindValue(":snippet", email.snippet);
    query.bindValue(":date", email.dateReceived.toString(Qt::ISODate));
    query.bindValue(":isRead", email.isRead);

    if (!query.exec()) {
        qCWarning(logFileSystem) << "Failed to insert email:" << query.lastError().text();
        return false;
    }

    emit databaseUpdated();
    return true;
}

bool DatabaseManager::saveAccountMetadata(const Account &account)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT INTO accounts (email_address, provider, display_name, imap_host, imap_port,
                               smtp_host, smtp_port, sync_calendar, sync_contacts,
                               caldav_url, carddav_url, last_used_at)
        VALUES (:email, :provider, :displayName, :imapHost, :imapPort,
                :smtpHost, :smtpPort, :syncCalendar, :syncContacts,
                :caldavUrl, :carddavUrl, :lastUsedAt)
        ON CONFLICT(email_address) DO UPDATE SET
            provider      = excluded.provider,
            display_name  = excluded.display_name,
            imap_host     = excluded.imap_host,
            imap_port     = excluded.imap_port,
            smtp_host     = excluded.smtp_host,
            smtp_port     = excluded.smtp_port,
            sync_calendar = excluded.sync_calendar,
            sync_contacts = excluded.sync_contacts,
            caldav_url    = excluded.caldav_url,
            carddav_url   = excluded.carddav_url,
            last_used_at  = excluded.last_used_at
    )");

    query.bindValue(":email", account.emailAddress);
    query.bindValue(":provider", static_cast<int>(account.provider));
    query.bindValue(":displayName", account.displayName);
    query.bindValue(":imapHost", account.imapHost);
    query.bindValue(":imapPort", account.imapPort);
    query.bindValue(":smtpHost", account.smtpHost);
    query.bindValue(":smtpPort", account.smtpPort);
    query.bindValue(":syncCalendar", account.syncCalendar);
    query.bindValue(":syncContacts", account.syncContacts);
    query.bindValue(":caldavUrl", account.caldavWellKnownUrl);
    query.bindValue(":carddavUrl", account.carddavWellKnownUrl);
    query.bindValue(":lastUsedAt", QDateTime::currentDateTimeUtc().toString(Qt::ISODate));

    if (!query.exec()) {
        qCWarning(logFileSystem) << "Failed to save account metadata: " << query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::loadAccountMetadata(Account &outAccount)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        SELECT account_id, email_address, provider, display_name, imap_host, imap_port,
               smtp_host, smtp_port, sync_calendar, sync_contacts,
               caldav_url, carddav_url
        FROM accounts
        ORDER BY last_used_at DESC
        LIMIT 1
    )");

    if (!query.exec()) {
        qCWarning(logFileSystem) << "Failed to load account metadata: " << query.lastError().text();
        return false;
    }
    if (!query.next())
        return false;

    outAccount.id                  = query.value(0).toInt();
    outAccount.emailAddress        = query.value(1).toString();
    outAccount.provider            = static_cast<MailProvider>(query.value(2).toInt());
    outAccount.displayName         = query.value(3).toString();
    outAccount.imapHost            = query.value(4).toString();
    outAccount.imapPort            = static_cast<quint16>(query.value(5).toUInt());
    outAccount.smtpHost            = query.value(6).toString();
    outAccount.smtpPort            = static_cast<quint16>(query.value(7).toUInt());
    outAccount.syncCalendar        = query.value(8).toBool();
    outAccount.syncContacts        = query.value(9).toBool();
    outAccount.caldavWellKnownUrl  = query.value(10).toString();
    outAccount.carddavWellKnownUrl = query.value(11).toString();

    return true;
}

int DatabaseManager::findAccountId(const QString &emailAddress)
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT account_id FROM accounts WHERE email_address = :email"));
    query.bindValue(":email", emailAddress);
    if (query.exec() && query.next())
        return query.value(0).toInt();
    return -1;
}

bool DatabaseManager::clearAccountMetadata()
{
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("DELETE FROM accounts"))) {
        qCWarning(logFileSystem) << "Failed to clear saved account: " << query.lastError().text();
        return false;
    }
    return true;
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
        qCWarning(logFileSystem) << "Failed to create accounts table: " << query.lastError().text();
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
            snippet TEXT,
            date_received TEXT,
            is_read BOOLEAN,
            FOREIGN KEY(account_id) REFERENCES accounts(account_id)
        )
    )";

    if (!query.exec(createEmailsTable)) {
        qCWarning(logFileSystem) << "Failed to create emails table: " << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::migrateAccountsTable()
{
    QSqlQuery pragma(m_db);
    if (!pragma.exec(QStringLiteral("PRAGMA table_info(accounts)"))) {
        qCWarning(logFileSystem) << "Failed to inspect accounts table: " << pragma.lastError().text();
        return false;
    }

    QSet<QString> existingColumns;
    while (pragma.next())
        existingColumns.insert(pragma.value(1).toString());

    struct ColumnDef { const char *name; const char *type; };
    static const ColumnDef expectedColumns[] = {
        { "provider",       "INTEGER DEFAULT 0" },
        { "display_name",   "TEXT" },
        { "imap_host",      "TEXT" },
        { "imap_port",      "INTEGER" },
        { "smtp_host",      "TEXT" },
        { "smtp_port",      "INTEGER" },
        { "sync_calendar",  "INTEGER DEFAULT 0" },
        { "sync_contacts",  "INTEGER DEFAULT 0" },
        { "caldav_url",     "TEXT" },
        { "carddav_url",    "TEXT" },
        { "last_used_at",   "TEXT" },
    };

    for (const auto &col : expectedColumns) {
        if (existingColumns.contains(QString::fromLatin1(col.name)))
            continue;

        QSqlQuery alter(m_db);
        if (!alter.exec(QStringLiteral("ALTER TABLE accounts ADD COLUMN %1 %2").arg(QString::fromLatin1(col.name), QString::fromLatin1(col.type)))) {
            qCWarning(logFileSystem) << "Failed to add accounts column" << col.name << ":" << alter.lastError().text();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::migrateEmailsTable()
{
    QSqlQuery pragma(m_db);
    if (!pragma.exec(QStringLiteral("PRAGMA table_info(emails)"))) {
        qCWarning(logFileSystem) << "Failed to inspect emails table: " << pragma.lastError().text();
        return false;
    }

    QSet<QString> existingColumns;
    while (pragma.next())
        existingColumns.insert(pragma.value(1).toString());

    if (existingColumns.contains(QStringLiteral("snippet")))
        return true;

    QSqlQuery alter(m_db);
    if (!alter.exec(QStringLiteral("ALTER TABLE emails ADD COLUMN snippet TEXT"))) {
        qCWarning(logFileSystem) << "Failed to add emails column snippet: " << alter.lastError().text();
        return false;
    }
    return true;
}
