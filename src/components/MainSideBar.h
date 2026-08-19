#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE
namespace Ui { class MainSideBar; }
QT_END_NAMESPACE

class MainSideBar : public QWidget
{
    Q_OBJECT
public:
    explicit MainSideBar(QWidget *parent = nullptr);
    ~MainSideBar() override;

    void setMailButtonSelected();
    void setCalendarButtonSelected();
    void setContactsButtonSelected();
    void setSettingsButtonSelected();

signals:
    void mailViewRequested();
    void calendarViewRequested();
    void contactsViewRequested();
    void settingsViewRequested();

private:
    enum ButtonIndex
    {
        Mail,
        Calendar,
        Contacts,
        Settings
    };

    void refreshStyleSheet(ButtonIndex index);

    Ui::MainSideBar *ui;

};
