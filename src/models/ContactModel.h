#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <QDebug>

#include "ContactCard.h"


class ContactModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles
    {
        FullNameRole = Qt::UserRole + 1,
        OrganizationRole,
        EmailsRole,
        PhonesRole
    };

    explicit ContactModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setContacts(const QVector<ContactCard> &contacts);

private:
    QVector<ContactCard> m_contacts;

};
