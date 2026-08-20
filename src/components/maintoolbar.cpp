#include <QHBoxLayout>
#include <QMenu>
#include <QAction>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>

#include "MainToolBar.h"
#include "ui_MainToolBar.h"
#include "RibbonGroup.h"
#include "RibbonButton.h"


MainToolBar::MainToolBar(QWidget *parent) : QWidget(parent), ui(new Ui::MainToolBar)
{
    ui->setupUi(this);

    setAttribute(Qt::WA_StyledBackground, true);

    ui->fileButton->setCheckable(true);
    ui->homeButton->setCheckable(true);
    ui->sendReceiveButton->setCheckable(true);
    ui->viewButton->setCheckable(true);
    ui->helpButton->setCheckable(true);

    connect(ui->fileButton, &QToolButton::clicked, this, &MainToolBar::onFileButton_Clicked);
    connect(ui->homeButton, &QToolButton::clicked, this, &MainToolBar::onHomeButton_Clicked);
    connect(ui->sendReceiveButton, &QToolButton::clicked, this, &MainToolBar::onSendReceiveButton_Clicked);
    connect(ui->viewButton, &QToolButton::clicked, this, &MainToolBar::onViewButton_Clicked);
    connect(ui->helpButton, &QToolButton::clicked, this, &MainToolBar::onHelpButton_Clicked);
    connect(ui->toolBarStackedWidget, &QStackedWidget::currentChanged, this, &MainToolBar::onToolbarIndex_Changed);

    buildFileTab();
    buildHomeTab();
    buildSendReceiveTab();
    buildViewTab();
    buildHelpTab();
    ui->toolBarStackedWidget->setCurrentIndex(1);
    refreshStyleSheet(ToolBarButtonIndex::Home);
}

MainToolBar::~MainToolBar()
{
    delete ui;
}

void MainToolBar::setFileTabSelected()
{

}

void MainToolBar::setHomeTabSelected()
{

}

void MainToolBar::setSendReceiveTabSelected()
{

}

void MainToolBar::setViewTabSelected()
{

}

void MainToolBar::setHelpTabSelected()
{

}

void MainToolBar::onToolbarIndex_Changed(const int index)
{
    switch (index) {
        case 0:
            refreshStyleSheet(ToolBarButtonIndex::File);
            break;
        case 1:
            refreshStyleSheet(ToolBarButtonIndex::Home);
            break;
        case 2:
            refreshStyleSheet(ToolBarButtonIndex::SendReceive);
            break;
        case 3:
            refreshStyleSheet(ToolBarButtonIndex::View);
            break;
        case 4:
            refreshStyleSheet(ToolBarButtonIndex::Help);
            break;
        default:
            break;
    }
}

void MainToolBar::onFileButton_Clicked()
{
    ui->toolBarStackedWidget->setCurrentIndex(0);
}

void MainToolBar::onHomeButton_Clicked()
{
    ui->toolBarStackedWidget->setCurrentIndex(1);
}

void MainToolBar::onSendReceiveButton_Clicked()
{
    ui->toolBarStackedWidget->setCurrentIndex(2);
}

void MainToolBar::onViewButton_Clicked()
{
    ui->toolBarStackedWidget->setCurrentIndex(3);
}

void MainToolBar::onHelpButton_Clicked()
{
    ui->toolBarStackedWidget->setCurrentIndex(4);
}

void MainToolBar::refreshStyleSheet(ToolBarButtonIndex index)
{
    ui->fileButton->setProperty("active", false);
    ui->homeButton->setProperty("active", false);
    ui->sendReceiveButton->setProperty("active", false);
    ui->viewButton->setProperty("active", false);
    ui->helpButton->setProperty("active", false);
    switch (index) {
        case ToolBarButtonIndex::File:
            ui->fileButton->setProperty("active", true);
            break;
        case ToolBarButtonIndex::Home:
            ui->homeButton->setProperty("active", true);
            break;
        case ToolBarButtonIndex::SendReceive:
            ui->sendReceiveButton->setProperty("active", true);
            break;
        case ToolBarButtonIndex::View:
            ui->viewButton->setProperty("active", true);
            break;
        case ToolBarButtonIndex::Help:
            ui->helpButton->setProperty("active", true);
            break;
        default:
            break;
    }
    ui->fileButton->style()->unpolish(ui->fileButton);
    ui->fileButton->style()->polish(ui->fileButton);
    ui->homeButton->style()->unpolish(ui->homeButton);
    ui->homeButton->style()->polish(ui->homeButton);
    ui->sendReceiveButton->style()->unpolish(ui->sendReceiveButton);
    ui->sendReceiveButton->style()->polish(ui->sendReceiveButton);
    ui->viewButton->style()->unpolish(ui->viewButton);
    ui->viewButton->style()->polish(ui->viewButton);
    ui->helpButton->style()->unpolish(ui->helpButton);
    ui->helpButton->style()->polish(ui->helpButton);
}

