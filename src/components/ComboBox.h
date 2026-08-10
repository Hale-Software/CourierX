#pragma once

#include <QComboBox>
#include <QWheelEvent>

/*!
    @class ComboBox

    @brief Custom QComboBox that implements custom
    functionality. (i.e. ignores mouse wheel.)

 */


class ComboBox : public QComboBox
{
    Q_OBJECT
public:
    explicit ComboBox(QWidget* parent = nullptr) : QComboBox(parent) {}

protected:
    void wheelEvent(QWheelEvent* event) override
    {
        event->ignore();
    }

};
