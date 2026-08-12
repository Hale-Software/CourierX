#pragma once

#include <QDialog>
#include <QList>

#include <libcourierx/logger.h>
#include <libcourierx/models/log-message.h>

#include "LogFilterProxyModel.h"
#include "LogTableModel.h"
#include "styles/LogFilterProxyModel.h"
#include "styles/LogTableModel.h"


QT_BEGIN_NAMESPACE

namespace Ui {
    class LogViewerDialog;
}

QT_END_NAMESPACE

class LogViewerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LogViewerDialog(QWidget *parent = nullptr);
    ~LogViewerDialog() override;

public slots:
    void appendLogMessage(const LogMessage &message);

private slots:
    void onSearchTextChanged(const QString &text);
    void onLogLevelChanged(int index);
    void onAutoScrollChanged(bool checked);
    void onClearLogClicked();
    void onExportLogClicked();

private:
    void appendToView(const LogMessage &message);
    static QString getLogColor(int level);

    Ui::LogViewerDialog *ui;
    QList<LogMessage> m_logMessages;
    LogTableModel *m_logTableModel;
    LogFilterProxyModel *m_logFilterProxyModel;

};
