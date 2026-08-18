#pragma once

#include <QTreeView>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QHash>
#include <QRegularExpression>
#include <QStringList>

class ImapTreeBuilder {
public:
    ImapTreeBuilder();

    QStandardItemModel* getModel() const;
    void addImapResponse(const QString& imapResponse);

private:
    QStandardItemModel* model;
    QHash<QString, QStandardItem*> folderMap; // Maps "INBOX/Work" -> QStandardItem*

    // Recursive helper to get an existing item, or create it and its parents if missing
    QStandardItem* getOrCreateFolder(const QString& fullPath, const QString& delimiter);
};
