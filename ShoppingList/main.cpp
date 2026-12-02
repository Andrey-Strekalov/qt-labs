#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // Цикл событий обязателен (ЛР3/ЛР4): без него не будет ни перерисовок
    // по сигналам модели, ни открытия редактора по двойному клику.
    return app.exec();
}
