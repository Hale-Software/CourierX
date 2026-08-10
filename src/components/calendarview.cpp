#include "CalendarView.h"
#include "ui_CalendarView.h"


CalendarView::CalendarView(QWidget *parent) : QWidget(parent), ui(new Ui::CalendarView)
{
    ui->setupUi(this);
}

CalendarView::~CalendarView()
{
    delete ui;
}
