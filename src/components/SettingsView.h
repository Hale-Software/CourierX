#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE
namespace Ui { class SettingsView; }
QT_END_NAMESPACE

class SettingsView : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsView(QWidget *parent = nullptr);
    ~SettingsView() override;

private:
    Ui::SettingsView *ui;

};
