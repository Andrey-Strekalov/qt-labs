#include "ratesclient.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>

RatesClient::RatesClient(QObject *parent)
    : QObject(parent)
    , m_manager(new QNetworkAccessManager(this))
{
    connect(m_manager, &QNetworkAccessManager::finished, this, &RatesClient::onFinished);
}

qint64 RatesClient::maxAgeSeconds()
{
    return 3600;          // один час по заданию
}

QString RatesClient::cachePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("rates.json"));
}

void RatesClient::requestRates()
{
    if (m_pending) {
        emit logLine(QStringLiteral("[HTTP] предыдущий запрос отменён"));
        m_pending->abort();
    }

    QUrl url(QStringLiteral("https://open.er-api.com/v6/latest/USD"));
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "CurrencyConverter/1.0 (educational project)");
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(15000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    emit logLine(QStringLiteral("[HTTP] GET %1").arg(url.toString()));
    m_pending = m_manager->get(request);
}

void RatesClient::onFinished(QNetworkReply *reply)
{
    if (!reply)
        return;
    reply->deleteLater();
    if (m_pending == reply)
        m_pending.clear();

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray body = reply->readAll();

    if (reply->error() == QNetworkReply::OperationCanceledError) {
        emit logLine(QStringLiteral("[HTTP] запрос отменён"));
        return;
    }

    emit logLine(QStringLiteral("[HTTP] код %1, тело %2 байт").arg(status).arg(body.size()));

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        const QString reason = reply->error() != QNetworkReply::NoError
            ? QStringLiteral("Сеть недоступна: %1").arg(reply->errorString())
            : QStringLiteral("Ответ не разобран как JSON: %1").arg(parseError.errorString());
        emit requestFailed(reason);
        return;
    }

    QString problem;
    const RateTable table = RateTable::fromApiJson(document.object(), &problem);
    if (!table.valid) {
        emit requestFailed(problem);
        return;
    }
    if (reply->error() != QNetworkReply::NoError) {
        emit requestFailed(QStringLiteral("Запрос завершился с ошибкой: %1")
                           .arg(reply->errorString()));
        return;
    }

    saveCache(table);
    emit logLine(QStringLiteral("[RATES] база %1, валют %2")
                 .arg(table.base).arg(table.rates.size()));
    emit ratesReady(table, false);
}

void RatesClient::saveCache(const RateTable &table)
{
    QFile file(cachePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        emit logLine(QStringLiteral("[CACHE] не удалось открыть файл: %1").arg(file.errorString()));
        return;
    }
    const QByteArray bytes = QJsonDocument(table.toJson()).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        emit logLine(QStringLiteral("[CACHE] запись не завершена: %1").arg(file.errorString()));
        return;
    }
    file.close();
    emit logLine(QStringLiteral("[CACHE] сохранено %1 байт").arg(bytes.size()));
}

bool RatesClient::loadCache(RateTable *table, QString *error, bool allowStale)
{
    const QString path = cachePath();
    QFile file(path);
    if (!file.exists()) {
        if (error)
            *error = QStringLiteral("Кэш курсов отсутствует");
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть кэш: %1").arg(file.errorString());
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error)
            *error = QStringLiteral("Кэш повреждён: %1").arg(parseError.errorString());
        return false;
    }

    const RateTable parsed = RateTable::fromJson(document.object());
    if (!parsed.valid) {
        if (error)
            *error = QStringLiteral("Кэш не содержит пригодной таблицы курсов");
        return false;
    }

    const qint64 age = parsed.ageSeconds();
    if (age < 0) {
        if (error)
            *error = QStringLiteral("В кэше неверная метка времени");
        return false;
    }
    if (age > maxAgeSeconds() && !allowStale) {
        if (error)
            *error = QStringLiteral("Кэш устарел: %1 с при пределе %2 с")
                        .arg(age).arg(maxAgeSeconds());
        return false;
    }

    if (table)
        *table = parsed;
    emit logLine(QStringLiteral("[CACHE] прочитан кэш, возраст %1 с%2")
                 .arg(age)
                 .arg(age > maxAgeSeconds() ? QStringLiteral(" (устарел)") : QString()));
    return true;
}
