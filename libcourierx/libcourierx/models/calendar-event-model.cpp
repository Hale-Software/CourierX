#include <QDebug>

#include "calendar-event-model.h"


CalendarEventModel::CalendarEventModel(QObject *parent) : QAbstractListModel(parent) {}

int CalendarEventModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_events.size();
}

QVariant CalendarEventModel::data(const QModelIndex &index, const int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_events.size())
        return {};

    const CalendarEvent &ev = m_events.at(index.row());

    switch (role) {
    case Qt::DisplayRole: {
        const QString when = ev.allDay ? ev.start.date().toString(Qt::ISODate)
                                        : ev.start.toString(QStringLiteral("MMM d, h:mm AP"));
        const QString summary = ev.summary.isEmpty() ? QStringLiteral("(no title)") : ev.summary;
        return QStringLiteral("%1 -- %2").arg(when, summary);
    }
    case SummaryRole:
        return ev.summary;
    case StartRole:
        return ev.start;
    case EndRole:
        return ev.end;
    case LocationRole:
        return ev.location;
    case AllDayRole:
        return ev.allDay;
    default:
        return {};
    }
}

QHash<int, QByteArray> CalendarEventModel::roleNames() const
{
    return {
        { SummaryRole, "summary" },
        { StartRole, "start" },
        { EndRole, "end" },
        { LocationRole, "location" },
        { AllDayRole, "allDay" }
    };
}

void CalendarEventModel::setEvents(const QVector<CalendarEvent> &events)
{
    beginResetModel();
    m_events = events;
    endResetModel();
}
