#pragma once

#include <QObject>
#include <QString>
#include <QOAuth2AuthorizationCodeFlow>
#include <QOAuthHttpServerReplyHandler>
#include <QNetworkAccessManager>


class QDesktopServices;
class QNetworkRequest;
class QNetworkReply;
class QJsonDocument;
class QJsonObject;
class QUrl;
class QUrlQuery;
class QDebug;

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

private:
    void fetchEmailAddress();

    QOAuth2AuthorizationCodeFlow m_flow;
    QOAuthHttpServerReplyHandler m_replyHandler;
    QNetworkAccessManager m_network;
    QString m_pendingAccessToken;
    QString m_pendingRefreshToken;

};
