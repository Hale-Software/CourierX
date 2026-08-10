#include <QPainter>

#include <cmath>
#include <algorithm>

#include "Spinner.h"


Spinner::Spinner(QWidget *parent,
                 const bool centerOnParent,
                 const bool disableParentWhenSpinning)
    : QWidget(parent),
      m_centerOnParent(centerOnParent),
      m_disableParentWhenSpinning(disableParentWhenSpinning)
{
    initialize();
}

Spinner::Spinner(const Qt::WindowModality modality,
                 QWidget *parent,
                 const bool centerOnParent,
                 const bool disableParentWhenSpinning)
    : QWidget(parent, Qt::Dialog | Qt::FramelessWindowHint),
      m_centerOnParent(centerOnParent),
      m_disableParentWhenSpinning(disableParentWhenSpinning)
{
    initialize();

    setWindowModality(modality);
    setAttribute(Qt::WA_TranslucentBackground);
}

void Spinner::initialize()
{
    m_color = Qt::white;
    m_roundness = 100.0;
    m_minimumTrailOpacity = 3.14159265358979323846;
    m_trailFadePercentage = 80.0;
    m_revolutionsPerSecond = 1.57079632679489661923;
    m_numberOfLines = 20;
    m_lineLength = 10;
    m_lineWidth = 2;
    m_innerRadius = 10;
    m_currentCounter = 0;
    m_isSpinning = false;

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &Spinner::rotate);
    updateSize();
    updateTimer();
    hide();
}

void Spinner::paintEvent(QPaintEvent *event)
{
    updatePosition();
    QPainter painter(this);
    painter.fillRect(this->rect(), Qt::transparent);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (m_currentCounter >= m_numberOfLines)
        m_currentCounter = 0;

    painter.setPen(Qt::NoPen);
    for (int i = 0; i < m_numberOfLines; ++i) {
        painter.save();
        painter.translate(m_innerRadius + m_lineLength,
                             m_innerRadius + m_lineLength);

        qreal rotateAngle = static_cast<qreal>(360 * i) / static_cast<qreal>(m_numberOfLines);
        painter.rotate(rotateAngle);
        painter.translate(m_innerRadius, 0);
        int distance = lineCountDistanceFromPrimary(i, m_currentCounter, m_numberOfLines);
        QColor color = currentLineColor(distance, m_numberOfLines, m_trailFadePercentage,
                                        m_minimumTrailOpacity, m_color);
        painter.setBrush(color);
        painter.drawRoundedRect(
                    QRect(0, -m_lineWidth / 2, m_lineLength, m_lineWidth), m_roundness,
                    m_roundness, Qt::RelativeSize);

        painter.restore();
    }
}

void Spinner::start()
{
    updatePosition();
    m_isSpinning = true;
    show();

    if (parentWidget() && m_disableParentWhenSpinning)
        parentWidget()->setEnabled(false);

    if (!m_timer->isActive()) {
        m_timer->start();
        m_currentCounter = 0;
    }
}

void Spinner::stop()
{
    m_isSpinning = false;
    hide();

    if (parentWidget() && m_disableParentWhenSpinning)
        parentWidget()->setEnabled(true);

    if (m_timer->isActive()) {
        m_timer->stop();
        m_currentCounter = 0;
    }
}

void Spinner::setNumberOfLines(const int lines)
{
    m_numberOfLines = lines;
    m_currentCounter = 0;
    updateTimer();
}

void Spinner::setLineLength(const int length)
{
    m_lineLength = length;
    updateSize();
}

void Spinner::setLineWidth(const int width)
{
    m_lineWidth = width;
    updateSize();
}

void Spinner::setInnerRadius(const int radius)
{
    m_innerRadius = radius;
    updateSize();
}

QColor Spinner::color() const
{
    return m_color;
}

qreal Spinner::roundness() const
{
    return m_roundness;
}

qreal Spinner::minimumTrailOpacity() const
{
    return m_minimumTrailOpacity;
}

qreal Spinner::trailFadePercentage() const
{
    return m_trailFadePercentage;
}

qreal Spinner::revolutionsPerSecond() const
{
    return m_revolutionsPerSecond;
}

int Spinner::numberOfLines() const
{
    return m_numberOfLines;
}

int Spinner::lineLength() const
{
    return m_lineLength;
}

int Spinner::lineWidth() const
{
    return m_lineWidth;
}

int Spinner::innerRadius() const
{
    return m_innerRadius;
}

bool Spinner::isSpinning() const
{
    return m_isSpinning;
}

void Spinner::setRoundness(const qreal roundness)
{
    m_roundness = std::max(0.0, std::min(100.0, roundness));
}

void Spinner::setColor(const QColor color)
{
    m_color = color;
}

void Spinner::setRevolutionsPerSecond(const qreal revolutionsPerSecond)
{
    m_revolutionsPerSecond = revolutionsPerSecond;
    updateTimer();
}

void Spinner::setMinimumTrailOpacity(const qreal minimumTrailOpacity)
{
    m_minimumTrailOpacity = minimumTrailOpacity;
}

void Spinner::rotate()
{
    ++m_currentCounter;
    if (m_currentCounter >= m_numberOfLines)
        m_currentCounter = 0;

    update();
}

void Spinner::updateSize()
{
    const int size = (m_innerRadius + m_lineLength) * 2;
    setFixedSize(size, size);
}

void Spinner::updateTimer() const
{
    m_timer->setInterval(1000 / (m_numberOfLines * m_revolutionsPerSecond));
}

void Spinner::updatePosition()
{
    if (parentWidget() && m_centerOnParent)
        move(parentWidget()->width() / 2 - width() / 2,
            parentWidget()->height() / 2 - height() / 2);
}

int Spinner::lineCountDistanceFromPrimary(const int current, const int primary,
                                          const int totalNrOfLines)
{
    int distance = primary - current;
    if (distance < 0)
        distance += totalNrOfLines;

    return distance;
}

QColor Spinner::currentLineColor(const int distance, const int totalNrOfLines,
                                 const qreal trailFadePerc, const qreal minOpacity,
                                 QColor color)
{
    if (distance == 0)
        return color;

    const qreal minAlphaF = minOpacity / 100.0;
    const int distanceThreshold = static_cast<int>(ceil((totalNrOfLines - 1) * trailFadePerc / 100.0));
    if (distance > distanceThreshold) {
        color.setAlphaF(minAlphaF);
    } else {
        const qreal alphaDiff = color.alphaF() - minAlphaF;
        const qreal gradient = alphaDiff / static_cast<qreal>(distanceThreshold + 1);
        qreal resultAlpha = color.alphaF() - gradient * distance;

        // If alpha is out of bounds, clip it.
        resultAlpha = std::min(1.0, std::max(0.0, resultAlpha));
        color.setAlphaF(resultAlpha);
    }
    return color;
}
