#include <QDebug>

#include "mail-list-model.h"


MailListModel::MailListModel(QObject *parent) : QAbstractListModel(parent) {}

int MailListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_messages.size();
}

QVariant MailListModel::data(const QModelIndex &index, const int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_messages.size())
        return {};

    const EmailMessage &msg = m_messages.at(index.row());

    switch (role) {
    case UidRole:
        return msg.uid;
    case SubjectRole:
    case Qt::DisplayRole:
        return msg.subject.isEmpty() ? QStringLiteral("(no subject)") : msg.subject;
    case FromRole:
        return msg.from;
    case DateRole:
        return msg.date;
    case SeenRole:
        return msg.seen;
    case SnippetRole:
        return msg.snippet;
    default:
        return {};
    }
}

QHash<int, QByteArray> MailListModel::roleNames() const
{
    return {
        { UidRole, "uid" },
        { SubjectRole, "subject" },
        { FromRole, "from" },
        { DateRole, "date" },
        { SeenRole, "seen" },
        { SnippetRole, "snippet" }
    };
}

void MailListModel::setMessages(const QVector<EmailMessage> &messages)
{
    beginResetModel();
    m_messages = messages;
    // Most recent first.
    std::sort(m_messages.begin(), m_messages.end(),
              [](const EmailMessage &a, const EmailMessage &b) { return a.date > b.date; });
    endResetModel();
}

const EmailMessage *MailListModel::messageAt(const int row)
{
    if (row < 0 || row >= m_messages.size())
        return nullptr;
    return &m_messages.at(row);
}

const EmailMessage *MailListModel::messageByUid(const quint32 uid)
{
    for (const auto &msg : m_messages) {
        if (msg.uid == uid)
            return &msg;
    }
    return nullptr;
}

void MailListModel::updateMessageBody(const quint32 uid, const QString &body)
{
    for (int i = 0; i < m_messages.size(); ++i) {
        if (m_messages[i].uid == uid) {
            m_messages[i].bodyPlain = body;
            m_messages[i].bodyLoaded = true;
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx);
            break;
        }
    }
}
