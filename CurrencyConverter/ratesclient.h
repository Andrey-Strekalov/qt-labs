#ifndef RATESCLIENT_H
#define RATESCLIENT_H

#include <QNetworkReply>
#include <QObject>
#include <QPointer>
#include <QString>

#include "ratesdata.h"

class QNetworkAccessManager;

// Сетевой слой и кэш курсов с проверкой срока давности.
class RatesClient : public QObject
{
    Q_OBJECT

public:
    explicit RatesClient(QObject *parent = nullptr);

    void requestRates();
    bool loadCache(RateTable *table, QString *error, bool allowStale = false);

    static QString cachePath();
    static qint64 maxAgeSeconds();

signals:
    void ratesReady(const RateTable &table, bool fromCache);
    void requestFailed(const QString &message);
    void logLine(const QString &line);

private slots:
    void onFinished(QNetworkReply *reply);

private:
    void saveCache(const RateTable &table);

    QNetworkAccessManager *m_manager = nullptr;
    QPointer<QNetworkReply> m_pending;
};

#endif // RATESCLIENT_H
