#include <QSplitter>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QMessageBox>
#include <QStackedWidget>
#include <QFileDialog>
#include <QDebug>

#include "MainWindow.h"
#include "ui_MainWindow.h"


MainWindow::MainWindow(DatabaseManager *dbManager, ImapClient *imapClient, const bool runInSystemTray, QWidget *parent)
    : QMainWindow(parent),
      m_runInBackground(runInSystemTray),
      ui(new Ui::MainWindow),
      m_imapClient(imapClient),
      m_smtpClient(new SmtpClient(this)),
      m_calDavClient(new CalDavClient(this)),
      m_cardDavClient(new CardDavClient(this)),
      m_googleOAuthClient(new GoogleOAuthClient(this)),
      m_calendarModel(new CalendarEventModel(this)),
      m_contactModel(new ContactModel(this)),
      m_databaseManager(dbManager),
      m_accountManager(new AccountManager(dbManager, this))
{
    ui->setupUi(this);

    qCDebug(logCore) << "Starting main window...";

    //initTitleBar();
    initSideBar();
    initToolBar();
    initStatusBar();
    initMainViews();
    initImapClient();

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
    connect(m_systemTrayWidget, &SystemTrayWidget::quitApplicationRequested, this, &MainWindow::quitRequested);
    connect(m_systemTrayWidget, &SystemTrayWidget::notificationClicked, this, &MainWindow::onNotificationClicked);
    m_systemTrayWidget->setVisibility(true);

    connect(ui->mainStackedWidget, &QStackedWidget::currentChanged, this, &MainWindow::onViewIndex_Changed);

    qCDebug(logCore) << "Checking for a saved account...";
    startAutoLogin();
}

MainWindow::~MainWindow()
{
    delete m_imapClient;
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_runInBackground) {
        qCDebug(logCore) << "Closing in background mode";
        event->ignore();
        this->hide();
    } else {
        qCDebug(logCore) << "Closing Application";
        emit quitApplication();
    }
}

void MainWindow::quitRequested()
{
    if (m_isQuitting)
        return;

    m_isQuitting = true;
    qCDebug(logCore) << "Quit requested; closing application...";
    emit quitApplication();
}

void MainWindow::accountAdded(const Account &account)
{
    if (!account.isValid()) {
        qCWarning(logCore) << "Invalid account";
        QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
        onNoSavedAccount();
    } else {
        qCDebug(logCore) << "Added account: " << account.emailAddress << " (" << account.imapHost << ")";
        m_emailView->setAccount(account);
        m_imapClient->connectAndLogin(m_emailView->account());
    }
}

void MainWindow::systemTrayClicked() {}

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

void MainWindow::onNotificationClicked()
{
    // Bring the window to the front the same way the tray's "Open
    // Application" action does, then jump straight to the message that
    // triggered the notification.
    systemTrayOpenApplicationRequested();
    onMailPageRequested();
    m_emailView->selectMostRecentMessage();
}

void MainWindow::logViewerRequested()
{
    showLogViewer();
}

void MainWindow::onViewIndex_Changed(const int index) const
{
    switch (index) {
        case 0:
            m_mainSideBar->setMailButtonSelected();
            break;
        case 1:
            m_mainSideBar->setCalendarButtonSelected();
            break;
        case 2:
            m_mainSideBar->setContactsButtonSelected();
            break;
        case 3:
            m_mainSideBar->setSettingsButtonSelected();
            break;
        default:
            break;
    }
}

void MainWindow::onMailPageRequested()
{
    if (ui->mainStackedWidget->currentIndex() != m_emailViewIndex) {
        ui->mainStackedWidget->setCurrentIndex(m_emailViewIndex);
        return;
    }
}

void MainWindow::onCalendarPageRequested()
{
    if (ui->mainStackedWidget->currentIndex() != m_calendarViewIndex) {
        ui->mainStackedWidget->setCurrentIndex(m_calendarViewIndex);
        return;
    }
}

void MainWindow::onContactsPageRequested()
{
    if (ui->mainStackedWidget->currentIndex() != 2) {
        ui->mainStackedWidget->setCurrentIndex(2);
        return;
    }
}