void MainToolBar::buildFileTab()
{

}

void MainToolBar::buildHomeTab()
{
    auto *layout = new QHBoxLayout(ui->homePage);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);

    // "New Items"
    auto *newGroup = new RibbonGroup(tr("New"), false, ui->homePage);

    auto *newItemsButton = newGroup->addButton(QIcon(":/icons/create-email-white.png"), tr("New Email"), true, RibbonButton::Size::Small);
    newItemsButton->setShortcut(QKeySequence("Ctrl+N"));
    newItemsButton->setDetailedToolTip(
        tr("New Item"),
        tr("Create a new item."));

    auto *newItemsMenu = new QMenu(newItemsButton);
    QAction *newEmailAction = newItemsMenu->addAction(QIcon(":/icons/envelope-white.png"), tr("Email Message"));
    newEmailAction->setShortcut(QKeySequence("Ctrl+Shift+M"));

    QAction *newChatAction = newItemsMenu->addAction(QIcon(":/icons/chat-white.png"), tr("Chat"));
    newChatAction->setEnabled(false);

    QAction *newEventAction = newItemsMenu->addAction(QIcon(":/icons/event-white.png"), tr("Event"));
    newEventAction->setShortcut(QKeySequence("Ctrl+Shift+A"));

    QAction *newContactAction = newItemsMenu->addAction(QIcon(":/icons/contact-white.png"), tr("Contact"));
    newContactAction->setShortcut(QKeySequence("Ctrl+Shift+C"));

    QAction *newTaskAction = newItemsMenu->addAction(QIcon(":/icons/task-white.png"), tr("Task"));
    newTaskAction->setShortcut(QKeySequence("Ctrl+Shift+K"));

    newItemsButton->setDropdownMenu(newItemsMenu, true);

    connect(newItemsButton, &QToolButton::clicked, this, &MainToolBar::newEmailRequested);
    connect(newEmailAction, &QAction::triggered, this, &MainToolBar::newEmailRequested);
    connect(newChatAction, &QAction::triggered, this, &MainToolBar::newChatRequested);
    connect(newEventAction, &QAction::triggered, this, &MainToolBar::newEventRequested);
    connect(newContactAction, &QAction::triggered, this, &MainToolBar::newContactRequested);
    connect(newTaskAction, &QAction::triggered, this, &MainToolBar::newTaskRequested);

    layout->addWidget(newGroup);

    // "Motify"
    auto *motifyGroup = new RibbonGroup(tr("Motify"), false, ui->homePage);

    auto *deleteItemsButton = motifyGroup->addButton(QIcon(":/icons/garbage-white.png"), tr("Delete"), true, RibbonButton::Size::Small);
    auto *deleteItemsMenu = new QMenu(deleteItemsButton);
    QAction *ignoreConversationAction = deleteItemsMenu->addAction(tr("Ignore"));
    deleteItemsMenu->addSeparator();
    QAction *cleanupConversationAction = deleteItemsMenu->addAction(tr("Clean Up Conversation"));
    QAction *cleanupFolderAction = deleteItemsMenu->addAction(tr("Clean Up Folder"));
    QAction *cleanupFolderAndSubfoldersAction = deleteItemsMenu->addAction(tr("Clean Up Folder and Subfolders"));
    deleteItemsButton->setDropdownMenu(deleteItemsMenu, true);

    connect(deleteItemsButton, &QToolButton::clicked, this, &MainToolBar::deleteRequested);
    connect(ignoreConversationAction, &QAction::triggered, this, &MainToolBar::ignoreConversationRequested);
    connect(cleanupConversationAction, &QAction::triggered, this, &MainToolBar::cleanupConversationRequested);
    connect(cleanupFolderAction, &QAction::triggered, this, &MainToolBar::cleanupFolderRequested);
    connect(cleanupFolderAndSubfoldersAction, &QAction::triggered, this, &MainToolBar::cleanupFolderAndSubfoldersRequested);

    auto *archiveItemsButton = motifyGroup->addButton(QIcon(":/icons/archive-white.png"), tr("Archive"), false, RibbonButton::Size::Small);

    connect(archiveItemsButton, &QToolButton::clicked, this, &MainToolBar::archiveRequested);

    auto *moveItemsButton = motifyGroup->addButton(QIcon(":/icons/move-folder-white.png"), tr("Move"), false, RibbonButton::Size::Small);
    auto *moveItemsMenu = new QMenu(moveItemsButton);
    QAction *moveContactsAction = moveItemsMenu->addAction(tr("Contacts"));
    moveItemsMenu->addSeparator();
    QAction *moveToFolderAction = moveItemsMenu->addAction(tr("To Folder"));
    QAction *copyToFolderAction = moveItemsMenu->addAction(tr("To Folder"));
    QAction *alwaysMoveMessagesInThisConversationAction = moveItemsMenu->addAction(tr("Always Move Messages in This Conversation"));
    moveItemsButton->setDropdownMenu(moveItemsMenu, false);

    connect(moveContactsAction, &QAction::triggered, this, &MainToolBar::moveContactsRequested);
    connect(moveToFolderAction, &QAction::triggered, this, &MainToolBar::moveToFolderRequested);
    connect(copyToFolderAction, &QAction::triggered, this, &MainToolBar::copyToFolderRequested);
    connect(alwaysMoveMessagesInThisConversationAction, &QAction::triggered, this, &MainToolBar::alwaysMoveMessagesInThisConversationToFolderRequested);

    layout->addWidget(motifyGroup);

    // "Replying"
    auto *replyGroup = new RibbonGroup(tr("Replying"), false, ui->homePage);

    auto *replyButton = replyGroup->addButton(QIcon(":/icons/reply-white.png"), tr("Reply"), true, RibbonButton::Size::Small);
    auto *replyAllButton = replyGroup->addButton(QIcon(":/icons/reply-white.png"), tr("Reply All"), true, RibbonButton::Size::Small);
    auto *forwardButton = replyGroup->addButton(QIcon(":/icons/right-arrow-long-white.png"), tr("Forward"), true, RibbonButton::Size::Small);

    connect(replyButton, &QToolButton::clicked, this, &MainToolBar::replyRequested);
    connect(replyAllButton, &QToolButton::clicked, this, &MainToolBar::replyAllRequested);
    connect(forwardButton, &QToolButton::clicked, this, &MainToolBar::forwardRequested);

    layout->addWidget(replyGroup);

    // "Marking"
    auto *markGroup = new RibbonGroup(tr("Marking"), false, ui->homePage);

    auto *toggleReadButton = markGroup->addButton(QIcon(":/icons/email-read-white.png"), tr("Unread/Read"), true, RibbonButton::Size::Small);
    auto *flagButton = markGroup->addButton(QIcon(":/icons/flag-white.png"), tr("Flag"), false, RibbonButton::Size::Small);
    auto *flagButtonMenu = new QMenu(flagButton);
    QAction *flagAsImportantAction = flagButtonMenu->addAction(tr("Important"));
    flagButton->setDropdownMenu(flagButtonMenu, false);

    connect(toggleReadButton, &QToolButton::clicked, this, &MainToolBar::readUnreadRequested);
    connect(flagAsImportantAction, &QAction::triggered, this, &MainToolBar::flagAsImportantRequested);

    layout->addWidget(markGroup);

    // "Connectivity"
    auto *connectivityGroup = new RibbonGroup(tr("Connectivity"), false, ui->homePage);

    auto *sendReceiveAllButton = connectivityGroup->addButton(QIcon(":/icons/refresh-white.png"), tr("Send/Receive All Folders"), true, RibbonButton::Size::Small);

    connect(sendReceiveAllButton, &QToolButton::clicked, this, &MainToolBar::sendReceiveAllFoldersRequested);

    layout->addWidget(connectivityGroup);

    layout->addStretch(1);
}

