#include <QPushButton>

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

void MainSideBar::mailViewRequested()
{
    emit mailViewRequested();
}

void MainSideBar::calendarViewRequested()
{
    emit calendarViewRequested();
}

void MainSideBar::contactsViewRequested()
{
    emit contactsViewRequested();
}

void MainSideBar::settingsViewRequested()
{
    emit settingsViewRequested();
}

void MainSideBar::refreshStyleSheet(ButtonIndex index)
{
    ui->mailButton->setProperty("active", false);
    ui->calendarButton->setProperty("active", false);
    ui->contactsButton->setProperty("active", false);
    ui->settingsButton->setProperty("active", false);
    switch (index) {
        case ButtonIndex::Mail:
            ui->mailButton->setProperty("active", true);
            break;
        case ButtonIndex::Calendar:
            ui->calendarButton->setProperty("active", true);
            break;
        case ButtonIndex::Contacts:
            ui->contactsButton->setProperty("active", true);
            break;
        case ButtonIndex::Settings:
            ui->settingsButton->setProperty("active", true);
            break;
        default:
            break;
    }

    QString buttonStyle = R"(
        QPushButton {
            background-color: transparent;
            border: none;
            color: #b0b0b0;
            padding: 6px 10px;
            font-size: 16px;
        }
        QPushButton:hover {
            color: #ffffff;
        }
        QPushButton[active="true"] {
            color: #ffffff;
            border-left: 3px solid #0078d4;
            font-weight: bold;
        }
    )";

    ui->mailButton->setStyleSheet(buttonStyle);
    ui->calendarButton->setStyleSheet(buttonStyle);
    ui->contactsButton->setStyleSheet(buttonStyle);
    ui->settingsButton->setStyleSheet(buttonStyle);
}
