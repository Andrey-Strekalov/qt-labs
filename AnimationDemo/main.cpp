#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // Цикл событий обязателен: именно в нём живёт единый таймер анимаций.
    // Без app.exec() не тикнет ни одна QPropertyAnimation.
    return app.exec();
}
