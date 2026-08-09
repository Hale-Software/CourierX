#pragma once

#include <QObject>
#include <QFile>
#include <QDir>
#include <QString>
#include <QList>
#include <QMessageLogContext>
#include <iostream>

#include "logger-categories.h"


class QSettings;
class QStandardPaths;
class QDateTime;
class QFileInfo;
class QDebug;

struct LogMessage {
    QString timestamp;
    int type;
    QString component;
    QString message;
};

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
    void newLogEntry(LogMessage);

private:
    explicit Logger(QObject* parent = nullptr);
    ~Logger() override;

    void initLogFile();
    static void rotateLogs(const QDir& logDir, int maxLogs);
    static QString formatMessage(QtMsgType type, const QMessageLogContext& context, const QString& msg);

    QString m_logFileName;
    QFile m_logFile;
    QList<LogMessage> m_logMessages;

};
