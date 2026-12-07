#include "mainwindow.h"

#include "weatherclient.h"

#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
constexpr int kMaxDiaryEntries = 200;

// Демонстрационные ответы: позволяют проверить оба разбора без сети.
QByteArray demoSearchResponse()
{
    return QByteArrayLiteral(R"({
        "results": [
            {"name": "Москва", "country": "Россия", "admin1": "Москва",
             "latitude": 55.7522, "longitude": 37.6156}
        ]
    })");
}

QByteArray demoForecastResponse()
{
    return QByteArrayLiteral(R"({
        "timezone": "Europe/Moscow",
        "current": {
            "time": "2024-11-14T21:00",
            "temperature_2m": -3.4,
            "relative_humidity_2m": 82,
            "apparent_temperature": -7.1,
            "pressure_msl": 1016.2,
            "wind_speed_10m": 3.2,
            "weather_code": 71
        }
    })");
}
}

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();

    m_client = new WeatherClient(this);
    connect(m_client, &WeatherClient::weatherReceived, this, &MainWindow::onWeatherReceived);
    connect(m_client, &WeatherClient::requestFailed, this, &MainWindow::onRequestFailed);
    connect(m_client, &WeatherClient::logLine, this, [this](const QString &line) { log(line); });
    connect(m_client, &WeatherClient::stageChanged, this, [this](const QString &stage) {
        m_status->setText(QStringLiteral("Этап: %1").arg(stage));
    });

    QSettings settings;
    m_cityEdit->setText(settings.value(QStringLiteral("lastCity"),
                                       QStringLiteral("Москва")).toString());

    loadDiary();
    refreshDiaryTable();
    log(QStringLiteral("[INIT] каталог данных: %1")
        .arg(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Погодный дневник – HTTP и JSON"));
    resize(940, 720);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    auto *requestRow = new QHBoxLayout();
    m_cityEdit = new QLineEdit(this);
    m_cityEdit->setPlaceholderText(QStringLiteral("Город"));
    m_fetchBtn = new QPushButton(QStringLiteral("Получить погоду"), this);
    m_cacheBtn = new QPushButton(QStringLiteral("Показать из кэша"), this);
    m_demoBtn = new QPushButton(QStringLiteral("Демо-ответ"), this);
    requestRow->addWidget(new QLabel(QStringLiteral("Город:"), this));
    requestRow->addWidget(m_cityEdit, 1);
    requestRow->addWidget(m_fetchBtn);
    requestRow->addWidget(m_cacheBtn);
    requestRow->addWidget(m_demoBtn);
    m_rootLayout->addLayout(requestRow);

    m_headline = new QLabel(QStringLiteral("Данные не загружены"), this);
    m_headline->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: bold;"));
    m_rootLayout->addWidget(m_headline);

    m_details = new QLabel(this);
    m_details->setWordWrap(true);
    m_rootLayout->addWidget(m_details);

    m_rootLayout->addWidget(new QLabel(QStringLiteral("Дневник наблюдений"), this));
    m_diary = new QTableWidget(this);
    m_diary->setColumnCount(5);
    m_diary->setHorizontalHeaderLabels({ QStringLiteral("Записано"), QStringLiteral("Город"),
                                         QStringLiteral("Температура"), QStringLiteral("Влажность"),
                                         QStringLiteral("Описание") });
    m_diary->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_diary->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_diary->horizontalHeader()->setStretchLastSection(true);
    m_rootLayout->addWidget(m_diary, 1);

    auto *diaryRow = new QHBoxLayout();
    m_clearBtn = new QPushButton(QStringLiteral("Очистить дневник"), this);
    diaryRow->addWidget(m_clearBtn);
    diaryRow->addStretch();
    m_rootLayout->addLayout(diaryRow);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    auto *sourceLabel = new QLabel(
        QStringLiteral("Данные: Open-Meteo (open-meteo.com), лицензия CC BY 4.0"), this);
    sourceLabel->setWordWrap(true);
    m_rootLayout->addWidget(sourceLabel);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMaximumHeight(150);
    m_rootLayout->addWidget(m_log);

    connect(m_fetchBtn, &QPushButton::clicked, this, &MainWindow::fetchFromNetwork);
    connect(m_cacheBtn, &QPushButton::clicked, this, &MainWindow::showFromCache);
    connect(m_demoBtn, &QPushButton::clicked, this, &MainWindow::showDemo);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearDiary);
    connect(m_cityEdit, &QLineEdit::returnPressed, this, &MainWindow::fetchFromNetwork);
}

