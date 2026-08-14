#pragma once

#include <QListWidgetItem>
#include <QWidget>

#include <libcourierx/models/email-list-model.h>
#include <libcourierx/models/email-message.h>
#include <libcourierx/models/mime-part.h>


QT_BEGIN_NAMESPACE

namespace Ui {
    class MessageView;
}

QT_END_NAMESPACE

class MessageView : public QWidget
{
    Q_OBJECT

public:
    explicit MessageView(QWidget *parent = nullptr);
    ~MessageView() override;

    void setMessageData(EmailMessage message);

    void setMessageBody(const QString &bodyHtml, const QString &bodyText);
    void setAttachments(const QList<MimePart> &attachments);

signals:
    void replyClicked(EmailMessage *message);
    void replyAllClicked(EmailMessage *message);
    void forwardClicked(EmailMessage *message);

private slots:
    void onBackgroundClicked();
    void onReplyClicked();
    void onReplyAllClicked();
    void onForwardClicked();
    void onOtherClicked();
    void onAttachmentActivated(QListWidgetItem *item);

private:
    Ui::MessageView *ui;
    EmailMessage m_message;
    QList<MimePart> m_attachments;

};
