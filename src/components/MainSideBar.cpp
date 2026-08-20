#include <QPushButton>
#include <QIcon>
#include <QStyle>

#include "MainSideBar.h"
#include "ui_MainSideBar.h"


MainSideBar::MainSideBar(QWidget *parent) : QWidget(parent), ui(new Ui::MainSideBar)
{
    ui->setupUi(this);

    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->mailButton, &QPushButton::clicked, this, &MainSideBar::mailViewRequested);
    connect(ui->calendarButton, &QPushButton::clicked, this, &MainSideBar::calendarViewRequested);
    connect(ui->contactsButton, &QPushButton::clicked, this, &MainSideBar::contactsViewRequested);
    connect(ui->settingsButton, &QPushButton::clicked, this, &MainSideBar::settingsViewRequested);

    refreshStyleSheet(SideBarButtonIndex::Mail);
}

MainSideBar::~MainSideBar()
{
    delete ui;
}

void MainSideBar::setMailButtonSelected()
{
    refreshStyleSheet(SideBarButtonIndex::Mail);
}

void MainSideBar::setCalendarButtonSelected()
{
    refreshStyleSheet(SideBarButtonIndex::Calendar);
}

void MainSideBar::setContactsButtonSelected()
{
    refreshStyleSheet(SideBarButtonIndex::Contacts);
}

void MainSideBar::setSettingsButtonSelected()
{
    refreshStyleSheet(SideBarButtonIndex::Settings);
}

void MainSideBar::refreshStyleSheet(const SideBarButtonIndex index)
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
        case SideBarButtonIndex::Mail:
            ui->mailButton->setProperty("active", true);
            ui->mailButton->setIcon(QIcon(":/icons/envelope-cyan.png"));
            break;
        case SideBarButtonIndex::Calendar:
            ui->calendarButton->setProperty("active", true);
            ui->calendarButton->setIcon(QIcon(":/icons/calendar-cyan.png"));
            break;
        case SideBarButtonIndex::Contacts:
            ui->contactsButton->setProperty("active", true);
            ui->contactsButton->setIcon(QIcon(":/icons/contact-book-cyan.png"));
            break;
        case SideBarButtonIndex::Settings:
            ui->settingsButton->setProperty("active", true);
            ui->settingsButton->setIcon(QIcon(":/icons/settings-cyan.png"));
            break;
        default:
            break;
    }

    ui->mailButton->style()->unpolish(ui->mailButton);
    ui->mailButton->style()->polish(ui->mailButton);
    ui->calendarButton->style()->unpolish(ui->calendarButton);
    ui->calendarButton->style()->polish(ui->calendarButton);
    ui->contactsButton->style()->unpolish(ui->contactsButton);
    ui->contactsButton->style()->polish(ui->contactsButton);
    ui->settingsButton->style()->unpolish(ui->settingsButton);
    ui->settingsButton->style()->polish(ui->settingsButton);
/*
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
    */
}
