#include <QDir>
#include <QStandardPaths>
#include <QNetworkRequest>
#include <QUrl>
#include <QFile>
#include <QDebug>

#include "crash-reporter.h"
#include "../constants.h"
#include "../logger.h"
#include <libcourierx/config.h>


CrashReporter::CrashReporter(QObject *parent) : QObject(parent) {}

void CrashReporter::checkForPreviousCrashes()
{
    qCDebug(logLogger) << "Checking for previous application crashes...";

    const QString crashDir = (QString(COURIERX_BUILD_TYPE) == "Debug") ? "debug/crashes" : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/crashes";

    const QDir dir(crashDir);
    if (!dir.exists()) {
        qCDebug(logLogger) << "Crash file directory doesn't exist. Returning.";
        emit scanFinished(false);
        return;
    }

    // Look for minidumps or text logs
    QStringList filters;
    filters << "*.dmp" << "*.log";
    m_crashFileList = dir.entryInfoList(filters, QDir::Files | QDir::NoSymLinks);

    if (m_crashFileList.isEmpty()) {
        qCDebug(logLogger) << "No crash files found in crash directory. Returning.";
        emit scanFinished(false);
        return;
    }
    qCDebug(logLogger) << QString::number(m_crashFileList.count()) << " crash files found in crash directory.";

    m_crashFile = m_crashFileList.first().absoluteFilePath();
    emit scanFinished(true);
}

void CrashReporter::uploadCrashFile(const bool uploadFile)
{
    if (uploadFile) {
        qCDebug(logLogger) << "Uploading crash file: " << m_crashFile;

        const QFileInfo fileInfo(m_crashFile);
        const QString fileName = fileInfo.fileName();

        const auto file = new QFile(m_crashFile);
        if (!file->open(QIODevice::ReadOnly)) {
            qCWarning(logLogger) << "Failed to read data from crash file: " << m_crashFile;
            emit finished(false, "Failed to read data from crash file: " + m_crashFile);
            delete file;
            return;
        }

        m_multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);

        QHttpPart filePart;
        filePart.setHeader(QNetworkRequest::ContentDispositionHeader, QVariant(QString("form-data; name=\"crashfile\"; filename=\"%1\"").arg(fileName)));
        filePart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("application/octet-stream"));
        filePart.setBodyDevice(file);

        file->setParent(m_multiPart);
        m_multiPart->append(filePart);

        // Server endpoint to send crash files
        const QUrl url(LOG_UPLOAD_URL);
        const QNetworkRequest request(url);

        m_manager = new QNetworkAccessManager();
        m_reply = m_manager->post(request, m_multiPart);

        m_multiPart->setParent(m_reply);

        connect(m_reply, &QNetworkReply::finished, this, &CrashReporter::replyFinished);
    } else {
        cleanupCrashFiles();
    }
}

void CrashReporter::replyFinished()
{
    qCDebug(logLogger) << "Crash file upload finished.";

    if (m_reply->error() == QNetworkReply::NoError) {
        qCDebug(logLogger) << "Crash file upload successful.";
        emit finished(true, "Crash file uploaded successfully!");
    } else {
        qCDebug(logLogger) << "Failed to send crash report. Error: " << m_reply->errorString();
        emit finished(false, "Failed to send crash report. Error: " + m_reply->errorString());
    }
    m_reply->deleteLater();
    m_manager->deleteLater();
    cleanupCrashFiles();
}

void CrashReporter::cleanupCrashFiles()
{
    qCDebug(logLogger) << "Removing all crash files...";

    for (const QFileInfo& file : m_crashFileList) {
        if (!QFile::remove(file.absoluteFilePath())) {
            qCWarning(logLogger) << "Failed to remove crash file located at: " << file.absoluteFilePath();
        } else {
            qCDebug(logLogger) << "Removed crash file located at: " << file.absoluteFilePath();
        }
    }

    qCDebug(logLogger) << "Successfully removed all crash files!";
}
