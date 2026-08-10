#include "MessageView.h"
#include "ui_MessageView.h"


MessageView::MessageView(QWidget *parent) : QWidget(parent), ui(new Ui::MessageView)
{
    ui->setupUi(this);
}

MessageView::~MessageView()
{
    delete ui;
}
