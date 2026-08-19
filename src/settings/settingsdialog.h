#pragma once

#include <QDialog>


QT_BEGIN_NAMESPACE
namespace Ui { class SettingsDialog; }
QT_END_NAMESPACE

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget *parent = nullptr);
    ~SettingsDialog() override;

private slots:
    void onSearchText_Changed(const QString &text);
    void onSearchTextClear_Clicked();
    void onAccountsButton_Clicked();
    void onDataFilesButton_Clicked();
    void onGeneralButton_Clicked();
    void onMailButton_Clicked();
    void onCalendarButton_Clicked();
    void onContactsButton_Clicked();
    void onAdvancedButton_Clicked();

private:
    Ui::SettingsDialog *ui;

};
