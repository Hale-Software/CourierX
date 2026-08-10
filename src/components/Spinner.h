#pragma once

#include <QWidget>
#include <QTimer>
#include <QColor>


class QPainter;

class Spinner : public QWidget
{
    Q_OBJECT
public:
    // Constructor for "standard" widget behaviour
    // use this constructor if you wish to, e.g. embed your widget in another
    explicit Spinner(QWidget *parent = nullptr,
                     bool centerOnParent = true,
                     bool disableParentWhenSpinning = true);

    // Constructor
    // use this constructor to automatically create a modal ("blocking") spinner
    // on top of the calling widget/window. If a valid parent widget is provided, "centreOnParent"
    // will ensure that QtWaitingSpinner automatically centres itself on it, if not, "centreOnParent"
    // is ignored.
    explicit Spinner(Qt::WindowModality modality,
                     QWidget *parent = nullptr,
                     bool centerOnParent = true,
                     bool disableParentWhenSpinning = true);

public slots:
    void start();
    void stop();

public:
    void setColor(QColor color);
    void setRoundness(qreal roundness);
    void setMinimumTrailOpacity(qreal minimumTrailOpacity);
    void setTrailFadePercentage(qreal trail);
    void setRevolutionsPerSecond(qreal revolutionsPerSecond);
    void setNumberOfLines(int lines);
    void setLineLength(int length);
    void setLineWidth(int width);
    void setInnerRadius(int radius);
    void setText(QString text);

    QColor color() const;
    qreal roundness() const;
    qreal minimumTrailOpacity() const;
    qreal trailFadePercentage() const;
    qreal revolutionsPerSecond() const;
    int numberOfLines() const;
    int lineLength() const;
    int lineWidth() const;
    int innerRadius() const;

    bool isSpinning() const;

private slots:
    void rotate();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    static int lineCountDistanceFromPrimary(int current, int primary,
                                            int totalNrOfLines);
    static QColor currentLineColor(int distance, int totalNrOfLines,
                                   qreal trailFadePerc, qreal minOpacity,
                                   QColor color);

    void initialize();
    void updateSize();
    void updateTimer() const;
    void updatePosition();

    QColor m_color;
    qreal m_roundness;
    qreal m_minimumTrailOpacity;
    qreal m_trailFadePercentage;
    qreal m_revolutionsPerSecond;
    int m_numberOfLines;
    int m_lineLength;
    int m_lineWidth;
    int m_innerRadius;

    Spinner(const Spinner&);
    Spinner& operator=(const Spinner&);

    QTimer *m_timer;
    bool m_centerOnParent;
    bool m_disableParentWhenSpinning;
    int m_currentCounter;
    bool m_isSpinning;

};
