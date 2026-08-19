#include <QPushButton>
#include <QIcon>

#include "MainSideBar.h"
#include "ui_MainSideBar.h"


MainSideBar::MainSideBar(QWidget *parent) : QWidget(parent), ui(new Ui::MainSideBar)
{
    ui->setupUi(this);

    connect(ui->mailButton, &QPushButton::clicked, this, &MainSideBar::mailViewRequested);
    connect(ui->calendarButton, &QPushButton::clicked, this, &MainSideBar::calendarViewRequested);
    connect(ui->contactsButton, &QPushButton::clicked, this, &MainSideBar::contactsViewRequested);
    connect(ui->settingsButton, &QPushButton::clicked, this, &MainSideBar::settingsViewRequested);

    refreshStyleSheet(ButtonIndex::Mail);
}

MainSideBar::~MainSideBar()
{
    delete ui;
}

void MainSideBar::setMailButtonSelected()
{
    refreshStyleSheet(ButtonIndex::Mail);
}

void MainSideBar::setCalendarButtonSelected()
{
    refreshStyleSheet(ButtonIndex::Calendar);
}

void MainSideBar::setContactsButtonSelected()
{
    refreshStyleSheet(ButtonIndex::Contacts);
}

void MainSideBar::setSettingsButtonSelected()
{
    refreshStyleSheet(ButtonIndex::Settings);
}

void MainSideBar::refreshStyleSheet(const ButtonIndex index)
{
    ui->mailButton->setProperty("active", false);
    ui->calendarButton->setProperty("active", false);
    ui->contactsButton->setProperty("active", false);
    ui->settingsButton->setProperty("active", false);
    ui->mailButton->setIcon(QIcon(":/icons/envelope-white.png"));
    ui->calendarButton->setIcon(QIcon(":/icons/calendar-white.png"));
    ui->contactsButton->setIcon(QIcon(":/icons/contact-book-white.png"));
    ui->settingsButton->setIcon(QIcon(":/icons/settings-white.png"));

    switch (index) {
        case ButtonIndex::Mail:
            ui->mailButton->setProperty("active", true);
            ui->mailButton->setIcon(QIcon(":/icons/envelope-cyan.png"));
            break;
        case ButtonIndex::Calendar:
            ui->calendarButton->setProperty("active", true);
            ui->calendarButton->setIcon(QIcon(":/icons/calendar-cyan.png"));
            break;
        case ButtonIndex::Contacts:
            ui->contactsButton->setProperty("active", true);
            ui->contactsButton->setIcon(QIcon(":/icons/contact-book-cyan.png"));
            break;
        case ButtonIndex::Settings:
            ui->settingsButton->setProperty("active", true);
            ui->settingsButton->setIcon(QIcon(":/icons/settings-cyan.png"));
            break;
        default:
            break;
    }

    QString buttonStyle = R"(
        QPushButton {
            background-color: transparent;
            border: none;
            padding: 6px 10px;
        }
        QPushButton:hover {
            background-color: #3F3F46;
        }
        QPushButton[active="true"] {
            border-left: 3px solid #0078d4;
            border-top-right-radius: 6px;
            border-bottom-right-radius: 6px;
            font-weight: bold;
        }
        QPushButton[active="false"] {
            border-left: 3px solid transparent;
            border-radius: 6px;
            font-weight: bold;
        }
    )";

    ui->mailButton->setStyleSheet(buttonStyle);
    ui->calendarButton->setStyleSheet(buttonStyle);
    ui->contactsButton->setStyleSheet(buttonStyle);
    ui->settingsButton->setStyleSheet(buttonStyle);
}
