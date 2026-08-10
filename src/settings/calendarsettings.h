#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class CalendarSettings;
}

QT_END_NAMESPACE

class CalendarSettings : public QWidget
{
    Q_OBJECT
public:
    explicit CalendarSettings(QWidget *parent = nullptr);
    ~CalendarSettings() override;

private:
    Ui::CalendarSettings *ui;

};
