#pragma once

#include <QWidget>


class QLabel;

class SplashScreen : public QWidget
{
    Q_OBJECT
public:
    explicit SplashScreen(QWidget *parent = nullptr);

    void setStatusText(const QString &text);

private:
    QLabel *m_statusLabel;

};
