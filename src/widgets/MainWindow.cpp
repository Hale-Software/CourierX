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
#include <QTimer>
#include <QDebug>

#include "libcourierx/logger.h"
#include "styles/MailListItemDelegate.h"


MainWindow::MainWindow(DatabaseManager *dbManager, ImapClient *imapClient, bool runInSystemTray, QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow),
      m_imapClient(imapClient),
      m_smtpClient(new SmtpClient(this)),
      m_calDavClient(new CalDavClient(this)),
      m_cardDavClient(new CardDavClient(this)),
      m_googleOAuthClient(new GoogleOAuthClient(this)),
      m_mailModel(new MailListModel(this)),
      m_calendarModel(new CalendarEventModel(this)),
      m_contactModel(new ContactModel(this)),
      m_databaseManager(dbManager),
      m_accountManager(new AccountManager(dbManager, this)),
      m_emailListModel(new EmailListModel(dbManager, this)),
      m_runInBackground(runInSystemTray)
{
    ui->setupUi(this);

    qCDebug(logCore) << "Starting main window...";

    //initTitleBar();
    initSideBar();
    initToolBar();
    initStatusBar();
    initImapClient();

    //m_imapTreeBuilder = new ImapTreeBuilder();

    connect(m_databaseManager, &DatabaseManager::databaseUpdated, this, &MainWindow::refreshEmailList);

    ui->emailListView->setModel(m_emailListModel);
    auto *mailDelegate = new MailListItemDelegate(this);
    ui->emailListView->setItemDelegate(mailDelegate);
    ui->emailListView->setAlternatingRowColors(false);
    ui->emailListView->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(ui->emailListView, &QAbstractItemView::activated, this, &MainWindow::onMessageSelected);
    connect(ui->emailListView, &QAbstractItemView::clicked, this, &MainWindow::onMessageSelected);

    ui->emailListView->setMouseTracking(true);
    ui->emailListView->viewport()->setMouseTracking(true);
    connect(ui->emailListView, &QAbstractItemView::entered, this, [this, mailDelegate](const QModelIndex &index) {
        const QModelIndex previous = mailDelegate->hoveredIndex();
        mailDelegate->setHoveredIndex(index);
        if (previous.isValid())
            ui->emailListView->update(previous);
        ui->emailListView->update(index);
    });
    connect(mailDelegate, &MailListItemDelegate::flagRequested, this, [this](quint32 uid) {
        qCDebug(logCore) << "Flag requested for UID " << uid;
        // Optimistic local update so the UI responds immediately; IMAP
        // confirmation reconciles it if the server rejects the STORE.
        const bool currentlyFlagged = /* look up from m_emailListModel if you add a helper, or just always "add" */ false;
        m_databaseManager->markEmailFlagged(m_account.id, m_currentFolder, static_cast<int>(uid), true);
        m_imapClient->setMessageFlag(m_account.id, m_currentFolder, uid, QStringLiteral("\\Flagged"), true);
    });
    connect(mailDelegate, &MailListItemDelegate::deleteRequested, this, [this](quint32 uid) {
        qCDebug(logCore) << "Delete requested for UID " << uid;
        m_imapClient->deleteMessage(m_account.id, m_currentFolder, uid);
    });

    ui->emailFolderTreeView->setMaximumWidth(m_emailFolderPaneExpandedWidth);
    //ui->emailFolderTreeView->setModel(m_imapTreeBuilder->getModel());
    connect(ui->emailFolderViewToggleButton, &QPushButton::clicked, this, &MainWindow::onEmailFolderPaneToggleClicked);

    m_mailFolderModel = new MailFolderModel(this);
    ui->emailFolderTreeView->setModel(m_mailFolderModel);
    ui->emailFolderTreeView->setHeaderHidden(true);
    ui->emailFolderTreeView->setIndentation(14);
    ui->emailFolderTreeView->setAnimated(true);
    ui->emailFolderTreeView->setRootIsDecorated(true);
    ui->emailFolderTreeView->expandToDepth(0);
    ui->emailFolderTreeView->setUniformRowHeights(true);
    ui->emailFolderTreeView->setIconSize(QSize(16, 16));
    ui->emailFolderTreeView->setStyleSheet(R"(
        QTreeView::branch:has-siblings:!adjoins-item {
            border-image: none;
            image: none;
        }
        QTreeView { outline: 0; }
    )");
    //ui->emailFolderTreeView->setItemDelegate(new FolderItemDelegate(this));
    connect(ui->emailFolderTreeView, &QAbstractItemView::clicked, this, &MainWindow::onFolderTreeClicked);

    m_messageView = new MessageView(this);
    m_messageViewIndex = ui->emailStackedWidget->addWidget(m_messageView);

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
    m_systemTrayWidget->setVisibility(true);

    connect(ui->stackedWidget, &QStackedWidget::currentChanged, this, &MainWindow::onViewIndex_Changed);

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
    m_account = account;
    if (!m_account.isValid()) {
        qCWarning(logCore) << "Invalid account";
        QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
        onNoSavedAccount();
    } else {
        qCDebug(logCore) << "Added account: " << m_account.emailAddress << " (" << m_account.imapHost << ")";
        m_imapClient->connectAndLogin(m_account);
    }
}

