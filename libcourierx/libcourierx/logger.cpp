#include <QSettings>
#include <QStandardPaths>
#include <QDateTime>
#include <QFileInfo>
#include <QDebug>

#include "logger.h"
#include <libcourierx/config.h>


Logger::Logger(QObject* parent) : QObject(parent)
{
    const QSettings settings;
    if (settings.value("logToFile", true).toBool()) {
        initLogFile();
    }
}

Logger::~Logger()
{
    if (m_logFile.isOpen())
        m_logFile.close();
}

Logger* Logger::instance()
{
    static Logger instance;
    return &instance;
}

QString Logger::getLogFileName() const
{
    return m_logFileName;
}

void Logger::initLogFile()
{
    const QSettings settings;
    const int maxLogs = settings.value("maxLogFiles", 10).toInt();

    const QString baseDir = (QString(COURIERX_BUILD_TYPE) == "Debug") ? "debug"
                             : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    const QDir logDir(baseDir + "/logs");

    if (!logDir.exists() && !logDir.mkpath(".")) {
        qCCritical(logLogger) << "Failed to create log directory at " << logDir.absolutePath();
        return;
    }

    rotateLogs(logDir, maxLogs);

    const QString fileName = QDateTime::currentDateTime().toString("yyyy-MM-dd HH-mm-ss") + ".log";
    m_logFileName = logDir.filePath(fileName);
    m_logFile.setFileName(m_logFileName);

    if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qCCritical(logLogger) << "Failed to open log file at " << m_logFile.fileName() << ". Error: " << m_logFile.errorString();
        return;
    }

    writeSessionBanner();
}

void Logger::writeSessionBanner()
{
    const QString banner = QStringLiteral("=== CourierX %1 (%2 build %3) - log file opened %4 ===")
        .arg(QString(COURIERX_VERSION_STRING),
             QString(COURIERX_BUILD_TYPE),
             QString(COURIERX_BUILD_NUMBER),
             QDateTime::currentDateTime().toString(Qt::ISODate));

    m_logFile.write((banner + "\n").toUtf8());
    m_logFile.flush();

    LogMessage bannerMessage;
    bannerMessage.timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    bannerMessage.level = LogLevel::Info;
    bannerMessage.component = QStringLiteral("Session");
    bannerMessage.message = banner;
    bannerMessage.fullText = banner;
    m_logMessages.append(bannerMessage);
}

void Logger::rotateLogs(const QDir &logDir, const int maxLogs)
{
    QFileInfoList logFiles = logDir.entryInfoList(QDir::Files, QDir::Time);

    while (logFiles.count() >= maxLogs) {
        QFile::remove(logFiles.last().absoluteFilePath());
        logFiles.removeLast();
    }
}

void Logger::clearLogFile()
{
    if (m_logFile.isOpen()) {
        m_logFile.close();
    }

    if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        qCCritical(logLogger) << "Failed to clear log file at " << m_logFile.fileName() << ". Error: " << m_logFile.errorString();
    }
}

QString Logger::formatMessage(const QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    QString typeStr;
    switch (type) {
        case QtDebugMsg:    typeStr = "[DEBUG]"; break;
        case QtInfoMsg:     typeStr = "[INFO]"; break;
        case QtWarningMsg:  typeStr = "[WARN]"; break;
        case QtCriticalMsg: typeStr = "[CRITICAL]"; break;
        case QtFatalMsg:    typeStr = "[FATAL]"; break;
    }

    return QString("[%1] [%2] [%3] [%4] %5 - %6")
        .arg(QDateTime::currentDateTime().toString("HH:mm:ss.zzz"))
        .arg(context.file ? context.file : "unknown")
        .arg(context.line)
        .arg(context.function ? context.function : "unknown")
        .arg(typeStr, msg);
}

QList<LogMessage> Logger::getLogMessages() const
{
    QMutexLocker locker(&m_mutex);
    return m_logMessages;
}


void Logger::messageHandler(const QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    Logger* logger = instance();
    const QString output = formatMessage(type, context, msg);

    LogLevel typeInt;
    switch (type) {
        case QtDebugMsg:    typeInt = LogLevel::Debug; break;
        case QtInfoMsg:     typeInt = LogLevel::Info; break;
        case QtWarningMsg:  typeInt = LogLevel::Warning; break;
        case QtCriticalMsg: typeInt = LogLevel::Error; break;
        case QtFatalMsg:    typeInt = LogLevel::Fatal; break;
        default:            typeInt = LogLevel::Debug; break;
    }

    LogMessage newMessage;
    newMessage.timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    newMessage.level = typeInt;
    newMessage.component = context.category ? context.category : "unknown";
    newMessage.message = msg;
    newMessage.fullText = output;

    {
        QMutexLocker locker(&logger->m_mutex);

        if (logger->m_logFile.isOpen()) {
            logger->m_logFile.write((output + "\n").toUtf8());
            logger->m_logFile.flush();

            if (logger->m_logFile.size() > kMaxLogSizeBytes) {
                logger->m_logFile.close();
                logger->initLogFile();
            }
        }

        logger->m_logMessages.append(newMessage);
    }

    emit logger->newLogEntry(newMessage);
}
