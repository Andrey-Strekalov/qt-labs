#include <QApplication>
#include <QDebug>
#include <QStandardPaths>

#include "logger.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("ValidationDemo"));

    // Журнал устанавливаем до создания окна: поймаем сообщения ранней инициализации.
    QString problem;
    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!Logger::install(logDir, &problem)) {
        qCritical() << "Журнал не открыт:" << problem;
    } else {
        qInfo() << "Журнал открыт:" << Logger::filePath();
    }

    qDebug() << "Сборка:"
#ifdef QT_NO_DEBUG
             << "итоговая (отладочные проверки отключены)";
#else
             << "отладочная (отладочные проверки включены)";
#endif

    MainWindow window;
    window.show();

    const int result = app.exec();

    qInfo() << "Приложение завершается с кодом" << result;
    Logger::shutdown();
    return result;
}
