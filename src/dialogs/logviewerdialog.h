#pragma once

#include <QDialog>


QT_BEGIN_NAMESPACE

namespace Ui {
    class LogViewerDialog;
}

QT_END_NAMESPACE

class LogViewerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LogViewerDialog(QWidget *parent = nullptr);

    ~LogViewerDialog() override;

private:
    Ui::LogViewerDialog *ui;
};

