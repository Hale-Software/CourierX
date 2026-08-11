#include "account-manager.h"


namespace {
const QString kAccessToken = QStringLiteral("oauthAccessToken");
const QString kRefreshToken = QStringLiteral("oauthRefreshToken");
const QString kAppSpecificPassword = QStringLiteral("appSpecificPassword");
}

AccountManager::AccountManager(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent),
      m_dbManager(dbManager),
      m_credentialStore(new CredentialStore(this))
{
    connect(m_credentialStore, &CredentialStore::writeFinished, this, [this](const QString &, const QString &, bool ok) {
        if (!ok)
            m_pendingOpsFailed = true;

        if (--m_pendingSecretOps > 0)
            return;

        if (m_pendingOpsFailed)
            emit accountSaveFailed(tr("Could not write credentials to the system keychain."));
        else
            emit accountSaved(m_pendingSaveAccount);
    });

    connect(m_credentialStore, &CredentialStore::readFinished, this, [this](const QString &, const QString &secretName, const QString &value, bool ok) {
        if (ok) {
            if (secretName == kAccessToken)
                m_workingAccount.oauthAccessToken = value;
            else if (secretName == kRefreshToken)
                m_workingAccount.oauthRefreshToken = value;
            else if (secretName == kAppSpecificPassword)
                m_workingAccount.appSpecificPassword = value;
        }

        if (--m_pendingSecretOps > 0)
            return;

        emit accountLoaded(m_workingAccount);
    });
}

void AccountManager::saveAccount(const Account &account)
{
    if (!m_dbManager->saveAccountMetadata(account)) {
        emit accountSaveFailed(tr("Could not save account details to the local database."));
        return;
    }

    m_pendingSaveAccount = account;
    m_pendingSaveAccount.id = m_dbManager->findAccountId(account.emailAddress);

    m_pendingSecretOps = 3;
    m_pendingOpsFailed = false;
    m_credentialStore->write(account.emailAddress, kAccessToken, account.oauthAccessToken);
    m_credentialStore->write(account.emailAddress, kRefreshToken, account.oauthRefreshToken);
    m_credentialStore->write(account.emailAddress, kAppSpecificPassword, account.appSpecificPassword);
}

void AccountManager::loadSavedAccount()
{
    Account metadata;
    if (!m_dbManager->loadAccountMetadata(metadata)) {
        emit noSavedAccountFound();
        return;
    }

    m_workingAccount = metadata;
    m_pendingSecretOps = 3;
    m_pendingOpsFailed = false;
    m_credentialStore->read(metadata.emailAddress, kAccessToken);
    m_credentialStore->read(metadata.emailAddress, kRefreshToken);
    m_credentialStore->read(metadata.emailAddress, kAppSpecificPassword);
}

void AccountManager::clearSavedAccount()
{
    Account metadata;
    if (m_dbManager->loadAccountMetadata(metadata)) {
        for (const QString &secretName : secretNames())
            m_credentialStore->remove(metadata.emailAddress, secretName);
    }
    m_dbManager->clearAccountMetadata();
    emit accountCleared();
}

QStringList AccountManager::secretNames()
{
    return { kAccessToken, kRefreshToken, kAppSpecificPassword };
}
