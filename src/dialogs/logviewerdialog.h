#pragma once

#include <QDialog>
#include <QList>

#include <libcourierx/logger.h>
#include <libcourierx/models/log-message.h>

#include "ElideItemDelegate.h"
#include "LogFilterProxyModel.h"
#include "LogTableModel.h"
#include "styles/LogFilterProxyModel.h"
#include "styles/LogTableModel.h"


QT_BEGIN_NAMESPACE

namespace Ui {
    class LogViewerDialog;
}

QT_END_NAMESPACE

class QItemSelection;

class LogViewerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LogViewerDialog(QWidget *parent = nullptr);
    ~LogViewerDialog() override;

public slots:
    void appendLogMessage(const LogMessage &message);

private slots:
    void onSearchTextChanged(const QString &text) const;
    void onSourceChanged(int index) const;
    void onLogLevelChanged(int index) const;
    void onAutoScrollChanged(bool checked) const;
    void onClearLogClicked();
    void onExportLogClicked();
    void showLogDetailContextMenu(const QPoint &pos);
    void onLogSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected) const;

private:
    static QString getLogLevelString(LogLevel level);
    static QString getLogColor(int level);

    Ui::LogViewerDialog *ui;
    QList<LogMessage> m_logMessages;
    LogTableModel *m_logTableModel;
    LogFilterProxyModel *m_logFilterProxyModel;

};
