#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Имена определяют каталог данных и область хранения настроек.
    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("WeatherDiary"));

    MainWindow window;
    window.show();

    // Цикл событий обязателен: сигнал завершения запроса доставляется через него.
    return app.exec();
}
