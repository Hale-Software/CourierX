#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class CalendarView;
}

QT_END_NAMESPACE

class CalendarView : public QWidget
{
    Q_OBJECT

public:
    explicit CalendarView(QWidget *parent = nullptr);

    ~CalendarView() override;

private:
    Ui::CalendarView *ui;
};

