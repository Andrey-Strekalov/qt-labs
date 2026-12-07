#include "mainwindow.h"

#include "ratesclient.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
constexpr int kMaxRecords = 500;
constexpr int kFormatJson = 0;
constexpr int kFormatXml = 1;
constexpr int kFormatCsv = 2;

QString formatName(int format)
{
    switch (format) {
    case kFormatJson: return QStringLiteral("JSON");
    case kFormatXml:  return QStringLiteral("XML");
    default:          return QStringLiteral("CSV");
    }
}

QString formatSuffix(int format)
{
    switch (format) {
    case kFormatJson: return QStringLiteral("json");
    case kFormatXml:  return QStringLiteral("xml");
    default:          return QStringLiteral("csv");
    }
}

QByteArray demoRatesJson()
{
    return QByteArrayLiteral(R"({
        "result": "success",
        "base_code": "USD",
        "time_last_update_unix": 1700000000,
        "rates": {
            "USD": 1.0, "RUB": 90.5, "EUR": 0.92, "GBP": 0.79,
            "CNY": 7.24, "KZT": 470.2, "BYN": 3.27, "JPY": 151.3, "TRY": 28.9
        }
    })");
}
}

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();

    m_client = new RatesClient(this);
    connect(m_client, &RatesClient::ratesReady, this, &MainWindow::onRatesReady);
    connect(m_client, &RatesClient::requestFailed, this, &MainWindow::onRatesFailed);
    connect(m_client, &RatesClient::logLine, this, [this](const QString &line) { log(line); });

    loadJournal();
    refreshJournal();

    // При запуске пробуем свежий кэш: запрос в сеть не отправляем, если он пригоден.
    RateTable cached;
    QString problem;
    if (m_client->loadCache(&cached, &problem)) {
        onRatesReady(cached, true);
    } else {
        log(QStringLiteral("[CACHE] %1").arg(problem));
        m_status->setText(QStringLiteral("Курсы не загружены: %1").arg(problem));
    }
    log(QStringLiteral("[INIT] каталог данных: %1")
        .arg(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Конвертер валют – JSON, XML, CSV и кэш"));
    resize(1020, 780);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    auto *convertRow = new QHBoxLayout();
    m_amount = new QDoubleSpinBox(this);
    m_amount->setRange(0.0, 1000000000.0);
    m_amount->setDecimals(2);
    m_amount->setValue(100.0);
    m_from = new QComboBox(this);
    m_to = new QComboBox(this);
    m_convertBtn = new QPushButton(QStringLiteral("Конвертировать"), this);
    convertRow->addWidget(new QLabel(QStringLiteral("Сумма:"), this));
    convertRow->addWidget(m_amount, 1);
    convertRow->addWidget(new QLabel(QStringLiteral("из"), this));
    convertRow->addWidget(m_from);
    convertRow->addWidget(new QLabel(QStringLiteral("в"), this));
    convertRow->addWidget(m_to);
    convertRow->addWidget(m_convertBtn);
    m_rootLayout->addLayout(convertRow);

    m_result = new QLabel(QStringLiteral("Результат появится здесь"), this);
    m_result->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: bold;"));
    m_rootLayout->addWidget(m_result);

    auto *ratesRow = new QHBoxLayout();
    m_refreshBtn = new QPushButton(QStringLiteral("Обновить курсы"), this);
    m_cacheBtn = new QPushButton(QStringLiteral("Показать из кэша"), this);
    m_demoBtn = new QPushButton(QStringLiteral("Демо-курсы"), this);
    ratesRow->addWidget(m_refreshBtn);
    ratesRow->addWidget(m_cacheBtn);
    ratesRow->addWidget(m_demoBtn);
    ratesRow->addStretch();
    m_rootLayout->addLayout(ratesRow);

    m_ratesInfo = new QLabel(this);
    m_ratesInfo->setWordWrap(true);
    m_rootLayout->addWidget(m_ratesInfo);

    m_rootLayout->addWidget(new QLabel(QStringLiteral("Журнал конвертаций"), this));
    m_journal = new QTableWidget(this);
    m_journal->setColumnCount(6);
    m_journal->setHorizontalHeaderLabels({ QStringLiteral("Время"), QStringLiteral("Из"),
                                           QStringLiteral("В"), QStringLiteral("Сумма"),
                                           QStringLiteral("Курс"), QStringLiteral("Результат") });
    m_journal->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_journal->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_journal->horizontalHeader()->setStretchLastSection(true);
    m_rootLayout->addWidget(m_journal, 1);

    auto *ioGrid = new QGridLayout();
    auto *expJson = new QPushButton(QStringLiteral("Экспорт JSON"), this);
    auto *expXml = new QPushButton(QStringLiteral("Экспорт XML"), this);
    auto *expCsv = new QPushButton(QStringLiteral("Экспорт CSV"), this);
    auto *impJson = new QPushButton(QStringLiteral("Импорт JSON"), this);
    auto *impXml = new QPushButton(QStringLiteral("Импорт XML"), this);
    auto *impCsv = new QPushButton(QStringLiteral("Импорт CSV"), this);
    ioGrid->addWidget(expJson, 0, 0);
    ioGrid->addWidget(expXml, 0, 1);
    ioGrid->addWidget(expCsv, 0, 2);
    ioGrid->addWidget(impJson, 1, 0);
    ioGrid->addWidget(impXml, 1, 1);
    ioGrid->addWidget(impCsv, 1, 2);
    m_rootLayout->addLayout(ioGrid);

    auto *toolsRow = new QHBoxLayout();
    m_compareBtn = new QPushButton(QStringLiteral("Сравнить форматы"), this);
    m_clearBtn = new QPushButton(QStringLiteral("Очистить журнал"), this);
    toolsRow->addWidget(m_compareBtn);
    toolsRow->addWidget(m_clearBtn);
    toolsRow->addStretch();
    m_rootLayout->addLayout(toolsRow);

    m_comparison = new QTableWidget(this);
    m_comparison->setColumnCount(6);
    m_comparison->setHorizontalHeaderLabels({ QStringLiteral("Формат"),
                                              QStringLiteral("Размер, байт"),
                                              QStringLiteral("Запись, мкс"),
                                              QStringLiteral("Чтение, мкс"),
                                              QStringLiteral("Записей"),
                                              QStringLiteral("Пропущено") });
    m_comparison->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_comparison->horizontalHeader()->setStretchLastSection(true);
    m_comparison->setMaximumHeight(140);
    m_rootLayout->addWidget(m_comparison);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    auto *sourceLabel = new QLabel(
        QStringLiteral("Курсы: open.er-api.com (ExchangeRate-API, открытый доступ)"), this);
    sourceLabel->setWordWrap(true);
    m_rootLayout->addWidget(sourceLabel);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMaximumHeight(140);
    m_rootLayout->addWidget(m_log);

    connect(m_convertBtn, &QPushButton::clicked, this, &MainWindow::convert);
    connect(m_refreshBtn, &QPushButton::clicked, this, &MainWindow::refreshRates);
    connect(m_cacheBtn, &QPushButton::clicked, this, &MainWindow::showCachedRates);
    connect(m_demoBtn, &QPushButton::clicked, this, &MainWindow::useDemoRates);
    connect(m_compareBtn, &QPushButton::clicked, this, &MainWindow::compareFormats);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearJournal);

    connect(expJson, &QPushButton::clicked, this, &MainWindow::exportJson);
    connect(expXml, &QPushButton::clicked, this, &MainWindow::exportXml);
    connect(expCsv, &QPushButton::clicked, this, &MainWindow::exportCsv);
    connect(impJson, &QPushButton::clicked, this, &MainWindow::importJson);
    connect(impXml, &QPushButton::clicked, this, &MainWindow::importXml);
    connect(impCsv, &QPushButton::clicked, this, &MainWindow::importCsv);
}

