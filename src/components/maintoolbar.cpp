#include "MainToolBar.h"
#include "ui_MainToolBar.h"


MainToolBar::MainToolBar(QWidget *parent) : QWidget(parent), ui(new Ui::MainToolBar)
{
    ui->setupUi(this);
}

MainToolBar::~MainToolBar()
{
    delete ui;
}
