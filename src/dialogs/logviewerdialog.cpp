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

    ui->logDetailsView->hide();

    m_logTableModel = new LogTableModel(this);
    m_logFilterProxyModel = new LogFilterProxyModel(this);
    m_logFilterProxyModel->setSourceModel(m_logTableModel);

    ui->logTableView->setModel(m_logFilterProxyModel);

    ui->logTableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ui->logTableView->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    connect(ui->search, &QLineEdit::textChanged, this, &LogViewerDialog::onSearchTextChanged);
    connect(ui->logLevel, &QComboBox::currentIndexChanged, this, &LogViewerDialog::onLogLevelChanged);
    connect(ui->autoScroll, &QCheckBox::toggled, this, &LogViewerDialog::onAutoScrollChanged);
    connect(ui->clearLog, &QPushButton::clicked, this, &LogViewerDialog::onClearLogClicked);
    connect(ui->exportLog, &QPushButton::clicked, this, &LogViewerDialog::onExportLogClicked);

    Logger *logger = Logger::instance();
    connect(logger, &Logger::newLogEntry, this, &LogViewerDialog::appendLogMessage);

    m_logMessages = logger->getLogMessages();
    // Populate table model with existing messages so the view shows history on open
    m_logTableModel->setLogs(m_logMessages);
    if (ui->autoScroll->isChecked() && m_logTableModel->rowCount() > 0)
        ui->logTableView->scrollToBottom();

    connect(ui->logTableView->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this](const QItemSelection &selected, const QItemSelection &deselected) {
        Q_UNUSED(deselected)
        if (selected.indexes().isEmpty()) {
            ui->logDetailsView->hide();
            return;
        }

        QModelIndex index = selected.indexes().first();

        LogMessage message = m_logTableModel->getLogAt(index.row());
        ui->logDetailsView->setPlainText(message.fullText);
        ui->logDetailsView->show();
    });
}

LogViewerDialog::~LogViewerDialog()
{
    delete ui;
}

void LogViewerDialog::appendLogMessage(const LogMessage &message)
{
    m_logMessages.append(message);
    appendToView(message);
}

void LogViewerDialog::onSearchTextChanged(const QString &text)
{
    m_logFilterProxyModel->setSearchString(text);
    if (ui->autoScroll->isChecked())
        ui->logTableView->scrollToBottom();
}

void LogViewerDialog::onLogLevelChanged(int index)
{
    int levelFilter = index;
    m_logFilterProxyModel->setLogLevelFilter(levelFilter);
}

void LogViewerDialog::onAutoScrollChanged(bool checked)
{
    if (checked)
        ui->logTableView->scrollToBottom();
}

void LogViewerDialog::onClearLogClicked()
{
    QMessageBox::StandardButton button = QMessageBox::question(this,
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

    QString filePath = QFileDialog::getSaveFileName(this,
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

void LogViewerDialog::appendToView(const LogMessage &message)
{
    m_logTableModel->addLog(message);
    if (ui->autoScroll->isChecked())
        ui->logTableView->scrollToBottom();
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
