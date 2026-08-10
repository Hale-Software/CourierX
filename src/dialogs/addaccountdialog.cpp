#include "AddAccountDialog.h"
#include "ui_AddAccountDialog.h"


AddAccountDialog::AddAccountDialog(QWidget *parent) : QDialog(parent), ui(new Ui::AddAccountDialog)
{
    ui->setupUi(this);
}

AddAccountDialog::~AddAccountDialog()
{
    delete ui;
}
