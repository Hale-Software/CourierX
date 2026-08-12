#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPainter>

#include "RibbonGroup.h"


RibbonGroup::RibbonGroup(const QString &groupTitle, const bool showTitle, QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(6, 2, 10, showTitle ? 2 : 4);
    outer->setSpacing(2);

    auto *buttonArea = new QWidget(this);
    m_buttonRow = new QHBoxLayout(buttonArea);
    m_buttonRow->setContentsMargins(0, 0, 0, 0);
    m_buttonRow->setSpacing(2);
    outer->addWidget(buttonArea, 1);

    if (showTitle) {
        m_titleLabel = new QLabel(groupTitle, this);
        m_titleLabel->setAlignment(Qt::AlignCenter);
        QFont f = m_titleLabel->font();
        f.setPointSizeF(f.pointSizeF() + 1.5);
        m_titleLabel->setFont(f);
        outer->addWidget(m_titleLabel);
    }
}

RibbonButton *RibbonGroup::addButton(const QIcon &icon, const QString &text, const bool showText, const RibbonButton::Size size)
{
    auto *button = new RibbonButton(icon, text, showText, size, this);
    m_buttonRow->addWidget(button);
    return button;
}

void RibbonGroup::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);
    QPainter painter(this);
    //painter.setPen(QPen(QColor(0, 0, 0, 40), 1));
    painter.setPen(QPen(QColor("#FFFFFF"), 1));
    painter.drawLine(width() - 1, 4, width() - 1, height() - 4);
}
