#pragma once

#include <QMainWindow>
#include <QCloseEvent>
#include <QPointer>
#include <QVector>

#include <libcourierx/logger.h>
#include <libcourierx/models/account.h>
#include <libcourierx/clients/imap-client.h>
#include <libcourierx/clients/smtp-client.h>
#include <libcourierx/clients/cal-dav-client.h>
#include <libcourierx/clients/card-dav-client.h>
#include <libcourierx/clients/google-oauth-client.h>
#include <libcourierx/models/calendar-event-model.h>
#include <libcourierx/models/contact-model.h>
#include <libcourierx/io/database-manager.h>
#include <libcourierx/io/account-manager.h>

#include "TitleBar.h"
#include "EmailView.h"
#include "CalendarView.h"
#include "ContactView.h"
#include "SettingsView.h"
#include "AddAccountDialog.h"
#include "MainToolBar.h"
#include "MainSideBar.h"
#include "StatusBar.h"
#include "LogViewerDialog.h"
#include "SystemTrayWidget.h"
#include "SettingsDialog.h"


QT_BEGIN_NAMESPACE

namespace Ui {
    class MainWindow;
}

QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

    friend class AddAccountDialog;
    friend class LogViewerDialog;
    friend class SettingsDialog;

public:
    explicit MainWindow(DatabaseManager *dbManager, ImapClient *imapClient, bool runInSystemTray = false, QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void readyToShow();
    void loginRequired();
    void quitApplication();

protected:
    void closeEvent(QCloseEvent *event) override;

public slots:
    void quitRequested();
    void accountAdded(const Account &account);
    void systemTrayClicked();
    void systemTrayOpenApplicationRequested();
    void logViewerRequested();

private slots:
    void onViewIndex_Changed(int index) const;
    void onMailPageRequested();
    void onCalendarPageRequested();
    void onContactsPageRequested();
    void onSettingsPageRequested();
    void showLogViewer();
    void onImapConnected();
    void onLoginSucceeded();
    void tempPrivateSlot();
    void onLoginFailed(const QString &reason);
    void onImapError(const QString &message);
    void onCalendarEventsReady(const QVector<CalendarEvent> &events);
    void onCalendarError(const QString &message);
    void onContactsReady(const QVector<ContactCard> &contacts);
    void onContactsError(const QString &message);

    void onSavedAccountLoaded(const Account &account);
    void onNoSavedAccount();
    void onSilentRefreshSucceeded(const QString &newAccessToken, int expiresInSeconds);
    void onSilentRefreshFailed(const QString &reason);
    void onAccountSaveFailed(const QString &reason);
    void onNewMailArrived(int count);
    void onFolderListReady(const QStringList &folders, const QString &delimiter);
    void onMessageListReady(const QVector<EmailMessage> &messages, int accountId, const QString &folder);
    void onNotificationClicked();

private:
    void initTitleBar();
    void initSideBar();
    void initToolBar();
    void initMainViews();
    void initStatusBar();
    void initImapClient();
    void startOptionalSync();
    void startAutoLogin();

    bool m_runInBackground;

    Ui::MainWindow *ui;
    TitleBar *m_titleBar = nullptr;
    SystemTrayWidget *m_systemTrayWidget = nullptr;
    MainToolBar *m_mainToolBar = nullptr;
    MainSideBar *m_mainSideBar = nullptr;
    StatusBar *m_statusBar = nullptr;
    EmailView *m_emailView = nullptr;
    CalendarView *m_calendarView = nullptr;
    ContactView *m_contactView = nullptr;
    SettingsView *m_settingsView = nullptr;

    ImapClient *m_imapClient = nullptr;
    SmtpClient *m_smtpClient = nullptr;
    CalDavClient *m_calDavClient = nullptr;
    CardDavClient *m_cardDavClient = nullptr;
    GoogleOAuthClient *m_googleOAuthClient = nullptr;
    CalendarEventModel *m_calendarModel = nullptr;
    ContactModel *m_contactModel = nullptr;
    DatabaseManager *m_databaseManager = nullptr;
    AccountManager *m_accountManager = nullptr;

    QPointer<AddAccountDialog> m_addAccountDialog;
    QPointer<LogViewerDialog> m_logViewerDialog;
    QPointer<SettingsDialog> m_settingsDialog;

    bool m_isQuitting = false;
    int m_emailViewIndex = 0;
    int m_calendarViewIndex = 0;
    int m_contactViewIndex = 0;
    int m_settingsViewIndex = 0;

};
