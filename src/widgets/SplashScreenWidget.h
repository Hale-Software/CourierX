#pragma once

#include <QWidget>


class QHBoxLayout;
class QVBoxLayout;
class QLabel;
class QPushButton;

class SplashScreenWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SplashScreenWidget(QWidget *parent = nullptr);

    void setStatusMessage(const QString &message);

protected:
    void mousePressEvent(QMouseEvent *event) override;

signals:
    void quitRequested();

private:
    void buildTitleBar();
    void buildCentralLayout();
    void buildStatusBar();

    QWidget *m_invisibleWidget = nullptr;
    QVBoxLayout *m_outerLayout = nullptr;
    QFrame *m_windowContainer = nullptr;
    QVBoxLayout *m_innerLayout = nullptr;
    QHBoxLayout *m_titleBarLayout = nullptr;
    QLabel *m_applicationName = nullptr;
    QHBoxLayout *m_windowButtonsLayout = nullptr;
    QPushButton *m_minimizeButton = nullptr;
    QPushButton *m_closeButton = nullptr;
    QVBoxLayout *m_contentLayout = nullptr;
    QLabel *m_logo = nullptr;
    QLabel *m_copyright = nullptr;
    QHBoxLayout *m_statusBarLayout = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_version = nullptr;

};
