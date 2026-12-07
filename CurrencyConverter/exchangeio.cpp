#include "exchangeio.h"

#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QStringConverter>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {

void setError(QString *error, const QString &text)
{
    if (error)
        *error = text;
}

void fillStats(IoStats *stats, qint64 bytes, qint64 nanoseconds, int records, int skipped)
{
    if (!stats)
        return;
    stats->bytes = bytes;
    stats->microseconds = nanoseconds / 1000;
    stats->records = records;
    stats->skipped = skipped;
}

// Числа пишутся с точкой независимо от региональных настроек.
QString numberToString(double value, int precision)
{
    return QString::number(value, 'f', precision);
}

bool parseRecordFields(const QString &at, const QString &from, const QString &to,
                       const QString &amount, const QString &rate, const QString &result,
                       ConversionRecord *record)
{
    bool okAmount = false;
    bool okRate = false;
    bool okResult = false;

    ConversionRecord parsed;
    parsed.at = QDateTime::fromString(at, Qt::ISODate);
    parsed.from = from;
    parsed.to = to;
    parsed.amount = amount.toDouble(&okAmount);
    parsed.rate = rate.toDouble(&okRate);
    parsed.result = result.toDouble(&okResult);

    if (from.isEmpty() || to.isEmpty() || !parsed.at.isValid()
        || !okAmount || !okRate || !okResult)
        return false;

    *record = parsed;
    return true;
}

// Чтение одной записи XML: курсор стоит на начале элемента conversion.
bool readConversionElement(QXmlStreamReader &reader, ConversionRecord *record)
{
    QString at;
    QString from;
    QString to;
    QString amount;
    QString rate;
    QString result;

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.tokenType() == QXmlStreamReader::StartElement) {
            const QString name = reader.name().toString();
            const QString text = reader.readElementText();
            if (name == QLatin1String("at"))
                at = text;
            else if (name == QLatin1String("from"))
                from = text;
            else if (name == QLatin1String("to"))
                to = text;
            else if (name == QLatin1String("amount"))
                amount = text;
            else if (name == QLatin1String("rate"))
                rate = text;
            else if (name == QLatin1String("result"))
                result = text;
        } else if (reader.tokenType() == QXmlStreamReader::EndElement
                   && reader.name() == QLatin1String("conversion")) {
            break;
        }
    }
    return parseRecordFields(at, from, to, amount, rate, result, record);
}

}

// ---------- JSON ----------

bool ExchangeIO::saveJson(const QList<ConversionRecord> &records, const QString &path,
                          IoStats *stats, QString *error)
{
    QElapsedTimer timer;
    timer.start();

    QJsonArray array;
    for (const ConversionRecord &record : records) {
        QJsonObject object;
        object[QStringLiteral("at")] = record.at.toString(Qt::ISODate);
        object[QStringLiteral("from")] = record.from;
        object[QStringLiteral("to")] = record.to;
        object[QStringLiteral("amount")] = record.amount;
        object[QStringLiteral("rate")] = record.rate;
        object[QStringLiteral("result")] = record.result;
        array.append(object);
    }
    QJsonObject root;
    root[QStringLiteral("formatVersion")] = 1;
    root[QStringLiteral("kind")] = QStringLiteral("currency-conversions");
    root[QStringLiteral("records")] = array;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setError(error, QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return false;
    }
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        setError(error, QStringLiteral("Запись не завершена: %1").arg(file.errorString()));
        return false;
    }
    file.close();

    fillStats(stats, bytes.size(), timer.nsecsElapsed(), records.size(), 0);
    return true;
}

bool ExchangeIO::loadJson(const QString &path, QList<ConversionRecord> *records,
                          IoStats *stats, QString *error)
{
    QElapsedTimer timer;
    timer.start();

    QFile file(path);
    if (!file.exists()) {
        setError(error, QStringLiteral("Файл не найден: %1").arg(path));
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return false;
    }
    const QByteArray bytes = file.readAll();

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        setError(error, QStringLiteral("Неверный JSON: %1").arg(parseError.errorString()));
        return false;
    }
    if (!document.isObject()) {
        setError(error, QStringLiteral("Ожидался JSON-объект верхнего уровня"));
        return false;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("formatVersion")).toInt() != 1) {
        setError(error, QStringLiteral("Неподдерживаемая версия формата"));
        return false;
    }
    if (!root.contains(QStringLiteral("records"))) {
        setError(error, QStringLiteral("В файле нет массива records"));
        return false;
    }

    QList<ConversionRecord> loaded;
    int skipped = 0;
    const QJsonArray array = root.value(QStringLiteral("records")).toArray();
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        ConversionRecord record;
        if (!parseRecordFields(object.value(QStringLiteral("at")).toString(),
                               object.value(QStringLiteral("from")).toString(),
                               object.value(QStringLiteral("to")).toString(),
                               QString::number(object.value(QStringLiteral("amount")).toDouble(-1)),
                               QString::number(object.value(QStringLiteral("rate")).toDouble(-1)),
                               QString::number(object.value(QStringLiteral("result")).toDouble(-1)),
                               &record)) {
            ++skipped;
            continue;
        }
        loaded.append(record);
    }

    if (records)
        *records = loaded;
    fillStats(stats, bytes.size(), timer.nsecsElapsed(), loaded.size(), skipped);
    return true;
}

