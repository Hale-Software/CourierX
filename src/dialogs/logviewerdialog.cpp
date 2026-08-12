#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QScrollBar>
#include <QHeaderView>

#include "LogViewerDialog.h"
#include "ui_LogViewerDialog.h"
#include "ComboBox.h"


LogViewerDialog::LogViewerDialog(QWidget *parent) : QDialog(parent), ui(new Ui::LogViewerDialog)
{
    ui->setupUi(this);

    m_logTableModel = new LogTableModel(this);
    ui->logTableView->setModel(m_logTableModel);

    ui->logTableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    QFont monoFont("Consolas");
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setPointSize(10);

    connect(ui->search, &QLineEdit::textChanged, this, &LogViewerDialog::onSearchTextChanged);
    connect(ui->logLevel, &QComboBox::currentIndexChanged, this, &LogViewerDialog::onLogLevelChanged);
    connect(ui->autoScroll, &QCheckBox::toggled, this, &LogViewerDialog::onAutoScrollChanged);
    connect(ui->clearLog, &QPushButton::clicked, this, &LogViewerDialog::onClearLogClicked);
    connect(ui->exportLog, &QPushButton::clicked, this, &LogViewerDialog::onExportLogClicked);

    Logger *logger = Logger::instance();
    connect(logger, &Logger::newLogEntry, this, &LogViewerDialog::appendLogMessage);

    m_logMessages = logger->getLogMessages();
    refreshLogView();
}

LogViewerDialog::~LogViewerDialog()
{
    delete ui;
}

void LogViewerDialog::appendLogMessage(const LogMessage &message)
{
    m_logMessages.append(message);

    if (ui->logLevel->currentIndex() > 0) {
        int filterLevel = ui->logLevel->currentIndex() - 1;
        if (message.level < filterLevel) return;
    }

    QString query = ui->search->text().toLower();
    if (!query.isEmpty() && !message.fullText.toLower().contains(query))
        return;

    appendToView(message);
}

void LogViewerDialog::onSearchTextChanged(const QString &text)
{
    refreshLogView();
}

void LogViewerDialog::onLogLevelChanged(int index)
{
    refreshLogView();
}

void LogViewerDialog::onAutoScrollChanged(bool checked)
{
    if (checked)
        ui->logTableView->scrollToBottom();
}

void LogViewerDialog::onClearLogClicked()
{
    QMessageBox::StandardButton button = QMessageBox::question(this, tr("Clear Log"), tr("Are you sure you want to clear the log?"), QMessageBox::Yes | QMessageBox::No);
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

    QString filePath = QFileDialog::getSaveFileName(this, tr("Export Log"), QStringLiteral("courierx.log"), tr("Log Files (*.log);;Text Files (*.txt);;All Files (*)"));

    if (filePath.isEmpty())
        return;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Export Failed"), tr("Could not open file for writing: %1").arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
    for (const auto &logMessage : m_logMessages) {
        if (!logMessage.fullText.isEmpty()) {
            out << logMessage.fullText << "\n";
        } else {
            QString levelString = getLogLevelString(logMessage.level);
            out << "[" << logMessage.timestamp << "] " << levelString << " [" << logMessage.component << "] " << logMessage.message << "\n";
        }
    }

    file.close();
    QMessageBox::information(this, tr("Export Complete"), tr("Log exported successfully to %1.").arg(filePath));
}

void LogViewerDialog::refreshLogView()
{
    QList<LogMessage> filteredList;
    QString query = ui->search->text().toLower();
    int levelIndex = ui->logLevel->currentIndex();

    for (const auto &logMessage : m_logMessages) {
        if (levelIndex > 0) {
            int filterLevel = levelIndex - 1;
            if (logMessage.level < filterLevel) continue;
        }

        if (!query.isEmpty() && !logMessage.fullText.toLower().contains(query))
            continue;

        filteredList.append(logMessage);
    }
    m_logTableModel->setLogs(filteredList);

    if (ui->autoScroll->isChecked())
        ui->logTableView->scrollToBottom();
}

void LogViewerDialog::appendToView(const LogMessage &message)
{
    m_logTableModel->addLog(message);

    if (ui->autoScroll->isChecked())
        ui->logTableView->scrollToBottom();
}

QString LogViewerDialog::getLogLevelString(const int level)
{
    switch (level) {
        case 0:     return "[DEBUG]";
        case 1:     return "[INFO]";
        case 2:     return "[WARN]";
        case 3:     return "[ERROR]";
        case 4:     return "[FATAL]";
        default:    return "[UNKNOWN]";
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
