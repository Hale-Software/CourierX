#pragma once

#include <QWidget>
#include <QPropertyAnimation>

#include <libcourierx/logger-categories.h>
#include <libcourierx/io/database-manager.h>
#include <libcourierx/models/account.h>
#include <libcourierx/models/email-list-model.h>

#include "MessageView.h"
#include "MailFolderModel.h"
#include "MailListItemDelegate.h"

QT_BEGIN_NAMESPACE
namespace Ui { class EmailView; }
QT_END_NAMESPACE

class EmailView : public QWidget
{
    Q_OBJECT
public:
    explicit EmailView(DatabaseManager *dbManager, QWidget *parent = nullptr);
    ~EmailView() override;

    Account account() const;
    QString currentFolder() const;

    void setAccount(const Account &account);
    void setFolder(const QString &folder);

signals:
    void fetchMessageList(int accountId, const QString &folderName, int maxCount);
    void fetchMessageBody(quint32 uid);
    void deleteEmail(int accountId, const QString &folderName, quint32 uid);

public slots:
    void refreshEmailList();
    void loadFolder();
    void onMessageBodyReady(quint32 uid, const QString &plainTextBody, const QString &htmlBody, const QList<MimePart> &attachments);
    void onFolderListReady(const QStringList &folders, const QString &delimiter);
    void onMessageListReady(const QVector<EmailMessage> &messages, int accountId, const QString &folder);
    void selectMostRecentMessage();

private slots:
    void onMessageSelected(const QModelIndex &index);
    void onEmailFolderPaneToggleClicked();
    void onFolderTreeClicked(const QModelIndex &index);

private:
    void renderSelectedMessage();

    Ui::EmailView *ui;

    DatabaseManager *m_dbManager = nullptr;
    MessageView *m_messageView = nullptr;
    EmailListModel *m_emailListModel = nullptr;
    MailFolderModel *m_mailFolderModel = nullptr;
    Account m_account;

    QPropertyAnimation *m_emailFolderPaneAnimation = nullptr;
    struct CachedBody { QString plain; QString html; QList<MimePart> attachments; };
    QMap<quint32, CachedBody> m_bodyCache;
    QList<MimePart> m_currentAttachments;
    QString m_currentFolder = QStringLiteral("INBOX");
    bool m_emailFolderPaneCollapsed = false;
    int m_emailFolderPaneExpandedWidth = 200;
    int m_messageViewIndex = 0;
    quint32 m_selectedUid = 0;

};