void MainWindow::log(const QString &line)
{
    const QString stamped = QStringLiteral("%1  %2")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), line);
    if (m_log)
        m_log->appendPlainText(stamped);
    qDebug().noquote() << stamped;
}

QString MainWindow::diaryPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("diary.json"));
}

void MainWindow::fetchFromNetwork()
{
    const QString city = m_cityEdit->text().trimmed();
    if (city.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Город"), QStringLiteral("Укажите город"));
        return;
    }
    saveSettings();
    m_client->requestWeather(city);
}

void MainWindow::showFromCache()
{
    const QString city = m_cityEdit->text().trimmed();
    WeatherData data;
    QDateTime stamp;
    QString problem;
    if (!m_client->loadFromCache(city, &data, &problem, &stamp)) {
        log(QStringLiteral("[CACHE] %1").arg(problem));
        QMessageBox::information(this, QStringLiteral("Кэш"), problem);
        return;
    }
    displayWeather(data, QStringLiteral("кэш"), stamp);
}

void MainWindow::showDemo()
{
    QString problem;

    QJsonParseError searchError{};
    const QJsonDocument searchDocument = QJsonDocument::fromJson(demoSearchResponse(), &searchError);
    if (searchError.error != QJsonParseError::NoError || !searchDocument.isObject()) {
        QMessageBox::warning(this, QStringLiteral("Демо"),
                             QStringLiteral("Демонстрационный ответ справочника повреждён"));
        return;
    }
    const Place place = Place::fromSearchJson(searchDocument.object(), &problem);
    if (!place.valid) {
        QMessageBox::warning(this, QStringLiteral("Демо"), problem);
        return;
    }

    QJsonParseError forecastError{};
    const QJsonDocument forecastDocument =
        QJsonDocument::fromJson(demoForecastResponse(), &forecastError);
    if (forecastError.error != QJsonParseError::NoError || !forecastDocument.isObject()) {
        QMessageBox::warning(this, QStringLiteral("Демо"),
                             QStringLiteral("Демонстрационный ответ о погоде повреждён"));
        return;
    }
    const WeatherData data = WeatherData::fromApiJson(forecastDocument.object(), place, &problem);
    if (!data.valid) {
        QMessageBox::warning(this, QStringLiteral("Демо"), problem);
        return;
    }

    log(QStringLiteral("[DEMO] разобраны оба демонстрационных ответа"));
    displayWeather(data, QStringLiteral("демонстрационный пример"), QDateTime::currentDateTime());
    addDiaryEntry(data);
}

void MainWindow::onWeatherReceived(const WeatherData &data, bool fromCache)
{
    displayWeather(data, fromCache ? QStringLiteral("кэш") : QStringLiteral("сеть"),
                   QDateTime::currentDateTime());
    addDiaryEntry(data);
}

void MainWindow::onRequestFailed(const QString &message)
{
    log(QStringLiteral("[ERROR] %1").arg(message));
    m_status->setText(QStringLiteral("Ошибка: %1").arg(message));

    // При отказе показываем сохранённые данные, если они есть.
    const QString city = m_cityEdit->text().trimmed();
    WeatherData cached;
    QDateTime stamp;
    QString problem;
    if (m_client->loadFromCache(city, &cached, &problem, &stamp)) {
        displayWeather(cached, QStringLiteral("кэш после ошибки"), stamp);
        m_status->setText(QStringLiteral("%1. Показаны сохранённые данные.").arg(message));
    } else {
        QMessageBox::warning(this, QStringLiteral("Запрос"), message);
    }
}

