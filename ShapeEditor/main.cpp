#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // Цикл событий обязателен: именно он доставляет mouse-события
    // и выполняет запланированные update() -> paintEvent().
    return app.exec();
}
