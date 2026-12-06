#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // Цикл событий GUI-потока: без него не придут ни queued-сигналы прогресса,
    // ни события ввода. Рабочий поток имеет СВОЙ цикл (запускает QThread::start).
    return app.exec();
}