void MainToolBar::buildSendReceiveTab()
{
    auto *layout = new QHBoxLayout(ui->sendReceivePage);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);

    // "Fetch Items"
    auto *fetchGroup = new RibbonGroup(tr("Fetch Items"), false, ui->sendReceivePage);

    auto *fetchAllButton = fetchGroup->addButton(QIcon(":/icons/refresh-green.png"), tr("Send/Receive All Folders"), true, RibbonButton::Size::Small);
    connect(fetchAllButton, &QToolButton::clicked, this, &MainToolBar::sendReceiveAllFoldersRequested);

    auto *fetchNewMailInFolderButton = fetchGroup->addButton(QIcon(":/icons/refresh-cyan.png"), tr("Update Folder"), true, RibbonButton::Size::Small);
    connect(fetchNewMailInFolderButton, &QToolButton::clicked, this, &MainToolBar::fetchNewMailInFolderRequested);

    auto *fetchFolderListButton = fetchGroup->addButton(QIcon(":/icons/refresh-folder-white.png"), tr("Fetch Folder List"), true, RibbonButton::Size::Small);
    connect(fetchFolderListButton, &QToolButton::clicked, this, &MainToolBar::fetchFolderListRequested);

    layout->addWidget(fetchGroup);

    // "IDLE Group
    auto *idleGroup = new RibbonGroup(tr("IDLE"), false, ui->sendReceivePage);

    auto *enableIdleButton = idleGroup->addButton(QIcon(":/icons/refresh-green.png"), tr("Enable IDLE"), true, RibbonButton::Size::Small);
    connect(enableIdleButton, &QToolButton::clicked, this, &MainToolBar::enterIdleModeRequested);

    auto *disableIdleButton = idleGroup->addButton(QIcon(":/icons/cancel-sync-orange.png"), tr("Disable IDLE"), true, RibbonButton::Size::Small);
    connect(disableIdleButton, &QToolButton::clicked, this, &MainToolBar::exitIdleModeRequested);

    layout->addWidget(idleGroup);

    // Misc Syncs Group
    auto *miscSyncsGroup = new RibbonGroup(tr("Misc Syncs"), false, ui->sendReceivePage);

    auto *syncCalendarButton = miscSyncsGroup->addButton(QIcon(":/icons/calendar-white.png"), tr("Sync Calendar"), true, RibbonButton::Size::Small);
    connect(syncCalendarButton, &QToolButton::clicked, this, &MainToolBar::syncCalendarRequested);

    auto *syncContactsButton = miscSyncsGroup->addButton(QIcon(":/icons/contacts-white.png"), tr("Sync Contacts"), true, RibbonButton::Size::Small);
    connect(syncContactsButton, &QToolButton::clicked, this, &MainToolBar::syncContactsRequested);

    auto *syncTasksButton = miscSyncsGroup->addButton(QIcon(":/icons/tasks-white.png"), tr("Sync Tasks"), true, RibbonButton::Size::Small);
    connect(syncTasksButton, &QToolButton::clicked, this, &MainToolBar::syncTasksRequested);

    layout->addWidget(miscSyncsGroup);
    layout->addStretch(1);
}

