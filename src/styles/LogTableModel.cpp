#include <QColor>
#include <QFont>

#include "LogTableModel.h"


LogTableModel::LogTableModel(QObject *parent) : QAbstractTableModel(parent) {}

int LogTableModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_logs.size();
}

int LogTableModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return 4; // Timestamp, Level, Component, Message
}

QVariant LogTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();

    if (orientation == Qt::Horizontal) {
        switch (section) {
            case 0: return tr("Timestamp");
            case 1: return tr("Level");
            case 2: return tr("Source");
            case 3: return tr("Message");
            default: return QVariant();
        }
    }
    return QVariant();
}

QVariant LogTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_logs.size() || index.row() < 0)
        return QVariant();

    const LogMessage &log = m_logs.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case 0: return log.timestamp;
            case 1: {
                switch (log.level) {
                    case LogLevel::Debug: return "[DEBUG]";
                    case LogLevel::Info:  return "[INFO]";
                    case LogLevel::Warning: return "[WARN]";
                    case LogLevel::Error: return "[ERROR]";
                    case LogLevel::Fatal: return "[FATAL]";
                }
                return "[UNKNOWN]";
            }
            case 2: return log.component;
            case 3: return log.message;
            default: return QVariant();
        }
    }

    if (role == Qt::ForegroundRole) {
        switch (log.level) {
            case LogLevel::Warning: return QColor(0xc9, 0x8a, 0x1a);
            case LogLevel::Error:   return QColor(0xd9, 0x53, 0x4f);
            case LogLevel::Fatal:   return QColor(0xb3, 0x2b, 0xb3);
            default: return QVariant();
        }
    }

    if (role == Qt::FontRole && (log.level == LogLevel::Error || log.level == LogLevel::Fatal)) {
        QFont font;
        font.setBold(true);
        return font;
    }

    return QVariant();
}

void LogTableModel::setLogs(const QList<LogMessage> &logs)
{
    beginResetModel();
    m_logs = logs;
    endResetModel();
}

void LogTableModel::addLog(const LogMessage &log)
{
    beginInsertRows(QModelIndex(), m_logs.size(), m_logs.size());
    m_logs.append(log);
    endInsertRows();
}

void LogTableModel::clearLogs()
{
    beginResetModel();
    m_logs.clear();
    endResetModel();
}

LogMessage LogTableModel::getLogAt(int row) const
{
    if (row >= 0 && row < m_logs.size())
        return m_logs.at(row);
    return LogMessage();
}
