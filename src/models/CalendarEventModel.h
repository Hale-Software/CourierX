#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <QDebug>

#include "CalendarEvent.h"


class CalendarEventModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles
    {
        SummaryRole = Qt::UserRole + 1,
        StartRole,
        EndRole,
        LocationRole,
        AllDayRole
    };

    explicit CalendarEventModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setEvents(const QVector<CalendarEvent> &events);

private:
    QVector<CalendarEvent> m_events;

};
