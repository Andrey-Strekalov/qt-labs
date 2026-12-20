#include <QApplication>

#include "mainwindow.h"
#include "platformservices.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("PlatformDemo"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    PlatformServices services;
    MainWindow window(nullptr, &services);
    window.show();

    // Трей создаётся после окна: значок и меню обращаются к готовому интерфейсу.
    services.initTray();

    return app.exec();
}
