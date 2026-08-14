#pragma once

#include <QCoreApplication>
#include <QSysInfo>
#include <QScreen>
#include <QGuiApplication>
#include <QStorageInfo>
#include <QThread>
#include <QOperatingSystemVersion>
#include <QDir>
#include <QDebug>

#include "../logger-categories.h"

#ifdef Q_OS_WIN

#include "windows/crash-handler.h"

#else

#include "macos/crash-handler.h"
#include "linux/crash-handler.h"

#endif


bool isRunningAsAdmin();
void logDeviceInfo();
