#include "ContactsSettings.h"
#include "ui_ContactsSettings.h"


ContactsSettings::ContactsSettings(QWidget *parent) : QWidget(parent), ui(new Ui::ContactsSettings)
{
    ui->setupUi(this);
}

ContactsSettings::~ContactsSettings()
{
    delete ui;
}
