#include "MailFolderModel.h"

MailFolderModel::MailFolderModel(QObject *parent) : QStandardItemModel(parent) {}

MailFolderModel::SpecialFolder MailFolderModel::classifyFolder(const QString &leafName, const QString &fullPath, QChar delimiter)
{
    const QString top = delimiter.isNull() ? fullPath.toLower() : fullPath.section(delimiter, 0, 0).toLower();
    const QString name = leafName.toLower();
    const QString check = !top.isEmpty() ? top : name;

    if (check == QStringLiteral("inbox"))                                  return SpecialFolder::Inbox;
    if (check.contains(QStringLiteral("sent")))                            return SpecialFolder::Sent;
    if (check.contains(QStringLiteral("draft")))                           return SpecialFolder::Drafts;
    if (check.contains(QStringLiteral("trash")) || check.contains(QStringLiteral("deleted")))
        return SpecialFolder::Trash;
    if (check.contains(QStringLiteral("junk")) || check.contains(QStringLiteral("spam")))
        return SpecialFolder::Junk;
    if (check.contains(QStringLiteral("archive")))                         return SpecialFolder::Archive;
    return SpecialFolder::None;
}

QIcon MailFolderModel::iconForSpecialFolder(SpecialFolder kind)
{
    switch (kind) {
        case SpecialFolder::Inbox:   return QIcon(QStringLiteral(":/icons/folder-inbox.svg"));
        case SpecialFolder::Sent:    return QIcon(QStringLiteral(":/icons/folder-sent.svg"));
        case SpecialFolder::Drafts:  return QIcon(QStringLiteral(":/icons/folder-drafts.svg"));
        case SpecialFolder::Trash:   return QIcon(QStringLiteral(":/icons/folder-trash.svg"));
        case SpecialFolder::Junk:    return QIcon(QStringLiteral(":/icons/folder-junk.svg"));
        case SpecialFolder::Archive: return QIcon(QStringLiteral(":/icons/folder-archive.svg"));
        default:                     return QIcon(QStringLiteral(":/icons/folder.svg"));
    }
}

void MailFolderModel::setAccount(const QString &emailAddress, const QStringList &folders, const QString &delimiter)
{
    clear();
    m_pathToItem.clear();

    // Single-char per RFC 3501; if a server somehow sends something
    // longer/empty, fall back to null (treat every folder as top-level
    // rather than crash on a QChar that doesn't fit one character).
    m_delimiter = (delimiter.size() == 1) ? delimiter.at(0) : QChar();

    auto *accountItem = new QStandardItem(emailAddress);
    accountItem->setSelectable(false);
    accountItem->setData(QString(), FullPathRole);
    QFont accountFont = accountItem->font();
    accountFont.setBold(true);
    accountItem->setFont(accountFont);

    QStringList sorted = folders;
    sorted.sort(Qt::CaseInsensitive);

    for (const QString &fullPath : std::as_const(sorted)) {
        if (m_pathToItem.contains(fullPath))
            continue;

        QStringList segments = m_delimiter.isNull()
            ? QStringList{fullPath}
            : fullPath.split(m_delimiter, Qt::SkipEmptyParts);
        if (segments.isEmpty())
            continue;

        QStandardItem *parentNode = accountItem;
        QString builtPath;

        for (int i = 0; i < segments.size(); ++i) {
            builtPath = builtPath.isEmpty()
                ? segments.at(i)
                : builtPath + m_delimiter + segments.at(i);

            QStandardItem *node = m_pathToItem.value(builtPath, nullptr);
            if (!node) {
                node = new QStandardItem(segments.at(i));
                node->setData(builtPath, FullPathRole);
                node->setData(0, UnreadCountRole);
                node->setEditable(false);

                const SpecialFolder kind = classifyFolder(segments.at(i), builtPath, m_delimiter);
                node->setIcon(iconForSpecialFolder(kind));

                parentNode->appendRow(node);
                m_pathToItem.insert(builtPath, node);
            }
            parentNode = node;
        }
    }

    appendRow(accountItem);
}

void MailFolderModel::refreshItemLabel(QStandardItem *item, QChar delimiter)
{
    const QString fullPath = item->data(FullPathRole).toString();
    const QString leafName = delimiter.isNull() ? fullPath : fullPath.section(delimiter, -1);
    const int unread = item->data(UnreadCountRole).toInt();

    QFont f = item->font();
    f.setBold(unread > 0);
    item->setFont(f);

    item->setText(unread > 0
        ? QStringLiteral("%1 (%2)").arg(leafName.isEmpty() ? fullPath : leafName).arg(unread)
        : (leafName.isEmpty() ? fullPath : leafName));
}

void MailFolderModel::setUnreadCount(const QString &fullPath, int unreadCount)
{
    QStandardItem *item = m_pathToItem.value(fullPath, nullptr);
    if (!item)
        return;
    item->setData(unreadCount, UnreadCountRole);
    refreshItemLabel(item, m_delimiter);
}
