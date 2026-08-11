#pragma once

#include <QStyledItemDelegate>


class MailListItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit MailListItemDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    static QString extractDisplayName(const QString &fromHeader);

};
