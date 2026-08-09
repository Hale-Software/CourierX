#pragma once

#include <QString>
#include <QDir>
#include <QDateTime>
#include <QStandardPaths>

#include <windows.h>
#include <dbghelp.h>


class CrashHandler
{
public:
    static void install();

private:
    static wchar_t s_crashLogPath[MAX_PATH];
    static HANDLE OpenCrashDumpFile(const wchar_t* dumpPath);
    static LONG WINAPI CrashFilter(EXCEPTION_POINTERS *exceptionInfo);

};
