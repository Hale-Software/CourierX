#include "SettingsDialog.h"
#include "ui_SettingsDialog.h"


SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent), ui(new Ui::SettingsDialog)
{
    ui->setupUi(this);
}

SettingsDialog::~SettingsDialog()
{
    delete ui;
}

void SettingsDialog::onSearchText_Changed(const QString &text) {}

void SettingsDialog::onSearchTextClear_Clicked() {}

void SettingsDialog::onAccountsButton_Clicked() {}

void SettingsDialog::onDataFilesButton_Clicked() {}

void SettingsDialog::onGeneralButton_Clicked() {}

void SettingsDialog::onMailButton_Clicked() {}

void SettingsDialog::onCalendarButton_Clicked() {}

void SettingsDialog::onContactsButton_Clicked() {}

void SettingsDialog::onAdvancedButton_Clicked() {}
