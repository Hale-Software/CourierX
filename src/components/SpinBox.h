#pragma once

#include <QSpinBox>
#include <QWheelEvent>

/*!
    @class SpinBox

    @brief Custom QSpinBox that implements custom
    functionality. (i.e. ignores mouse wheel)

 */


class SpinBox : public QSpinBox
{
    Q_OBJECT
public:
    explicit SpinBox(QWidget* parent = nullptr) : QSpinBox(parent) {}

protected:
    void wheelEvent(QWheelEvent* event) override
    {
        event->ignore();
    }

};
