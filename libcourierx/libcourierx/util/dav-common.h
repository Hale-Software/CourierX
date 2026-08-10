#pragma once

#include <QNetworkRequest>
#include <QString>

#include "../models/account.h"
#include "../models/mail-provider.h"

namespace DavCommon {

// iCloud CalDAV/CardDAV accept the same app-specific password as IMAP,
// over HTTP Basic auth. Google's CalDAV/CardDAV bridge instead expects
// the OAuth2 access token as a Bearer token, same as its REST APIs.
inline void applyAuth(QNetworkRequest &request, const Account &account)
{
    if (account.provider == MailProvider::Gmail) {
        request.setRawHeader("Authorization", ("Bearer " + account.oauthAccessToken).toUtf8());
    } else {
        const QByteArray credentials =
            (account.emailAddress + ":" + account.appSpecificPassword).toUtf8().toBase64();
        request.setRawHeader("Authorization", "Basic " + credentials);
    }
}

} // namespace DavCommon
