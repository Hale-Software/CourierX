#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <QDebug>

#include "EmailMessage.h"


class MailListModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles
    {
        UidRole = Qt::UserRole + 1,
        SubjectRole,
        FromRole,
        DateRole,
        SeenRole,
        SnippetRole
    };

    explicit MailListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setMessages(const QVector<EmailMessage> &messages);
    const EmailMessage *messageAt(int row) const;
    const EmailMessage *messageByUid(quint32 uid) const;
    void updateMessageBody(quint32 uid, const QString &body);

private:
    QVector<EmailMessage> m_messages;

};
