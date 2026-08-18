#include <QMenu>

#include "RibbonButton.h"


RibbonButton::RibbonButton(const QIcon &icon, const QString &text, const bool showText, const Size size, QWidget *parent)
    : QToolButton(parent)
{
    setIcon(icon);
    if (showText)
        setText(text);
    setAutoRaise(true);
    setCursor(Qt::PointingHandCursor);

    if (size == Size::Large) {
        setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        setIconSize(QSize(28, 28));
        setFixedSize(60, 60);
    } else {
        setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        setIconSize(QSize(18, 18));
        setFixedHeight(36);
    }
}

void RibbonButton::setDropdownMenu(QMenu *menu, const bool splitButton)
{
    menu->setParent(this);
    setMenu(menu);
    setPopupMode(splitButton ? QToolButton::MenuButtonPopup : QToolButton::InstantPopup);

    if (splitButton && toolButtonStyle() == Qt::ToolButtonTextUnderIcon)
        setFixedSize(68, 60);
}

void RibbonButton::setDetailedToolTip(const QString &title, const QString &description, const QString &shortcut)
{
    QString html = QStringLiteral("<div style='white-space:pre; padding:2px;'>"
                                  "<b>%1</b>").arg(title.toHtmlEscaped());

    if (!shortcut.isEmpty())
        html += QStringLiteral("&nbsp;&nbsp;<span style='color:#666666;'>%1</span>")
                                .arg(shortcut.toHtmlEscaped());

    if (!description.isEmpty())
        html += QStringLiteral("<br><span style='color:#666666;'>%1</span>")
                               .arg(description.toHtmlEscaped());

    html += QStringLiteral("</div>");
    setToolTip(html);
}
