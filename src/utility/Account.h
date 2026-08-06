#pragma once

#include <QString>

#include "MailProvider.h"

// iCloud requires an app-specific password (generated at appleid.apple.com)
// for any third-party IMAP/SMTP client -- the regular Apple ID password will
// not work here.
//
// Gmail no longer accepts a plain account password over IMAP/SMTP for
// third-party clients either; it requires OAuth2 (XOAUTH2), so a Gmail
// Account carries tokens instead of appSpecificPassword.
struct Account
{
    MailProvider provider = MailProvider::ICloud;

    QString displayName;
    QString emailAddress;

    // iCloud auth
    QString appSpecificPassword;

    // Gmail auth (OAuth2 / XOAUTH2)
    QString oauthAccessToken;
    QString oauthRefreshToken;
    QString oauthClientId;
    QString oauthClientSecret;

    QString imapHost = QStringLiteral("imap.mail.me.com");
    quint16 imapPort = 993;      // implicit TLS

    QString smtpHost = QStringLiteral("smtp.mail.me.com");
    quint16 smtpPort = 587;      // STARTTLS

    // Optional PIM sync. Off by default -- enabling these on the Gmail
    // side also widens the OAuth consent scope, so the login UI only
    // requests them when the user asks for it.
    bool syncCalendar = false;
    bool syncContacts = false;

    // CalDAV/CardDAV well-known entry points. iCloud requires a discovery
    // dance (see CalDavClient/CardDavClient) that resolves to a
    // per-account server; Google's endpoints are deterministic from the
    // email address so no discovery is needed there.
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
