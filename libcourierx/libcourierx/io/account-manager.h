#pragma once

#include <QObject>
#include <QString>
#include <QDebug>

#include "database-manager.h"
#include "../models/account.h"
#include "../util/credential-store.h"


class AccountManager : public QObject
{
    Q_OBJECT
public:
    explicit AccountManager(DatabaseManager *dbManager, QObject *parent = nullptr);

    void saveAccount(const Account &account);
    void loadSavedAccount();
    void clearSavedAccount();

signals:
    void accountSaved(const Account &account);
    void accountSaveFailed(const QString &reason);
    void accountLoaded(const Account &account);
    void noSavedAccountFound();
    void accountCleared();

private slots:
    void onCredentialStoreWriteFinished(const QString &emailAddress, const QString &secretName, bool ok);
    void onCredentialStoreReadFinished(const QString &emailAddress, const QString &secretName, const QString &value, bool ok);

private:
    static QStringList secretNames();

    DatabaseManager *m_dbManager;
    CredentialStore *m_credentialStore;

    int m_pendingSecretOps = 0;
    bool m_pendingOpsFailed = false;
    Account m_workingAccount;
    Account m_pendingSaveAccount;

};
