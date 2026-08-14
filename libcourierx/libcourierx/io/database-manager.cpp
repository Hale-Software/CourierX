#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QVariant>
#include <QSet>
#include <QDebug>

#include "database-manager.h"
#include "../libcourierx.h"


DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initializeCache()
{
    qCDebug(logDB) << "Initializing database cache...";

    const QString dataDir = (QString(COURIERX_BUILD_TYPE) == "Debug") ? "debug"
                             : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    QDir().mkpath(dataDir);

    const QString dbPath = dataDir + "/" + QString(DEFAULT_DATABASE_FILE_NAME);

    if (QSqlDatabase::contains(QSqlDatabase::defaultConnection)) {
        m_db = QSqlDatabase::database(QSqlDatabase::defaultConnection);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE");
        m_db.setDatabaseName(dbPath);
    }

    if (!m_db.open()) {
        qCCritical(logDB) << "Failed to open cache database: " << m_db.lastError().text();
        return false;
    }

    if (!createTables()) {
        qCCritical(logDB) << "Failed to create database tables: " << m_db.lastError().text()
                          << " - " << m_db.lastError().text();
        return false;
    }

    qCDebug(logDB) << "Database cache initialized.";
    return migrateAccountsTable() && migrateEmailsTable();
}

int DatabaseManager::getLastUid(const int accountId, const QString &folderName) const
{
    qCDebug(logDB) << "Getting last UID for account ID " << accountId << "in folder " << folderName << "...";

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
    qCDebug(logDB) << "Inserting email into database...";

    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT OR IGNORE INTO emails (account_id, folder_name, imap_uid, sender, subject, snippet, date_received, is_read, is_flagged)
        VALUES (:accId, :folder, :uid, :sender, :subject, :snippet, :date, :isRead, :isFlagged)
    )");

    query.bindValue(":accId", email.accountId);
    query.bindValue(":folder", email.folderName);
    query.bindValue(":uid", email.imapUid);
    query.bindValue(":sender", email.sender);
    query.bindValue(":subject", email.subject);
    query.bindValue(":snippet", email.snippet);
    query.bindValue(":date", email.dateReceived.toString(Qt::ISODate));
    query.bindValue(":isRead", email.isRead);
    query.bindValue(":isFlagged", false);

    if (!query.exec()) {
        qCCritical(logDB) << "Failed to insert email into database: " << query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() > 0) {
        qCDebug(logDB) << "Email inserted into database";
        emit databaseUpdated();
        return true;
    }

    qCDebug(logDB) << "Email already exists in database";
    return false;
}

int DatabaseManager::insertEmails(const QList<EmailRecord> &emails)
{
    qCDebug(logDB) << "Inserting " << emails.size() << " emails into database...";

    QSqlQuery query(m_db);
    int numInserted = 0;

    for (const auto &email : emails) {
        query.prepare(R"(
            INSERT OR IGNORE INTO emails (account_id, folder_name, imap_uid, sender, subject, snippet, date_received, is_read, is_flagged)
            VALUES (:accId, :folder, :uid, :sender, :subject, :snippet, :date, :isRead, :isFlagged)
        )");

        query.bindValue(":accId", email.accountId);
        query.bindValue(":folder", email.folderName);
        query.bindValue(":uid", email.imapUid);
        query.bindValue(":sender", email.sender);
        query.bindValue(":subject", email.subject);
        query.bindValue(":snippet", email.snippet);
        query.bindValue(":date", email.dateReceived.toString(Qt::ISODate));
        query.bindValue(":isRead", email.isRead);
        query.bindValue(":isFlagged", false);

        if (!query.exec()) {
            qCWarning(logDB) << "Failed to insert email into database: " << query.lastError().text();
        } else {
            qCDebug(logDB) << "Email inserted into database";
            numInserted++;
        }
    }

    emit databaseUpdated();
    return numInserted;
}

bool DatabaseManager::markEmailRead(const int accountId, const QString &folderName, const int imapUid, const bool isRead)
{
    qCDebug(logDB) << "Marking email UID " << imapUid << " in folder " << folderName << " as " << (isRead ? "read" : "unread") << "...";

    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE emails
        SET is_read = :isRead
        WHERE account_id = :accId AND folder_name = :folder AND imap_uid = :uid
    )");
    query.bindValue(":isRead", isRead);
    query.bindValue(":accId", accountId);
    query.bindValue(":folder", folderName);
    query.bindValue(":uid", imapUid);

    if (!query.exec()) {
        qCCritical(logDB) << "Failed to mark email read: " << query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() > 0) {
        emit databaseUpdated();
        return true;
    }
    return false;
}

bool DatabaseManager::markEmailFlagged(const int accountId, const QString &folderName, const int imapUid, const bool isFlagged)
{
    qCDebug(logDB) << "Marking email UID " << imapUid << " in folder " << folderName << " as " << (isFlagged ? "flagged" : "unflagged") << "...";

    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE emails
        SET is_flagged = :isFlagged
        WHERE account_id = :accId AND folder_name = :folder AND imap_uid = :uid
    )");
    query.bindValue(":isFlagged", isFlagged);
    query.bindValue(":accId", accountId);
    query.bindValue(":folder", folderName);
    query.bindValue(":uid", imapUid);

    if (!query.exec()) {
        qCCritical(logDB) << "Failed to mark email flagged: " << query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() > 0) {
        emit databaseUpdated();
        return true;
    }
    return false;
}

