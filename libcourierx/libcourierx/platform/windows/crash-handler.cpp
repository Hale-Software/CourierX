#include "crash-handler.h"
#include <libcourierx/config.h>


wchar_t CrashHandler::s_crashLogPath[MAX_PATH] = { 0 };

void CrashHandler::install()
{
    const QString crashDir = (QString(COURIERX_BUILD_TYPE) == "Debug") ? "debug/crashes" : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/crashes";

    // Ensure the crash directory exists safely before a crash happens
    if (!QDir().mkpath(crashDir)) {
        qCritical() << "Failed to ensure crash directory exists!";
        return;
    }

    crashDir.toWCharArray(s_crashLogPath);

    // Null-terminate the string properly
    s_crashLogPath[crashDir.length()] = L'\0';

    // Hook the Windows exception filter
    SetUnhandledExceptionFilter(CrashFilter);
}

// Open the crash dump file
HANDLE CrashHandler::OpenCrashDumpFile(const wchar_t* dumpPath)
{
    return CreateFileW(
        dumpPath,
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
}

// The actual callback that writes the dump
LONG WINAPI CrashHandler::CrashFilter(EXCEPTION_POINTERS *exceptionInfo)
{
    // Generate a unique filename using system time
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t dumpPath[MAX_PATH];
    wsprintfW(dumpPath, L"%s\\CourierXCrash_%04d%02d%02d_%02d%02d%02d.dmp", s_crashLogPath, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    // Open the file natively
    const HANDLE hFile = OpenCrashDumpFile(dumpPath);

    if (hFile != INVALID_HANDLE_VALUE) {
        // Configure the Minidump parameters
        MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
        dumpInfo.ThreadId = GetCurrentThreadId();
        dumpInfo.ExceptionPointers = exceptionInfo;
        dumpInfo.ClientPointers = FALSE;

        // Write the dump to disk
        MiniDumpWriteDump(
            GetCurrentProcess(),
            GetCurrentProcessId(),
            hFile,
            MiniDumpNormal,
            &dumpInfo,
            NULL,
            NULL
            );

        CloseHandle(hFile);
    }

    // Tell Windows to execute the standard crash termination
    return EXCEPTION_EXECUTE_HANDLER;
}
