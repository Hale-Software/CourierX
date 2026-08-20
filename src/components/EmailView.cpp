#include <QPushButton>
#include <QAbstractItemView>
#include <QDebug>

#include "EmailView.h"
#include "ui_EmailView.h"


EmailView::EmailView(DatabaseManager *dbManager, QWidget *parent)
    : QWidget(parent),
      ui(new Ui::EmailView),
      m_dbManager(dbManager)
{
    ui->setupUi(this);

    m_emailListModel = new EmailListModel(m_dbManager, this);
    ui->emailListView->setModel(m_emailListModel);
    auto *mailDelegate = new MailListItemDelegate(this);
    ui->emailListView->setItemDelegate(mailDelegate);
    ui->emailListView->setAlternatingRowColors(false);
    ui->emailListView->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(ui->emailListView, &QAbstractItemView::activated, this, &EmailView::onMessageSelected);
    connect(ui->emailListView, &QAbstractItemView::clicked, this, &EmailView::onMessageSelected);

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
        m_dbManager->markEmailFlagged(m_account.id, m_currentFolder, static_cast<int>(uid), true);
        //m_imapClient->setMessageFlag(m_account.id, m_currentFolder, uid, QStringLiteral("\\Flagged"), true);
    });
    connect(mailDelegate, &MailListItemDelegate::deleteRequested, this, [this](quint32 uid) {
        qCDebug(logCore) << "Delete requested for UID " << uid;
        //m_imapClient->deleteMessage(m_account.id, m_currentFolder, uid);
    });

    ui->emailFolderTreeView->setMaximumWidth(m_emailFolderPaneExpandedWidth);
    connect(ui->emailFolderViewToggleButton, &QPushButton::clicked, this, &EmailView::onEmailFolderPaneToggleClicked);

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
    connect(ui->emailFolderTreeView, &QAbstractItemView::clicked, this, &EmailView::onFolderTreeClicked);

    m_messageView = new MessageView(this);
    m_messageViewIndex = ui->emailStackedWidget->addWidget(m_messageView);
}

EmailView::~EmailView()
{
    delete ui;
}

Account EmailView::account() const
{
    return m_account;
}

QString EmailView::currentFolder() const
{
    return m_currentFolder;
}

void EmailView::setAccount(const Account &account)
{
    m_account = account;
}

void EmailView::setFolder(const QString &folder)
{
    m_currentFolder = folder;
}

void EmailView::refreshEmailList()
{
    m_emailListModel->loadFolder(m_account.id, m_currentFolder);
}

void EmailView::loadFolder()
{
    m_emailListModel->loadFolder(m_account.id, m_currentFolder);
}

void EmailView::onMessageSelected(const QModelIndex &index)
{
    const quint32 uid = m_emailListModel->uidAt(index.row());
    if (uid == 0)
        return;

    const EmailMessage message = m_emailListModel->messageAt(index.row());
    m_messageView->setMessageData(message);
    m_selectedUid = uid;
    renderSelectedMessage();

    if (!message.seen)
        m_dbManager->markEmailRead(m_account.id, m_currentFolder, static_cast<int>(uid));
}

void EmailView::selectMostRecentMessage()
{
    // Assumes the list model's row 0 is the newest message (i.e. it's
    // sorted newest-first) -- adjust this if EmailListModel sorts
    // differently.
    if (m_emailListModel->rowCount() == 0)
        return;

    const QModelIndex topIndex = m_emailListModel->index(0, 0);
    ui->emailListView->setCurrentIndex(topIndex);
    onMessageSelected(topIndex);
}

void EmailView::onMessageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments)
{
    m_bodyCache.insert(uid, { plainTextBody, htmlBody, attachments });
    if (uid == m_selectedUid) {
        m_messageView->setMessageBody(htmlBody, plainTextBody);
        m_messageView->setAttachments(attachments);
        ui->emailStackedWidget->setCurrentIndex(m_messageViewIndex);
    }
}

void EmailView::onEmailFolderPaneToggleClicked()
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

void EmailView::onFolderListReady(const QStringList &folders, const QString &delimiter)
{
    qCDebug(logCore) << "Loaded folder list: " << folders.count() << " folders";
    m_mailFolderModel->setAccount(m_account.emailAddress, folders, delimiter);
    ui->emailFolderTreeView->expandAll();
}

void EmailView::onFolderTreeClicked(const QModelIndex &index)
{
    const QString folder = index.data(MailFolderModel::FullPathRole).toString();
    if (folder.isEmpty())
        return;
    m_currentFolder = folder;
    emit fetchMessageList(m_account.id, folder, 50);
    //m_imapClient->fetchMessageList(m_account.id, folder, 50);
}

void EmailView::onMessageListReady(const QVector<EmailMessage> &messages, int accountId, const QString &folder)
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
    m_dbManager->insertEmails(records);

    // Only refresh the visible list if the user hasn't already clicked
    // to a different folder while this fetch was in flight -- otherwise
    // a slow response for a folder they've since navigated away from
    // would yank the list back out from under them.
    if (accountId == m_account.id && folder == m_currentFolder)
        m_emailListModel->loadFolder(accountId, folder);
}

void EmailView::renderSelectedMessage()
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
    emit fetchMessageBody(m_selectedUid);
    //m_imapClient->fetchMessageBody(m_selectedUid);
}
