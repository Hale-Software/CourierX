#include <QScreen>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QWindow>
#include <QPushButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QIcon>
#include <QFont>

#include "SplashScreenWidget.h"


SplashScreenWidget::SplashScreenWidget(const QString &appName,
                                       const QString &companyName,
                                       const QString &appVersion,
                                       const QString &compileYear,
                                       QWidget *parent)
    : QWidget(parent),
      m_appName(appName),
      m_companyName(companyName),
      m_appVersion(appVersion),
      m_compileYear(compileYear)
{
    setFixedSize(400, 300);
    setWindowTitle(appName);
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinMaxButtonsHint);
    setAttribute(Qt::WA_TranslucentBackground, true);

    m_invisibleWidget = new QWidget(this);
    m_outerLayout = new QVBoxLayout(m_invisibleWidget);
    m_outerLayout->setContentsMargins(0, 0, 0, 0);

    m_windowContainer = new QFrame(this);
    m_windowContainer->setObjectName("WindowContainer");
    m_windowContainer->setFixedSize(400, 300);
    m_windowContainer->setStyleSheet(
            "QFrame#WindowContainer {"
            "   background-color: #1e1e1e;"
            "   border: 1px solid #3f3f46;"
            "   border-radius: 12px;"
            "}"
        );

    m_innerLayout = new QVBoxLayout(m_windowContainer);
    m_innerLayout->setContentsMargins(0, 0, 0, 0);
    m_innerLayout->setSpacing(0);

    buildTitleBar();
    buildCentralLayout();
    buildStatusBar();

    m_innerLayout->setStretch(1, 1);
    m_outerLayout->addWidget(m_windowContainer);

    const QRect screenGeometry = QGuiApplication::primaryScreen()->geometry();
    move(screenGeometry.center() - rect().center());
}

void SplashScreenWidget::setStatusMessage(const QString &message)
{
    m_status->setText(message);
}

void SplashScreenWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && event->position().y() < 35) {
        this->windowHandle()->startSystemMove();
        event->accept();
    } else {
        QWidget::mousePressEvent(event);
    }
}

void SplashScreenWidget::buildTitleBar()
{
    m_titleBarLayout = new QHBoxLayout(m_windowContainer);
    m_titleBarLayout->setContentsMargins(10, 0, 0, 0);
    m_titleBarLayout->setSpacing(0);

    m_applicationName = new QLabel(m_appName, this);
    QFont nameFont = m_applicationName->font();
    nameFont.setPointSize(14);
    nameFont.setWeight(QFont::DemiBold);
    m_applicationName->setFont(nameFont);
    m_titleBarLayout->addWidget(m_applicationName);

    m_titleBarLayout->addStretch(1);

    m_windowButtonsLayout = new QHBoxLayout(m_windowContainer);
    m_windowButtonsLayout->setContentsMargins(0, 0, 0, 0);
    m_windowButtonsLayout->setSpacing(0);

    m_minimizeButton = new QPushButton(QIcon(":/icons/minus-white.png"), "", this);
    m_minimizeButton->setObjectName("minimizeButton");
    m_minimizeButton->setIconSize(QSize(16, 16));
    m_minimizeButton->setStyleSheet(
            "QPushButton {"
            "   background: transparent;"
            "   color: #ffffff;"
            "   border: none;"
            "   width: 45px;"
            "   height: 35px;"
            "}"
            "QPushButton:hover {"
            "   background-color: #3f3f46;"
            "}"
        );
    m_windowButtonsLayout->addWidget(m_minimizeButton);

    m_closeButton = new QPushButton(QIcon(":/icons/close-white.png"), "", this);
    m_closeButton->setObjectName("closeButton");
    m_closeButton->setIconSize(QSize(16, 16));
    m_closeButton->setStyleSheet(
            "QPushButton {"
            "   background: transparent;"
            "   color: #ffffff;"
            "   border: none;"
            "   border-top-right-radius: 12px;"
            "   width: 45px;"
            "   height: 35px;"
            "}"
            "QPushButton:hover {"
            "   background-color: #e81123;"
            "}"
        );
    m_windowButtonsLayout->addWidget(m_closeButton);

    m_titleBarLayout->addLayout(m_windowButtonsLayout);
    m_innerLayout->addLayout(m_titleBarLayout);

    connect(m_minimizeButton, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(m_closeButton, &QPushButton::clicked, this, [this]() { emit quitRequested(); });
}

void SplashScreenWidget::buildCentralLayout()
{
    m_contentLayout = new QVBoxLayout(m_windowContainer);
    m_contentLayout->setContentsMargins(0, 0, 0, 0);
    m_contentLayout->setSpacing(6);
    m_contentLayout->addStretch(1);

    m_logo = new QLabel(this);
    m_logo->setPixmap(QPixmap(":/icons/icon.png").scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_logo->setAlignment(Qt::AlignCenter);
    m_contentLayout->addWidget(m_logo);

    m_copyright = new QLabel(QString(u8"© " + m_compileYear + " " + m_companyName), this);
    m_copyright->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    QFont copyrightFont = m_copyright->font();
    copyrightFont.setPointSize(11);
    m_copyright->setFont(copyrightFont);
    m_contentLayout->addWidget(m_copyright);

    m_contentLayout->addStretch(1);
    m_innerLayout->addLayout(m_contentLayout);
}

void SplashScreenWidget::buildStatusBar()
{
    m_statusBarLayout = new QHBoxLayout(m_windowContainer);
    m_statusBarLayout->setContentsMargins(9, 0, 9, 6);
    m_statusBarLayout->setSpacing(6);

    m_status = new QLabel("Starting CourierX...", this);
    m_status->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_statusBarLayout->addWidget(m_status);

    m_statusBarLayout->addStretch(1);

    m_version = new QLabel(m_appVersion, this);
    m_version->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_version->setStyleSheet("color: #6d6d73;");
    m_statusBarLayout->addWidget(m_version);

    m_innerLayout->addLayout(m_statusBarLayout);
}
