#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QProgressBar>
#include <QSlider>
#include <QDebug>

#include "StatusBar.h"
#include "ui_StatusBar.h"


StatusBar::StatusBar(QWidget *parent) : QWidget(parent), ui(new Ui::StatusBar)
{
    ui->setupUi(this);
    this->setFixedHeight(24);
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: black; ");

    connect(ui->sendReceiveMessage, &QPushButton::clicked, this, &StatusBar::onSendReceiveMessageClicked);
}

StatusBar::~StatusBar()
{
    delete ui;
}

void StatusBar::clearMessage()
{
    ui->message->setText("");
}

void StatusBar::showMessage(const QString &message)
{
    ui->message->setText(message);
}

void StatusBar::setHasSendReceiveError(bool hasError)
{
    if (!m_isSending) {
        m_hasSendReceiveError = hasError;
        if (hasError) {
            ui->sendReceiveWidget->setCurrentIndex(1);
        } else {
            ui->sendReceiveWidget->setCurrentIndex(0);
        }
    }
}

void StatusBar::isSendingReceiving(bool isSending)
{
    m_isSending = isSending;
    if (isSending) {
        ui->sendReceiveWidget->setCurrentIndex(2);
    } else if (m_hasSendReceiveError) {
        ui->sendReceiveWidget->setCurrentIndex(1);
    } else {
        ui->sendReceiveWidget->setCurrentIndex(0);
    }
}

void StatusBar::setSendingReceivingProgress(int progress)
{
    ui->sendReceiveProgress->setValue(progress);
}

void StatusBar::setConnectionStatus(const QString &status)
{

}

void StatusBar::setZoom(double zoom)
{

}

void StatusBar::onSendReceiveMessageClicked()
{

}

void StatusBar::onConnectionStatusClicked()
{

}

void StatusBar::onZoomChanged(int value)
{

}
