#pragma once

#include <QObject>
#include <QLocalServer>


class QLocalSocket;
class QDataStream;
class QDebug;

class SingleInstanceController : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstanceController(const QString &uniqueKey, QObject *parent = nullptr);

    bool checkForExistingInstance(const QStringList &args);

signals:
    void argumentsReceived(QStringList args);

private slots:
    void handleNewConnection();

private:
    QString m_serverName;
    QLocalServer *m_localServer = nullptr;

};