void MainWindow::refreshEmailList()
{
    m_emailListModel->loadFolder(m_account.id, m_currentFolder);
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
    if (ui->stackedWidget->currentIndex() != 0) {
        ui->stackedWidget->setCurrentIndex(0);
        return;
    }
}

void MainWindow::onCalendarPageRequested()
{
    if (ui->stackedWidget->currentIndex() != 1) {
        ui->stackedWidget->setCurrentIndex(1);
        return;
    }
}

void MainWindow::onContactsPageRequested()
{
    if (ui->stackedWidget->currentIndex() != 2) {
        ui->stackedWidget->setCurrentIndex(2);
        return;
    }
}

void MainWindow::onSettingsPageRequested()
{
    if (ui->stackedWidget->currentIndex() != 3) {
        ui->stackedWidget->setCurrentIndex(3);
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

void MainWindow::onAddAccount()
{
    qCDebug(logCore) << "Opening add account dialog...";
    LoginDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_account = dialog.account();
    if (!m_account.isValid()) {
        qCWarning(logCore) << "Invalid account";
        QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
        return;
    }

    qCDebug(logCore) << "Added account: " << m_account.emailAddress << " (" << m_account.imapHost << ")";
    m_imapClient->connectAndLogin(m_account);
}

void MainWindow::onImapConnected()
{
    qCDebug(logCore) << "Connected to IMAP server";
}

void MainWindow::onLoginSucceeded()
{
    qCDebug(logCore) << QString("Signed in as %1").arg(m_account.emailAddress);
    m_accountManager->saveAccount(m_account);

    if (m_account.id <= 0)
        m_account.id = m_databaseManager->findAccountId(m_account.emailAddress);

    m_emailListModel->loadFolder(m_account.id, m_currentFolder);
    //m_imapClient->fetchNewMail(m_account.id, QStringLiteral("INBOX"));
    //m_imapClient->fetchFolderList(m_account.id);
    //m_imapClient->fetchMessageList(m_account.id, QStringLiteral("INBOX"), 50);
    //m_imapClient->enterIdleState(m_account.id, QStringLiteral("INBOX"));
    //startOptionalSync();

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

void MainWindow::onMessageSelected(const QModelIndex &index)
{
    const quint32 uid = m_emailListModel->uidAt(index.row());
    if (uid == 0)
        return;

    EmailMessage message = m_emailListModel->messageAt(index.row());
    m_messageView->setMessageData(message);
    m_selectedUid = uid;
    renderSelectedMessage();

    if (!message.seen)
        m_databaseManager->markEmailRead(m_account.id, m_currentFolder, static_cast<int>(uid));
}

void MainWindow::onMessageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments)
{
    m_bodyCache.insert(uid, { plainTextBody, htmlBody, attachments });
    if (uid == m_selectedUid) {
        m_messageView->setMessageBody(htmlBody, plainTextBody);
        m_messageView->setAttachments(attachments);
        ui->emailStackedWidget->setCurrentIndex(m_messageViewIndex);
    }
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

void MainWindow::onEmailFolderPaneToggleClicked()
{
    m_emailFolderPaneCollapsed = !m_emailFolderPaneCollapsed;

    if (!m_emailFolderPaneAnimation) {
        m_emailFolderPaneAnimation = new QPropertyAnimation(ui->emailFolderTreeView, "maximumWidth", this);
        m_emailFolderPaneAnimation->setDuration(150);
        m_emailFolderPaneAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    }

    m_emailFolderPaneAnimation->stop();
    m_emailFolderPaneAnimation->setStartValue(ui->emailFolderTreeView->maximumWidth());
    m_emailFolderPaneAnimation->setEndValue(m_emailFolderPaneCollapsed ? 0 : m_emailFolderPaneExpandedWidth);
    m_emailFolderPaneAnimation->start();

    const QString icon = m_emailFolderPaneCollapsed
        ? QStringLiteral(":/icons/right-arrow-short-white.png")
        : QStringLiteral(":/icons/left-arrow-short-white.png");
    ui->emailFolderViewToggleButton->setIcon(QIcon(icon));
    if (m_emailFolderPaneCollapsed) {
        ui->horizontalSpacer->changeSize(1, 20, QSizePolicy::Fixed);
    } else {
        ui->horizontalSpacer->changeSize(40, 20, QSizePolicy::Expanding);
    }
}

void MainWindow::onSavedAccountLoaded(const Account &account)
{
    qCDebug(logCore) << "Loaded saved account: " << account.emailAddress << " (" << account.imapHost << ")";
    m_account = account;
    m_emailListModel->loadFolder(account.id, m_currentFolder);

    if (m_account.provider == MailProvider::Gmail) {
        qCDebug(logCore) << "Saved account is Gmail; Refreshing OAuth token...";
        m_googleOAuthClient->refreshAccessToken(m_account.oauthRefreshToken);
    } else {
        qCDebug(logCore) << "Saved account is iCloud; No need to refresh token";
        m_imapClient->connectAndLogin(m_account);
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
        m_account = account;
        if (!m_account.isValid()) {
            qCWarning(logCore) << "Invalid account";
            QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
            onNoSavedAccount();
        } else {
            qCDebug(logCore) << "Added account: " << m_account.emailAddress << " (" << m_account.imapHost << ")";
            m_imapClient->connectAndLogin(m_account);
        }
    });

    connect(m_addAccountDialog, &AddAccountDialog::windowClosing, this, [this]() {
        if (!m_account.isValid()) {
            qCWarning(logCore) << "User cancelled sign-in";
            emit quitApplication();
        }
    });
/*
    LoginDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        qCDebug(logCore) << "User cancelled sign-in";
        emit quitApplication();
        return;
    }

    m_account = dialog.account();
    if (!m_account.isValid()) {
        qCWarning(logCore) << "Invalid account";
        QMessageBox::warning(this, tr("Invalid Account"), tr("The account you entered is invalid."));
        onNoSavedAccount();
        return;
    }

    qCDebug(logCore) << "Added account: " << m_account.emailAddress << " (" << m_account.imapHost << ")";
    m_imapClient->connectAndLogin(m_account);
*/
}

void MainWindow::onSilentRefreshSucceeded(const QString &newAccessToken, int expiresInSeconds)
{
    qCDebug(logCore) << "Silent refresh succeeded";
    Q_UNUSED(expiresInSeconds);

    m_account.oauthAccessToken = newAccessToken;
    m_imapClient->connectAndLogin(m_account);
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

    // No manual re-fetch needed: fetchNewMail() already inserted the rows,
    // DatabaseManager::databaseUpdated fired, and EmailListModel::refresh()
    // picked it up on its own.
    m_systemTrayWidget->hasUnreadMailChanged(true);

    DesktopNotification note;
    note.type = NewMail;
    note.title = tr("New Mail");
    note.message = tr("%n new message(s) for %1", "", count).arg(m_account.emailAddress);
    m_systemTrayWidget->showNotification(note);
}

void MainWindow::onFolderListReady(const QStringList &folders, const QString &delimiter)
{
    qCDebug(logCore) << "Loaded folder list: " << folders.count() << " folders";
    m_mailFolderModel->setAccount(m_account.emailAddress, folders, delimiter);
    //for (const QString &folder : folders) {
    //    m_imapTreeBuilder->addImapResponse(folder);
    //}
    ui->emailFolderTreeView->expandAll();
}

void MainWindow::onFolderTreeClicked(const QModelIndex &index)
{
    const QString folder = index.data(MailFolderModel::FullPathRole).toString();
    if (folder.isEmpty())
        return;
    m_currentFolder = folder;   // NEW
    m_imapClient->fetchMessageList(m_account.id, folder, 50);
}

void MainWindow::onMessageListReady(const QVector<EmailMessage> &messages, int accountId, const QString &folder)
{
    QList<EmailRecord> records;
    records.reserve(messages.size());
    for (const EmailMessage &msg : messages) {
        EmailRecord record;
        record.accountId = accountId;
        record.folderName = folder;
        record.imapUid = static_cast<int>(msg.uid);
        record.sender = msg.from;
        record.subject = msg.subject;
        record.snippet = msg.snippet;
        record.dateReceived = msg.date;
        record.isRead = msg.seen;
        records.append(record);
    }
    m_databaseManager->insertEmails(records);

    // Only refresh the visible list if the user hasn't already clicked
    // to a different folder while this fetch was in flight -- otherwise
    // a slow response for a folder they've since navigated away from
    // would yank the list back out from under them.
    if (accountId == m_account.id && folder == m_currentFolder)
        m_emailListModel->loadFolder(accountId, folder);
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
        if (m_selectedUid == 0) return;
        // TODO: open compose pre-filled from m_bodyCache[m_selectedUid]
    });
    connect(m_mainToolBar, &MainToolBar::deleteRequested, this, [this]() {
        // TODO: IMAP STORE +FLAGS \Deleted, then EXPUNGE or move to Trash
    });

    connect(m_mainToolBar, &MainToolBar::fetchNewMailInFolderRequested, this, [this]() {
        m_imapClient->fetchNewMail(m_account.id, m_currentFolder);
    });

    connect(m_mainToolBar, &MainToolBar::fetchFolderListRequested, this, [this]() {
        m_imapClient->fetchFolderList(m_account.id);
    });

    connect(m_mainToolBar, &MainToolBar::enterIdleModeRequested, this, [this]() {
        m_imapClient->enterIdleState(m_account.id, m_currentFolder);
    });

    connect(m_mainToolBar, &MainToolBar::exitIdleModeRequested, this, [this]() {
        m_imapClient->exitIdleState();
    });

    connect(m_mainToolBar, &MainToolBar::syncCalendarRequested, this, [this]() {
        qCDebug(logCore) << "Starting optional sync...";
        if (m_account.syncCalendar) {
            qCDebug(logCore) << "Syncing calendar...";
            m_calDavClient->fetchUpcomingEvents(m_account);
        } else {
            m_calendarModel->setEvents({});
        }
    });

    connect(m_mainToolBar, &MainToolBar::syncContactsRequested, this, [this]() {
        if (m_account.syncContacts) {
            qCDebug(logCore) << "Syncing contacts...";
            m_cardDavClient->fetchContacts(m_account);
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
    connect(m_imapClient, &ImapClient::messageBodyReady, this, &MainWindow::onMessageBodyReady);
    connect(m_imapClient, &ImapClient::errorOccurred, this, &MainWindow::onImapError);
    connect(m_imapClient, &ImapClient::newMailArrived, this, &MainWindow::onNewMailArrived);
    connect(m_imapClient, &ImapClient::folderListReady, this, &MainWindow::onFolderListReady);
    connect(m_imapClient, &ImapClient::stateChanged, m_statusBar, &StatusBar::setConnectionStatus);
    connect(m_imapClient, &ImapClient::messageListReady, this, &MainWindow::onMessageListReady);
    //connect(m_imapClient, &ImapClient::fetchProgress, m_statusBar, &StatusBar::setProgress);
    connect(m_imapClient, &ImapClient::newMailFetchFinished, this, [this]() {
        //m_imapClient->fetchFolderList(m_account.id);
        //m_imapClient->fetchMessageList(m_account.id, QStringLiteral("INBOX"), 50);
        //m_imapClient->enterIdleState(m_account.id, QStringLiteral("INBOX"));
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

        m_databaseManager->deleteEmail(m_account.id, m_currentFolder, static_cast<int>(uid));

        if (uid == m_selectedUid) {
            m_selectedUid = 0;
            m_bodyCache.remove(uid);
            ui->emailStackedWidget->setCurrentIndex(0); // back to emailEmptyViewPage
        }
    });
}

void MainWindow::startOptionalSync()
{
    qCDebug(logCore) << "Starting optional sync...";
    if (m_account.syncCalendar) {
        qCDebug(logCore) << "Syncing calendar...";
        m_calDavClient->fetchUpcomingEvents(m_account);
    } else {
        m_calendarModel->setEvents({});
    }

    if (m_account.syncContacts) {
        qCDebug(logCore) << "Syncing contacts...";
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
        m_messageView->setMessageBody(it->html, it->plain);
        m_messageView->setAttachments(it->attachments);
        ui->emailStackedWidget->setCurrentIndex(m_messageViewIndex);
    //    displayBody(it->plain, it->html);
    //    displayAttachments(it->attachments);
        return;
    }

    //ui->attachmentsListWidget->setVisible(false);
    qCDebug(logCore) << "Loading message body for UID " << m_selectedUid;
    m_imapClient->fetchMessageBody(m_selectedUid);
}

void MainWindow::startAutoLogin()
{
    m_accountManager->loadSavedAccount();
}
