#include <QLabel>
#include <QVBoxLayout>
#include <QScreen>
#include <QGuiApplication>

#include "SplashScreen.h"


SplashScreen::SplashScreen(QWidget *parent) : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::SplashScreen  | Qt::WindowStaysOnTopHint);
    setFixedSize(360, 200);

    auto *layout = new QVBoxLayout(this);
    auto *logo = new QLabel(this);
    logo->setPixmap(QPixmap(":/icons/icon-prototype.png").scaled(96, 96, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    layout->addWidget(logo);

    m_statusLabel = new QLabel(tr("Starting CourierX..."), this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_statusLabel);

    const QRect screenGeometry = QGuiApplication::primaryScreen()->geometry();
    move(screenGeometry.center() - rect().center());
}

void SplashScreen::setStatusText(const QString &text)
{
    m_statusLabel->setText(text);
}
