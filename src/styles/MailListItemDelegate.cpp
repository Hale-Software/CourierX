#include <QPainter>
#include <QStyle>
#include <QDateTime>
#include <QRegularExpression>

#include "MailListItemDelegate.h"
#include <libcourierx/models/email-list-model.h>


namespace {
constexpr int kVMargin = 8, kHMargin = 12, kLineSpacing = 2, kDotSize = 8;
}

MailListItemDelegate::MailListItemDelegate(QObject *parent) : QStyledItemDelegate(parent) {}

void MailListItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const bool selected = option.state & QStyle::State_Selected;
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

    QFont senderFont = option.font, subjectFont = option.font, snippetFont = option.font;
    senderFont.setBold(!seen);
    subjectFont.setBold(!seen);
    snippetFont.setPointSizeF(option.font.pointSizeF() - 1);

    const QFontMetrics senderFm(senderFont), subjectFm(subjectFont), snippetFm(snippetFont);
    const QString dateText = date.isValid() ? date.toString(QStringLiteral("MMM d")) : QString();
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

    painter->restore();
}

QSize MailListItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QFontMetrics fm(option.font);
    const int h = kVMargin * 2 + fm.height() * 2 + (fm.height() - 1) + kLineSpacing * 2;
    return QSize(option.rect.width(), h);
}

QString MailListItemDelegate::extractDisplayName(const QString &fromHeader)
{
    static const QRegularExpression re(QStringLiteral("^\\s*\"?([^\"<]*?)\"?\\s*<[^>]+>\\s*$"));
    const auto m = re.match(fromHeader);
    if (m.hasMatch() && !m.captured(1).trimmed().isEmpty())
        return m.captured(1).trimmed();

    return fromHeader.trimmed();
}
