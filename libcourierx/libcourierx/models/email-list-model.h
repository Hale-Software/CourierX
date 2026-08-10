#pragma once

#include <QAbstractListModel>
#include <QList>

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
        SenderRole,
        SubjectRole,
        DateRole,
        IsReadRole
    };

    explicit EmailListModel(DatabaseManager *dbManager, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    void loadFolder(int accountId, const QString &folderName);

public slots:
    void refresh();

private:
    DatabaseManager *m_dbManager;
    QList<EmailRecord> m_emails;
    int m_currentAccountId;
    QString m_currentFolder;

};
