#pragma once

#include <QStandardItemModel>


class MailFolderModel : public QStandardItemModel
{
    Q_OBJECT
public:
    explicit MailFolderModel(QObject *parent = nullptr);

    void setAccount(const QString &emailAddress, const QStringList &folders);

};
