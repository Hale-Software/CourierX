#pragma once

#include <QDialog>


QT_BEGIN_NAMESPACE

namespace Ui {
    class AddAccountDialog;
}

QT_END_NAMESPACE

class AddAccountDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AddAccountDialog(QWidget *parent = nullptr);

    ~AddAccountDialog() override;

private:
    Ui::AddAccountDialog *ui;
};

