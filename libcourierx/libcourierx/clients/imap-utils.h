#pragma once

#include <QString>
#include <QDateTime>
#include <QRegularExpression>

/**
 ** @brief IMAP Client States
*/
enum class State
{
    Disconnected,
    Connecting,
    AwaitingGreeting,
    LoggingIn,
    Idle,
    Selecting,
    FetchingList,
    FetchingBody,
    SelectingForNewMail,
    FetchingNewMail,
    Idling,
    FetchingFolders,
    SettingFlags,
    SelectingForDelete,
    Deleting,
    Expunging
};

QString stateToString(const State state);
bool hasImapControlChars(const QString &value);
QString imapQuoteString(const QString &value);
QString unfoldHeaders(const QString &text);
QString decodeMimeHeaderWord(const QString &raw);
QDateTime parseImapDate(const QString &raw);
