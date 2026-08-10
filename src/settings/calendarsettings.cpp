#include "CalendarSettings.h"
#include "ui_CalendarSettings.h"


CalendarSettings::CalendarSettings(QWidget *parent) : QWidget(parent), ui(new Ui::CalendarSettings)
{
    ui->setupUi(this);
}

CalendarSettings::~CalendarSettings()
{
    delete ui;
}
