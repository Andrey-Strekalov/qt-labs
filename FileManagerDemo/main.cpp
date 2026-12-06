#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Имена задаются ДО создания окна: от них зависит путь AppDataLocation.
    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("FileManagerDemo"));

    MainWindow window;
    window.show();

    return app.exec();
}
