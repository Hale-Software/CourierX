#include "LogUploadDialog.h"
#include "ui_LogUploadDialog.h"


LogUploadDialog::LogUploadDialog(QWidget *parent) : QDialog(parent), ui(new Ui::LogUploadDialog)
{
    ui->setupUi(this);
}

LogUploadDialog::~LogUploadDialog()
{
    delete ui;
}