void MainToolBar::buildViewTab()
{
    auto *layout = new QHBoxLayout(ui->viewPage);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);
}

void MainToolBar::buildHelpTab()
{
    auto *layout = new QHBoxLayout(ui->helpPage);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);

    auto *helpGroup = new RibbonGroup(tr("Help"), false, ui->helpPage);

    auto *helpButton = helpGroup->addButton(QIcon(":/icons/help-white.png"), tr("Help"), true, RibbonButton::Size::Small);
    connect(helpButton, &QToolButton::clicked, this, &MainToolBar::helpRequested);

    auto *supportButton = helpGroup->addButton(QIcon(":/icons/support-white.png"), tr("Support"), true, RibbonButton::Size::Small);
    connect(supportButton, &QToolButton::clicked, this, &MainToolBar::supportRequested);

    auto *troubleshootButton = helpGroup->addButton(QIcon(":/icons/troubleshooting-white.png"), tr("Troubleshoot"), true, RibbonButton::Size::Small);
    connect(troubleshootButton, &QToolButton::clicked, this, &MainToolBar::troubleshootRequested);

    auto *feedbackButton = helpGroup->addButton(QIcon(":/icons/feedback-white.png"), tr("Feedback"), true, RibbonButton::Size::Small);
    connect(feedbackButton, &QToolButton::clicked, this, &MainToolBar::feedbackRequested);

    auto *suggestFeatureButton = helpGroup->addButton(QIcon(":/icons/suggestion-white.png"), tr("Suggest Feature"), true, RibbonButton::Size::Small);
    connect(suggestFeatureButton, &QToolButton::clicked, this, &MainToolBar::suggestFeatureRequested);

    auto *whatsNewButton = helpGroup->addButton(QIcon(":/icons/announcement-white.png"), tr("What's New"), true, RibbonButton::Size::Small);
    connect(whatsNewButton, &QToolButton::clicked, this, &MainToolBar::whatsNewRequested);

    auto *aboutButton = helpGroup->addButton(QIcon(":/icons/information-white.png"), tr("About"), true, RibbonButton::Size::Small);
    connect(aboutButton, &QToolButton::clicked, this, &MainToolBar::aboutRequested);

    auto *moreButton = helpGroup->addButton(QIcon(":/icons/more-white.png"), tr("More"), false, RibbonButton::Size::Small);
    auto *moreMenu = new QMenu(moreButton);
    QAction *showLogsButton = moreMenu->addAction(tr("Show Logs"));
    moreButton->setDropdownMenu(moreMenu, false);
    connect(showLogsButton, &QAction::triggered, this, &MainToolBar::showLogsRequested);

    layout->addWidget(helpGroup);
    layout->addStretch(1);
}
