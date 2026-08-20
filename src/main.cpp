#include <QApplication>
#include <QCoreApplication>
#include <QSettings>
#include <QMessageBox>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDebug>

#include <libcourierx/logger.h>
#include <libcourierx/platform/platform.h>
#include <libcourierx/exceptions/error-service.h>
#include <libcourierx/util/single-instance-controller.h>
#include <libcourierx/io/database-manager.h>
#include <libcourierx/clients/imap-client.h>

#include "AddAccountDialog.h"
#include "MainWindow.h"
#include "SplashScreenWidget.h"
#include <config.h>


int main(int argc, char *argv[])
{
    CrashHandler::install();

    QApplication app(argc, argv);
    QApplication::setOrganizationName(COURIERX_COMPANY_NAME);
    QApplication::setApplicationName(COURIERX_PRODUCT_NAME);
    QApplication::setApplicationVersion(COURIERX_VERSION_CANONICAL);

    qInstallMessageHandler(Logger::messageHandler);
    qCDebug(logCore) << "CourierX" << COURIERX_VERSION_STRING << "(" << COURIERX_BUILD_TYPE << "build" << COURIERX_BUILD_NUMBER << ") starting...";
    logDeviceInfo();

    QFile file(":/styles/dark-theme.qss"); // Use absolute, relative, or resource path
    if (file.open(QFile::ReadOnly | QFile::Text)) {
        // 2. Read the file contents into a stream
        QTextStream stream(&file);
        QString styleSheet = stream.readAll();

        // 3. Apply the styles globally
        app.setStyleSheet(styleSheet);
        file.close();
    }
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
/*
        auto *addAccountDialog = new AddAccountDialog();
        QObject::connect(addAccountDialog, &AddAccountDialog::accountAdded, []() { QApplication::quit(); });
        addAccountDialog->show();
        app.processEvents();
*/
        auto *splash = new SplashScreenWidget();
        QObject::connect(splash, &SplashScreenWidget::quitRequested, []() { QApplication::quit(); });
        splash->show();
        app.processEvents();

        DatabaseManager dbManager;
        splash->setStatusMessage("Initializing database...");
        if (!dbManager.initializeCache()) {
            splash->close();
            QMessageBox::critical(nullptr, "Database Error", "Failed to initialize local cache.");
            return -1;
        }

        splash->setStatusMessage("Loading accounts...");
        ImapClient imapClient(&dbManager);
        QApplication::setQuitOnLastWindowClosed(false);

        bool runInSystemTray = app.arguments().contains("--system-tray");
        auto *window = new MainWindow(&dbManager, &imapClient, runInSystemTray);

        QObject::connect(window, &MainWindow::readyToShow, splash, &SplashScreenWidget::close);
        QObject::connect(window, &MainWindow::loginRequired, splash, &SplashScreenWidget::close);
        QObject::connect(window, &MainWindow::quitApplication, []() { QApplication::quit(); });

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
