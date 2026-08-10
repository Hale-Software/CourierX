#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class MainToolBar;
}

QT_END_NAMESPACE

class MainToolBar : public QWidget
{
    Q_OBJECT

public:
    explicit MainToolBar(QWidget *parent = nullptr);

    ~MainToolBar() override;

private:
    Ui::MainToolBar *ui;
};

