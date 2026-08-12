#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QSplitter>
#include <QListView>
#include <QTextBrowser>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QMenuBar>
#include <QToolBar>
#include <QMessageBox>
#include <QTabWidget>
#include <QStackedWidget>
#include <QTreeView>
#include <QIcon>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QDebug>

#include <qglobal.h>

#include "libcourierx/logger.h"
#include "styles/MailListItemDelegate.h"


static Logger* globalRedirector = nullptr;

MainWindow::MainWindow(DatabaseManager *dbManager, ImapClient *imapClient, bool runInSystemTray, QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow),
      m_imapClient(imapClient),
      m_smtpClient(new SmtpClient),
      m_calDavClient(new CalDavClient),
      m_cardDavClient(new CardDavClient),
      m_googleOAuthClient(new GoogleOAuthClient(this)),
      m_mailModel(new MailListModel),
      m_calendarModel(new CalendarEventModel),
      m_contactModel(new ContactModel),
      m_databaseManager(dbManager),
      m_accountManager(new AccountManager(dbManager, this)),
      m_emailListModel(new EmailListModel(dbManager, this)),
      m_runInBackground(runInSystemTray)
{
    ui->setupUi(this);
    ui->attachmentsListWidget->setVisible(false);

    qInstallMessageHandler(Logger::messageHandler);
    globalRedirector = Logger::instance();

    m_statusBar = new StatusBar(this);
    ui->verticalLayout_10->addWidget(m_statusBar);

    connect(m_databaseManager, &DatabaseManager::databaseUpdated, this, &MainWindow::refreshEmailList);

    ui->emailListView->setModel(m_emailListModel);
    ui->emailListView->setItemDelegate(new MailListItemDelegate(this));
    ui->emailListView->setAlternatingRowColors(false);
    ui->emailListView->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(ui->emailListView, &QAbstractItemView::activated, this, &MainWindow::onMessageSelected);
    connect(ui->emailListView, &QAbstractItemView::clicked, this, &MainWindow::onMessageSelected);

    connect(ui->settingsSideButton, &QPushButton::clicked, this, &MainWindow::showLogViewer);
    connect(ui->messageRendererPlainTextButton, &QPushButton::clicked, this, &MainWindow::actionMessageRendererPlainText_Clicked);
    connect(ui->messageRendererWebViewButton, &QPushButton::clicked, this, &MainWindow::actionMessageRendererHtml_Clicked);

    connect(ui->attachmentsListWidget, &QListWidget::itemDoubleClicked, this, &MainWindow::onAttachmentActivated);

    if (m_plainTextRenderer)
    {
        ui->messageRendererPlainTextButton->setIcon(QIcon(":/icons/test-cyan.png"));
    } else {
        ui->messageRendererWebViewButton->setIcon(QIcon(":/icons/test-checked-cyan.png"));
    }

    connect(m_imapClient, &ImapClient::connected, this, &MainWindow::onImapConnected);
    connect(m_imapClient, &ImapClient::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    connect(m_imapClient, &ImapClient::loginFailed, this, &MainWindow::onLoginFailed);
    connect(m_imapClient, &ImapClient::messageBodyReady, this, &MainWindow::onMessageBodyReady);
    connect(m_imapClient, &ImapClient::errorOccurred, this, &MainWindow::onImapError);
    connect(m_imapClient, &ImapClient::newMailArrived, this, &MainWindow::onNewMailArrived);

    connect(m_calDavClient, &CalDavClient::eventsReady, this, &MainWindow::onCalendarEventsReady);
    connect(m_calDavClient, &CalDavClient::errorOccurred, this, &MainWindow::onCalendarError);
    connect(m_cardDavClient, &CardDavClient::contactsReady, this, &MainWindow::onContactsReady);
    connect(m_cardDavClient, &CardDavClient::errorOccurred, this, &MainWindow::onContactsError);

    connect(m_accountManager, &AccountManager::accountLoaded, this, &MainWindow::onSavedAccountLoaded);
    connect(m_accountManager, &AccountManager::noSavedAccountFound, this, &MainWindow::onNoSavedAccount);
    connect(m_accountManager, &AccountManager::accountSaveFailed, this, &MainWindow::onAccountSaveFailed);
    connect(m_googleOAuthClient, &GoogleOAuthClient::tokenRefreshed, this, &MainWindow::onSilentRefreshSucceeded);
    connect(m_googleOAuthClient, &GoogleOAuthClient::tokenRefreshFailed, this, &MainWindow::onSilentRefreshFailed);

    m_systemTrayWidget = new SystemTrayWidget(this);
    connect(m_systemTrayWidget, &SystemTrayWidget::clicked, this, &MainWindow::systemTrayClicked);
    connect(m_systemTrayWidget, &SystemTrayWidget::openApplicationRequested, this, &MainWindow::systemTrayOpenApplicationRequested);
    connect(m_systemTrayWidget, &SystemTrayWidget::quitApplicationRequested, this, &MainWindow::systemTrayQuitApplicationRequested);
    m_systemTrayWidget->setVisibility(true);

    m_statusBar->showMessage(tr("Checking for a saved account..."));
    startAutoLogin();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_runInBackground) {
        event->ignore();
        this->hide();
    } else {
        emit quitApplication();
    }
}

