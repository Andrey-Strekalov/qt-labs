#include <QApplication>
#include <QIcon>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("DeployDemo"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));

    MainWindow window;
    window.show();

    return app.exec();
}
