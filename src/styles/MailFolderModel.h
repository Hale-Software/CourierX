#pragma once

#include <QStandardItemModel>
#include <QIcon>

class MailFolderModel : public QStandardItemModel
{
    Q_OBJECT
public:
    enum Role {
        FullPathRole = Qt::UserRole + 1,
        UnreadCountRole
    };

    enum class SpecialFolder {
        None, Inbox, Sent, Drafts, Trash, Junk, Archive
    };

    explicit MailFolderModel(QObject *parent = nullptr);

    void setAccount(const QString &emailAddress, const QStringList &folders, const QString &delimiter);   // CHANGED

    void setUnreadCount(const QString &fullPath, int unreadCount);

private:
    static SpecialFolder classifyFolder(const QString &leafName, const QString &fullPath, QChar delimiter);
    static QIcon iconForSpecialFolder(SpecialFolder kind);
    void refreshItemLabel(QStandardItem *item, QChar delimiter);

    QMap<QString, QStandardItem *> m_pathToItem;
    QChar m_delimiter;   // NEW -- remembered for refreshItemLabel()'s leaf-name split later

};
