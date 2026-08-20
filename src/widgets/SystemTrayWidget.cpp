#include <QIcon>
#include <QDebug>

#include "SystemTrayWidget.h"


SystemTrayWidget::SystemTrayWidget(QWidget *parent)
    : QSystemTrayIcon(parent)
{
    m_systemTrayIcon = new QSystemTrayIcon(this);
    m_systemTrayIcon->setIcon(QIcon(":/icons/icon-no-background-white.png"));
    m_systemTrayIcon->setToolTip(tr("CourierX"));

    // Was previously never connected, so a plain click on the tray icon
    // did nothing -- systemTray_Clicked() existed but nothing ever called
    // it, so clicked() never fired.
    connect(m_systemTrayIcon, &QSystemTrayIcon::activated, this, &SystemTrayWidget::systemTray_Clicked);
    connect(m_systemTrayIcon, &QSystemTrayIcon::messageClicked, this, &SystemTrayWidget::systemTrayMessage_Clicked);

    createContextMenu();
}

void SystemTrayWidget::setVisibility(const bool visible)
{
    m_isVisible = visible;

    if (m_isVisible) {
        m_systemTrayIcon->show();
    } else {
        m_systemTrayIcon->hide();
    }
}

bool SystemTrayWidget::getHideWhenMinimized() const
{
    return m_hideWhenMinimized;
}

void SystemTrayWidget::showNotification(const DesktopNotification &notification) const
{
    switch (notification.type)
    {
        case NewMail:
            if (m_showNewMailDesktopAlert) {
                m_systemTrayIcon->showMessage(notification.title, notification.message, Information, notification.timeout);
            }
            break;
        case NetworkWarning:
            if (m_showNetworkWarnings) {
                m_systemTrayIcon->showMessage(notification.title, notification.message, Warning, notification.timeout);
            }
            break;
        case NetworkConnectivityChange:
            if (m_showNetworkConnectivityChanges) {
                m_systemTrayIcon->showMessage(notification.title, notification.message, Information, notification.timeout);
            }
            break;
        default:
            break;
    }
}

void SystemTrayWidget::hasUnreadMailChanged(const bool hasUnreadMail) const
{
    if (hasUnreadMail) {
        m_systemTrayIcon->setIcon(QIcon(":/icons/system-tray-unread-white.png"));
    } else {
        m_systemTrayIcon->setIcon(QIcon(":/icons/icon-no-background-white.png"));
    }
}

void SystemTrayWidget::systemTray_Clicked(const ActivationReason reason)
{
    if (reason == Trigger) {
        emit clicked();
    }
}

void SystemTrayWidget::systemTrayMessage_Clicked()
{
    emit notificationClicked();
}

void SystemTrayWidget::showNetworkWarnings_Changed(const bool checked)
{
    m_showNetworkWarnings = checked;
}

void SystemTrayWidget::showNetworkConnectivityChanges_Changed(const bool checked)
{
    m_showNetworkConnectivityChanges = checked;
}

void SystemTrayWidget::showNewMailDesktopAlert_Changed(const bool checked)
{
    m_showNewMailDesktopAlert = checked;
}

void SystemTrayWidget::hideWhenMinimized_Changed(const bool checked)
{
    m_hideWhenMinimized = checked;
}

void SystemTrayWidget::openApplication_Clicked()
{
    emit openApplicationRequested();
}

void SystemTrayWidget::quitApplication_Clicked()
{
    emit quitApplicationRequested();
}

void SystemTrayWidget::createContextMenu()
{
    m_contextMenu = new QMenu();
    m_showNetworkWarningsAction = new QAction(tr("Show Network Warnings"), m_contextMenu);
    connect(m_showNetworkWarningsAction, &QAction::toggled, this, &SystemTrayWidget::showNetworkWarnings_Changed);
    m_showNetworkWarningsAction->setCheckable(true);
    m_showNetworkWarningsAction->setChecked(m_showNetworkWarnings);
    m_contextMenu->addAction(m_showNetworkWarningsAction);

    m_showNetworkConnectivityChangesAction = new QAction(tr("Show Network Connectivity Changes"), m_contextMenu);
    connect(m_showNetworkConnectivityChangesAction, &QAction::toggled, this, &SystemTrayWidget::showNetworkConnectivityChanges_Changed);
    m_showNetworkConnectivityChangesAction->setCheckable(true);
    m_showNetworkConnectivityChangesAction->setChecked(m_showNetworkConnectivityChanges);
    m_contextMenu->addAction(m_showNetworkConnectivityChangesAction);

    m_contextMenu->addSeparator();

    m_showNewMailDesktopAlertAction = new QAction(tr("Show New Mail Desktop Alert"), m_contextMenu);
    connect(m_showNewMailDesktopAlertAction, &QAction::toggled, this, &SystemTrayWidget::showNewMailDesktopAlert_Changed);
    m_showNewMailDesktopAlertAction->setCheckable(true);
    m_showNewMailDesktopAlertAction->setChecked(m_showNewMailDesktopAlert);
    m_contextMenu->addAction(m_showNewMailDesktopAlertAction);

    m_contextMenu->addSeparator();

    m_hideWhenMinimizedAction = new QAction(tr("Hide When Minimized"), m_contextMenu);
    connect(m_hideWhenMinimizedAction, &QAction::toggled, this, &SystemTrayWidget::hideWhenMinimized_Changed);
    m_hideWhenMinimizedAction->setCheckable(true);
    m_hideWhenMinimizedAction->setChecked(m_hideWhenMinimized);
    m_contextMenu->addAction(m_hideWhenMinimizedAction);

    m_openApplicationAction = new QAction(tr("Open Application"), m_contextMenu);
    connect(m_openApplicationAction, &QAction::triggered, this, &SystemTrayWidget::openApplication_Clicked);
    m_contextMenu->addAction(m_openApplicationAction);

    m_contextMenu->addSeparator();

    m_quitApplicationAction = new QAction(tr("Quit Application"), m_contextMenu);
    connect(m_quitApplicationAction, &QAction::triggered, this, &SystemTrayWidget::quitApplication_Clicked);
    m_contextMenu->addAction(m_quitApplicationAction);

    m_systemTrayIcon->setContextMenu(m_contextMenu);
}
