#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QScrollBar>
#include <QMenu>
#include <QAction>

#include "LogViewerDialog.h"
#include "ui_LogViewerDialog.h"
#include "ComboBox.h"


LogViewerDialog::LogViewerDialog(QWidget *parent) : QDialog(parent), ui(new Ui::LogViewerDialog)
{
    ui->setupUi(this);
    ui->logDetailsView->hide();

    m_logTableModel = new LogTableModel(this);
    m_logFilterProxyModel = new LogFilterProxyModel(this);
    m_logFilterProxyModel->setSourceModel(m_logTableModel);
    ui->logTableView->setModel(m_logFilterProxyModel);
    ElideItemDelegate *elideDelegate = new ElideItemDelegate(Qt::ElideRight, this);
    ui->logTableView->setItemDelegateForColumn(3, elideDelegate);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    const Logger *logger = Logger::instance();
    connect(logger, &Logger::newLogEntry, this, &LogViewerDialog::appendLogMessage);
    connect(ui->search, &QLineEdit::textChanged, this, &LogViewerDialog::onSearchTextChanged);
    connect(ui->source, &QComboBox::currentIndexChanged, this, &LogViewerDialog::onSourceChanged);
    connect(ui->logLevel, &QComboBox::currentIndexChanged, this, &LogViewerDialog::onLogLevelChanged);
    connect(ui->autoScroll, &QCheckBox::toggled, this, &LogViewerDialog::onAutoScrollChanged);
    connect(ui->clearLog, &QPushButton::clicked, this, &LogViewerDialog::onClearLogClicked);
    connect(ui->exportLog, &QPushButton::clicked, this, &LogViewerDialog::onExportLogClicked);
    connect(ui->logDetailsView, &QTextBrowser::customContextMenuRequested, this, &LogViewerDialog::showLogDetailContextMenu);
    connect(ui->logTableView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &LogViewerDialog::onLogSelectionChanged);

    m_logMessages = logger->getLogMessages();
    m_logTableModel->setLogs(m_logMessages);
    if (ui->autoScroll->isChecked() && m_logTableModel->rowCount() > 0)
        ui->logTableView->scrollToBottom();
}

LogViewerDialog::~LogViewerDialog()
{
    delete ui;
}

void LogViewerDialog::appendLogMessage(const LogMessage &message)
{
    m_logMessages.append(message);
    m_logTableModel->addLog(message);
    if (ui->autoScroll->isChecked())
        ui->logTableView->scrollToBottom();
}

void LogViewerDialog::onSearchTextChanged(const QString &text) const
{
    m_logFilterProxyModel->setSearchString(text);
    if (ui->autoScroll->isChecked())
        ui->logTableView->scrollToBottom();
}

void LogViewerDialog::onSourceChanged(const int index) const
{
    Q_UNUSED(index)
    const QString sourceFilter = ui->source->currentText();
    m_logFilterProxyModel->setSourceFilter(sourceFilter);
}

void LogViewerDialog::onLogLevelChanged(const int index) const
{
    const int levelFilter = index;
    m_logFilterProxyModel->setLogLevelFilter(levelFilter);
}

void LogViewerDialog::onAutoScrollChanged(const bool checked) const
{
    if (checked)
        ui->logTableView->scrollToBottom();
}

void LogViewerDialog::onClearLogClicked()
{
    const QMessageBox::StandardButton button = QMessageBox::question(this,
                                                           tr("Clear Log"),
                                                           tr("Are you sure you want to clear the log?"),
                                                           QMessageBox::Yes | QMessageBox::No);

    if (button == QMessageBox::Yes) {
        m_logMessages.clear();
        m_logTableModel->clearLogs();
        Logger::instance()->clearLogFile();
    }
}

void LogViewerDialog::onExportLogClicked()
{
    if (m_logMessages.isEmpty()) {
        QMessageBox::warning(this, tr("Export Log"), tr("There are no log entries to export."));
        return;
    }

    const QString filePath = QFileDialog::getSaveFileName(this,
                                             tr("Export Log"),
                                             QStringLiteral("courierx.log"),
                                             tr("Log Files (*.log);;Text Files (*.txt);;All Files (*)"));

    if (filePath.isEmpty())
        return;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                         tr("Export Failed"),
                         tr("Could not open file for writing: %1").arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
    for (const auto &logMessage : m_logMessages) {
        if (!logMessage.fullText.isEmpty())
            out << logMessage.fullText << "\n";
    }

    file.close();
    QMessageBox::information(this,
                         tr("Export Complete"),
                         tr("Log exported successfully to %1.").arg(filePath));
}

void LogViewerDialog::showLogDetailContextMenu(const QPoint &pos)
{
    const auto menu = new QMenu(this);

    const QAction *copyAction = menu->addAction(tr("Copy"));
    connect(copyAction, &QAction::triggered, this, [this]() {
        ui->logDetailsView->copy();
    });

    const QAction *selectAllAction = menu->addAction(tr("Select All"));
    connect(selectAllAction, &QAction::triggered, this, [this]() {
        ui->logDetailsView->selectAll();
    });

    menu->addSeparator();

    const QAction *hideViewAction = menu->addAction(tr("Hide View"));
    connect(hideViewAction, &QAction::triggered, this, [this]() {
        ui->logDetailsView->hide();
        ui->logTableView->clearSelection();
    });

    menu->exec(ui->logDetailsView->mapToGlobal(pos));
    delete menu;
}

void LogViewerDialog::onLogSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected) const
{
    Q_UNUSED(deselected)
    if (selected.indexes().isEmpty()) {
        ui->logDetailsView->hide();
        return;
    }

    const QModelIndex index = selected.indexes().first();
    const LogMessage message = m_logTableModel->getLogAt(index.row());

    ui->logDetailsView->setPlainText(QString("Timestamp: %1 \n\nSeverity: %2 \n\nComponent: %3 \n\nMessage: %4")
                                     .arg(message.timestamp)
                                     .arg(getLogLevelString(message.level))
                                     .arg(message.component)
                                     .arg(message.message));
    ui->logDetailsView->show();
}

QString LogViewerDialog::getLogLevelString(const LogLevel level)
{
    switch (level) {
        case LogLevel::Debug:       return "[DEBUG]";
        case LogLevel::Info:        return "[INFO]";
        case LogLevel::Warning:     return "[WARN]";
        case LogLevel::Error:       return "[ERROR]";
        case LogLevel::Fatal:       return "[FATAL]";
        default:                    return "[UNKNOWN]";
    }
}

QString LogViewerDialog::getLogColor(const int level)
{
    switch (level) {
        case 0:     return "#888888";
        case 1:     return "#FFFFFF";
        case 2:     return "#FFFF00";
        case 3:     return "#FF0000";
        case 4:     return "#FF00FF";
        default:    return "#FFFFFF";
    }
}
