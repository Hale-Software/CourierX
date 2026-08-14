#include <QPainter>
#include <QStyle>
#include <QDateTime>
#include <QEvent>
#include <QMouseEvent>
#include <QRegularExpression>

#include "MailListItemDelegate.h"
#include <libcourierx/models/email-list-model.h>


namespace {
constexpr int kVMargin = 8, kHMargin = 12, kLineSpacing = 2, kDotSize = 8;
constexpr int kHeaderHeight = 28;
constexpr int kActionIconSize = 16;
constexpr int kActionIconSpacing = 6;
}

MailListItemDelegate::MailListItemDelegate(QObject *parent) : QStyledItemDelegate(parent) {}

void MailListItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (index.data(EmailListModel::EmailRoles::IsHeaderRole).toBool()) {
        paintHeader(painter, option, index);
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = (index == m_hoveredIndex);
    const bool seen = index.data(EmailListModel::EmailRoles::IsReadRole).toBool();
    const QString sender = extractDisplayName(index.data(EmailListModel::EmailRoles::SenderRole).toString());
    const QString subject = index.data(EmailListModel::EmailRoles::SubjectRole).toString();
    const QString snippet = index.data(EmailListModel::EmailRoles::SnippetRole).toString();
    const QDateTime date = index.data(EmailListModel::EmailRoles::DateRole).toDateTime();

    painter->fillRect(option.rect, selected ? option.palette.highlight()
                       : (index.row() % 2 == 0 ? option.palette.base() : option.palette.alternateBase()));

    const QColor primary = selected ? option.palette.highlightedText().color() : option.palette.text().color();
    QColor secondary = primary;
    secondary.setAlphaF(seen ? 0.55 : 0.75);

    QRect textRect = option.rect.adjusted(kHMargin, kVMargin, -kHMargin, -kVMargin);

    if (!seen) {
        const int dotY = option.rect.top() + option.rect.height() / 2 - kDotSize / 2;
        painter->setPen(Qt::NoPen);
        painter->setBrush(option.palette.highlight());
        painter->drawEllipse(QRect(option.rect.left() + 2, dotY, kDotSize, kDotSize));
    }
    textRect.setLeft(textRect.left() + kDotSize + 6);

    if (hovered)
        textRect.setRight(textRect.right() - (kActionIconSize * 2 + kActionIconSpacing + kHMargin));

    QFont senderFont = option.font, subjectFont = option.font, snippetFont = option.font;
    senderFont.setBold(!seen);
    subjectFont.setBold(!seen);
    snippetFont.setPointSizeF(option.font.pointSizeF() - 1);

    const QFontMetrics senderFm(senderFont), subjectFm(subjectFont), snippetFm(snippetFont);

    QString dateText;
    if (date.isValid()) {
        if (date.date() == QDate::currentDate()) {
            dateText = date.toString(QStringLiteral("h:mm AP"));
        } else {
            dateText = date.toString(QStringLiteral("ddd h:mm AP"));
        }
    }

    const int dateWidth = senderFm.horizontalAdvance(dateText);

    QRect senderRect = textRect;
    senderRect.setHeight(senderFm.height());
    senderRect.setRight(textRect.right() - dateWidth - 8);
    painter->setFont(senderFont);
    painter->setPen(primary);
    painter->drawText(senderRect, Qt::AlignLeft | Qt::AlignVCenter,
                       senderFm.elidedText(sender.isEmpty() ? tr("(unknown sender)") : sender,
                                            Qt::ElideRight, senderRect.width()));

    QRect dateRect = textRect;
    dateRect.setHeight(senderFm.height());
    dateRect.setLeft(textRect.right() - dateWidth);
    painter->setPen(secondary);
    painter->drawText(dateRect, Qt::AlignRight | Qt::AlignVCenter, dateText);

    QRect subjectRect = textRect;
    subjectRect.setTop(senderRect.bottom() + kLineSpacing);
    subjectRect.setHeight(subjectFm.height());
    painter->setFont(subjectFont);
    painter->setPen(primary);
    painter->drawText(subjectRect, Qt::AlignLeft | Qt::AlignVCenter,
                       subjectFm.elidedText(subject.isEmpty() ? tr("(no subject)") : subject,
                                             Qt::ElideRight, subjectRect.width()));

    QRect snippetRect = textRect;
    snippetRect.setTop(subjectRect.bottom() + kLineSpacing);
    snippetRect.setHeight(snippetFm.height());
    painter->setFont(snippetFont);
    painter->setPen(secondary);
    painter->drawText(snippetRect, Qt::AlignLeft | Qt::AlignVCenter,
                       snippetFm.elidedText(snippet, Qt::ElideRight, snippetRect.width()));

    // NEW: paint flag/delete icons on hover, on top of everything else.
    if (hovered) {
        const QRect flagRect = flagIconRect(option);
        const QRect delRect = deleteIconRect(option);
        QIcon(QStringLiteral(":/icons/flag-white.png")).paint(painter, flagRect);
        QIcon(QStringLiteral(":/icons/garbage-white.png")).paint(painter, delRect);
    }

    painter->restore();
}

