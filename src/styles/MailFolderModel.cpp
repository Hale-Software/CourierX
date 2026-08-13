#include "MailFolderModel.h"


MailFolderModel::MailFolderModel(QObject *parent) : QStandardItemModel(parent) {}

void MailFolderModel::setAccount(const QString &emailAddress, const QStringList &folders)
{
    clear();
    auto *accountItem = new QStandardItem(emailAddress);
    accountItem->setSelectable(false);
    accountItem->setData(QString(), Qt::UserRole + 1);
    for (const QString &folder : folders) {
        auto *item = new QStandardItem(folder);
        item->setData(folder, Qt::UserRole + 1);
        accountItem->appendRow(item);
    }
    appendRow(accountItem);
}