void MainWindow::displayWeather(const WeatherData &data, const QString &source,
                                const QDateTime &receivedAt)
{
    m_headline->setText(QStringLiteral("%1 – %2 °C")
                        .arg(data.city, QLocale().toString(data.temperature, 'f', 1)));

    const qint64 age = receivedAt.isValid()
        ? receivedAt.secsTo(QDateTime::currentDateTime()) : 0;

    m_details->setText(QStringLiteral(
        "Место: %1, %2\n"
        "Координаты: %3, %4\n"
        "Описание: %5 (код %6)\n"
        "Ощущается как: %7 °C\n"
        "Влажность: %8 %\n"
        "Давление: %9 гПа\n"
        "Ветер: %10 м/с\n"
        "Часовой пояс: %11\n"
        "Время наблюдения: %12\n"
        "Источник: %13, получено %14 (возраст %15 с)")
        .arg(data.city, data.country)
        .arg(data.latitude, 0, 'f', 4)
        .arg(data.longitude, 0, 'f', 4)
        .arg(data.description)
        .arg(data.weatherCode)
        .arg(QLocale().toString(data.feelsLike, 'f', 1))
        .arg(data.humidity)
        .arg(QLocale().toString(data.pressure, 'f', 1))
        .arg(QLocale().toString(data.windSpeed, 'f', 1))
        .arg(data.timeZone)
        .arg(data.observedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm")))
        .arg(source)
        .arg(receivedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm")))
        .arg(age));
}

void MainWindow::addDiaryEntry(const WeatherData &data)
{
    m_entries.append(qMakePair(QDateTime::currentDateTime(), data));
    while (m_entries.size() > kMaxDiaryEntries)
        m_entries.removeFirst();
    refreshDiaryTable();
    saveDiary();
}

void MainWindow::refreshDiaryTable()
{
    m_diary->setRowCount(m_entries.size());
    for (int row = 0; row < m_entries.size(); ++row) {
        const auto &entry = m_entries.at(row);
        m_diary->setItem(row, 0, new QTableWidgetItem(
            entry.first.toString(QStringLiteral("dd.MM.yyyy HH:mm"))));
        m_diary->setItem(row, 1, new QTableWidgetItem(entry.second.city));
        m_diary->setItem(row, 2, new QTableWidgetItem(
            QLocale().toString(entry.second.temperature, 'f', 1)));
        m_diary->setItem(row, 3, new QTableWidgetItem(QString::number(entry.second.humidity)));
        m_diary->setItem(row, 4, new QTableWidgetItem(entry.second.description));
    }
    m_diary->scrollToBottom();
}

void MainWindow::saveDiary()
{
    QJsonArray array;
    for (const auto &entry : m_entries) {
        QJsonObject object;
        object[QStringLiteral("recordedAt")] = entry.first.toString(Qt::ISODate);
        object[QStringLiteral("weather")] = entry.second.toJson();
        array.append(object);
    }
    QJsonObject root;
    root[QStringLiteral("formatVersion")] = 1;
    root[QStringLiteral("entries")] = array;

    QFile file(diaryPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        log(QStringLiteral("[DIARY] не удалось сохранить: %1").arg(file.errorString()));
        return;
    }
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        log(QStringLiteral("[DIARY] запись не завершена: %1").arg(file.errorString()));
        return;
    }
    log(QStringLiteral("[DIARY] сохранено записей: %1").arg(m_entries.size()));
}

void MainWindow::loadDiary()
{
    QFile file(diaryPath());
    if (!file.exists())
        return;

    if (!file.open(QIODevice::ReadOnly)) {
        log(QStringLiteral("[DIARY] не удалось открыть: %1").arg(file.errorString()));
        return;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        log(QStringLiteral("[DIARY] файл повреждён: %1").arg(parseError.errorString()));
        return;
    }

    const QJsonArray array = document.object().value(QStringLiteral("entries")).toArray();
    int skipped = 0;
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        const WeatherData data = WeatherData::fromJson(
            object.value(QStringLiteral("weather")).toObject());
        if (!data.valid) {
            ++skipped;
            continue;
        }
        const QDateTime stamp = QDateTime::fromString(
            object.value(QStringLiteral("recordedAt")).toString(), Qt::ISODate);
        m_entries.append(qMakePair(stamp, data));
    }
    log(QStringLiteral("[DIARY] загружено записей: %1, пропущено: %2")
        .arg(m_entries.size()).arg(skipped));
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue(QStringLiteral("lastCity"), m_cityEdit->text().trimmed());
}

void MainWindow::clearDiary()
{
    if (QMessageBox::question(this, QStringLiteral("Дневник"),
                              QStringLiteral("Удалить все записи дневника?"))
        != QMessageBox::Yes)
        return;
    m_entries.clear();
    refreshDiaryTable();
    saveDiary();
    log(QStringLiteral("[DIARY] очищен"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    saveDiary();
    event->accept();
}
