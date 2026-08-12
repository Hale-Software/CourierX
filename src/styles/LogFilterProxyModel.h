#pragma once

#include <QSortFilterProxyModel>

#include <libcourierx/models/log-message.h>


class LogFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit LogFilterProxyModel(QObject* parent = nullptr);

    void setSourceFilter(const QString &source);
    void setLogLevelFilter(int level);
    void setSearchString(const QString& searchString);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    int m_minLogLevel = -1;
    QString m_sourceFilter;
    QString m_searchString;

};
