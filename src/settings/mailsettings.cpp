#include "MailSettings.h"
#include "ui_MailSettings.h"


MailSettings::MailSettings(QWidget *parent) : QWidget(parent), ui(new Ui::MailSettings)
{
    ui->setupUi(this);
}

MailSettings::~MailSettings()
{
    delete ui;
}
