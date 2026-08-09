#pragma once

#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>

#include <libcourierx/models/desktop-notification.h>


class QIcon;
class QDebug;

class SystemTrayWidget : public QSystemTrayIcon
{
    Q_OBJECT
public:
    explicit SystemTrayWidget(QWidget *parent = nullptr);

    void setVisibility(bool visible);

signals:
    void clicked();
    void hiding(bool hiding);
    void openApplicationRequested();

public slots:
    void showNotification(const DesktopNotification &notification);
    void hasUnreadMailChanged(bool hasUnreadMail);

private slots:
    void systemTray_Clicked(ActivationReason reason);
    void showNetworkWarnings_Changed(bool checked);
    void showNetworkConnectivityChanges_Changed(bool checked);
    void showNewMailDesktopAlert_Changed(bool checked);
    void hideWhenMinimized_Changed(bool checked);
    void openApplication_Clicked();

private:
    void createContextMenu();

    QSystemTrayIcon *m_systemTrayIcon = nullptr;
    QMenu *m_contextMenu = nullptr;
    QAction *m_showNetworkWarningsAction = nullptr;
    QAction *m_showNetworkConnectivityChangesAction = nullptr;
    QAction *m_showNewMailDesktopAlertAction = nullptr;
    QAction *m_hideWhenMinimizedAction = nullptr;
    QAction *m_openApplicationAction = nullptr;

    bool m_isVisible = false;
    bool m_hasUnreadMail = false;
    bool m_showNetworkWarnings = true;
    bool m_showNetworkConnectivityChanges = false;
    bool m_showNewMailDesktopAlert = true;
    bool m_hideWhenMinimized = false;

};
