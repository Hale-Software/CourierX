#include <QApplication>
#include <QPainter>
#include <QStyleOptionViewItem>

#include "ElideItemDelegate.h"


ElideItemDelegate::ElideItemDelegate(const Qt::TextElideMode elideMode, QObject *parent)
    : QStyledItemDelegate(parent),
      m_elideMode(elideMode) {}

void ElideItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    opt.features &= ~QStyleOptionViewItem::WrapText;

    const QString text = index.data(Qt::DisplayRole).toString();
    opt.text = opt.fontMetrics.elidedText(text, m_elideMode, opt.rect.width());

    const QWidget *widget = option.widget;
    const QStyle *style = widget ? widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);
}
