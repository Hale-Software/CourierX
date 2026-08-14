#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class MainToolBar; }
QT_END_NAMESPACE


class MainToolBar : public QWidget
{
    Q_OBJECT
public:
    explicit MainToolBar(QWidget *parent = nullptr);
    ~MainToolBar() override;

signals:
    void newEmailRequested();
    void newChatRequested();
    void newEventRequested();
    void newContactRequested();
    void newTaskRequested();

    void deleteRequested();
    void ignoreConversationRequested();
    void cleanupConversationRequested();
    void cleanupFolderRequested();
    void cleanupFolderAndSubfoldersRequested();
    void archiveRequested();
    void moveRequested();
    void moveContactsRequested();
    void moveToFolderRequested();
    void copyToFolderRequested();
    void alwaysMoveMessagesInThisConversationToFolderRequested();

    void replyRequested();
    void replyAllRequested();
    void forwardRequested();

    void readUnreadRequested();
    void flagUnflagRequested();
    void flagAsImportantRequested();

    void sendReceiveAllFoldersRequested();


    void fetchNewMailInFolderRequested();
    void fetchFolderListRequested();
    void enterIdleModeRequested();
    void exitIdleModeRequested();
    void syncCalendarRequested();
    void syncContactsRequested();
    void syncTasksRequested();

private:
    void buildHomeTab();
    void buildSendReceiveTab();

    Ui::MainToolBar *ui;

};
