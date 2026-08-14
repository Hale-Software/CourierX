#include <QLineEdit>
#include <QPushButton>
#include <QMouseEvent>
#include <QIcon>

#include "TitleBar.h"

#include <QWindow>

#include "ui_TitleBar.h"


TitleBar::TitleBar(QWidget *parent, const bool refreshEnabled, const bool undoEnabled, const bool redoEnabled,
    const bool searchEnabled, const bool windowMaximized)
    : QWidget(parent),
      ui(new Ui::TitleBar),
      m_refreshEnabled(refreshEnabled),
      m_undoEnabled(undoEnabled),
      m_redoEnabled(redoEnabled),
      m_searchEnabled(searchEnabled),
      m_windowMaximized(windowMaximized)
{
    ui->setupUi(this);

    ui->alertButton->hide();

    QString buttonStyle = "QPushButton {"
                          "   background: transparent;"
                          "   color: #ffffff;"
                          "   border: none;"
                          "   width: 45px;"
                          "   height: 35px;"
                          "}"
                          "QPushButton:hover {"
                          "   background-color: #3f3f46;"
                          "}";

    ui->refreshButton->setStyleSheet(buttonStyle);
    ui->undoButton->setStyleSheet(buttonStyle);
    ui->redoButton->setStyleSheet(buttonStyle);
    ui->alertButton->setStyleSheet(buttonStyle);
    ui->settingsButton->setStyleSheet(buttonStyle);
    ui->minimizeButton->setStyleSheet(buttonStyle);
    ui->maximizeButton->setStyleSheet(buttonStyle);

    if (m_windowMaximized) {
        ui->maximizeButton->setIcon(QIcon(":/icons/unmaximize-white.png"));
    } else {
        ui->maximizeButton->setIcon(QIcon(":/icons/maximize-white.png"));
    }

    ui->closeButton->setStyleSheet(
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

    ui->refreshButton->setEnabled(m_refreshEnabled);
    ui->undoButton->setEnabled(m_undoEnabled);
    ui->redoButton->setEnabled(m_redoEnabled);
    ui->searchTextBox->setEnabled(m_searchEnabled);

    connect(ui->refreshButton, &QPushButton::clicked, this, &TitleBar::refreshRequested);
    connect(ui->undoButton, &QPushButton::clicked, this, &TitleBar::undoRequested);
    connect(ui->redoButton, &QPushButton::clicked, this, &TitleBar::redoRequested);
    connect(ui->searchTextBox, &QLineEdit::textChanged, this, &TitleBar::searchTextBox_TextChanged);
    connect(ui->alertButton, &QPushButton::clicked, this, &TitleBar::showAlertDialog);
    connect(ui->settingsButton, &QPushButton::clicked, this, &TitleBar::showSettingsDialog);
    connect(ui->minimizeButton, &QPushButton::clicked, this, &TitleBar::minimizeRequested);
    connect(ui->maximizeButton, &QPushButton::clicked, this, &TitleBar::maximizeRequested);
    connect(ui->closeButton, &QPushButton::clicked, this, &TitleBar::closeRequested);
}

TitleBar::~TitleBar()
{
    delete ui;
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        window()->windowHandle()->startSystemMove();
    }
    QWidget::mousePressEvent(event);
}

void TitleBar::setRefreshEnabled(bool enable)
{
    m_refreshEnabled = enable;
    ui->refreshButton->setEnabled(m_refreshEnabled);
}

void TitleBar::setUndoEnabled(bool enable)
{
    m_undoEnabled = enable;
    ui->undoButton->setEnabled(m_undoEnabled);
}

void TitleBar::setRedoEnabled(bool enable)
{
    m_redoEnabled = enable;
    ui->redoButton->setEnabled(m_redoEnabled);
}

void TitleBar::setSearchEnabled(bool enable)
{
    m_searchEnabled = enable;
    ui->searchTextBox->setEnabled(m_searchEnabled);
    if (!m_searchEnabled)
        ui->searchTextBox->clear();
}

void TitleBar::clearSearch()
{
    ui->searchTextBox->clear();
}

void TitleBar::showAlert(const QString &text)
{
    ui->alertButton->show();
}

void TitleBar::setWindowMaximized(bool maximized)
{
    m_windowMaximized = maximized;
    if (m_windowMaximized) {
        ui->maximizeButton->setIcon(QIcon(":/icons/unmaximize-white.png"));
    } else {
        ui->maximizeButton->setIcon(QIcon(":/icons/maximize-white.png"));
    }
}

void TitleBar::searchTextBox_TextChanged(const QString &searchText)
{
    if (searchText.isEmpty()) {
        emit searchCleared();
    } else {
        emit searchRequested(searchText);
    }
}
