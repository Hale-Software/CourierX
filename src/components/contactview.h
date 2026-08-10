#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class ContactView;
}

QT_END_NAMESPACE

class ContactView : public QWidget
{
    Q_OBJECT

public:
    explicit ContactView(QWidget *parent = nullptr);

    ~ContactView() override;

private:
    Ui::ContactView *ui;
};