void MainWindow::onSettingsPageRequested()
{
    m_accountManager->clearSavedAccount();
    if (ui->mainStackedWidget->currentIndex() != 3) {
        ui->mainStackedWidget->setCurrentIndex(3);
        return;
    }
}

void MainWindow::showLogViewer()
{
    if (m_logViewerDialog)
        m_logViewerDialog->close();

    m_logViewerDialog = new LogViewerDialog(this);
    m_logViewerDialog->setAttribute(Qt::WA_DeleteOnClose);
    m_logViewerDialog->show();
}

void MainWindow::onImapConnected()
{
    qCDebug(logCore) << "Connected to IMAP server";
}

void MainWindow::onLoginSucceeded()
{
    Account account = m_emailView->account();
    qCDebug(logCore) << QString("Signed in as %1").arg(account.emailAddress);
    m_accountManager->saveAccount(account);

    if (account.id <= 0) {
        account.id = m_databaseManager->findAccountId(account.emailAddress);
        m_emailView->setAccount(account); // keep EmailView's copy in sync -- everything
                                           // downstream (fetchNewMail, IDLE, etc.) reads
                                           // the id back out of m_emailView->account()
    }

    m_emailView->loadFolder();
    m_imapClient->fetchFolderList(account.id);

    if (!m_runInBackground)
        this->showMaximized();
    emit readyToShow();
}

void MainWindow::tempPrivateSlot()
{
    if (!m_runInBackground)
        this->showMaximized();
    emit readyToShow();
}

void MainWindow::onLoginFailed(const QString &reason)
{
    qCWarning(logCore) << QString("Sign-in failed: %1").arg(reason);
    QMessageBox::warning(this, tr("Sign-in failed"), reason);
    m_statusBar->showMessage(tr("Sign-in failed."));
    onNoSavedAccount();
}

void MainWindow::onImapError(const QString &message)
{
    qCCritical(logCore) << "IMAP error: " << message;
    m_statusBar->showMessage(tr("IMAP error: %1").arg(message));
}

void MainWindow::onCalendarEventsReady(const QVector<CalendarEvent> &events)
{
    qCDebug(logCore) << "Loaded " << events.size() << " calendar events";
    m_calendarModel->setEvents(events);
}

void MainWindow::onCalendarError(const QString &message)
{
    qCCritical(logCore) << "Calendar sync error: " << message;
}

void MainWindow::onContactsReady(const QVector<ContactCard> &contacts)
{
    qCDebug(logCore) << "Loaded " << contacts.size() << " contacts";
    m_contactModel->setContacts(contacts);
}

void MainWindow::onContactsError(const QString &message)
{
    qCCritical(logCore) << "Contacts sync error: " << message;
}

void MainWindow::onSavedAccountLoaded(const Account &account)
{
    qCDebug(logCore) << "Loaded saved account: " << account.emailAddress << " (" << account.imapHost << ")";
    m_emailView->setAccount(account);
    m_emailView->loadFolder();

    if (m_emailView->account().provider == MailProvider::Gmail) {
        qCDebug(logCore) << "Saved account is Gmail; Refreshing OAuth token...";
        m_googleOAuthClient->refreshAccessToken(m_emailView->account().oauthRefreshToken);
    } else {
        qCDebug(logCore) << "Saved account is iCloud; No need to refresh token";
        m_imapClient->connectAndLogin(m_emailView->account());
    }
}

