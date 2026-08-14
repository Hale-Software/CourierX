#pragma once

#include <QWidget>


class QLabel;
class QPushButton;
class QStackedWidget;
class QProgressBar;
class QSlider;
class QDebug;

QT_BEGIN_NAMESPACE

namespace Ui {
    class StatusBar;
}

QT_END_NAMESPACE

class StatusBar : public QWidget
{
    Q_OBJECT

public:
    explicit StatusBar(QWidget *parent = nullptr);
    ~StatusBar() override;

signals:
    void zoomChanged(double zoom);
    void normalViewRequested();
    void readingViewRequested();
    void logViewerRequested();

public slots:
    void clearMessage();
    void showMessage(const QString &message);
    void setHasSendReceiveError(bool hasError);
    void isSendingReceiving(bool isSending);
    void setSendingReceivingProgress(int progress);
    void setConnectionStatus(const QString &status);
    void setZoom(double zoom);
    void setProgress(int current, int total);

private slots:
    void onSendReceiveMessageClicked();
    void onConnectionStatusClicked();
    void onZoomChanged(int value);

private:
    Ui::StatusBar *ui;
    bool m_hasSendReceiveError = false;
    bool m_isSending = false;

};
