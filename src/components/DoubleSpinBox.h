#pragma once

#include <QDoubleSpinBox>
#include <QWheelEvent>

/*!
    @class DoubleSpinBox

    @brief Custom QDoubleSpinBox that implements custom
    functionality. (i.e. ignores mouse wheel)

 */


class DoubleSpinBox : public QDoubleSpinBox
{
    Q_OBJECT
public:
    explicit DoubleSpinBox(QWidget* parent = nullptr) : QDoubleSpinBox(parent) {}

protected:
    void wheelEvent(QWheelEvent* event) override
    {
        event->ignore();
    }

};
