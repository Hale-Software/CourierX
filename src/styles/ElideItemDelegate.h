#pragma once

#include <QStyledItemDelegate>


class ElideItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit ElideItemDelegate(Qt::TextElideMode elideMode = Qt::ElideRight, QObject *parent = nullptr);

protected:
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    Qt::TextElideMode m_elideMode;

};
