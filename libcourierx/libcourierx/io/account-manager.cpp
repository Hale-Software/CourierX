#include "account-manager.h"

#include "../libcourierx.h"


AccountManager::AccountManager(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent),
      m_dbManager(dbManager),
      m_credentialStore(new CredentialStore(this))
{
    connect(m_credentialStore, &CredentialStore::writeFinished, this, &AccountManager::onCredentialStoreWriteFinished);
    connect(m_credentialStore, &CredentialStore::readFinished, this, &AccountManager::onCredentialStoreReadFinished);
}

void AccountManager::saveAccount(const Account &account)
{
    qCDebug(logFileSystem) << "Saving account details to local database...";

    if (!m_dbManager->saveAccountMetadata(account)) {
        qCCritical(logFileSystem) << "Failed to save account details to the local database.";
        emit accountSaveFailed(tr("Could not save account details to the local database."));
        return;
    }

    m_pendingSaveAccount = account;
    m_pendingSaveAccount.id = m_dbManager->findAccountId(account.emailAddress);

    m_pendingSecretOps = 3;
    m_pendingOpsFailed = false;
    m_credentialStore->write(account.emailAddress, QString(CREDENTIAL_STORE_ACCESS_TOKEN_KEY_NAME), account.oauthAccessToken);
    m_credentialStore->write(account.emailAddress, QString(CREDENTIAL_STORE_REFRESH_TOKEN_KEY_NAME), account.oauthRefreshToken);
    m_credentialStore->write(account.emailAddress, QString(CREDENTIAL_STORE_APP_SPECIFIC_PASSWORD_KEY_NAME), account.appSpecificPassword);
}

void AccountManager::loadSavedAccount()
{
    qCDebug(logFileSystem) << "Loading saved account details...";

    Account metadata;
    if (!m_dbManager->loadAccountMetadata(metadata)) {
        qCDebug(logFileSystem) << "No saved account found";
        emit noSavedAccountFound();
        return;
    }

    m_workingAccount = metadata;
    m_pendingSecretOps = 3;
    m_pendingOpsFailed = false;
    m_credentialStore->read(metadata.emailAddress, QString(CREDENTIAL_STORE_ACCESS_TOKEN_KEY_NAME));
    m_credentialStore->read(metadata.emailAddress, QString(CREDENTIAL_STORE_REFRESH_TOKEN_KEY_NAME));
    m_credentialStore->read(metadata.emailAddress, QString(CREDENTIAL_STORE_APP_SPECIFIC_PASSWORD_KEY_NAME));
}

void AccountManager::clearSavedAccount()
{
    qCDebug(logFileSystem) << "Clearing saved account details...";

    Account metadata;
    if (m_dbManager->loadAccountMetadata(metadata)) {
        for (const QString &secretName : secretNames())
            m_credentialStore->remove(metadata.emailAddress, secretName);
    }
    m_dbManager->clearAccountMetadata();

    qCDebug(logFileSystem) << "Successfully cleared saved account details";
    emit accountCleared();
}

QStringList AccountManager::secretNames()
{
    return {
        QString(CREDENTIAL_STORE_ACCESS_TOKEN_KEY_NAME),
        QString(CREDENTIAL_STORE_REFRESH_TOKEN_KEY_NAME),
        QString(CREDENTIAL_STORE_APP_SPECIFIC_PASSWORD_KEY_NAME)
    };
}

void AccountManager::onCredentialStoreWriteFinished(const QString &emailAddress, const QString &secretName, const bool ok)
{
    Q_UNUSED(emailAddress)
    Q_UNUSED(secretName)
    qCDebug(logFileSystem) << "Credential store write finished: " << ok;

    if (!ok)
        m_pendingOpsFailed = true;

    if (--m_pendingSecretOps > 0)
        return;

    if (m_pendingOpsFailed) {
        qCWarning(logFileSystem) << "Could not write credentials to the system keychain.";
        emit accountSaveFailed(tr("Could not write credentials to the system keychain."));
    } else {
        qCDebug(logFileSystem) << "Successfully saved account details to system keychain.";
        emit accountSaved(m_pendingSaveAccount);
    }
}

void AccountManager::onCredentialStoreReadFinished(const QString &emailAddress, const QString &secretName, const QString &value, const bool ok)
{
    Q_UNUSED(emailAddress)
    qCDebug(logFileSystem) << "Credential store read finished: " << ok;

    if (ok) {
        if (secretName == QString(CREDENTIAL_STORE_ACCESS_TOKEN_KEY_NAME))
            m_workingAccount.oauthAccessToken = value;
        else if (secretName == QString(CREDENTIAL_STORE_REFRESH_TOKEN_KEY_NAME))
            m_workingAccount.oauthRefreshToken = value;
        else if (secretName == QString(CREDENTIAL_STORE_APP_SPECIFIC_PASSWORD_KEY_NAME))
            m_workingAccount.appSpecificPassword = value;
    }

    if (--m_pendingSecretOps > 0)
        return;

    qCDebug(logFileSystem) << "Successfully loaded account details from system keychain.";
    emit accountLoaded(m_workingAccount);
}
