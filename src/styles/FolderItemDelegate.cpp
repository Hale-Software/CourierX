#include <QPainter>
#include <QApplication>
#include <QFontMetrics>

#include "FolderItemDelegate.h"
#include "MailFolderModel.h"


FolderItemDelegate::FolderItemDelegate(QObject *parent) : QStyledItemDelegate(parent) {}

void FolderItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariant parentData = index.data(MailFolderModel::ParentPathRole);
    const QString parentPath = parentData.toString();

    // Account row (no ParentPathRole at all) or a top-level folder
    // (empty parent) just gets the normal single-line rendering.
    if (!parentData.isValid() || parentPath.isEmpty()) {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }

    painter->save();

    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text.clear(); // suppress default text -- we lay out two lines ourselves
    QApplication::style()->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

    const QString folderName = index.data(Qt::DisplayRole).toString();

    QFont nameFont = opt.font;
    QFont parentFont = opt.font;
    parentFont.setPointSizeF(parentFont.pointSizeF() * 0.85);

    QColor parentColor = opt.palette.color(QPalette::Text);
    parentColor.setAlpha(140); // dimmed secondary line

    const QRect textRect = opt.rect.adjusted(4, 2, -4, -2);
    const int nameHeight = QFontMetrics(nameFont).height();

    painter->setFont(nameFont);
    painter->setPen(opt.palette.color(
        (opt.state & QStyle::State_Selected) ? QPalette::HighlightedText : QPalette::Text));
    painter->drawText(QRect(textRect.left(), textRect.top(), textRect.width(), nameHeight),
                       Qt::AlignLeft | Qt::AlignVCenter, folderName);

    painter->setFont(parentFont);
    painter->setPen(parentColor);
    painter->drawText(QRect(textRect.left(), textRect.top() + nameHeight,
                             textRect.width(), textRect.height() - nameHeight),
                       Qt::AlignLeft | Qt::AlignTop, parentPath);

    painter->restore();
}

QSize FolderItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariant parentData = index.data(MailFolderModel::ParentPathRole);
    if (!parentData.isValid() || parentData.toString().isEmpty())
        return QStyledItemDelegate::sizeHint(option, index);

    QFont nameFont = option.font;
    QFont parentFont = option.font;
    parentFont.setPointSizeF(parentFont.pointSizeF() * 0.85);

    const int height = QFontMetrics(nameFont).height() + QFontMetrics(parentFont).height() + 6;
    return QSize(option.rect.width(), height);
}