QSize MailListItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (index.data(EmailListModel::EmailRoles::IsHeaderRole).toBool())
        return QSize(option.rect.width(), kHeaderHeight);

    const QFontMetrics fm(option.font);
    const int h = kVMargin * 2 + fm.height() * 2 + (fm.height() - 1) + kLineSpacing * 2;
    return QSize(option.rect.width(), h);
}

bool MailListItemDelegate::editorEvent(QEvent *event, QAbstractItemModel *model,
                                        const QStyleOptionViewItem &option, const QModelIndex &index)
{
    if (index.data(EmailListModel::EmailRoles::IsHeaderRole).toBool())
        return false;

    if (event->type() == QEvent::MouseButtonRelease && index == m_hoveredIndex) {
        const auto *mouseEvent = static_cast<QMouseEvent *>(event);
        const quint32 uid = static_cast<quint32>(index.data(EmailListModel::EmailRoles::UidRole).toUInt());
        if (uid == 0)
            return false;

        if (flagIconRect(option).contains(mouseEvent->pos())) {
            emit flagRequested(uid);
            return true;
        }
        if (deleteIconRect(option).contains(mouseEvent->pos())) {
            emit deleteRequested(uid);
            return true;
        }
    }

    return QStyledItemDelegate::editorEvent(event, model, option, index);
}

QModelIndex MailListItemDelegate::hoveredIndex()
{
    return m_hoveredIndex;
}

void MailListItemDelegate::setHoveredIndex(const QModelIndex &index)
{
    if (m_hoveredIndex == index)
        return;
    m_hoveredIndex = index;
    // Caller (the view) is expected to trigger a repaint of both the old
    // and new hovered rows; see MainWindow's mouseMoveEvent handling below.
}

QString MailListItemDelegate::extractDisplayName(const QString &fromHeader)
{
    static const QRegularExpression re(QStringLiteral("^\\s*\"?([^\"<]*?)\"?\\s*<[^>]+>\\s*$"));
    const auto m = re.match(fromHeader);
    if (m.hasMatch() && !m.captured(1).trimmed().isEmpty())
        return m.captured(1).trimmed();

    return fromHeader.trimmed();
}

void MailListItemDelegate::paintHeader(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    painter->save();
    painter->fillRect(option.rect, option.palette.window());

    QFont headerFont = option.font;
    headerFont.setBold(true);
    headerFont.setPointSizeF(option.font.pointSizeF() - 0.5);
    painter->setFont(headerFont);

    QColor textColor = option.palette.text().color();
    textColor.setAlphaF(0.8);
    painter->setPen(textColor);

    const QRect textRect = option.rect.adjusted(kHMargin, 0, -kHMargin, 0);
    painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                       index.data(Qt::DisplayRole).toString());

    painter->restore();
}

QRect MailListItemDelegate::flagIconRect(const QStyleOptionViewItem &option) const
{
    const QRect del = deleteIconRect(option);
    return del.adjusted(-(kActionIconSize + kActionIconSpacing), 0,
                         -(kActionIconSize + kActionIconSpacing), 0);
}

QRect MailListItemDelegate::deleteIconRect(const QStyleOptionViewItem &option) const
{
    const int y = option.rect.top() + (option.rect.height() - kActionIconSize) / 2;
    const int x = option.rect.right() - kHMargin - kActionIconSize;
    return QRect(x, y, kActionIconSize, kActionIconSize);
}
