#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("CurrencyConverter"));

    MainWindow window;
    window.show();

    return app.exec();
}