bool DatabaseManager::deleteEmail(const int accountId, const QString &folderName, const int imapUid)
{
    qCDebug(logDB) << "Deleting email UID " << imapUid << " from local cache...";

    QSqlQuery query(m_db);
    query.prepare(R"(
        DELETE FROM emails
        WHERE account_id = :accId AND folder_name = :folder AND imap_uid = :uid
    )");
    query.bindValue(":accId", accountId);
    query.bindValue(":folder", folderName);
    query.bindValue(":uid", imapUid);

    if (!query.exec()) {
        qCCritical(logDB) << "Failed to delete email: " << query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() > 0) {
        emit databaseUpdated();
        return true;
    }
    return false;
}

bool DatabaseManager::saveAccountMetadata(const Account &account) const
{
    qCDebug(logDB) << "Saving account metadata...";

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
        qCCritical(logDB) << "Failed to save account metadata: " << query.lastError().text();
        return false;
    }

    qCDebug(logDB) << "Account metadata saved";
    return true;
}

bool DatabaseManager::loadAccountMetadata(Account &outAccount) const
{
    qCDebug(logDB) << "Loading account metadata...";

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
        qCCritical(logDB) << "Failed to load account metadata from database: " << query.lastError().text();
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

    qCDebug(logDB) << "Account metadata loaded";
    return true;
}

int DatabaseManager::findAccountId(const QString &emailAddress) const
{
    qCDebug(logDB) << "Finding account ID for email address " << emailAddress << "...";

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT account_id FROM accounts WHERE email_address = :email"));
    query.bindValue(":email", emailAddress);
    if (query.exec() && query.next())
        return query.value(0).toInt();
    return -1;
}

bool DatabaseManager::clearAccountMetadata() const
{
    qCDebug(logDB) << "Clearing account metadata...";

    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("DELETE FROM accounts"))) {
        qCCritical(logDB) << "Failed to clear saved account: " << query.lastError().text();
        return false;
    }

    qCDebug(logDB) << "Account metadata cleared";
    return true;
}

bool DatabaseManager::createTables() const
{
    qCDebug(logDB) << "Creating database tables...";

    QSqlQuery query(m_db);

    const QString createAccountsTable = R"(
        CREATE TABLE IF NOT EXISTS accounts (
            account_id INTEGER PRIMARY KEY AUTOINCREMENT,
            email_address TEXT UNIQUE
        )
    )";

    if (!query.exec(createAccountsTable)) {
        qCCritical(logDB) << "Failed to create accounts table: " << query.lastError().text();
        return false;
    }
    qCDebug(logDB) << "Accounts tables created";

    const QString createEmailsTable = R"(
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
        qCCritical(logDB) << "Failed to create emails table: " << query.lastError().text();
        return false;
    }
    qCDebug(logDB) << "Emails tables created";

    return true;
}

bool DatabaseManager::migrateAccountsTable() const
{
    qCDebug(logDB) << "Migrating accounts table...";

    QSqlQuery pragma(m_db);
    if (!pragma.exec(QStringLiteral("PRAGMA table_info(accounts)"))) {
        qCCritical(logDB) << "Failed to inspect accounts table: " << pragma.lastError().text();
        return false;
    }

    QSet<QString> existingColumns;
    while (pragma.next())
        existingColumns.insert(pragma.value(1).toString());

    struct ColumnDef { const char *name; const char *type; };
    static const ColumnDef expectedColumns[] = {
        { .name = "provider",       .type = "INTEGER DEFAULT 0" },
        { .name = "display_name",   .type = "TEXT" },
        { .name = "imap_host",      .type = "TEXT" },
        { .name = "imap_port",      .type = "INTEGER" },
        { .name = "smtp_host",      .type = "TEXT" },
        { .name = "smtp_port",      .type = "INTEGER" },
        { .name = "sync_calendar",  .type = "INTEGER DEFAULT 0" },
        { .name = "sync_contacts",  .type = "INTEGER DEFAULT 0" },
        { .name = "caldav_url",     .type = "TEXT" },
        { .name = "carddav_url",    .type = "TEXT" },
        { .name = "last_used_at",   .type = "TEXT" },
    };

    for (const auto &col : expectedColumns) {
        if (existingColumns.contains(QString::fromLatin1(col.name)))
            continue;

        QSqlQuery alter(m_db);
        if (!alter.exec(QStringLiteral("ALTER TABLE accounts ADD COLUMN %1 %2").arg(QString::fromLatin1(col.name), QString::fromLatin1(col.type)))) {
            qCCritical(logDB) << "Failed to add accounts column" << col.name << ":" << alter.lastError().text();
            return false;
        }
    }

    qCDebug(logDB) << "Accounts table migrated";
    return true;
}

bool DatabaseManager::migrateEmailsTable() const
{
    qCDebug(logDB) << "Migrating emails table...";

    QSqlQuery pragma(m_db);
    if (!pragma.exec(QStringLiteral("PRAGMA table_info(emails)"))) {
        qCCritical(logDB) << "Failed to inspect emails table: " << pragma.lastError().text();
        return false;
    }

    QSet<QString> existingColumns;
    while (pragma.next())
        existingColumns.insert(pragma.value(1).toString());

    if (!existingColumns.contains(QStringLiteral("snippet"))) {
        QSqlQuery alter(m_db);
        if (!alter.exec(QStringLiteral("ALTER TABLE emails ADD COLUMN snippet TEXT"))) {
            qCCritical(logDB) << "Failed to add emails column snippet: " << alter.lastError().text();
            return false;
        }
    }

    // NEW
    if (!existingColumns.contains(QStringLiteral("is_flagged"))) {
        QSqlQuery alter(m_db);
        if (!alter.exec(QStringLiteral("ALTER TABLE emails ADD COLUMN is_flagged BOOLEAN DEFAULT 0"))) {
            qCCritical(logDB) << "Failed to add emails column is_flagged: " << alter.lastError().text();
            return false;
        }
    }

    qCDebug(logDB) << "Emails table migrated";
    return true;
}
