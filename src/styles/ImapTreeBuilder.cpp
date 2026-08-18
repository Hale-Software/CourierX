#include "ImapTreeBuilder.h"


ImapTreeBuilder::ImapTreeBuilder()
{
    model = new QStandardItemModel();
    model->setHorizontalHeaderLabels(QStringList() << "Mailboxes");
}

QStandardItemModel* ImapTreeBuilder::getModel() const
{
    return model;
}

void ImapTreeBuilder::addImapResponse(const QString& imapResponse)
{
    QString myRegexStr = R"re((^\* LIST \(([^)]*)\)\s+(?:"([^"]+)"|NIL)\s+(?:"([^"]+)"|(.+))))re";
    QRegularExpression re(myRegexStr);
    QRegularExpressionMatch match = re.match(imapResponse);

    if (!match.hasMatch()) return;

    QString delimiter = match.captured(3);
    QString fullPath = match.captured(4);
    if (fullPath.isEmpty()) {
        fullPath = match.captured(5);
    }

    // 2. Build the tree item
    getOrCreateFolder(fullPath, delimiter);
}

QStandardItem *ImapTreeBuilder::getOrCreateFolder(const QString &fullPath, const QString &delimiter)
{
    // Base case: empty path belongs to the root of the tree
    if (fullPath.isEmpty()) {
        return model->invisibleRootItem();
    }

    // If we already created this folder, return it
    if (folderMap.contains(fullPath)) {
        return folderMap[fullPath];
    }

    // Otherwise, figure out the parent path and folder name
    QString parentPath = "";
    QString folderName = fullPath;

    if (!delimiter.isEmpty() && fullPath.contains(delimiter)) {
        int lastDelim = fullPath.lastIndexOf(delimiter);
        parentPath = fullPath.left(lastDelim);
        folderName = fullPath.mid(lastDelim + delimiter.length());
    }

    // Ensure the parent exists (this handles out-of-order IMAP responses)
    QStandardItem* parentItem = getOrCreateFolder(parentPath, delimiter);

    // Create the new item
    QStandardItem* newItem = new QStandardItem(folderName);

    // Store the full path in the item's custom data so we can retrieve it when clicked
    newItem->setData(fullPath, Qt::UserRole + 1);

    // Prevent the user from typing/editing the folder name in the UI
    newItem->setEditable(false);

    // Add it to the parent and record it in our map
    parentItem->appendRow(newItem);
    folderMap[fullPath] = newItem;

    return newItem;
}
