#include <QIcon>
#include <QDebug>

#include "SystemTrayWidget.h"


SystemTrayWidget::SystemTrayWidget(QWidget *parent)
    : QSystemTrayIcon(parent)
{
    m_systemTrayIcon = new QSystemTrayIcon(this);
    m_systemTrayIcon->setIcon(QIcon(":/icons/courierx.png"));

    createContextMenu();
}

void SystemTrayWidget::setVisibility(bool visible)
{
    m_isVisible = visible;

    if (m_isVisible) {
        m_systemTrayIcon->show();
    } else {
        m_systemTrayIcon->hide();
    }
}

void SystemTrayWidget::showNotification(const DesktopNotification &notification) {}

void SystemTrayWidget::hasUnreadMailChanged(bool hasUnreadMail) {}

void SystemTrayWidget::systemTray_Clicked(ActivationReason reason) {}

void SystemTrayWidget::showNetworkWarnings_Changed(bool checked) {}

void SystemTrayWidget::showNetworkConnectivityChanges_Changed(bool checked) {}

void SystemTrayWidget::showNewMailDesktopAlert_Changed(bool checked) {}

void SystemTrayWidget::hideWhenMinimized_Changed(bool checked) {}

void SystemTrayWidget::openApplication_Clicked() {}

void SystemTrayWidget::createContextMenu()
{

}
