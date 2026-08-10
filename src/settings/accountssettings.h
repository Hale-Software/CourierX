#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class AccountsSettings;
}

QT_END_NAMESPACE

class AccountsSettings : public QWidget
{
    Q_OBJECT
public:
    explicit AccountsSettings(QWidget *parent = nullptr);
    ~AccountsSettings() override;

private:
    Ui::AccountsSettings *ui;

};
