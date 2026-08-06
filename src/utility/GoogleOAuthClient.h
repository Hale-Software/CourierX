#pragma once

#include <QObject>
#include <QString>
#include <QOAuth2AuthorizationCodeFlow>
#include <QOAuthHttpServerReplyHandler>
#include <QNetworkAccessManager>

// Drives the "installed app" OAuth2 flow for Gmail:
//  1. Opens the user's browser to Google's consent screen.
//  2. Catches the redirect on a loopback HTTP server (127.0.0.1:<port>).
//  3. Exchanges the authorization code for access + refresh tokens.
//  4. Looks up the signed-in address via Google's userinfo endpoint so the
//     caller doesn't have to ask the user to type their email separately.
//
// Requires a Google Cloud OAuth client ID (Desktop app type) -- see
// README.md for how to create one. IMAP/SMTP access needs the
// "https://mail.google.com/" scope, which is a restricted scope subject to
// Google's verification process for anything beyond testing/personal use.
// Calendar/contacts sync are opt-in and add their own scopes to the same
// consent screen so the user only grants what they actually asked for.
class GoogleOAuthClient : public QObject
{
    Q_OBJECT
public:
    explicit GoogleOAuthClient(QObject *parent = nullptr);

    // clientSecret may be empty if the OAuth client was registered as a
    // "Desktop app" using PKCE only; Google still issues one for Desktop
    // clients today, but treat it as non-secret since it ships in the app.
    void authorize(bool includeCalendar = false, bool includeContacts = false);

signals:
    void authorized(const QString &accessToken, const QString &refreshToken, const QString &emailAddress);
    void authorizationFailed(const QString &reason);

private:
    void fetchEmailAddress();

    QOAuth2AuthorizationCodeFlow m_flow;
    QOAuthHttpServerReplyHandler m_replyHandler;
    QNetworkAccessManager m_network;
    QString m_pendingAccessToken;
    QString m_pendingRefreshToken;
};
