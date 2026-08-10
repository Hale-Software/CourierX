#pragma once

#include <QDialog>


QT_BEGIN_NAMESPACE
namespace Ui {
    class ReleaseNotesDialog;
}
QT_END_NAMESPACE

class ReleaseNotesDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ReleaseNotesDialog(QWidget *parent = nullptr);
    ~ReleaseNotesDialog() override;

private:
    Ui::ReleaseNotesDialog *ui;

};
