#pragma once

#include <QDialog>


QT_BEGIN_NAMESPACE

namespace Ui {
    class LogUploadDialog;
}

QT_END_NAMESPACE

class LogUploadDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LogUploadDialog(QWidget *parent = nullptr);

    ~LogUploadDialog() override;

private:
    Ui::LogUploadDialog *ui;
};

