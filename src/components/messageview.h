#pragma once

#include <QWidget>


QT_BEGIN_NAMESPACE

namespace Ui {
    class MessageView;
}

QT_END_NAMESPACE

class MessageView : public QWidget
{
    Q_OBJECT

public:
    explicit MessageView(QWidget *parent = nullptr);

    ~MessageView() override;

private:
    Ui::MessageView *ui;
};

