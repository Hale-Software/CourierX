#include <QLocalSocket>
#include <QDataStream>
#include <QDebug>

#include "single-instance-controller.h"


SingleInstanceController::SingleInstanceController(const QString &uniqueKey, QObject *parent)
    : QObject(parent), m_serverName(uniqueKey) {}

bool SingleInstanceController::checkForExistingInstance(const QStringList &args)
{
    qDebug() << "Checking for existing instance...";
    QLocalSocket socket;
    socket.connectToServer(m_serverName);

    if (socket.waitForConnected(500)) {
        qDebug() << "Connected to existing instance";
        QDataStream stream(&socket);
        stream.setVersion(QDataStream::Qt_6_0);

        stream << args;
        socket.waitForBytesWritten(1000);
        return true;
    }

    qDebug() << "No existing instance found";
    QLocalServer::removeServer(m_serverName);

    qDebug() << "Starting local instance server...";
    m_localServer = new QLocalServer(this);
    connect(m_localServer, &QLocalServer::newConnection, this, &SingleInstanceController::handleNewConnection);
    m_localServer->listen(m_serverName);

    return false;
}

void SingleInstanceController::handleNewConnection()
{
    qDebug() << "New connection received";
    QLocalSocket *socket = m_localServer->nextPendingConnection();
    if (!socket) return;

    connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
        QDataStream stream(socket);
        stream.setVersion(QDataStream::Qt_6_0);
        stream.startTransaction();

        QStringList args;
        stream >> args;

        if (!stream.commitTransaction()) {
            return;
        }

        if (args.size() > 1)
            emit argumentsReceived(args);

        socket->disconnectFromServer();
    });

    connect(socket, &QLocalSocket::disconnected, socket, &QLocalSocket::deleteLater);
}
