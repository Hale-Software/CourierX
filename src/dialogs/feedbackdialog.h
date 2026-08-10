#pragma once

#include <QDialog>


QT_BEGIN_NAMESPACE

namespace Ui {
    class FeedbackDialog;
}

QT_END_NAMESPACE

class FeedbackDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FeedbackDialog(QWidget *parent = nullptr);

    ~FeedbackDialog() override;

private:
    Ui::FeedbackDialog *ui;
};