void MainWindow::log(const QString &line)
{
    const QString stamped = QStringLiteral("%1  %2")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), line);
    if (m_log)
        m_log->appendPlainText(stamped);
    qDebug().noquote() << stamped;
}

QString MainWindow::journalPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("journal.json"));
}

void MainWindow::fillCurrencyBoxes()
{
    const QStringList codes = m_rates.currencies();
    const QString previousFrom = m_from->currentText();
    const QString previousTo = m_to->currentText();

    m_from->clear();
    m_to->clear();
    m_from->addItems(codes);
    m_to->addItems(codes);

    const int indexFrom = m_from->findText(previousFrom.isEmpty() ? QStringLiteral("USD")
                                                                  : previousFrom);
    const int indexTo = m_to->findText(previousTo.isEmpty() ? QStringLiteral("RUB") : previousTo);
    m_from->setCurrentIndex(indexFrom >= 0 ? indexFrom : 0);
    m_to->setCurrentIndex(indexTo >= 0 ? indexTo : 0);
}

void MainWindow::refreshRatesInfo(const QString &source)
{
    m_source = source;
    if (!m_rates.valid) {
        m_ratesInfo->setText(QStringLiteral("Курсы не загружены"));
        return;
    }
    const qint64 age = m_rates.ageSeconds();
    const bool stale = age > RatesClient::maxAgeSeconds();
    m_ratesInfo->setText(QStringLiteral(
        "База: %1 | валют: %2 | обновлено сервисом: %3 | получено: %4 | возраст: %5 с | источник: %6%7")
        .arg(m_rates.base)
        .arg(m_rates.rates.size())
        .arg(m_rates.updatedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm")))
        .arg(m_rates.fetchedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm")))
        .arg(age)
        .arg(source)
        .arg(stale ? QStringLiteral(" | ВНИМАНИЕ: данные устарели") : QString()));
}

void MainWindow::refreshRates()
{
    m_status->setText(QStringLiteral("Запрос курсов отправлен…"));
    m_client->requestRates();
}

void MainWindow::showCachedRates()
{
    RateTable cached;
    QString problem;
    if (!m_client->loadCache(&cached, &problem)) {
        log(QStringLiteral("[CACHE] %1").arg(problem));
        QMessageBox::information(this, QStringLiteral("Кэш"), problem);
        return;
    }
    onRatesReady(cached, true);
}

void MainWindow::useDemoRates()
{
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(demoRatesJson(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        QMessageBox::warning(this, QStringLiteral("Демо"),
                             QStringLiteral("Демонстрационный набор повреждён"));
        return;
    }
    QString problem;
    const RateTable table = RateTable::fromApiJson(document.object(), &problem);
    if (!table.valid) {
        QMessageBox::warning(this, QStringLiteral("Демо"), problem);
        return;
    }
    log(QStringLiteral("[DEMO] разобран демонстрационный набор курсов"));
    onRatesReady(table, false);
    refreshRatesInfo(QStringLiteral("демонстрационный набор"));
}

void MainWindow::onRatesReady(const RateTable &table, bool fromCache)
{
    m_rates = table;
    fillCurrencyBoxes();
    refreshRatesInfo(fromCache ? QStringLiteral("кэш") : QStringLiteral("сеть"));
    m_status->setText(QStringLiteral("Курсы готовы, валют: %1").arg(table.rates.size()));
}

void MainWindow::onRatesFailed(const QString &message)
{
    log(QStringLiteral("[ERROR] %1").arg(message));

    // При отказе сети допустимо показать устаревший кэш с явным предупреждением.
    RateTable stale;
    QString problem;
    if (m_client->loadCache(&stale, &problem, true)) {
        m_rates = stale;
        fillCurrencyBoxes();
        refreshRatesInfo(QStringLiteral("устаревший кэш"));
        m_status->setText(QStringLiteral("%1. Показан устаревший кэш.").arg(message));
    } else {
        m_status->setText(QStringLiteral("Ошибка: %1").arg(message));
        QMessageBox::warning(this, QStringLiteral("Курсы"), message);
    }
}

void MainWindow::convert()
{
    if (!m_rates.valid) {
        QMessageBox::warning(this, QStringLiteral("Курсы"),
                             QStringLiteral("Сначала загрузите курсы"));
        return;
    }
    const QString from = m_from->currentText();
    const QString to = m_to->currentText();
    double value = 0.0;
    double cross = 0.0;

    QString problem;
    if (!m_rates.convert(m_amount->value(), from, to, &value, &cross, &problem)) {
        QMessageBox::warning(this, QStringLiteral("Конвертация"), problem);
        return;
    }

    m_result->setText(QStringLiteral("%1 %2 = %3 %4")
                      .arg(QLocale().toString(m_amount->value(), 'f', 2), from,
                           QLocale().toString(value, 'f', 2), to));

    ConversionRecord record;
    record.at = QDateTime::currentDateTime();
    record.from = from;
    record.to = to;
    record.amount = m_amount->value();
    record.rate = cross;
    record.result = value;
    addRecord(record);

    log(QStringLiteral("[CONVERT] %1 %2 -> %3 %4, курс %5")
        .arg(record.amount).arg(from).arg(value).arg(to).arg(cross));
}

void MainWindow::addRecord(const ConversionRecord &record)
{
    m_records.append(record);
    while (m_records.size() > kMaxRecords)
        m_records.removeFirst();
    refreshJournal();
    saveJournal();
}

void MainWindow::refreshJournal()
{
    m_journal->setRowCount(m_records.size());
    for (int row = 0; row < m_records.size(); ++row) {
        const ConversionRecord &record = m_records.at(row);
        m_journal->setItem(row, 0, new QTableWidgetItem(
            record.at.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))));
        m_journal->setItem(row, 1, new QTableWidgetItem(record.from));
        m_journal->setItem(row, 2, new QTableWidgetItem(record.to));
        m_journal->setItem(row, 3, new QTableWidgetItem(QString::number(record.amount, 'f', 2)));
        m_journal->setItem(row, 4, new QTableWidgetItem(QString::number(record.rate, 'f', 6)));
        m_journal->setItem(row, 5, new QTableWidgetItem(QString::number(record.result, 'f', 2)));
    }
    m_journal->scrollToBottom();
}

void MainWindow::saveJournal()
{
    IoStats stats;
    QString problem;
    if (!ExchangeIO::saveJson(m_records, journalPath(), &stats, &problem))
        log(QStringLiteral("[JOURNAL] не удалось сохранить: %1").arg(problem));
}

void MainWindow::loadJournal()
{
    IoStats stats;
    QString problem;
    QList<ConversionRecord> loaded;
    if (!ExchangeIO::loadJson(journalPath(), &loaded, &stats, &problem)) {
        log(QStringLiteral("[JOURNAL] %1").arg(problem));
        return;
    }
    m_records = loaded;
    log(QStringLiteral("[JOURNAL] загружено записей: %1, пропущено: %2")
        .arg(stats.records).arg(stats.skipped));
}

void MainWindow::doExport(int format)
{
    if (m_records.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Экспорт"),
                                 QStringLiteral("Журнал пуст: сначала выполните конвертацию"));
        return;
    }
    const QString suffix = formatSuffix(format);
    const QString path = QFileDialog::getSaveFileName(this,
                             QStringLiteral("Экспорт %1").arg(formatName(format)),
                             QDir::homePath() + QStringLiteral("/conversions.") + suffix,
                             QStringLiteral("%1 (*.%2)").arg(formatName(format), suffix));
    if (path.isEmpty())
        return;

    IoStats stats;
    QString problem;
    bool ok = false;
    switch (format) {
    case kFormatJson: ok = ExchangeIO::saveJson(m_records, path, &stats, &problem); break;
    case kFormatXml:  ok = ExchangeIO::saveXml(m_records, path, &stats, &problem); break;
    default:          ok = ExchangeIO::saveCsv(m_records, path, &stats, &problem); break;
    }
    if (!ok) {
        log(QStringLiteral("[EXPORT] %1").arg(problem));
        QMessageBox::warning(this, QStringLiteral("Экспорт"), problem);
        return;
    }
    log(QStringLiteral("[EXPORT] %1: %2 байт, %3 мкс, записей %4")
        .arg(formatName(format)).arg(stats.bytes).arg(stats.microseconds).arg(stats.records));
    m_status->setText(QStringLiteral("Экспорт %1 выполнен: %2").arg(formatName(format), path));
}

