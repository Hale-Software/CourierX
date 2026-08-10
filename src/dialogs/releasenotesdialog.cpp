#include "ReleaseNotesDialog.h"
#include "ui_ReleaseNotesDialog.h"


ReleaseNotesDialog::ReleaseNotesDialog(QWidget *parent) : QDialog(parent), ui(new Ui::ReleaseNotesDialog)
{
    ui->setupUi(this);
}

ReleaseNotesDialog::~ReleaseNotesDialog()
{
    delete ui;
}
