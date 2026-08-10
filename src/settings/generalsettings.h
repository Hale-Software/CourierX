#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class GeneralSettings;
}

QT_END_NAMESPACE

class GeneralSettings : public QWidget
{
    Q_OBJECT
public:
    explicit GeneralSettings(QWidget *parent = nullptr);
    ~GeneralSettings() override;

private:
    Ui::GeneralSettings *ui;

};
