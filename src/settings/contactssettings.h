#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class ContactsSettings;
}

QT_END_NAMESPACE

class ContactsSettings : public QWidget
{
    Q_OBJECT
public:
    explicit ContactsSettings(QWidget *parent = nullptr);
    ~ContactsSettings() override;

private:
    Ui::ContactsSettings *ui;

};
