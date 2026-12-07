#ifndef RATESDATA_H
#define RATESDATA_H

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QMetaType>
#include <QString>
#include <QStringList>

// Курсы относительно базовой валюты.
struct RateTable
{
    QString base;                     // базовая валюта, например USD
    QHash<QString, double> rates;     // код валюты -> курс к базовой
    QDateTime updatedAt;              // время обновления по данным сервиса
    QDateTime fetchedAt;              // время получения нами
    bool valid = false;

    static RateTable fromApiJson(const QJsonObject &root, QString *error);
    QJsonObject toJson() const;
    static RateTable fromJson(const QJsonObject &object);

    QStringList currencies() const;
    qint64 ageSeconds() const;

    // Конвертация через кросс-курс: обе валюты заданы относительно базы.
    bool convert(double amount, const QString &from, const QString &to,
                 double *result, double *usedRate, QString *error) const;
};

Q_DECLARE_METATYPE(RateTable)

#endif // RATESDATA_H
