#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class DataFilesSettings;
}

QT_END_NAMESPACE

class DataFilesSettings : public QWidget
{
    Q_OBJECT
public:
    explicit DataFilesSettings(QWidget *parent = nullptr);
    ~DataFilesSettings() override;

private:
    Ui::DataFilesSettings *ui;

};
