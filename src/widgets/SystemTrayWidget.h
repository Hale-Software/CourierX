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
    bool getHideWhenMinimized() const;

    signals:
        void clicked();
    void openApplicationRequested();
    void quitApplicationRequested();
    void notificationClicked();

public slots:
    void showNotification(const DesktopNotification &notification) const;
    void hasUnreadMailChanged(bool hasUnreadMail) const;

private slots:
    void systemTray_Clicked(ActivationReason reason);
    void systemTrayMessage_Clicked();
    void showNetworkWarnings_Changed(bool checked);
    void showNetworkConnectivityChanges_Changed(bool checked);
    void showNewMailDesktopAlert_Changed(bool checked);
    void hideWhenMinimized_Changed(bool checked);
    void openApplication_Clicked();
    void quitApplication_Clicked();

private:
    void createContextMenu();

    QSystemTrayIcon *m_systemTrayIcon = nullptr;
    QMenu *m_contextMenu = nullptr;
    QAction *m_showNetworkWarningsAction = nullptr;
    QAction *m_showNetworkConnectivityChangesAction = nullptr;
    QAction *m_showNewMailDesktopAlertAction = nullptr;
    QAction *m_hideWhenMinimizedAction = nullptr;
    QAction *m_openApplicationAction = nullptr;
    QAction *m_quitApplicationAction = nullptr;

    bool m_isVisible = false;
    bool m_hasUnreadMail = false;
    bool m_showNetworkWarnings = true;
    bool m_showNetworkConnectivityChanges = false;
    bool m_showNewMailDesktopAlert = true;
    bool m_hideWhenMinimized = false;

};
