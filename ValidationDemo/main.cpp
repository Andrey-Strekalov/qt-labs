#include <QApplication>
#include <QDebug>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStringList>

#include "logger.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("ValidationDemo"));

    // Журнал устанавливаем до создания окна: поймаем сообщения ранней инициализации.
    // Основной каталог данных может быть недоступен, поэтому пробуем запасной.
    const QStringList candidates = {
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
    };

    QStringList failures;
    bool logReady = false;
    for (const QString &directory : candidates) {
        QString error;
        if (Logger::install(directory, &error)) {
            logReady = true;
            qInfo() << "Журнал открыт:" << Logger::filePath();
            break;
        }
        failures << QStringLiteral("%1 — %2").arg(directory, error);
    }

    if (!logReady) {
        // Обработчик не установлен, поэтому причина видна только здесь.
        QMessageBox::warning(nullptr, QStringLiteral("Журнал"),
                             QStringLiteral("Не удалось открыть журнал:\n%1")
                                 .arg(failures.join(QLatin1Char('\n'))));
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
