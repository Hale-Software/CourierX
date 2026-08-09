#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QSplitter>
#include <QListView>
#include <QTextBrowser>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QTabWidget>


MainWindow::MainWindow(DatabaseManager *dbManager, ImapClient *imapClient, QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), m_databaseManager(dbManager), m_imapClient(imapClient)
{
    ui->setupUi(this);

    connect(m_databaseManager, &DatabaseManager::databaseUpdated, this, &MainWindow::refreshEmailList);

    ui->messageListView->setModel(&m_mailModel);
    ui->messageListView->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(ui->messageListView, &QAbstractItemView::activated, this, &MainWindow::onMessageSelected);
    connect(ui->messageListView, &QAbstractItemView::clicked, this, &MainWindow::onMessageSelected);

    connect(ui->actionAdd_Account, &QAction::triggered, this, &MainWindow::onAddAccount);
    connect(ui->actionQuit, &QAction::triggered, this, &MainWindow::close);

    connect(m_imapClient, &ImapClient::connected, this, &MainWindow::onImapConnected);
    connect(m_imapClient, &ImapClient::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    connect(m_imapClient, &ImapClient::loginFailed, this, &MainWindow::onLoginFailed);
    connect(m_imapClient, &ImapClient::messageListReady, this, &MainWindow::onMessageListReady);
    connect(m_imapClient, &ImapClient::messageBodyReady, this, &MainWindow::onMessageBodyReady);
    connect(m_imapClient, &ImapClient::errorOccurred, this, &MainWindow::onImapError);

    connect(&m_calDavClient, &CalDavClient::eventsReady, this, &MainWindow::onCalendarEventsReady);
    connect(&m_calDavClient, &CalDavClient::errorOccurred, this, &MainWindow::onCalendarError);
    connect(&m_cardDavClient, &CardDavClient::contactsReady, this, &MainWindow::onContactsReady);
    connect(&m_cardDavClient, &CardDavClient::errorOccurred, this, &MainWindow::onContactsError);

    ui->statusbar->showMessage(tr("Not connected. Use File > Add Account to sign in."));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::refreshEmailList() {

}

void MainWindow::onAddAccount()
{
    LoginDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_account = dialog.account();
    if (!m_account.isValid()) {
        QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
        return;
    }

    setWindowTitle(QStringLiteral("%1 - %2").arg(tr("CourierX"), m_account.emailAddress));
    ui->statusbar->showMessage(tr("Connecting to %1...").arg(m_account.imapHost));
    m_imapClient->connectAndLogin(m_account);
}

void MainWindow::onImapConnected()
{
    ui->statusbar->showMessage(tr("Connected, logging in..."));
}

void MainWindow::onLoginSucceeded()
{
    ui->statusbar->showMessage(tr("Signed in as %1").arg(m_account.emailAddress), 5000);
    m_imapClient->fetchMessageList(QStringLiteral("INBOX"), 50);
    startOptionalSync();
}

void MainWindow::onLoginFailed(const QString &reason)
{
    QMessageBox::warning(this, tr("Sign-in failed"), reason);
    ui->statusbar->showMessage(tr("Sign-in failed."));
}

void MainWindow::onMessageListReady(const QVector<EmailMessage> &messages)
{
    m_mailModel.setMessages(messages);
    ui->statusbar->showMessage(tr("Loaded %1 messages").arg(messages.size()), 5000);
}

void MainWindow::onMessageSelected(const QModelIndex &index)
{
    const EmailMessage *msg = m_mailModel.messageAt(index.row());
    if (!msg)
        return;

    if (msg->bodyLoaded) {
        //ui->previewPane->setPlainText(msg->bodyPlain);
        ui->previewPane->setHtml(msg->bodyPlain);
    } else {
        ui->previewPane->setPlainText(tr("Loading message..."));
        m_imapClient->fetchMessageBody(msg->uid);
    }
}

void MainWindow::onMessageBodyReady(quint32 uid, const QString &body)
{
    m_mailModel.updateMessageBody(uid, body);
    const EmailMessage *msg = m_mailModel.messageByUid(uid);
    if (msg)
        ui->previewPane->setHtml(body.isEmpty() ? tr("(empty message body)") : body);
}

void MainWindow::onImapError(const QString &message)
{
    ui->statusbar->showMessage(tr("IMAP error: %1").arg(message), 8000);
}

void MainWindow::onCalendarEventsReady(const QVector<CalendarEvent> &events)
{
    m_calendarModel.setEvents(events);
    ui->statusbar->showMessage(tr("Loaded %1 calendar events").arg(events.size()), 5000);
}

void MainWindow::onCalendarError(const QString &message)
{
    ui->statusbar->showMessage(tr("Calendar sync error: %1").arg(message), 8000);
}

void MainWindow::onContactsReady(const QVector<ContactCard> &contacts)
{
    m_contactModel.setContacts(contacts);
    ui->statusbar->showMessage(tr("Loaded %1 contacts").arg(contacts.size()), 5000);
}

void MainWindow::onContactsError(const QString &message)
{
    ui->statusbar->showMessage(tr("Contacts sync error: %1").arg(message), 8000);
}

void MainWindow::startOptionalSync()
{
    if (m_account.syncCalendar) {
        ui->statusbar->showMessage(tr("Syncing calendar..."), 3000);
        m_calDavClient.fetchUpcomingEvents(m_account);
    } else {
        m_calendarModel.setEvents({});
    }

    if (m_account.syncContacts) {
        ui->statusbar->showMessage(tr("Syncing contacts..."), 3000);
        m_cardDavClient.fetchContacts(m_account);
    } else {
        m_contactModel.setContacts({});
    }
}
