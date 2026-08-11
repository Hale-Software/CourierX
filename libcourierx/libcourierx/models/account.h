#pragma once

#include <QString>
#include <QDebug>

#include "mail-provider.h"
#include "../constants.h"


struct Account
{
    int id = -1;
    MailProvider provider = MailProvider::ICloud;
    QString displayName;
    QString emailAddress;
    QString appSpecificPassword;
    QString oauthAccessToken;
    QString oauthRefreshToken;
    QString oauthClientId;
    QString oauthClientSecret;
    QString imapHost = ICLOUD_IMAP_HOST_URL;
    quint16 imapPort = ICLOUD_IMAP_PORT;
    QString smtpHost = ICLOUD_SMTP_HOST_URL;
    quint16 smtpPort = ICLOUD_SMTP_PORT;
    bool syncCalendar = false;
    bool syncContacts = false;
    QString caldavWellKnownUrl = ICLOUD_CALENDAR_URL;
    QString carddavWellKnownUrl = ICLOUD_CONTACTS_URL;

    static Account makeICloud()
    {
        Account a;
        a.provider = MailProvider::ICloud;
        a.imapHost = ICLOUD_IMAP_HOST_URL;
        a.imapPort = ICLOUD_IMAP_PORT;
        a.smtpHost = ICLOUD_SMTP_HOST_URL;
        a.smtpPort = ICLOUD_SMTP_PORT;
        return a;
    }

    static Account makeGmail()
    {
        Account a;
        a.provider = MailProvider::Gmail;
        a.imapHost = GOOGLE_IMAP_HOST_URL;
        a.imapPort = GOOGLE_IMAP_PORT;
        a.smtpHost = GOOGLE_SMTP_HOST_URL;
        a.smtpPort = GOOGLE_SMTP_PORT;
        return a;
    }

    bool isValid() const
    {
        if (emailAddress.isEmpty())
            return false;

        switch (provider) {
        case MailProvider::ICloud:
            return !appSpecificPassword.isEmpty();
        case MailProvider::Gmail:
            return !oauthAccessToken.isEmpty();
        }
        return false;
    }
};
