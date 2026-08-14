#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QProgressBar>
#include <QSlider>
#include <QStyleFactory>
#include <QDebug>

#include "StatusBar.h"
#include "ui_StatusBar.h"


StatusBar::StatusBar(QWidget *parent) : QWidget(parent), ui(new Ui::StatusBar)
{
    ui->setupUi(this);
    this->setFixedHeight(24);
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: black; ");

    //ui->sendReceiveProgress->setStyle(QStyleFactory::create("Fusion"));

    connect(ui->sendReceiveMessage, &QPushButton::clicked, this, &StatusBar::onSendReceiveMessageClicked);

    ui->sendReceiveProgress->setTextVisible(false);
    ui->sendReceiveProgress->setStyleSheet(
        "QProgressBar {"
        "   border: 1px solid #555555;"
        "   background-color: #000000;"
        "   padding: 1px;"
        "}"
        "QProgressBar::chunk {"
        "   background-color: #ffffff;"
        "   width: 6px;"
        "   margin: 1px;"
        "}"
    );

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
    ui->zoomSlider->setStyleSheet(
        "QSlider::groove:horizontal {"
        "   height: 1px;"
        "   background: #6e6e6e;"
        "}"
        "QSlider::sub-page:horizontal {"
        "   background: #9e9e9e;"
        "   height: 1px;"
        "}"
        "QSlider::add-page:horizontal {"
        "   background: #4a4a4a;"
        "   height: 1px;"
        "}"
        "QSlider::handle:horizontal {"
        "   background: #ffffff;"
        "   border: none;"
        "   width: 9px;"
        "   height: 9px;"
        "   margin: -4px 0;"
        "   border-radius: 4px;"
        "}"
        "QSlider::handle:horizontal:hover {"
        "   background: #d0d0d0;"
        "}"
    );

    const QString zoomButtonStyle =
        "QPushButton {"
        "   background: transparent;"
        "   border: none;"
        "   color: #9e9e9e;"
        "   font-size: 13px;"
        "   padding: 0px 4px;"
        "}"
        "QPushButton:hover { color: #ffffff; }"
        "QPushButton:disabled { color: #4a4a4a; }";
    //ui->zoomOutButton->setText(QStringLiteral("\u2212")); // minus sign, not a hyphen
    //ui->zoomInButton->setText(QStringLiteral("+"));
    ui->zoomOutButton->setStyleSheet(zoomButtonStyle);
    ui->zoomInButton->setStyleSheet(zoomButtonStyle);

    ui->zoomLabel->setStyleSheet("color: #9e9e9e;");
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

void StatusBar::onZoomChanged(int value)
{
    ui->zoomLabel->setText(QStringLiteral("%1%").arg(value));
    emit zoomChanged(value / 100.0);
}
