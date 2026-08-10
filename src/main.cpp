#include <QApplication>
#include <QCoreApplication>
#include <QSettings>
#include <QMessageBox>
#include <QDir>
#include <QDebug>

#include <libcourierx/platform/platform.h>
#include <libcourierx/exceptions/error-service.h>
#include <libcourierx/util/single-instance-controller.h>
#include <libcourierx/io/database-manager.h>
#include <libcourierx/clients/imap-client.h>

#include "MainWindow.h"
#include <config.h>


int main(int argc, char *argv[])
{
    CrashHandler::install();

    QApplication app(argc, argv);
    QApplication::setOrganizationName(COURIERX_COMPANY_NAME);
    QApplication::setApplicationName(COURIERX_PRODUCT_NAME);
    QApplication::setApplicationVersion(COURIERX_VERSION_CANONICAL);
/*
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    QString appName = QCoreApplication::applicationName();
    QString appPath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());

    bool runOnStartup = false;
    if (runOnStartup) {
        settings.setValue(appName, appPath);
    } else {
        settings.remove(appName);
    }
*/
    try {
        const QString uniqueKey = "CourierX.SingleInstance.Gatekeeper.v1";
        //SingleInstanceController instanceController(uniqueKey);

        //if (instanceController.checkForExistingInstance(QCoreApplication::arguments())) {
        //    return 0;
        //}

        DatabaseManager dbManager;
        if (!dbManager.initializeCache()) {
            QMessageBox::critical(nullptr, "Database Error", "Failed to initialize local cache.");
            return -1;
        }

        ImapClient imapClient(&dbManager);

        QApplication::setQuitOnLastWindowClosed(false);
        MainWindow window(&dbManager, &imapClient);

        QObject::connect(&window, &MainWindow::quitApplication, []() {
           QApplication::quit();
        });

        bool runInSystemTray = app.arguments().contains("--system-tray");
        if (!runInSystemTray) {
            window.show();
        }

        //QObject::connect(&instanceController, &SingleInstanceController::argumentsReceived, [&window](const QStringList &arguments) {
        //   window.setWindowState((window.windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
        //    window.raise();
        //    window.activateWindow();
        //});

        return QApplication::exec();

    } catch (const std::exception &e) {
        QMessageBox::critical(nullptr, "Fatal Crash", e.what());
        return -1;
    }
}
