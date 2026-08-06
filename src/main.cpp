#include <QApplication>
#include "MainWindow.h"
#include <config.h>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(COURIERX_COMPANY_NAME);
    QApplication::setApplicationName(COURIERX_PRODUCT_NAME);
    QApplication::setApplicationVersion(COURIERX_VERSION_CANONICAL);

    MainWindow window;
    window.show();

    return app.exec();
}
