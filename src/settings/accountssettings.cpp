#include "AccountsSettings.h"
#include "ui_AccountsSettings.h"


AccountsSettings::AccountsSettings(QWidget *parent) : QWidget(parent), ui(new Ui::AccountsSettings)
{
    ui->setupUi(this);
}

AccountsSettings::~AccountsSettings()
{
    delete ui;
}
