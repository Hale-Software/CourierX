#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
class MailSettings;
}

QT_END_NAMESPACE

class MailSettings : public QWidget
{
    Q_OBJECT
public:
    explicit MailSettings(QWidget *parent = nullptr);
    ~MailSettings() override;

private:
    Ui::MailSettings *ui;

};
