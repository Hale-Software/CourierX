#pragma once

#include <QAbstractTableModel>
#include <QList>

#include <libcourierx/models/log-message.h>


class LogTableModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    explicit LogTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    void setLogs(const QList<LogMessage> &logs);
    void addLog(const LogMessage &log);
    void clearLogs();

    LogMessage getLogAt(int row) const;

private:
    QList<LogMessage> m_logs;

};
