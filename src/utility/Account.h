#pragma once

#include <QString>
#include <QDebug>

#include "MailProvider.h"


struct Account
{
    MailProvider provider = MailProvider::ICloud;
    QString displayName;
    QString emailAddress;
    QString appSpecificPassword;
    QString oauthAccessToken;
    QString oauthRefreshToken;
    QString oauthClientId;
    QString oauthClientSecret;
    QString imapHost = QStringLiteral("imap.mail.me.com");
    quint16 imapPort = 993;
    QString smtpHost = QStringLiteral("smtp.mail.me.com");
    quint16 smtpPort = 587;
    bool syncCalendar = false;
    bool syncContacts = false;
    QString caldavWellKnownUrl = QStringLiteral("https://caldav.icloud.com/.well-known/caldav");
    QString carddavWellKnownUrl = QStringLiteral("https://contacts.icloud.com/.well-known/carddav");

    static Account makeICloud()
    {
        Account a;
        a.provider = MailProvider::ICloud;
        a.imapHost = QStringLiteral("imap.mail.me.com");
        a.imapPort = 993;
        a.smtpHost = QStringLiteral("smtp.mail.me.com");
        a.smtpPort = 587;
        return a;
    }

    static Account makeGmail()
    {
        Account a;
        a.provider = MailProvider::Gmail;
        a.imapHost = QStringLiteral("imap.gmail.com");
        a.imapPort = 993;
        a.smtpHost = QStringLiteral("smtp.gmail.com");
        a.smtpPort = 587;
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
