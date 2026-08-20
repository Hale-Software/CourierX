#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QProgressBar>
#include <QSlider>
#include <QStyleFactory>
#include <QStyle>
#include <QDebug>

#include "StatusBar.h"
#include "ui_StatusBar.h"


StatusBar::StatusBar(QWidget *parent) : QWidget(parent), ui(new Ui::StatusBar)
{
    ui->setupUi(this);
    this->setFixedHeight(24);
    setAttribute(Qt::WA_StyledBackground, true);

    ui->sendReceiveMessage->setCheckable(true);
    ui->normalView->setCheckable(true);
    ui->readingView->setCheckable(true);
    ui->normalView->setProperty("active", true);
    ui->readingView->setProperty("active", false);
    ui->normalView->style()->unpolish(ui->normalView);
    ui->normalView->style()->polish(ui->normalView);
    ui->readingView->style()->unpolish(ui->readingView);
    ui->readingView->style()->polish(ui->readingView);

    connect(ui->sendReceiveMessage, &QPushButton::clicked, this, &StatusBar::onSendReceiveMessageClicked);

    ui->sendReceiveProgress->setTextVisible(false);

    connect(ui->normalView, &QPushButton::clicked, this, &StatusBar::onNormalViewClicked);
    connect(ui->readingView, &QPushButton::clicked, this, &StatusBar::onReadingViewClicked);

    // --- Zoom control -----------------------------------------------
    // NOTE: assumes the .ui file has a QSlider "zoomSlider", two flat
    // QPushButtons "zoomOutButton"/"zoomInButton", and a QLabel
    // "zoomLabel" -- rename these to match your actual .ui object names.
    ui->zoomSlider->setOrientation(Qt::Horizontal);
    ui->zoomSlider->setMinimum(25);
    ui->zoomSlider->setMaximum(400);
    ui->zoomSlider->setSingleStep(10);
    ui->zoomSlider->setPageStep(10);
    ui->zoomSlider->setValue(100);
    ui->zoomSlider->setFixedWidth(120);

    //ui->zoomOutButton->setText(QStringLiteral("\u2212")); // minus sign, not a hyphen
    //ui->zoomInButton->setText(QStringLiteral("+"));

    ui->zoomLabel->setText(QStringLiteral("100%"));

    connect(ui->zoomSlider, &QSlider::valueChanged, this, &StatusBar::onZoomChanged);
    connect(ui->zoomOutButton, &QPushButton::clicked, this, [this]() {
        ui->zoomSlider->setValue(ui->zoomSlider->value() - ui->zoomSlider->singleStep());
    });
    connect(ui->zoomInButton, &QPushButton::clicked, this, [this]() {
        ui->zoomSlider->setValue(ui->zoomSlider->value() + ui->zoomSlider->singleStep());
    });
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
    m_hasSendReceiveError = hasError;
    if (hasError) {
        ui->sendReceiveMessage->show();
    } else {
        ui->sendReceiveMessage->hide();
    }
}

void StatusBar::isSendingReceiving(bool isSending)
{
    m_isSending = isSending;
    if (isSending) {
        //ui->sendReceiveProgress->show();
    } else {
        //ui->sendReceiveProgress->setValue(0);
    }
}

void StatusBar::setSendingReceivingProgress(int progress)
{
    ui->sendReceiveProgress->setValue(progress);
}

void StatusBar::setConnectionStatus(const QString &status)
{
    ui->connectivity->setText(status);
}

void StatusBar::setZoom(double zoom)
{
    const int percent = qRound(zoom * 100.0);

    // Programmatic updates (e.g. Ctrl+scroll in the view) shouldn't
    // re-emit zoomChanged() back out and risk a feedback loop with
    // whatever called setZoom() in the first place.
    ui->zoomSlider->blockSignals(true);
    ui->zoomSlider->setValue(percent);
    ui->zoomSlider->blockSignals(false);

    ui->zoomLabel->setText(QStringLiteral("%1%").arg(percent));
}

void StatusBar::setProgress(int current, int total)
{
    ui->sendReceiveProgress->setMaximum(total);
    ui->sendReceiveProgress->setValue(current);

    ui->message->setText(QStringLiteral("Downloading %1 / %2...").arg(current).arg(total));
}

void StatusBar::onSendReceiveMessageClicked()
{
    emit logViewerRequested();
}

void StatusBar::onConnectionStatusClicked()
{

}

void StatusBar::onNormalViewClicked()
{
    ui->normalView->setProperty("active", true);
    ui->readingView->setProperty("active", false);
    ui->normalView->style()->unpolish(ui->normalView);
    ui->normalView->style()->polish(ui->normalView);
    ui->readingView->style()->unpolish(ui->readingView);
    ui->readingView->style()->polish(ui->readingView);
    emit normalViewRequested();
}

void StatusBar::onReadingViewClicked()
{
    ui->normalView->setProperty("active", false);
    ui->readingView->setProperty("active", true);
    ui->normalView->style()->unpolish(ui->normalView);
    ui->normalView->style()->polish(ui->normalView);
    ui->readingView->style()->unpolish(ui->readingView);
    ui->readingView->style()->polish(ui->readingView);
    emit readingViewRequested();
}

void StatusBar::onZoomChanged(int value)
{
    ui->zoomLabel->setText(QStringLiteral("%1%").arg(value));
    emit zoomChanged(value / 100.0);
}
