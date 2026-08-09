#pragma once

#include <QMainWindow>

#include "LoginDialog.h"
#include "Account.h"
#include "ImapClient.h"
#include "SmtpClient.h"
#include "CalDavClient.h"
#include "CardDavClient.h"
#include "MailListModel.h"
#include "CalendarEventModel.h"
#include "ContactModel.h"
#include "DatabaseManager.h"

class QListView;
class QTextBrowser;
class QLabel;
class QStatusBar;
class QTabWidget;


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

public slots:
    void refreshEmailList();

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

private:
    Ui::MainWindow *ui;

    ImapClient *m_imapClient;
    SmtpClient m_smtpClient;
    CalDavClient m_calDavClient;
    CardDavClient m_cardDavClient;
    MailListModel m_mailModel;
    CalendarEventModel m_calendarModel;
    ContactModel m_contactModel;
    Account m_account;
    DatabaseManager *m_databaseManager;

    void startOptionalSync();

};