void MainWindow::refreshEmailList()
{

}

void MainWindow::systemTrayClicked()
{

}

void MainWindow::systemTrayOpenApplicationRequested()
{
    if (this->isMinimized()) {
        this->showNormal();
        this->activateWindow();
        this->raise();
    } else if (this->isHidden()) {
        this->show();
        this->activateWindow();
        this->raise();
    }
}

void MainWindow::systemTrayQuitApplicationRequested()
{
    emit quitApplication();
}

void MainWindow::showLogViewer()
{
    if (m_logViewerDialog)
        m_logViewerDialog->close();

    m_logViewerDialog = new LogViewerDialog(this);
    m_logViewerDialog->setAttribute(Qt::WA_DeleteOnClose);
    m_logViewerDialog->show();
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
    m_statusBar->showMessage(tr("Connecting to %1...").arg(m_account.imapHost));
    m_imapClient->connectAndLogin(m_account);
}

void MainWindow::onImapConnected()
{
    m_statusBar->showMessage(tr("Connected, logging in..."));
}

void MainWindow::onLoginSucceeded()
{
    qCDebug(logCore) << QString("Signed in as %1").arg(m_account.emailAddress);
    m_accountManager->saveAccount(m_account);

    //m_emailListModel->loadFolder(m_account.id, QStringLiteral("INBOX"));
    //m_imapClient->fetchNewMail(m_account.id, QStringLiteral("INBOX"));
    //m_imapClient->enterIdleState(m_account.id, QStringLiteral("INBOX"));
    m_imapClient->fetchMessageList(QStringLiteral("INBOX"), 50);
    startOptionalSync();

    if (!m_runInBackground)
        this->showMaximized();
    emit readyToShow();
}

void MainWindow::onLoginFailed(const QString &reason)
{
    QMessageBox::warning(this, tr("Sign-in failed"), reason);
    m_statusBar->showMessage(tr("Sign-in failed."));
    onNoSavedAccount();
}

void MainWindow::onMessageSelected(const QModelIndex &index)
{
    const quint32 uid = m_emailListModel->uidAt(index.row());
    if (uid == 0)
        return;

    m_selectedUid = uid;
    renderSelectedMessage();
}

void MainWindow::onMessageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments)
{
    m_bodyCache.insert(uid, { plainTextBody, htmlBody, attachments });
    if (uid == m_selectedUid) {
        displayBody(plainTextBody, htmlBody);
        displayAttachments(attachments);
    }
}

void MainWindow::onImapError(const QString &message)
{
    m_statusBar->showMessage(tr("IMAP error: %1").arg(message));
}

void MainWindow::onCalendarEventsReady(const QVector<CalendarEvent> &events)
{
    m_calendarModel->setEvents(events);
    m_statusBar->showMessage(tr("Loaded %1 calendar events").arg(events.size()));
}

