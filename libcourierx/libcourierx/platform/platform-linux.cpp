#include "platform.h"

#include <unistd.h>


bool isRunningAsAdmin()
{
    return (geteuid() == 0);
}

void logDeviceInfo()
{
    const QString osStr = QString("OS: %1 (%2)")
        .arg(QSysInfo::prettyProductName())
        .arg(QSysInfo::kernelType() + " " + QSysInfo::kernelVersion());

    const QString cpuStr = QString("CPU Architecture: %1 (Build: %2)")
        .arg(QSysInfo::currentCpuArchitecture())
        .arg(QSysInfo::buildCpuArchitecture());

    const QString threadStr = QString("Logical Cores: %1").arg(QThread::idealThreadCount());

    QString screenStr = "Display: Unknown";
    if (QScreen *primaryScreen = QGuiApplication::primaryScreen()) {
        const QRect geometry = primaryScreen->geometry();
        screenStr = QString("Display: %1x%2 @ %3Hz")
            .arg(geometry.width())
            .arg(geometry.height())
            .arg(primaryScreen->refreshRate());
    }

    const QStorageInfo storage(QDir::currentPath());
    const QString storageStr = QString("Storage: %1 GB Free / %2 GB Total")
        .arg(storage.bytesAvailable() / (1024 * 1024 * 1024))
        .arg(storage.bytesTotal() / (1024 * 1024 * 1024));

    const QString adminStr = QString("Running as root: %1").arg(isRunningAsAdmin() ? "Yes" : "No");

    const QString finalSpecLog = QString("\n--- DEVICE SPECIFICATIONS ---\n%1\n%2\n%3\n%4\n%5\n%6\n-----------------------------")
        .arg(osStr, cpuStr, threadStr, screenStr, storageStr, adminStr);

    qCDebug(logCore) << finalSpecLog;
}
