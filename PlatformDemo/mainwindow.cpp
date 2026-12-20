#include "mainwindow.h"

#include "platformservices.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
#include <QStringConverter>
#include <QTextEdit>
#include <QTextStream>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent, PlatformServices *services)
    : QWidget(parent)
    , m_services(services)
{
    setupUi();

    connect(m_services, &PlatformServices::showRequested, this, [this] {
        show();
        raise();
        activateWindow();
        report(QStringLiteral("Окно восстановлено из трея"));
    });
    connect(m_services, &PlatformServices::quitRequested, this, [this] {
        m_forceQuit = true;
        close();
    });
    connect(m_services, &PlatformServices::logLine, this, [this](const QString &line) {
        report(line);
    });

    m_platformCard->setText(QStringLiteral("Платформа сборки: %1\n%2\n%3")
        .arg(PlatformServices::platformName(),
             PlatformServices::runtimeInfo(),
             PlatformServices::hotkeyHint()));
    report(QStringLiteral("Приложение готово. Платформа: %1")
           .arg(PlatformServices::platformName()));
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("PlatformDemo – адаптация под две системы"));
    resize(820, 640);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    m_platformCard = new QLabel(this);
    m_platformCard->setWordWrap(true);
    m_platformCard->setStyleSheet(QStringLiteral("QLabel { background:#f0f4fa; padding:8px; }"));
    root->addWidget(m_platformCard);

    auto *buttons = new QHBoxLayout();
    auto *pathsBtn = new QPushButton(QStringLiteral("Пути и разделители"), this);
    auto *encBtn = new QPushButton(QStringLiteral("Кодировки"), this);
    auto *noteBtn = new QPushButton(QStringLiteral("Уведомление"), this);
    auto *trayBtn = new QPushButton(QStringLiteral("Скрыть в трей"), this);
    auto *helpBtn = new QPushButton(QStringLiteral("Справка по клавишам"), this);
    buttons->addWidget(pathsBtn);
    buttons->addWidget(encBtn);
    buttons->addWidget(noteBtn);
    buttons->addWidget(trayBtn);
    buttons->addWidget(helpBtn);
    root->addLayout(buttons);

    m_trayOnClose = new QCheckBox(QStringLiteral("Сворачивать в трей при закрытии окна"), this);
    m_trayOnClose->setChecked(true);
    root->addWidget(m_trayOnClose);

    m_report = new QTextEdit(this);
    m_report->setReadOnly(true);
    root->addWidget(m_report, 1);

    connect(pathsBtn, &QPushButton::clicked, this, &MainWindow::showPaths);
    connect(encBtn, &QPushButton::clicked, this, &MainWindow::showEncodings);
    connect(noteBtn, &QPushButton::clicked, this, &MainWindow::sendNotification);
    connect(trayBtn, &QPushButton::clicked, this, &MainWindow::hideToTray);
    connect(helpBtn, &QPushButton::clicked, this, &MainWindow::showHotkeyHelp);

    // Стандартные последовательности: модификатор подставляется платформой.
    m_saveShortcut = new QShortcut(QKeySequence(QKeySequence::Save), this);
    connect(m_saveShortcut, &QShortcut::activated, this, &MainWindow::saveReport);

    m_toggleShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_T), this);
    connect(m_toggleShortcut, &QShortcut::activated, this, [this] {
        if (isVisible())
            hide();
        else {
            show();
            raise();
        }
    });

    m_helpShortcut = new QShortcut(QKeySequence(Qt::Key_F1), this);
    connect(m_helpShortcut, &QShortcut::activated, this, &MainWindow::showHotkeyHelp);
}

void MainWindow::report(const QString &line)
{
    m_report->append(line);
}

void MainWindow::showPaths()
{
    report(QStringLiteral("--- Пути и разделители ---"));
    report(PlatformServices::pathReport());
}

void MainWindow::showEncodings()
{
    report(QStringLiteral("--- Кодировки ---"));
    report(PlatformServices::encodingReport());
}

void MainWindow::sendNotification()
{
    m_services->notify(QStringLiteral("PlatformDemo"),
                       QStringLiteral("Проверочное уведомление на платформе %1")
                           .arg(PlatformServices::platformName()));
}

void MainWindow::hideToTray()
{
    if (!m_services->trayAvailable()) {
        QMessageBox::information(this, QStringLiteral("Трей"),
                                 QStringLiteral("Системный трей недоступен в этой сессии, "
                                                "сворачивание не выполнено"));
        report(QStringLiteral("Сворачивание отклонено: трей недоступен"));
        return;
    }
    hide();
    m_services->notify(QStringLiteral("PlatformDemo"),
                       QStringLiteral("Приложение свёрнуто в системный трей"));
}

void MainWindow::showHotkeyHelp()
{
    QFile file(QStringLiteral(":/text/hotkeys.txt"));
    QString text;
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        text = QString::fromUtf8(file.readAll());
    else
        text = QStringLiteral("Текст справки не загружен: ресурс недоступен.");

    text += QLatin1Char('\n') + PlatformServices::hotkeyHint();
    QMessageBox::information(this, QStringLiteral("Горячие клавиши"), text);
    report(QStringLiteral("Показана справка по горячим клавишам"));
}

void MainWindow::saveReport()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    const QString path = QDir(dir).filePath(QStringLiteral("platform_report.txt"));

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        report(QStringLiteral("ОТКАЗ: не удалось сохранить отчёт: %1").arg(file.errorString()));
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << m_report->toPlainText();
    out.flush();
    file.close();

    report(QStringLiteral("Отчёт сохранён: %1").arg(path));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Сворачивание в трей – поведение платформы с областью уведомлений;
    // при недоступности трея окно закрывается как обычно.
    if (!m_forceQuit && m_trayOnClose->isChecked() && m_services->trayAvailable()) {
        hide();
        m_services->notify(QStringLiteral("PlatformDemo"),
                           QStringLiteral("Окно закрыто: приложение осталось в трее"));
        event->ignore();
        return;
    }
    event->accept();
}
