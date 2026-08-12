#pragma once

#include <QString>


// Google
QString const GOOGLE_IMAP_HOST_URL = "imap.gmail.com";
quint16 const GOOGLE_IMAP_PORT = 993;
QString const GOOGLE_SMTP_HOST_URL = "smtp.gmail.com";
quint16 const GOOGLE_SMTP_PORT = 587;
QString const GOOGLE_AUTH_URL = "https://accounts.google.com/o/oauth2/v2/auth";
QString const GOOGLE_TOKEN_URL = "https://oauth2.googleapis.com/token";
QString const GOOGLE_USER_INFO_URL = "https://www.googleapis.com/oauth2/v2/userinfo";
QString const GOOGLE_EMAIL_URL = "https://mail.google.com/";
QString const GOOGLE_CALENDAR_URL = "https://www.googleapis.com/auth/calendar";
QString const GOOGLE_CONTACTS_URL = "https://www.googleapis.com/auth/carddav";

// iCloud
QString const ICLOUD_IMAP_HOST_URL = "imap.mail.me.com";
quint16 const ICLOUD_IMAP_PORT = 993;
QString const ICLOUD_SMTP_HOST_URL = "smtp.mail.me.com";
quint16 const ICLOUD_SMTP_PORT = 587;
QString const ICLOUD_CALENDAR_URL = "https://caldav.icloud.com/.well-known/caldav";
QString const ICLOUD_CONTACTS_URL = "https://contacts.icloud.com/.well-known/carddav";

// Misc
QString const LOG_UPLOAD_URL = "https://www.website.com/api/crash-report";
QString const DEFAULT_DATABASE_FILE_NAME = "courierx_cache.sqlite";
QString const CREDENTIAL_STORE_ACCESS_TOKEN_KEY_NAME = "oauthAccessToken";
QString const CREDENTIAL_STORE_REFRESH_TOKEN_KEY_NAME = "oauthRefreshToken";
QString const CREDENTIAL_STORE_APP_SPECIFIC_PASSWORD_KEY_NAME = "appSpecificPassword";
