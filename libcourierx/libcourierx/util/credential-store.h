#pragma once

#include <QObject>
#include <QString>
#include <QDebug>


class CredentialStore : public QObject
{
    Q_OBJECT
public:
    explicit CredentialStore(QObject *parent = nullptr);

    void write(const QString &accountEmail, const QString &secretName, const QString &value);
    void read(const QString &accountEmail, const QString &secretName);
    void remove(const QString &accountEmail, const QString &secretName);

signals:
    void writeFinished(const QString &accountEmail, const QString &secretName, bool ok);
    void readFinished(const QString &accountEmail, const QString &secretName, const QString &value, bool ok);
    void removeFinished(const QString &accountEmail, const QString &secretName, bool ok);

private:
    static QString keyFor(const QString &accountEmail, const QString &secretName);

};
