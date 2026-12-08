#ifndef STATISTICS_H
#define STATISTICS_H

#include <QList>
#include <QString>

// Итоги по набору значений.
struct Summary
{
    int count = 0;
    double total = 0.0;
    double average = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;
};

class Statistics
{
public:
    // Пустой набор – допустимое состояние данных, а не ошибка вызывающего кода.
    static bool summarize(const QList<double> &values, Summary *out, QString *error);
};

#endif // STATISTICS_H
