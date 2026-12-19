#include "mainwindow.h"

#include "ui_aboutdialog.h"

#include <QCoreApplication>
#include <QDialog>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QLibraryInfo>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QSslSocket>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QVariant>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    report(QStringLiteral("Нажмите «Проверить окружение»: отчёт покажет, чего не хватает."));
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("DeployDemo – проверка дистрибутива"));
    resize(760, 560);

    auto *root = new QVBoxLayout(this);
    auto *buttons = new QHBoxLayout();
    m_checkBtn = new QPushButton(QStringLiteral("Проверить окружение"), this);
    m_aboutBtn = new QPushButton(QStringLiteral("О программе"), this);
    buttons->addWidget(m_checkBtn);
    buttons->addWidget(m_aboutBtn);
    buttons->addStretch();
    root->addLayout(buttons);

    m_report = new QTextEdit(this);
    m_report->setReadOnly(true);
    root->addWidget(m_report, 1);

    connect(m_checkBtn, &QPushButton::clicked, this, &MainWindow::checkEnvironment);
    connect(m_aboutBtn, &QPushButton::clicked, this, &MainWindow::showAbout);
}

void MainWindow::report(const QString &line)
{
    m_report->append(line);
}

void MainWindow::checkEnvironment()
{
    m_report->clear();

    report(QStringLiteral("Версия Qt во время работы: %1").arg(QString::fromLatin1(qVersion())));
    report(QStringLiteral("Версия Qt при сборке: %1").arg(QStringLiteral(QT_VERSION_STR)));
    report(QStringLiteral("Путь поиска плагинов: %1")
               .arg(QLibraryInfo::path(QLibraryInfo::PluginsPath)));
    report(QStringLiteral("Каталог приложения: %1")
               .arg(QCoreApplication::applicationDirPath()));
    report(QString());

    report(QStringLiteral("Драйверы баз данных: %1")
               .arg(QSqlDatabase::drivers().join(QStringLiteral(", "))));
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        report(QStringLiteral("ОТКАЗ: драйвер SQLite не найден – не скопирован плагин драйверов."));
    } else {
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                         QStringLiteral("deploy_check"));
            db.setDatabaseName(QStringLiteral(":memory:"));
            if (!db.open()) {
                report(QStringLiteral("ОТКАЗ: база не открылась: %1")
                           .arg(db.lastError().text()));
            } else {
                QSqlQuery query(db);
                query.exec(QStringLiteral("CREATE TABLE probe (id INTEGER PRIMARY KEY, name TEXT)"));
                query.exec(QStringLiteral("INSERT INTO probe (name) VALUES ('первая'), ('вторая')"));
                if (query.exec(QStringLiteral("SELECT COUNT(*) FROM probe")) && query.next()) {
                    report(QStringLiteral("База работает, строк в пробной таблице: %1")
                               .arg(query.value(0).toInt()));
                } else {
                    report(QStringLiteral("ОТКАЗ: запрос не выполнен: %1")
                               .arg(query.lastError().text()));
                }
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(QStringLiteral("deploy_check"));
    }
    report(QString());

    report(QStringLiteral("Защищённое соединение поддерживается: %1")
               .arg(QSslSocket::supportsSsl() ? QStringLiteral("да") : QStringLiteral("НЕТ")));
    report(QStringLiteral("Версия библиотеки шифрования: %1")
               .arg(QSslSocket::sslLibraryVersionString()));
    const QNetworkAccessManager manager;
    report(QStringLiteral("Поддерживаемые схемы: %1")
               .arg(manager.supportedSchemes().join(QStringLiteral(", "))));
    report(QString());

    const QIcon icon(QStringLiteral(":/icons/app.svg"));
    report(QStringLiteral("Значок из ресурсов: %1")
               .arg(icon.isNull()
                        ? QStringLiteral("ПУСТОЙ – нет обработчика формата или ресурса")
                        : QStringLiteral("загружен")));

    QFile aboutFile(QStringLiteral(":/text/about.txt"));
    if (aboutFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QByteArray bytes = aboutFile.readAll();
        report(QStringLiteral("Текст из ресурсов прочитан, байт: %1").arg(bytes.size()));
    } else {
        report(QStringLiteral("ОТКАЗ: текст из ресурсов не прочитан – ресурсы не встроены."));
    }
}

void MainWindow::showAbout()
{
    QDialog dialog(this);
    Ui::AboutDialog form;
    form.setupUi(&dialog);

    QFile file(QStringLiteral(":/text/about.txt"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        form.textLabel->setText(QString::fromUtf8(file.readAll()));
    else
        form.textLabel->setText(QStringLiteral("Текст не загружен: ресурс недоступен."));

    connect(form.closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}
