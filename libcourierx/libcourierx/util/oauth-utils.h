#pragma once

#include <QString>
#include <QByteArray>

namespace OAuthUtils {

// Builds the base64-encoded SASL XOAUTH2 initial response, per Google's
// documented format: "user=<email>\x01auth=Bearer <token>\x01\x01"
// Used as the payload for IMAP "AUTHENTICATE XOAUTH2" and SMTP
// "AUTH XOAUTH2".
inline QByteArray buildXOAuth2Token(const QString &email, const QString &accessToken)
{
    QByteArray raw = "user=" + email.toUtf8() + "\x01" + "auth=Bearer " + accessToken.toUtf8()
                      + "\x01\x01";
    return raw.toBase64();
}

} // namespace OAuthUtils
