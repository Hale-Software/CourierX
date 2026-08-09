#pragma once

#include <QCoreApplication>
#include <QSysInfo>
#include <QScreen>
#include <QGuiApplication>
#include <QStorageInfo>
#include <QThread>
#include <QOperatingSystemVersion>
#include <QDebug>

#ifdef Q_OS_WIN

#include "windows/crash-handler.h"

#else

#include "macos/crash-handler.h"
#include "linux/crash-handler.h"

#endif


static void logDeviceInfo();
