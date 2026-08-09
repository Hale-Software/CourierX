#include <QDebug>

#include "contact-model.h"


ContactModel::ContactModel(QObject *parent) : QAbstractListModel(parent) {}

int ContactModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_contacts.size();
}

QVariant ContactModel::data(const QModelIndex &index, const int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_contacts.size())
        return {};

    const ContactCard &c = m_contacts.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
    case FullNameRole: {
        const QString name = c.fullName.isEmpty() ? QStringLiteral("(no name)") : c.fullName;
        if (role == Qt::DisplayRole && !c.emails.isEmpty())
            return QStringLiteral("%1 <%2>").arg(name, c.emails.first());
        return name;
    }
    case OrganizationRole:
        return c.organization;
    case EmailsRole:
        return c.emails;
    case PhonesRole:
        return c.phones;
    default:
        return {};
    }
}

QHash<int, QByteArray> ContactModel::roleNames() const
{
    return {
        { FullNameRole, "fullName" },
        { OrganizationRole, "organization" },
        { EmailsRole, "emails" },
        { PhonesRole, "phones" }
    };
}

void ContactModel::setContacts(const QVector<ContactCard> &contacts)
{
    beginResetModel();
    m_contacts = contacts;
    endResetModel();
}