void MainWindow::onCalendarError(const QString &message)
{
    m_statusBar->showMessage(tr("Calendar sync error: %1").arg(message));
}

void MainWindow::onContactsReady(const QVector<ContactCard> &contacts)
{
    m_contactModel->setContacts(contacts);
    m_statusBar->showMessage(tr("Loaded %1 contacts").arg(contacts.size()));
}

void MainWindow::onContactsError(const QString &message)
{
    m_statusBar->showMessage(tr("Contacts sync error: %1").arg(message));
}

void MainWindow::actionMessageRendererPlainText_Clicked()
{
    if (!m_plainTextRenderer)
    {
        ui->messageRendererPlainTextButton->setIcon(QIcon(":/icons/test-cyan.png"));
        ui->messageRendererWebViewButton->setIcon(QIcon(":/icons/test-checked-white.png"));
        m_plainTextRenderer = true;
        renderSelectedMessage();
    }
}

void MainWindow::actionMessageRendererHtml_Clicked()
{
    if (m_plainTextRenderer) {
        ui->messageRendererPlainTextButton->setIcon(QIcon(":/icons/test-white.png"));
        ui->messageRendererWebViewButton->setIcon(QIcon(":/icons/test-cyan.png"));
        m_plainTextRenderer = false;
        renderSelectedMessage();
    }
}

void MainWindow::onSavedAccountLoaded(const Account &account)
{
    m_account = account;
    setWindowTitle(QStringLiteral("%1 - %2").arg(tr("CourierX"), m_account.emailAddress));

    if (m_account.provider == MailProvider::Gmail) {
        // Access tokens are short-lived (~1 hour); assume it's stale by
        // the next launch and refresh before ever touching IMAP.
        m_statusBar->showMessage(tr("Refreshing sign-in for %1...").arg(m_account.emailAddress));
        m_googleOAuthClient->refreshAccessToken(m_account.oauthRefreshToken);
    } else {
        // iCloud app-specific passwords don't expire -- connect directly.
        m_statusBar->showMessage(tr("Signing in as %1...").arg(m_account.emailAddress));
        m_imapClient->connectAndLogin(m_account);
    }
}

void MainWindow::onNoSavedAccount()
{
    emit loginRequired();

    LoginDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        emit quitApplication();
        return;
    }

    m_account = dialog.account();
    if (!m_account.isValid()) {
        QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
        onNoSavedAccount();
        return;
    }

    setWindowTitle(QStringLiteral("%1 - %2").arg(tr("CourierX"), m_account.emailAddress));
    m_statusBar->showMessage(tr("Connecting to %1...").arg(m_account.imapHost));
    m_imapClient->connectAndLogin(m_account);
}

void MainWindow::onSilentRefreshSucceeded(const QString &newAccessToken, int expiresInSeconds)
{
    Q_UNUSED(expiresInSeconds);

    m_account.oauthAccessToken = newAccessToken;
    m_imapClient->connectAndLogin(m_account);
}

void MainWindow::onSilentRefreshFailed(const QString &reason)
{
    // The refresh token itself is invalid/revoked -- silently retrying
    // won't help, so drop the saved account and ask for a fresh sign-in
    // rather than repeating this failure on every future launch.
    m_statusBar->showMessage(tr("Saved sign-in expired (%1). Please sign in again.").arg(reason));
    m_accountManager->clearSavedAccount();
    onNoSavedAccount();
}

void MainWindow::onAccountSaveFailed(const QString &reason)
{
    // Non-fatal: the current session is still fully functional, it just
    // won't be remembered for next time.
    m_statusBar->showMessage(tr("Could not save account for next time: %1").arg(reason));
}

