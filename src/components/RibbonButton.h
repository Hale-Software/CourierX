#pragma once

#include <QToolButton>


class QMenu;

/** @class RibbonButton
 *  @brief Custom QToolButton class for ribbon
 *
 */
class RibbonButton : public QToolButton
{
    Q_OBJECT
public:
    enum class Size { Large, Small };

    explicit RibbonButton(const QIcon &icon, const QString &text, bool showText = true,
                           Size size = Size::Large, QWidget *parent = nullptr);

    /**
     *
     * @param menu The menu to attach to the button.
     * @param splitButton True keeps the icon clickable as the default action. False makes the whole button open the menu
     */
    void setDropdownMenu(QMenu *menu, bool splitButton = true);

    /**
     * @brief Builds a detailed tooltip with title, description and shortcut.
     *
     * @param title Bold text to display.
     * @param description A description line to display below title in muted text.
     * @param shortcut An optional shortcut hint (e.g. "Ctrl+R")
     */
    void setDetailedToolTip(const QString &title, const QString &description, const QString &shortcut = QString());

};
