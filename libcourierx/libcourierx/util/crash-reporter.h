#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QHttpMultiPart>
#include <QNetworkReply>
#include <QFileInfoList>


class QDir;
class QStandardPaths;
class QNetworkRequest;
class QUrl;
class QFile;
class QDebug;

class CrashReporter : public QObject
{
    Q_OBJECT

public:
    explicit CrashReporter(QObject *parent = nullptr);

    void checkForPreviousCrashes();

signals:
    void scanFinished(bool crashFileExists);
    void uploadStarted();
    void finished(bool success, const QString& message);

public slots:
    void uploadCrashFile(bool uploadFile);

private slots:
    void replyFinished();

private:
    void cleanupCrashFiles();
    QString m_crashFile = "";
    QFileInfoList m_crashFileList;
    QHttpMultiPart *m_multiPart = nullptr;
    QNetworkAccessManager *m_manager = nullptr;
    QNetworkReply *m_reply = nullptr;

};