void MainWindow::onNewMailArrived(int count)
{
    if (count <= 0)
        return;

    // No manual re-fetch needed: fetchNewMail() already inserted the rows,
    // DatabaseManager::databaseUpdated fired, and EmailListModel::refresh()
    // picked it up on its own.
    m_statusBar->showMessage(tr("%n new message(s) arrived", "", count));
    m_systemTrayWidget->hasUnreadMailChanged(true);

    DesktopNotification note;
    note.type = NewMail;
    note.title = tr("New Mail");
    note.message = tr("%n new message(s) for %1", "", count).arg(m_account.emailAddress);
    m_systemTrayWidget->showNotification(note);
}

void MainWindow::startOptionalSync()
{
    if (m_account.syncCalendar) {
        m_statusBar->showMessage(tr("Syncing calendar..."));
        m_calDavClient->fetchUpcomingEvents(m_account);
    } else {
        m_calendarModel->setEvents({});
    }

    if (m_account.syncContacts) {
        m_statusBar->showMessage(tr("Syncing contacts..."));
        m_cardDavClient->fetchContacts(m_account);
    } else {
        m_contactModel->setContacts({});
    }
}

void MainWindow::renderSelectedMessage()
{
    if (m_selectedUid == 0)
        return;

    const auto it = m_bodyCache.constFind(m_selectedUid);
    if (it != m_bodyCache.constEnd()) {
        displayBody(it->plain, it->html);
        displayAttachments(it->attachments);
        return;
    }

    ui->attachmentsListWidget->setVisible(false);
    qCDebug(logCore) << "Loading message body for UID " << m_selectedUid;
    m_imapClient->fetchMessageBody(m_selectedUid);
}

void MainWindow::displayBody(const QString &plainBody, const QString &htmlBody)
{
    // Fall back to the plain-text page if HTML rendering is selected but
    // this particular message has no HTML part, rather than showing a
    // blank pane.
    if (m_plainTextRenderer || htmlBody.isEmpty()) {
        if (ui->emailStackedWidget->currentIndex() != 1)
            ui->emailStackedWidget->setCurrentIndex(1);
        ui->textBrowser->setPlainText(plainBody.isEmpty() ? tr("(empty message body)") : plainBody);
    } else {
        if (ui->emailStackedWidget->currentIndex() != 2)
            ui->emailStackedWidget->setCurrentIndex(2);
        ui->htmlBrowser->setHtml(htmlBody);
    }
}

void MainWindow::displayAttachments(const QList<MimePart> &attachments)
{
    m_currentAttachments = attachments;
    ui->attachmentsListWidget->clear();

    if (attachments.isEmpty()) {
        ui->attachmentsListWidget->setVisible(false);
        return;
    }

    for (int i = 0; i < attachments.size(); ++i) {
        const MimePart &part = attachments.at(i);
        QString name = part.filename();
        if (name.isEmpty())
            name = tr("attachment-%1").arg(i + 1);

        const double kb = part.body.size() / 1024.0;
        auto *item = new QListWidgetItem(tr("%1 (%2 KB)").arg(name).arg(kb, 0, 'f', 1));
        item->setData(Qt::UserRole, i);   // index into m_currentAttachments
        item->setToolTip(tr("Double-click to save"));
        ui->attachmentsListWidget->addItem(item);
    }

    ui->attachmentsListWidget->setVisible(true);
}

void MainWindow::onAttachmentActivated(QListWidgetItem *item)
{
    if (!item)
        return;

    const int index = item->data(Qt::UserRole).toInt();
    if (index < 0 || index >= m_currentAttachments.size())
        return;

    const MimePart &part = m_currentAttachments.at(index);
    QString suggestedName = part.filename();
    if (suggestedName.isEmpty())
        suggestedName = tr("attachment-%1").arg(index + 1);

    const QString path = QFileDialog::getSaveFileName(this, tr("Save Attachment"), suggestedName);
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, tr("Save Failed"), tr("Could not write to %1").arg(path));
        return;
    }
    file.write(part.body);
    file.close();

    m_statusBar->showMessage(tr("Saved %1").arg(QFileInfo(path).fileName()));
}

void MainWindow::startAutoLogin()
{
    m_accountManager->loadSavedAccount();
}
