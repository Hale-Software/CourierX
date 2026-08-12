#include "LogFilterProxyModel.h"
#include "LogTableModel.h"


LogFilterProxyModel::LogFilterProxyModel(QObject *parent) : QSortFilterProxyModel(parent) {}

void LogFilterProxyModel::setSourceFilter(const QString &source)
{
    m_sourceFilter = source;
    invalidateFilter();
}

void LogFilterProxyModel::setLogLevelFilter(const int level)
{
    m_minLogLevel = level;
    invalidateFilter();
}

void LogFilterProxyModel::setSearchString(const QString &searchString)
{
    m_searchString = searchString.toLower();
    invalidateFilter();
}

bool LogFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    auto logModel = qobject_cast<LogTableModel*>(this->sourceModel());
    if (!logModel)
        return false;

    LogMessage log = logModel->getLogAt(sourceRow);

    if (m_minLogLevel >= 0 && static_cast<int>(log.level) < m_minLogLevel)
        return false;

    if (!m_sourceFilter.isEmpty() && m_sourceFilter != "All") {
        if (log.component != m_sourceFilter)
            return false;
    }

    if (!m_searchString.isEmpty()) {
        bool matches = log.timestamp.toLower().contains(m_searchString) ||
                       log.component.toLower().contains(m_searchString) ||
                       log.message.toLower().contains(m_searchString) ||
                       log.fullText.toLower().contains(m_searchString);
        if (!matches)
            return false;
    }

    return true;
}
