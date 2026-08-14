#pragma once

#include <QAbstractListModel>
#include <QList>

#include "email-message.h"
#include "../io/database-manager.h"


class QSqlQuery;
class QSqlError;
class QDebug;

class EmailListModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum EmailRoles {
        IdRole = Qt::UserRole + 1,
        UidRole,
        SenderRole,
        SubjectRole,
        SnippetRole,
        DateRole,
        IsReadRole,
        IsFlaggedRole,
        IsHeaderRole,
        HeaderLabelRole
    };

    explicit EmailListModel(DatabaseManager *dbManager, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    void loadFolder(int accountId, const QString &folderName);
    quint32 uidAt(int row) const;
    EmailMessage messageAt(int row);

public slots:
    void refresh();

private:
    struct ListRow
    {
        bool isHeader = false;
        QString headerLabel;
        EmailRecord email;
    };

    static QString dayBucketLabel(const QDate &date);

    DatabaseManager *m_dbManager;
    QList<ListRow> m_rows;
    int m_currentAccountId;
    QString m_currentFolder;

};