void MainWindow::doImport(int format)
{
    const QString suffix = formatSuffix(format);
    const QString path = QFileDialog::getOpenFileName(this,
                             QStringLiteral("Импорт %1").arg(formatName(format)),
                             QDir::homePath(),
                             QStringLiteral("%1 (*.%2);;Все файлы (*)").arg(formatName(format), suffix));
    if (path.isEmpty())
        return;

    IoStats stats;
    QString problem;
    QList<ConversionRecord> loaded;
    bool ok = false;
    switch (format) {
    case kFormatJson: ok = ExchangeIO::loadJson(path, &loaded, &stats, &problem); break;
    case kFormatXml:  ok = ExchangeIO::loadXml(path, &loaded, &stats, &problem); break;
    default:          ok = ExchangeIO::loadCsv(path, &loaded, &stats, &problem); break;
    }
    if (!ok) {
        log(QStringLiteral("[IMPORT] %1").arg(problem));
        QMessageBox::warning(this, QStringLiteral("Импорт"), problem);
        return;
    }

    for (const ConversionRecord &record : loaded)
        m_records.append(record);
    while (m_records.size() > kMaxRecords)
        m_records.removeFirst();
    refreshJournal();
    saveJournal();

    log(QStringLiteral("[IMPORT] %1: %2 байт, %3 мкс, принято %4, пропущено %5")
        .arg(formatName(format)).arg(stats.bytes).arg(stats.microseconds)
        .arg(stats.records).arg(stats.skipped));
    m_status->setText(QStringLiteral("Импорт %1: принято %2, пропущено %3")
                      .arg(formatName(format)).arg(stats.records).arg(stats.skipped));
}

