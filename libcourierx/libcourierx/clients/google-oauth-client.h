#pragma once

#include <QObject>
#include <QString>


class QOAuth2AuthorizationCodeFlow;
class QOAuthHttpServerReplyHandler;
class QNetworkAccessManager;
class QNetworkReply;
class QUrl;

/**
 *  @class GoogleOAuthClient
 *  @brief Google OAuth2 client
 *
 *  Drives the "installed app" OAuth2 flow for Gmail:
 *    1. Opens the user's browser to Google's consent screen.
 *    2. Catches the redirect on a loopback HTTP server (127.0.0.1:<port>).
 *    3. Exchanges the authorization code for access + refresh tokens.
 *    4. Looks up the signed-in address via Google's userinfo endpoint so the
 *       caller doesn't have to ask the user to type their email separately.
 */
class GoogleOAuthClient : public QObject
{
    Q_OBJECT
public:
    explicit GoogleOAuthClient(QObject *parent = nullptr);

    // clientSecret may be empty if the OAuth client was registered as a
    // "Desktop app" using PKCE only; Google still issues one for Desktop
    // clients today, but treat it as non-secret since it ships in the app.
    void authorize(bool includeCalendar = false, bool includeContacts = false);
    void refreshAccessToken(const QString& refreshToken);

signals:
    void authorized(const QString &accessToken, const QString &refreshToken, const QString &emailAddress);
    void authorizationFailed(const QString &reason);
    void tokenRefreshed(const QString& newAccessToken, int expiresInSeconds);
    void tokenRefreshFailed(const QString& errorReason);

private slots:
    void authorizeWithBrowser(const QUrl &url);
    void onAuthorizationSuccess();
    void onAuthorizationFailure(const QString &error, const QString &errorDescription, const QUrl &url);
    void onRefreshTokenReplyFinished();
    void onFetchUserInfoReplyFinished();

private:
    void fetchEmailAddress();

    /**
     * @brief Builds Google OAuth2 scope string.
     *
     * @param includeCalendar
     * @param includeContacts
     * @return
     */
    QString buildScopes(const bool includeCalendar, const bool includeContacts);

    QOAuth2AuthorizationCodeFlow *m_flow;
    QOAuthHttpServerReplyHandler *m_replyHandler;
    QNetworkAccessManager *m_network;
    QNetworkReply *m_refreshTokenReply;
    QNetworkReply *m_fetchUserInfoReply;
    QString m_pendingAccessToken;
    QString m_pendingRefreshToken;

};
