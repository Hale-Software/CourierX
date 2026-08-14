#pragma once

#include <QObject>
#include <QFile>
#include <QDir>
#include <QString>
#include <QList>
#include <QMutex>
#include <QMessageLogContext>
#include <iostream>

#include "logger-categories.h"
#include "models/log-message.h"


class Logger : public QObject
{
    Q_OBJECT
public:
    static Logger* instance();
    void clearLogFile();
    QString getLogFileName() const;
    QList<LogMessage> getLogMessages() const;
    static void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg);

signals:
    void newLogEntry(LogMessage message);

private:
    explicit Logger(QObject* parent = nullptr);
    ~Logger() override;

    void initLogFile();
    void writeSessionBanner();
    static void rotateLogs(const QDir& logDir, int maxLogs);
    static QString formatMessage(QtMsgType type, const QMessageLogContext& context, const QString& msg);

    static constexpr qint64 kMaxLogSizeBytes = 10LL * 1024 * 1024;

    QString m_logFileName;
    QFile m_logFile;
    QList<LogMessage> m_logMessages;
    mutable QMutex m_mutex;

};