void MainWindow::exportJson() { doExport(kFormatJson); }
void MainWindow::exportXml()  { doExport(kFormatXml); }
void MainWindow::exportCsv()  { doExport(kFormatCsv); }
void MainWindow::importJson() { doImport(kFormatJson); }
void MainWindow::importXml()  { doImport(kFormatXml); }
void MainWindow::importCsv()  { doImport(kFormatCsv); }

void MainWindow::compareFormats()
{
    if (m_records.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Сравнение"),
                                 QStringLiteral("Нужны записи: выполните несколько конвертаций"));
        return;
    }

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    m_comparison->setRowCount(3);

    for (int format = kFormatJson; format <= kFormatCsv; ++format) {
        const QString path = QDir(dir).filePath(
            QStringLiteral("compare_%1.%2").arg(format).arg(formatSuffix(format)));

        IoStats writeStats;
        IoStats readStats;
        QString problem;
        QList<ConversionRecord> restored;

        bool saved = false;
        bool loaded = false;
        switch (format) {
        case kFormatJson:
            saved = ExchangeIO::saveJson(m_records, path, &writeStats, &problem);
            if (saved)
                loaded = ExchangeIO::loadJson(path, &restored, &readStats, &problem);
            break;
        case kFormatXml:
            saved = ExchangeIO::saveXml(m_records, path, &writeStats, &problem);
            if (saved)
                loaded = ExchangeIO::loadXml(path, &restored, &readStats, &problem);
            break;
        default:
            saved = ExchangeIO::saveCsv(m_records, path, &writeStats, &problem);
            if (saved)
                loaded = ExchangeIO::loadCsv(path, &restored, &readStats, &problem);
            break;
        }

        if (!saved || !loaded) {
            log(QStringLiteral("[COMPARE] %1: %2").arg(formatName(format), problem));
            continue;
        }

        // Проверка обратимости: число записей должно совпасть.
        const bool roundTrip = restored.size() == m_records.size();
        m_comparison->setItem(format, 0, new QTableWidgetItem(formatName(format)));
        m_comparison->setItem(format, 1, new QTableWidgetItem(QString::number(writeStats.bytes)));
        m_comparison->setItem(format, 2, new QTableWidgetItem(QString::number(writeStats.microseconds)));
        m_comparison->setItem(format, 3, new QTableWidgetItem(QString::number(readStats.microseconds)));
        m_comparison->setItem(format, 4, new QTableWidgetItem(QString::number(restored.size())));
        m_comparison->setItem(format, 5, new QTableWidgetItem(QString::number(readStats.skipped)));

        log(QStringLiteral("[COMPARE] %1: %2 байт, запись %3 мкс, чтение %4 мкс, обратимость %5")
            .arg(formatName(format)).arg(writeStats.bytes)
            .arg(writeStats.microseconds).arg(readStats.microseconds)
            .arg(roundTrip ? QStringLiteral("да") : QStringLiteral("НЕТ")));
    }

    m_status->setText(QStringLiteral("Сравнение выполнено, файлы во временном каталоге"));
}

void MainWindow::clearJournal()
{
    if (QMessageBox::question(this, QStringLiteral("Журнал"),
                              QStringLiteral("Удалить все записи журнала?"))
        != QMessageBox::Yes)
        return;
    m_records.clear();
    refreshJournal();
    saveJournal();
    log(QStringLiteral("[JOURNAL] очищен"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveJournal();
    event->accept();
}
