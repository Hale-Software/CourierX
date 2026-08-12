#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

#include "email-list-model.h"


EmailListModel::EmailListModel(DatabaseManager *dbManager, QObject *parent)
    : QAbstractListModel(parent), m_dbManager(dbManager), m_currentAccountId(-1)
{
    // Automatically wire the database updates to refresh the list model
    if (m_dbManager) {
        connect(m_dbManager, &DatabaseManager::databaseUpdated, this, &EmailListModel::refresh);
    }
}

int EmailListModel::rowCount(const QModelIndex &parent) const
{
    // List models do not have tree hierarchies, so return 0 for valid parents
    if (parent.isValid()) {
        return 0;
    }
    return m_emails.size();
}

QVariant EmailListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_emails.size() || index.row() < 0) {
        return QVariant();
    }

    const EmailRecord &email = m_emails.at(index.row());

    // Map the requested role to the correct piece of data
    switch (role) {
        case Qt::DisplayRole: return email.subject; // Default standard text
        case IdRole:          return email.id;
        case UidRole:         return email.imapUid;
        case SenderRole:      return email.sender;
        case SubjectRole:     return email.subject;
        case SnippetRole:     return email.snippet;
        case DateRole:        return email.dateReceived;
        case IsReadRole:      return email.isRead;
        default:              return QVariant();
    }
}

QHash<int, QByteArray> EmailListModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "id";
    roles[UidRole] = "uid";
    roles[SenderRole] = "sender";
    roles[SubjectRole] = "subject";
    roles[SnippetRole] = "snippet";
    roles[DateRole] = "date";
    roles[IsReadRole] = "isRead";
    return roles;
}

quint32 EmailListModel::uidAt(int row) const
{
    if (row < 0 || row >= m_emails.size())
        return 0;

    return static_cast<quint32>(m_emails.at(row).imapUid);
}

EmailMessage EmailListModel::messageAt(int row)
{
    if (row < 0 || row >= m_emails.size())
        return EmailMessage();

    EmailMessage msg;
    msg.uid = static_cast<quint32>(m_emails.at(row).imapUid);
    msg.subject = m_emails.at(row).subject;
    msg.from = m_emails.at(row).sender;
    msg.to = "todo@example.com";
    msg.date = m_emails.at(row).dateReceived;
    msg.seen = m_emails.at(row).isRead;
    return msg;
}

void EmailListModel::loadFolder(int accountId, const QString &folderName)
{
    m_currentAccountId = accountId;
    m_currentFolder = folderName;
    refresh(); // Trigger the first load
}

void EmailListModel::refresh()
{
    if (!m_dbManager || m_currentAccountId <= 0 || m_currentFolder.isEmpty()) {
        return;
    }

    // beginResetModel() informs attached Views that the entire data structure is changing
    beginResetModel();
    m_emails.clear();

    // Query the default database connection set up by DatabaseManager
    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);

    query.prepare(R"(
        SELECT email_id, account_id, folder_name, imap_uid, sender, subject, snippet, date_received, is_read
        FROM emails
        WHERE account_id = :accId AND folder_name = :folder
        ORDER BY date_received DESC
    )");

    query.bindValue(":accId", m_currentAccountId);
    query.bindValue(":folder", m_currentFolder);

    if (query.exec()) {
        while (query.next()) {
            EmailRecord record;
            record.id = query.value(0).toInt();
            record.accountId = query.value(1).toInt();
            record.folderName = query.value(2).toString();
            record.imapUid = query.value(3).toInt();
            record.sender = query.value(4).toString();
            record.subject = query.value(5).toString();
            record.snippet = query.value(6).toString();
            record.dateReceived = QDateTime::fromString(query.value(7).toString(), Qt::ISODate);
            record.isRead = query.value(8).toBool();

            m_emails.append(record);
        }
    } else {
        qDebug() << "Failed to query emails for model:" << query.lastError().text();
    }

    // endResetModel() tells the Views they can now redraw themselves with the new data
    endResetModel();
}
