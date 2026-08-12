#include <QOAuth2AuthorizationCodeFlow>
#include <QOAuthHttpServerReplyHandler>
#include <QNetworkAccessManager>
#include <QDesktopServices>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QUrlQuery>
#include <QDebug>

#include "google-oauth-client.h"
#include "../libcourierx.h"


GoogleOAuthClient::GoogleOAuthClient(QObject *parent)
    : QObject(parent),
      m_flow(new QOAuth2AuthorizationCodeFlow(this)),
      m_replyHandler(new QOAuthHttpServerReplyHandler(0, this)),
      m_network(new QNetworkAccessManager(this))
{
    m_flow->setAuthorizationUrl(QUrl(GOOGLE_AUTH_URL));
    m_flow->setAccessTokenUrl(QUrl(GOOGLE_TOKEN_URL));
    m_flow->setReplyHandler(m_replyHandler);
    m_flow->setModifyParametersFunction(
        [](const QAbstractOAuth::Stage stage, QMultiMap<QString, QVariant> *params) {
            if (stage == QAbstractOAuth::Stage::RequestingAuthorization) {
                params->insert(QStringLiteral("access_type"), QStringLiteral("offline"));
                params->insert(QStringLiteral("prompt"), QStringLiteral("consent"));
            }
        });

    connect(m_flow, &QOAuth2AuthorizationCodeFlow::authorizeWithBrowser, this, &GoogleOAuthClient::authorizeWithBrowser);
    connect(m_flow, &QOAuth2AuthorizationCodeFlow::granted, this, &GoogleOAuthClient::onAuthorizationSuccess);
    connect(m_flow, &QOAuth2AuthorizationCodeFlow::error, this, &GoogleOAuthClient::onAuthorizationFailure);
}

void GoogleOAuthClient::authorize(const bool includeCalendar, const bool includeContacts)
{
    qCDebug(logGoogle) << "Starting Google OAuth authorization flow";

    if (QString(GOOGLE_CLIENT_ID).isEmpty()) {
        qCCritical(logGoogle) << "No Google OAuth client ID configured.";
        emit authorizationFailed("No Google OAuth client ID configured.");
        return;
    }

    m_flow->setScope(buildScopes(includeCalendar, includeContacts));
    m_flow->setClientIdentifier(QString(GOOGLE_CLIENT_ID));
    if (!QString(GOOGLE_CLIENT_SECRET).isEmpty())
        m_flow->setClientIdentifierSharedKey(QString(GOOGLE_CLIENT_SECRET));

    if (!m_replyHandler->isListening()) {
        qCCritical(logGoogle) << "Could not start local redirect listener for OAuth callback.";
        emit authorizationFailed("Could not start local redirect listener for OAuth callback.");
        return;
    }

    m_flow->grant();
}

void GoogleOAuthClient::refreshAccessToken(const QString &refreshToken)
{
    qCDebug(logGoogle) << "Refreshing Google OAuth access token";

    const QUrl url(GOOGLE_TOKEN_URL);
    QNetworkRequest request(url);

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    QUrlQuery params;
    params.addQueryItem("client_id", QString(GOOGLE_CLIENT_ID));
    params.addQueryItem("client_secret", QString(GOOGLE_CLIENT_SECRET));
    params.addQueryItem("refresh_token", refreshToken);
    params.addQueryItem("grant_type", "refresh_token");

    const QByteArray postData = params.toString(QUrl::FullyEncoded).toUtf8();

    m_refreshTokenReply = m_network->post(request, postData);
    connect(m_refreshTokenReply, &QNetworkReply::finished, this, &GoogleOAuthClient::onRefreshTokenReplyFinished);
}

void GoogleOAuthClient::authorizeWithBrowser(const QUrl &url)
{
    qCDebug(logGoogle) << "Opening browser to authorize Google OAuth access";
    QDesktopServices::openUrl(url);
}

void GoogleOAuthClient::onAuthorizationSuccess()
{
    qCDebug(logGoogle) << "Google OAuth authorization succeeded";
    m_pendingAccessToken = m_flow->token();
    m_pendingRefreshToken = m_flow->refreshToken();
    fetchEmailAddress();
}

void GoogleOAuthClient::onAuthorizationFailure(const QString &error, const QString &errorDescription, const QUrl &url)
{
    qCWarning(logGoogle) << "Google OAuth authorization failed: " << error << " - " << errorDescription;
    emit authorizationFailed(QStringLiteral("%1: %2").arg(error, errorDescription));
}

void GoogleOAuthClient::onRefreshTokenReplyFinished()
{
    m_refreshTokenReply->deleteLater();

    if (m_refreshTokenReply->error() == QNetworkReply::NoError) {
        qCDebug(logGoogle) << "Google OAuth refresh token reply finished with no error";

        const QByteArray response = m_refreshTokenReply->readAll();
        const QJsonDocument jsonDoc = QJsonDocument::fromJson(response);
        const QJsonObject jsonObj = jsonDoc.object();
        const QString newAccessToken = jsonObj.value("access_token").toString();
        const int expiresIn = jsonObj.value("expires_in").toInt();

        emit tokenRefreshed(newAccessToken, expiresIn);
    } else {
        qCWarning(logGoogle) << "Google OAuth refresh token reply finished with error: "
                             << m_refreshTokenReply->errorString()
                             << " - " << m_refreshTokenReply->readAll();

        emit tokenRefreshFailed(m_refreshTokenReply->errorString());
    }
}

void GoogleOAuthClient::onFetchUserInfoReplyFinished()
{
    m_fetchUserInfoReply->deleteLater();

    QString email;
    if (m_fetchUserInfoReply->error() == QNetworkReply::NoError) {
        qCDebug(logGoogle) << "Google OAuth user info reply finished with no error";

        const auto doc = QJsonDocument::fromJson(m_fetchUserInfoReply->readAll());
        email = doc.object().value(QStringLiteral("email")).toString();
    } else {
        qCWarning(logGoogle) << "Google OAuth user info reply finished with error: "
                             << m_fetchUserInfoReply->errorString()
                             << " - " << m_fetchUserInfoReply->readAll();
    }

    if (email.isEmpty()) {
        qCWarning(logGoogle) << "Signed in, but could not retrieve the account email from Google OAuth. Error: "
                             << m_fetchUserInfoReply->errorString()
                             << " - " << m_fetchUserInfoReply->readAll();

        emit authorizationFailed(
            QStringLiteral("Signed in, but could not retrieve the account email: %1")
                .arg(m_fetchUserInfoReply->errorString()));
        return;
    }

    emit authorized(m_pendingAccessToken, m_pendingRefreshToken, email);
}

void GoogleOAuthClient::fetchEmailAddress()
{
    qCDebug(logGoogle) << "Fetching email address from Google OAuth";

    const QUrl url(GOOGLE_USER_INFO_URL);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", ("Bearer " + m_pendingAccessToken).toUtf8());

    m_fetchUserInfoReply = m_network->get(request);
    connect(m_fetchUserInfoReply, &QNetworkReply::finished, this, &GoogleOAuthClient::onFetchUserInfoReplyFinished);
}

QString GoogleOAuthClient::buildScopes(const bool includeCalendar, const bool includeContacts)
{
    QStringList scopes{ GOOGLE_EMAIL_URL, QStringLiteral("email") };
    if (includeCalendar)
        scopes << GOOGLE_CALENDAR_URL;
    if (includeContacts)
        scopes << GOOGLE_CONTACTS_URL;
    return scopes.join(QLatin1Char(' '));
}
