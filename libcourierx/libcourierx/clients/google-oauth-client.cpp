#include <QDesktopServices>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QUrlQuery>
#include <QDebug>

#include "google-oauth-client.h"
#include "../constants.h"
#include <libcourierx/config.h>


namespace {
const QUrl kAuthUrl(GOOGLE_AUTH_URL);
const QUrl kTokenUrl(GOOGLE_TOKEN_URL);
const QUrl kUserInfoUrl(GOOGLE_USER_INFO_URL);

// Mail scope is always requested (XOAUTH2 for IMAP/SMTP); "email" lets us
// look up the signed-in address afterwards without a separate text field.
// Calendar/contacts scopes are added only when the user opts into that
// sync, so the consent screen only ever asks for what's actually used.
// The CalDAV/CardDAV bridges predate Google's granular read-only scopes,
// so full access scopes are what they actually honor.
QString buildScopes(const bool includeCalendar, const bool includeContacts)
{
    QStringList scopes{ GOOGLE_EMAIL_URL, QStringLiteral("email") };
    if (includeCalendar)
        scopes << GOOGLE_CALENDAR_URL;
    if (includeContacts)
        scopes << GOOGLE_CONTACTS_URL;
    return scopes.join(QLatin1Char(' '));
}
}

GoogleOAuthClient::GoogleOAuthClient(QObject *parent)
    : QObject(parent),
      m_replyHandler(0, this)
{
    m_flow.setAuthorizationUrl(kAuthUrl);
    m_flow.setAccessTokenUrl(kTokenUrl);
    m_flow.setReplyHandler(&m_replyHandler);

    // Google's installed-app flow expects offline access so we get a
    // refresh token back, and a consent prompt so that refresh token is
    // actually issued on repeat sign-ins.
    m_flow.setModifyParametersFunction(
        [](const QAbstractOAuth::Stage stage, QMultiMap<QString, QVariant> *params) {
            if (stage == QAbstractOAuth::Stage::RequestingAuthorization) {
                params->insert(QStringLiteral("access_type"), QStringLiteral("offline"));
                params->insert(QStringLiteral("prompt"), QStringLiteral("consent"));
            }
        });

    connect(&m_flow, &QOAuth2AuthorizationCodeFlow::authorizeWithBrowser,
            this, [](const QUrl &url) { QDesktopServices::openUrl(url); });

    connect(&m_flow, &QOAuth2AuthorizationCodeFlow::granted, this, [this]() {
        m_pendingAccessToken = m_flow.token();
        m_pendingRefreshToken = m_flow.refreshToken();
        fetchEmailAddress();
    });

    connect(&m_flow, &QOAuth2AuthorizationCodeFlow::error, this,
            [this](const QString &error, const QString &description, const QUrl &) {
                emit authorizationFailed(QStringLiteral("%1: %2").arg(error, description));
            });
}

void GoogleOAuthClient::authorize(const bool includeCalendar, const bool includeContacts)
{
    if (QString(GOOGLE_CLIENT_ID).isEmpty()) {
        emit authorizationFailed(
            QStringLiteral("No Google OAuth client ID configured. See README.md."));
        return;
    }

    m_flow.setScope(buildScopes(includeCalendar, includeContacts));
    m_flow.setClientIdentifier(QString(GOOGLE_CLIENT_ID));
    if (!QString(GOOGLE_CLIENT_SECRET).isEmpty())
        m_flow.setClientIdentifierSharedKey(QString(GOOGLE_CLIENT_SECRET));

    if (!m_replyHandler.isListening()) {
        emit authorizationFailed(
            QStringLiteral("Could not start local redirect listener for OAuth callback."));
        return;
    }

    m_flow.grant();
}

void GoogleOAuthClient::refreshAccessToken(const QString &refreshToken)
{
    QUrl url(GOOGLE_TOKEN_URL);
    QNetworkRequest request(url);

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    QUrlQuery params;
    params.addQueryItem("client_id", QString(GOOGLE_CLIENT_ID));
    params.addQueryItem("client_secret", QString(GOOGLE_CLIENT_SECRET));
    params.addQueryItem("refresh_token", refreshToken);
    params.addQueryItem("grant_type", "refresh_token");

    QByteArray postData = params.toString(QUrl::FullyEncoded).toUtf8();

    QNetworkReply* reply = m_network.post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() == QNetworkReply::NoError) {
            QByteArray response = reply->readAll();
            QJsonDocument jsonDoc = QJsonDocument::fromJson(response);
            QJsonObject jsonObj = jsonDoc.object();

            QString newAccessToken = jsonObj.value("access_token").toString();
            int expiresIn = jsonObj.value("expires_in").toInt();

            emit tokenRefreshed(newAccessToken, expiresIn);
        } else {
            QString errorStr = reply->errorString();
            QByteArray errorBody = reply->readAll();

            emit tokenRefreshFailed(errorStr);
        }
    });
}

void GoogleOAuthClient::fetchEmailAddress()
{
    QNetworkRequest request(kUserInfoUrl);
    request.setRawHeader("Authorization", ("Bearer " + m_pendingAccessToken).toUtf8());

    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        QString email;
        if (reply->error() == QNetworkReply::NoError) {
            const auto doc = QJsonDocument::fromJson(reply->readAll());
            email = doc.object().value(QStringLiteral("email")).toString();
        }

        if (email.isEmpty()) {
            emit authorizationFailed(
                QStringLiteral("Signed in, but could not retrieve the account email: %1")
                    .arg(reply->errorString()));
            return;
        }

        emit authorized(m_pendingAccessToken, m_pendingRefreshToken, email);
    });
}
