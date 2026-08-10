#pragma once

#include <QDialog>


QT_BEGIN_NAMESPACE

namespace Ui {
    class ErrorDialog;
}

QT_END_NAMESPACE

class ErrorDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ErrorDialog(QWidget *parent = nullptr);

    ~ErrorDialog() override;

private:
    Ui::ErrorDialog *ui;
};

