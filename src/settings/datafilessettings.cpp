#include "DataFilesSettings.h"
#include "ui_DataFilesSettings.h"


DataFilesSettings::DataFilesSettings(QWidget *parent) : QWidget(parent), ui(new Ui::DataFilesSettings)
{
    ui->setupUi(this);
}

DataFilesSettings::~DataFilesSettings()
{
    delete ui;
}