void MainWindow::onNoSavedAccount()
{
    qCDebug(logCore) << "No saved account found";
    this->showMaximized();
    emit loginRequired();

    if (m_addAccountDialog)
        m_addAccountDialog->close();

    m_addAccountDialog = new AddAccountDialog(this);
    m_addAccountDialog->setAttribute(Qt::WA_DeleteOnClose);
    m_addAccountDialog->show();

    connect(m_addAccountDialog, &AddAccountDialog::accountAdded, this, [this](const Account &account) {
        if (!account.isValid()) {
            qCWarning(logCore) << "Invalid account";
            QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
            onNoSavedAccount();
        } else {
            qCDebug(logCore) << "Added account: " << account.emailAddress << " (" << account.imapHost << ")";
            m_emailView->setAccount(account);
            m_imapClient->connectAndLogin(m_emailView->account());
        }
    });

    connect(m_addAccountDialog, &AddAccountDialog::windowClosing, this, [this]() {
        if (!m_emailView->account().isValid()) {
            qCWarning(logCore) << "User cancelled sign-in";
            emit quitApplication();
        }
    });
}

void MainWindow::onSilentRefreshSucceeded(const QString &newAccessToken, int expiresInSeconds)
{
    qCDebug(logCore) << "Silent refresh succeeded";
    Q_UNUSED(expiresInSeconds);

    m_emailView->account().oauthAccessToken = newAccessToken;
    m_imapClient->connectAndLogin(m_emailView->account());
}

void MainWindow::onSilentRefreshFailed(const QString &reason)
{
    qCWarning(logCore) << "Silent refresh failed: " << reason;
    m_accountManager->clearSavedAccount();
    onNoSavedAccount();
}

void MainWindow::onAccountSaveFailed(const QString &reason)
{
    qCWarning(logCore) << "Could not save account: " << reason;
}

void MainWindow::onNewMailArrived(int count)
{
    if (count <= 0)
        return;

    qCDebug(logCore) << "New mail arrived: " << count;

    m_systemTrayWidget->hasUnreadMailChanged(true);

    DesktopNotification note;
    note.type = NewMail;
    note.title = tr("New Mail");
    note.message = tr("%n new message(s) for %1", "", count).arg(m_emailView->account().emailAddress);
    m_systemTrayWidget->showNotification(note);
}

void MainWindow::onFolderListReady(const QStringList &folders, const QString &delimiter)
{
    Q_UNUSED(folders)
    Q_UNUSED(delimiter)

    // Next step of the sync chain: check the current folder for mail that
    // arrived since we were last connected. EmailView has its own slot on
    // this same signal to populate the folder tree -- this one just keeps
    // the sync sequence moving.
    m_imapClient->fetchNewMail(m_emailView->account().id, m_emailView->currentFolder());
}

void MainWindow::onMessageListReady(const QVector<EmailMessage> &messages, int accountId, const QString &folder)
{
    Q_UNUSED(messages)

    // Only resume IDLE if this response is still for the folder actually
    // showing -- a slow response for a folder the user has since clicked
    // away from shouldn't pin IDLE back onto it. EmailView has its own
    // slot on this same signal to render the list.
    if (accountId == m_emailView->account().id && folder == m_emailView->currentFolder())
        m_imapClient->enterIdleState(accountId, folder);
}

void MainWindow::initTitleBar()
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinMaxButtonsHint);
    m_titleBar = new TitleBar(this);
    ui->verticalLayout_3->insertWidget(0, m_titleBar);

    connect(m_titleBar, &TitleBar::refreshRequested, this, [this]() {

    });

    connect(m_titleBar, &TitleBar::undoRequested, this, [this]() {

    });

    connect(m_titleBar, &TitleBar::redoRequested, this, [this]() {

    });

    connect(m_titleBar, &TitleBar::searchRequested, this, [this]() {

    });

    connect(m_titleBar, &TitleBar::searchCleared, this, [this]() {

    });

    connect(m_titleBar, &TitleBar::showAlertDialog, this, [this]() {

    });

    connect(m_titleBar, &TitleBar::showSettingsDialog, this, [this]() {
        if (m_settingsDialog)
            m_settingsDialog->close();

        m_settingsDialog = new SettingsDialog(this);
        m_settingsDialog->setAttribute(Qt::WA_DeleteOnClose, true);
        m_settingsDialog->show();
    });

    connect(m_titleBar, &TitleBar::minimizeRequested, this, [this]() {
        showMinimized();
    });
    connect(m_titleBar, &TitleBar::maximizeRequested, this, [this]() {
        if (isMaximized()) {
            showNormal();
            m_titleBar->setWindowMaximized(false);
        } else {
            showMaximized();
            m_titleBar->setWindowMaximized(true);
        }
    });
    connect(m_titleBar, &TitleBar::closeRequested, this, [this]() {
        close();
    });
}

