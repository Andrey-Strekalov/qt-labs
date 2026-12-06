#ifndef FILEPARSER_H
#define FILEPARSER_H

#include <QHash>
#include <QList>
#include <QMutex>
#include <QObject>
#include <QPair>
#include <QString>

// Рабочий объект: живёт в отдельном потоке, про GUI не знает вообще.
// Q_OBJECT обязателен: класс вводит сигналы и слот.
class FileParser : public QObject
{
    Q_OBJECT

public:
    explicit FileParser(QObject *parent = nullptr);

    // Потокобезопасные методы: трогают только данные под мьютексом,
    // поэтому их легально вызывать из GUI-потока напрямую.
    QList<QPair<QString, int>> topWords(int limit) const;
    void cancel();

public slots:
    void parse(const QString &path);

signals:
    void progressChanged(int percent);
    void finished(int totalWords, int uniqueWords, qint64 elapsedMs);
    void errorOccurred(const QString &message);
    void cancelled();

private:
    static void mergeCounts(QHash<QString, int> &dst, const QHash<QString, int> &src);

    mutable QMutex m_mutex;          // mutable: блокируем в const-методе topWords()
    QHash<QString, int> m_counts;
    bool m_cancelRequested = false;
};

#endif // FILEPARSER_H
