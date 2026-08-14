#include <QPushButton>
#include <QLabel>
#include <QTextBrowser>
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>

#include "MessageView.h"
#include "ui_MessageView.h"


MessageView::MessageView(QWidget *parent) : QWidget(parent), ui(new Ui::MessageView)
{
    ui->setupUi(this);
    ui->attachmentList->setVisible(false);

    connect(ui->backgroundButton, &QPushButton::clicked, this, &MessageView::onBackgroundClicked);
    connect(ui->replyButton, &QPushButton::clicked, this, &MessageView::onReplyClicked);
    connect(ui->replyAllButton, &QPushButton::clicked, this, &MessageView::onReplyAllClicked);
    connect(ui->forwardButton, &QPushButton::clicked, this, &MessageView::onForwardClicked);
    connect(ui->otherButton, &QPushButton::clicked, this, &MessageView::onOtherClicked);
    connect(ui->attachmentList, &QListWidget::itemDoubleClicked, this, &MessageView::onAttachmentActivated);
}

MessageView::~MessageView()
{
    delete ui;
}

void MessageView::setMessageData(EmailMessage message)
{
    m_message = message;
    ui->subject->setText(message.subject);
    ui->senderEmail->setText(message.from);
    ui->receiverEmail->setText(message.to);
    QString format = "M/d/yyyy h:mm AP";
    QDateTime dateTime = QDateTime::fromString(message.date.toString(), format);
    ui->timestamp->setText(dateTime.toString(format));
}

void MessageView::setMessageBody(const QString &bodyHtml, const QString &bodyText)
{
    if (bodyHtml.isEmpty()) {
        ui->messageView->setPlainText(bodyText.isEmpty() ? tr("(no message)") : bodyText);
        //ui->messageView->setPlainText(bodyText);
    } else {
        ui->messageView->setHtml(bodyHtml);
    }
}

void MessageView::setAttachments(const QList<MimePart> &attachments)
{
    m_attachments = attachments;
    ui->attachmentList->clear();
    ui->attachmentList->setVisible(!attachments.isEmpty());

    for (int i = 0; i < attachments.size(); ++i) {
        const MimePart &part = attachments.at(i);
        QString name = part.filename();
        if (name.isEmpty())
            name = tr("attachment-%1").arg(i + 1);

        const double kb = part.body.size() / 1024.0;
        auto *item = new QListWidgetItem(tr("%1 (%2 KB)").arg(name).arg(kb, 0, 'f', 1));
        item->setData(Qt::UserRole, i);
        item->setToolTip(tr("Double-click to save"));
        ui->attachmentList->addItem(item);
    }
}

void MessageView::onBackgroundClicked()
{

}

void MessageView::onReplyClicked()
{

}

void MessageView::onReplyAllClicked()
{

}

void MessageView::onForwardClicked()
{

}

void MessageView::onOtherClicked()
{

}

void MessageView::onAttachmentActivated(QListWidgetItem *item)
{
    if (!item)
        return;

    const int index = item->data(Qt::UserRole).toInt();
    if (index < 0 || index >= m_attachments.size())
        return;

    const MimePart &part = m_attachments.at(index);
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
    QMessageBox::information(this, tr("Save Complete"), tr("Attachment saved to %1.").arg(path));
}
