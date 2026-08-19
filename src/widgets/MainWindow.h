#pragma once

#include <QMainWindow>
#include <QEvent>
#include <QCloseEvent>
#include <QListWidgetItem>
#include <QPointer>
#include <QPropertyAnimation>

#include <libcourierx/logger.h>
#include <libcourierx/models/account.h>
#include <libcourierx/clients/imap-client.h>
#include <libcourierx/clients/smtp-client.h>
#include <libcourierx/clients/cal-dav-client.h>
#include <libcourierx/clients/card-dav-client.h>
#include <libcourierx/clients/google-oauth-client.h>
#include <libcourierx/models/mail-list-model.h>
#include <libcourierx/models/calendar-event-model.h>
#include <libcourierx/models/contact-model.h>
#include <libcourierx/models/email-list-model.h>
#include <libcourierx/models/mime-part.h>
#include <libcourierx/io/database-manager.h>
#include <libcourierx/io/account-manager.h>

#include "TitleBar.h"
#include "MessageView.h"
#include "MailListItemDelegate.h"
#include "MailFolderModel.h"
#include "AddAccountDialog.h"
#include "MainToolBar.h"
#include "MainSideBar.h"
#include "StatusBar.h"
#include "LoginDialog.h"
#include "LogViewerDialog.h"
#include "SystemTrayWidget.h"
#include "SettingsDialog.h"
#include "ImapTreeBuilder.h"
//#include "FolderItemDelegate.h"


class QListView;
class QTextBrowser;
class QPushButton;
class QLabel;
class QTabWidget;
class QStackedWidget;
class QTreeView;
class QIcon;
class QDebug;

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
    void refreshEmailList();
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
    void onAddAccount();
    void onImapConnected();
    void onLoginSucceeded();
    void tempPrivateSlot();
    void onLoginFailed(const QString &reason);
    void onMessageSelected(const QModelIndex &index);
    void onMessageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments);
    void onImapError(const QString &message);
    void onCalendarEventsReady(const QVector<CalendarEvent> &events);
    void onCalendarError(const QString &message);
    void onContactsReady(const QVector<ContactCard> &contacts);
    void onContactsError(const QString &message);
    void onEmailFolderPaneToggleClicked();

    void onSavedAccountLoaded(const Account &account);
    void onNoSavedAccount();
    void onSilentRefreshSucceeded(const QString &newAccessToken, int expiresInSeconds);
    void onSilentRefreshFailed(const QString &reason);
    void onAccountSaveFailed(const QString &reason);
    void onNewMailArrived(int count);
    void onFolderListReady(const QStringList &folders, const QString &delimiter);
    void onFolderTreeClicked(const QModelIndex &index);
    void onMessageListReady(const QVector<EmailMessage> &messages, int accountId, const QString &folder);

private:
    void initTitleBar();
    void initSideBar();
    void initToolBar();
    void initStatusBar();
    void initImapClient();
    void startOptionalSync();
    void renderSelectedMessage();
    void startAutoLogin();

    bool m_runInBackground;

    Ui::MainWindow *ui;
    TitleBar *m_titleBar = nullptr;
    SystemTrayWidget *m_systemTrayWidget = nullptr;
    MainToolBar *m_mainToolBar = nullptr;
    MainSideBar *m_mainSideBar = nullptr;
    StatusBar *m_statusBar = nullptr;
    MailFolderModel *m_mailFolderModel = nullptr;
    ImapClient *m_imapClient = nullptr;
    SmtpClient *m_smtpClient = nullptr;
    CalDavClient *m_calDavClient = nullptr;
    CardDavClient *m_cardDavClient = nullptr;
    GoogleOAuthClient *m_googleOAuthClient = nullptr;
    MailListModel *m_mailModel = nullptr;
    CalendarEventModel *m_calendarModel = nullptr;
    ContactModel *m_contactModel = nullptr;
    MessageView *m_messageView = nullptr;
    Account m_account;
    DatabaseManager *m_databaseManager = nullptr;
    AccountManager *m_accountManager = nullptr;
    EmailListModel *m_emailListModel = nullptr;
    QPropertyAnimation *m_emailFolderPaneAnimation = nullptr;
    const EmailMessage *m_selectedMessage = nullptr;
    ImapTreeBuilder *m_imapTreeBuilder = nullptr;

    QPointer<AddAccountDialog> m_addAccountDialog;
    QPointer<LogViewerDialog> m_logViewerDialog;
    QPointer<SettingsDialog> m_settingsDialog;

    bool m_isQuitting = false;
    bool m_plainTextRenderer = true;
    quint32 m_selectedUid = 0;
    struct CachedBody { QString plain; QString html; QList<MimePart> attachments; };
    QMap<quint32, CachedBody> m_bodyCache;
    QList<MimePart> m_currentAttachments;
    int m_messageViewIndex = 0;
    bool m_emailFolderPaneCollapsed = false;
    int m_emailFolderPaneExpandedWidth = 200;
    QString m_currentFolder = QStringLiteral("INBOX");

};