void MainWindow::initSideBar()
{
    m_mainSideBar = new MainSideBar(this);
    ui->horizontalLayout->insertWidget(0, m_mainSideBar);
    ui->horizontalLayout->setStretch(1, 1);

    connect(m_mainSideBar, &MainSideBar::mailViewRequested, this, &MainWindow::onMailPageRequested);
    connect(m_mainSideBar, &MainSideBar::calendarViewRequested, this, &MainWindow::onCalendarPageRequested);
    connect(m_mainSideBar, &MainSideBar::contactsViewRequested, this, &MainWindow::onContactsPageRequested);
    connect(m_mainSideBar, &MainSideBar::settingsViewRequested, this, &MainWindow::onSettingsPageRequested);
}

void MainWindow::initToolBar()
{
    m_mainToolBar = new MainToolBar(this);
    ui->verticalLayout_2->insertWidget(0, m_mainToolBar);
    ui->verticalLayout_2->setStretch(1, 1);

    connect(m_mainToolBar, &MainToolBar::newEmailRequested, this, [this]() {
        // TODO: open compose window once it exists
    });
    connect(m_mainToolBar, &MainToolBar::replyRequested, this, [this]() {
        //if (m_selectedUid == 0) return;
        // TODO: open compose pre-filled from m_bodyCache[m_selectedUid]
    });
    connect(m_mainToolBar, &MainToolBar::deleteRequested, this, [this]() {
        // TODO: IMAP STORE +FLAGS \Deleted, then EXPUNGE or move to Trash
    });

    connect(m_mainToolBar, &MainToolBar::fetchNewMailInFolderRequested, this, [this]() {
        m_imapClient->fetchNewMail(m_emailView->account().id, m_emailView->currentFolder());
    });

    connect(m_mainToolBar, &MainToolBar::fetchFolderListRequested, this, [this]() {
        m_imapClient->fetchFolderList(m_emailView->account().id);
    });

    connect(m_mainToolBar, &MainToolBar::enterIdleModeRequested, this, [this]() {
        m_imapClient->enterIdleState(m_emailView->account().id, m_emailView->currentFolder());
    });

    connect(m_mainToolBar, &MainToolBar::exitIdleModeRequested, this, [this]() {
        m_imapClient->exitIdleState();
    });

    connect(m_mainToolBar, &MainToolBar::syncCalendarRequested, this, [this]() {
        qCDebug(logCore) << "Starting optional sync...";
        if (m_emailView->account().syncCalendar) {
            qCDebug(logCore) << "Syncing calendar...";
            m_calDavClient->fetchUpcomingEvents(m_emailView->account());
        } else {
            m_calendarModel->setEvents({});
        }
    });

    connect(m_mainToolBar, &MainToolBar::syncContactsRequested, this, [this]() {
        if (m_emailView->account().syncContacts) {
            qCDebug(logCore) << "Syncing contacts...";
            m_cardDavClient->fetchContacts(m_emailView->account());
        } else {
            m_contactModel->setContacts({});
        }
    });

    connect(m_mainToolBar, &MainToolBar::syncTasksRequested, this, [this]() {

    });
}

void MainWindow::initStatusBar()
{
    m_statusBar = new StatusBar(this);
    ui->verticalLayout_10->addWidget(m_statusBar);

    connect(m_statusBar, &StatusBar::logViewerRequested, this, &MainWindow::logViewerRequested);
}

void MainWindow::initMainViews()
{
    m_emailView = new EmailView(m_databaseManager, this);

    connect(m_databaseManager, &DatabaseManager::databaseUpdated, m_emailView, &EmailView::refreshEmailList);

    m_emailViewIndex = ui->mainStackedWidget->addWidget(m_emailView);
    ui->mainStackedWidget->setCurrentIndex(m_emailViewIndex);

    m_calendarView = new CalendarView(this);
    m_calendarViewIndex = ui->mainStackedWidget->addWidget(m_calendarView);
    ui->mainStackedWidget->setCurrentIndex(m_calendarViewIndex);
}

