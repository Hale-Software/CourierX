#pragma once

#include <QWidget>

#include <libcourierx/enums.h>

QT_BEGIN_NAMESPACE
namespace Ui { class MainToolBar; }
QT_END_NAMESPACE


class MainToolBar : public QWidget
{
    Q_OBJECT
public:
    explicit MainToolBar(QWidget *parent = nullptr);
    ~MainToolBar() override;

    void setFileTabSelected();
    void setHomeTabSelected();
    void setSendReceiveTabSelected();
    void setViewTabSelected();
    void setHelpTabSelected();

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

    void helpRequested();
    void supportRequested();
    void troubleshootRequested();
    void feedbackRequested();
    void suggestFeatureRequested();
    void whatsNewRequested();
    void aboutRequested();
    void showLogsRequested();

private slots:
    void onToolbarIndex_Changed(int index);
    void onFileButton_Clicked();
    void onHomeButton_Clicked();
    void onSendReceiveButton_Clicked();
    void onViewButton_Clicked();
    void onHelpButton_Clicked();

private:
    void refreshStyleSheet(ToolBarButtonIndex index);
    void buildFileTab();
    void buildHomeTab();
    void buildSendReceiveTab();
    void buildViewTab();
    void buildHelpTab();

    Ui::MainToolBar *ui;

};
