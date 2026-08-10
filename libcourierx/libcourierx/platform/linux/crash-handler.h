#pragma once

#include <QString>
#include <QDir>
#include <QDateTime>
#include <QStandardPaths>

#include <csignal>
#include <exception>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <execinfo.h>
#include <unistd.h>


class CrashHandler
{
public:
    static void install();

private:
    static char s_crashLogPath[1024];
    static void handleSignal(int signal);
    static void handleTerminate();
    static void writeCrashReport(const char* reason);

};
