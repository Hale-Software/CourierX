#include "AdvancedSettings.h"
#include "ui_AdvancedSettings.h"


AdvancedSettings::AdvancedSettings(QWidget *parent) : QWidget(parent), ui(new Ui::AdvancedSettings)
{
    ui->setupUi(this);
}

AdvancedSettings::~AdvancedSettings()
{
    delete ui;
}