// ---------- XML ----------

bool ExchangeIO::saveXml(const QList<ConversionRecord> &records, const QString &path,
                         IoStats *stats, QString *error)
{
    QElapsedTimer timer;
    timer.start();

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setError(error, QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return false;
    }

    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(2);
    writer.writeStartDocument();
    writer.writeStartElement(QStringLiteral("conversions"));
    writer.writeAttribute(QStringLiteral("formatVersion"), QStringLiteral("1"));

    for (const ConversionRecord &record : records) {
        writer.writeStartElement(QStringLiteral("conversion"));
        writer.writeTextElement(QStringLiteral("at"), record.at.toString(Qt::ISODate));
        writer.writeTextElement(QStringLiteral("from"), record.from);
        writer.writeTextElement(QStringLiteral("to"), record.to);
        writer.writeTextElement(QStringLiteral("amount"), numberToString(record.amount, 6));
        writer.writeTextElement(QStringLiteral("rate"), numberToString(record.rate, 8));
        writer.writeTextElement(QStringLiteral("result"), numberToString(record.result, 6));
        writer.writeEndElement();
    }

    writer.writeEndElement();
    writer.writeEndDocument();

    if (writer.hasError()) {
        setError(error, QStringLiteral("Запись XML не завершена"));
        return false;
    }
    if (file.error() != QFile::NoError) {
        setError(error, QStringLiteral("Ошибка записи: %1").arg(file.errorString()));
        return false;
    }
    const qint64 size = file.size();
    file.close();

    fillStats(stats, size, timer.nsecsElapsed(), records.size(), 0);
    return true;
}

bool ExchangeIO::loadXml(const QString &path, QList<ConversionRecord> *records,
                         IoStats *stats, QString *error)
{
    QElapsedTimer timer;
    timer.start();

    QFile file(path);
    if (!file.exists()) {
        setError(error, QStringLiteral("Файл не найден: %1").arg(path));
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return false;
    }
    const qint64 size = file.size();

    QXmlStreamReader reader(&file);
    QList<ConversionRecord> loaded;
    int skipped = 0;
    bool rootSeen = false;

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.tokenType() != QXmlStreamReader::StartElement)
            continue;

        if (!rootSeen) {
            if (reader.name() != QLatin1String("conversions")) {
                setError(error, QStringLiteral("Ожидался документ conversions"));
                return false;
            }
            rootSeen = true;
            continue;
        }

        if (reader.name() == QLatin1String("conversion")) {
            ConversionRecord record;
            if (readConversionElement(reader, &record))
                loaded.append(record);
            else
                ++skipped;
        }
    }

    if (reader.hasError()) {
        setError(error, QStringLiteral("Неверный XML: %1").arg(reader.errorString()));
        return false;
    }
    if (!rootSeen) {
        setError(error, QStringLiteral("Документ пуст"));
        return false;
    }

    if (records)
        *records = loaded;
    fillStats(stats, size, timer.nsecsElapsed(), loaded.size(), skipped);
    return true;
}

// ---------- CSV ----------

bool ExchangeIO::saveCsv(const QList<ConversionRecord> &records, const QString &path,
                         IoStats *stats, QString *error)
{
    QElapsedTimer timer;
    timer.start();

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setError(error, QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "at;from;to;amount;rate;result\n";
    for (const ConversionRecord &record : records) {
        out << record.at.toString(Qt::ISODate) << ';'
            << record.from << ';'
            << record.to << ';'
            << numberToString(record.amount, 6) << ';'
            << numberToString(record.rate, 8) << ';'
            << numberToString(record.result, 6) << '\n';
    }
    out.flush();
    if (file.error() != QFile::NoError) {
        setError(error, QStringLiteral("Ошибка записи: %1").arg(file.errorString()));
        return false;
    }
    const qint64 size = file.size();
    file.close();

    fillStats(stats, size, timer.nsecsElapsed(), records.size(), 0);
    return true;
}

bool ExchangeIO::loadCsv(const QString &path, QList<ConversionRecord> *records,
                         IoStats *stats, QString *error)
{
    QElapsedTimer timer;
    timer.start();

    QFile file(path);
    if (!file.exists()) {
        setError(error, QStringLiteral("Файл не найден: %1").arg(path));
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return false;
    }
    const QByteArray bytes = file.readAll();

    QTextStream in(bytes);
    in.setEncoding(QStringConverter::Utf8);

    QList<ConversionRecord> loaded;
    int skipped = 0;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1String("at;")))
            continue;
        const QStringList fields = line.split(QLatin1Char(';'));
        if (fields.size() != 6) {
            ++skipped;
            continue;
        }
        ConversionRecord record;
        if (!parseRecordFields(fields.at(0), fields.at(1), fields.at(2),
                               fields.at(3), fields.at(4), fields.at(5), &record)) {
            ++skipped;
            continue;
        }
        loaded.append(record);
    }

    if (records)
        *records = loaded;
    fillStats(stats, bytes.size(), timer.nsecsElapsed(), loaded.size(), skipped);
    return true;
}
