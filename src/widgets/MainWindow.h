#pragma once

#include <QMainWindow>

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
#include <libcourierx/io/database-manager.h>
#include <libcourierx/io/account-manager.h>

#include "LoginDialog.h"
#include "SystemTrayWidget.h"


class QListView;
class QTextBrowser;
class QPushButton;
class QLabel;
class QStatusBar;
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
public:
    explicit MainWindow(DatabaseManager *dbManager, ImapClient *imapClient, QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void quitApplication();

public slots:
    void refreshEmailList();
    void systemTrayClicked();
    void systemTrayOpenApplicationRequested();
    void systemTrayQuitApplicationRequested();

private slots:
    void onAddAccount();
    void onImapConnected();
    void onLoginSucceeded();
    void onLoginFailed(const QString &reason);
    void onMessageListReady(const QVector<EmailMessage> &messages);
    void onMessageSelected(const QModelIndex &index);
    void onMessageBodyReady(quint32 uid, const QString &body);
    void onImapError(const QString &message);
    void onCalendarEventsReady(const QVector<CalendarEvent> &events);
    void onCalendarError(const QString &message);
    void onContactsReady(const QVector<ContactCard> &contacts);
    void onContactsError(const QString &message);
    void actionMessageRendererPlainText_Clicked();
    void actionMessageRendererHtml_Clicked();

    void onSavedAccountLoaded(const Account &account);
    void onNoSavedAccount();
    void onSilentRefreshSucceeded(const QString &newAccessToken, int expiresInSeconds);
    void onSilentRefreshFailed(const QString &reason);
    void onAccountSaveFailed(const QString &reason);

private:
    void startOptionalSync();
    void renderSelectedMessage();
    void startAutoLogin();

    Ui::MainWindow *ui;
    SystemTrayWidget *m_systemTrayWidget = nullptr;
    ImapClient *m_imapClient = nullptr;
    SmtpClient *m_smtpClient = nullptr;
    CalDavClient *m_calDavClient = nullptr;
    CardDavClient *m_cardDavClient = nullptr;
    GoogleOAuthClient *m_googleOAuthClient = nullptr;
    MailListModel *m_mailModel = nullptr;
    CalendarEventModel *m_calendarModel = nullptr;
    ContactModel *m_contactModel = nullptr;
    Account m_account;
    DatabaseManager *m_databaseManager = nullptr;
    AccountManager *m_accountManager = nullptr;
    const EmailMessage *m_selectedMessage = nullptr;

    bool m_plainTextRenderer = true;

};
