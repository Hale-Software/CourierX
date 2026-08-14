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
    return m_rows.size();
}

QVariant EmailListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size() || index.row() < 0)
        return QVariant();

    const ListRow &row = m_rows.at(index.row());

    if (role == IsHeaderRole)
        return row.isHeader;

    if (row.isHeader) {
        if (role == HeaderLabelRole || role == Qt::DisplayRole)
            return row.headerLabel;
        return QVariant();
    }

    const EmailRecord &email = row.email;
    switch (role) {
        case Qt::DisplayRole: return email.subject;
        case IdRole:          return email.id;
        case UidRole:         return email.imapUid;
        case SenderRole:      return email.sender;
        case SubjectRole:     return email.subject;
        case SnippetRole:     return email.snippet;
        case DateRole:        return email.dateReceived;
        case IsReadRole:      return email.isRead;
        case IsFlaggedRole:   return email.isFlagged;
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
    roles[IsFlaggedRole] = "isFlagged";
    roles[IsHeaderRole] = "isHeader";
    roles[HeaderLabelRole] = "headerLabel";
    return roles;
}

Qt::ItemFlags EmailListModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = QAbstractListModel::flags(index);
    if (index.isValid() && m_rows.at(index.row()).isHeader)
        f &= ~(Qt::ItemIsSelectable | Qt::ItemIsEnabled); // headers aren't clickable rows
    return f;
}

quint32 EmailListModel::uidAt(int row) const
{
    if (row < 0 || row >= m_rows.size() || m_rows.at(row).isHeader)
        return 0;
    return static_cast<quint32>(m_rows.at(row).email.imapUid);
}

EmailMessage EmailListModel::messageAt(int row)
{
    if (row < 0 || row >= m_rows.size() || m_rows.at(row).isHeader)
        return EmailMessage();

    const EmailRecord &e = m_rows.at(row).email;
    EmailMessage msg;
    msg.uid = static_cast<quint32>(e.imapUid);
    msg.subject = e.subject;
    msg.from = e.sender;
    msg.to = "todo@example.com";
    msg.date = e.dateReceived;
    msg.seen = e.isRead;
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
    if (!m_dbManager || m_currentAccountId <= 0 || m_currentFolder.isEmpty())
        return;

    beginResetModel();
    m_rows.clear();

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT email_id, account_id, folder_name, imap_uid, sender, subject, snippet, date_received, is_read, is_flagged
        FROM emails
        WHERE account_id = :accId AND folder_name = :folder
        ORDER BY date_received DESC
    )");
    query.bindValue(":accId", m_currentAccountId);
    query.bindValue(":folder", m_currentFolder);

    if (query.exec()) {
        QString lastBucket; // sentinel: no email has this as a label
        while (query.next()) {
            EmailRecord record;
            record.id = query.value(0).toInt();
            record.accountId = query.value(1).toInt();
            record.folderName = query.value(2).toString();
            record.imapUid = query.value(3).toInt();
            record.sender = query.value(4).toString();
            record.subject = query.value(5).toString();
            record.snippet = query.value(6).toString();
            record.dateReceived = QDateTime::fromString(query.value(7).toString(), Qt::ISODate).toLocalTime();
            record.isRead = query.value(8).toBool();
            record.isFlagged = query.value(9).toBool();

            const QString bucket = dayBucketLabel(record.dateReceived.date());
            if (bucket != lastBucket) {
                ListRow header;
                header.isHeader = true;
                header.headerLabel = bucket;
                m_rows.append(header);
                lastBucket = bucket;
            }

            ListRow row;
            row.isHeader = false;
            row.email = record;
            m_rows.append(row);
        }
    } else {
        qDebug() << "Failed to query emails for model:" << query.lastError().text();
    }

    endResetModel();
}

namespace {
QString dayBucketLabelImpl(const QDate &date)
{
    const QDate today = QDate::currentDate();
    const qint64 diffDays = date.daysTo(today);

    if (diffDays == 0) return QObject::tr("Today");
    if (diffDays == 1) return QObject::tr("Yesterday");
    if (diffDays > 1 && diffDays < 7) return date.toString(QStringLiteral("dddd")); // e.g. "Monday"
    if (diffDays >= 7 && diffDays < 14) return QObject::tr("Last Week");
    if (diffDays >= 14 && diffDays < 31) return QObject::tr("Last Month");
    return date.toString(QStringLiteral("MMMM yyyy")); // e.g. "March 2025"
}

}

QString EmailListModel::dayBucketLabel(const QDate &date)
{
    return dayBucketLabelImpl(date);
}
