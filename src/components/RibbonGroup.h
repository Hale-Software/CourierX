#pragma once

#include <QWidget>

#include "RibbonButton.h"


class QLabel;
class QHBoxLayout;

/**
 *  @class RibbonGroup
 *  @brief One labelled cluster of buttons within a ribbon tab
 *
 *  Paints its own thin separator on the right edge so groups read as
 *  distinct clusters without needing a QToolBar-per-group workaround.
 */
class RibbonGroup : public QWidget
{
    Q_OBJECT
public:
    /**
     *
     * @param groupTitle The text to display below the group.
     * @param showTitle Toggle if text is displayed below the group.
     * @param parent
     */
    explicit RibbonGroup(const QString &groupTitle, bool showTitle = true, QWidget *parent = nullptr);

    /**
     * @brief Adds a button to the group's row.
     *
     * @param icon Button icon.
     * @param text Button text.
     * @param size Button size.
     * @return Pointer to created button so caller can connect its clicked() signal.
     */
    RibbonButton *addButton(const QIcon &icon, const QString &text, bool showText = true, RibbonButton::Size size = RibbonButton::Size::Large);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QHBoxLayout *m_buttonRow;
    QLabel *m_titleLabel;

};
