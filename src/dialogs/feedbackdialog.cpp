#include "FeedbackDialog.h"
#include "ui_FeedbackDialog.h"


FeedbackDialog::FeedbackDialog(QWidget *parent) : QDialog(parent), ui(new Ui::FeedbackDialog)
{
    ui->setupUi(this);
}

FeedbackDialog::~FeedbackDialog()
{
    delete ui;
}