void MainWindow::initImapClient()
{
    //connect(m_imapClient, &ImapClient::downloadProgress, this, [this](qint64 received, qint64 total) {
    //if (total <= 0)
    //    return;
    //const int percent = static_cast<int>((received * 100) / total);
    //m_statusBar->setSendingReceivingProgress(percent);
    //});

    connect(m_imapClient, &ImapClient::connected, this, &MainWindow::onImapConnected);
    connect(m_imapClient, &ImapClient::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    connect(m_imapClient, &ImapClient::loginFailed, this, &MainWindow::onLoginFailed);
    connect(m_imapClient, &ImapClient::messageBodyReady, m_emailView, &EmailView::onMessageBodyReady);
    connect(m_imapClient, &ImapClient::errorOccurred, this, &MainWindow::onImapError);
    connect(m_imapClient, &ImapClient::newMailArrived, this, &MainWindow::onNewMailArrived);
    connect(m_imapClient, &ImapClient::folderListReady, m_emailView, &EmailView::onFolderListReady);
    connect(m_imapClient, &ImapClient::folderListReady, this, &MainWindow::onFolderListReady);
    connect(m_imapClient, &ImapClient::stateChanged, m_statusBar, &StatusBar::setConnectionStatus);
    connect(m_imapClient, &ImapClient::messageListReady, m_emailView, &EmailView::onMessageListReady);
    connect(m_imapClient, &ImapClient::messageListReady, this, &MainWindow::onMessageListReady);
    connect(m_emailView, &EmailView::fetchMessageList, m_imapClient, &ImapClient::fetchMessageList);
    connect(m_emailView, &EmailView::fetchMessageBody, m_imapClient, &ImapClient::fetchMessageBody);
    //connect(m_imapClient, &ImapClient::fetchProgress, m_statusBar, &StatusBar::setProgress);
    connect(m_imapClient, &ImapClient::newMailFetchFinished, this, [this]() {
        // Last step of the startup/sync chain: sit in IDLE on the current
        // folder so the server can push new-mail notifications instead of
        // us having to poll.
        m_imapClient->enterIdleState(m_emailView->account().id, m_emailView->currentFolder());
    });
    connect(m_imapClient, &ImapClient::flagUpdateFinished, this, [this](quint32 uid, bool ok) {
        if (!ok) {
            qCWarning(logCore) << "Failed to update flag on server for UID " << uid;
            // TODO: revert the optimistic DB write, or just leave it and
            // let the next fetchNewMail() reconcile — depends how strict
            // you want local/server consistency to be.
        }
    });
    connect(m_imapClient, &ImapClient::messageDeleted, this, [this](quint32 uid, bool ok) {
        if (!ok) {
            qCWarning(logCore) << "Failed to delete UID " << uid << " on server";
            return;
        }

        //m_databaseManager->deleteEmail(m_account.id, m_currentFolder, static_cast<int>(uid));

        //if (uid == m_selectedUid) {
            //m_selectedUid = 0;
            //m_bodyCache.remove(uid);
            //ui->emailStackedWidget->setCurrentIndex(0); // back to emailEmptyViewPage
        //}
    });
}

void MainWindow::startOptionalSync()
{
    qCDebug(logCore) << "Starting optional sync...";
    if (m_emailView->account().syncCalendar) {
        qCDebug(logCore) << "Syncing calendar...";
        m_calDavClient->fetchUpcomingEvents(m_emailView->account());
    } else {
        m_calendarModel->setEvents({});
    }

    if (m_emailView->account().syncContacts) {
        qCDebug(logCore) << "Syncing contacts...";
        m_cardDavClient->fetchContacts(m_emailView->account());
    } else {
        m_contactModel->setContacts({});
    }
}

void MainWindow::startAutoLogin()
{
    m_accountManager->loadSavedAccount();
}
