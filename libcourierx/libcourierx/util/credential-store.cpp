#include <qtkeychain/keychain.h>

#include "credential-store.h"
#include "../logger.h"


namespace {
const QString kService = QStringLiteral("CourierX");
}

CredentialStore::CredentialStore(QObject *parent) : QObject(parent) {}

void CredentialStore::write(const QString &accountEmail, const QString &secretName, const QString &value)
{
    auto *job = new QKeychain::WritePasswordJob(kService, this);
    job->setKey(keyFor(accountEmail, secretName));
    job->setTextData(value);

    connect(job, &QKeychain::WritePasswordJob::finished, this, [this, accountEmail, secretName](QKeychain::Job *finishedJob) {
        const bool ok = finishedJob->error() == QKeychain::NoError;
        if (!ok)
            qCWarning(logCore) << "Keychain write failed for " << secretName << ": " << finishedJob->errorString();

        emit writeFinished(accountEmail, secretName, ok);
        finishedJob->deleteLater();
    });

    job->start();
}

void CredentialStore::read(const QString &accountEmail, const QString &secretName)
{
    auto *job = new QKeychain::ReadPasswordJob(kService, this);
    job->setKey(keyFor(accountEmail, secretName));

    connect(job, &QKeychain::ReadPasswordJob::finished, this, [this, accountEmail, secretName](QKeychain::Job *finishedJob) {
        auto *readJob = qobject_cast<QKeychain::ReadPasswordJob *>(finishedJob);

        const bool notFound = readJob && readJob->error() == QKeychain::EntryNotFound;
        const bool ok = readJob && (readJob->error() == QKeychain::NoError || notFound);
        const QString value = (readJob && readJob->error() == QKeychain::NoError) ? readJob->textData() : QString();

        if (!ok)
            qCWarning(logCore) << "Keychain read failed for " << secretName << ": " << finishedJob->errorString();

        emit readFinished(accountEmail, secretName, value, ok);
        finishedJob->deleteLater();
    });

    job->start();
}

void CredentialStore::remove(const QString &accountEmail, const QString &secretName)
{
    auto *job = new QKeychain::DeletePasswordJob(kService, this);
    job->setKey(keyFor(accountEmail, secretName));

    connect(job, &QKeychain::DeletePasswordJob::finished, this, [this, accountEmail, secretName](QKeychain::Job *finishedJob) {
        const bool ok = finishedJob->error() == QKeychain::NoError || finishedJob->error() == QKeychain::EntryNotFound;

        emit removeFinished(accountEmail, secretName, ok);
        finishedJob->deleteLater();
    });

    job->start();
}

QString CredentialStore::keyFor(const QString &accountEmail, const QString &secretName)
{
    return accountEmail + QLatin1Char('/') + secretName;
}
