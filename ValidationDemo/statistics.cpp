#include "statistics.h"

#include <QDebug>

bool Statistics::summarize(const QList<double> &values, Summary *out, QString *error)
{
    // Контракт вызывающего кода: указатель результата обязан быть задан.
    Q_ASSERT_X(out != nullptr, "Statistics::summarize", "указатель результата не задан");

    if (values.isEmpty()) {
        if (error)
            *error = QStringLiteral("Набор значений пуст: сводку посчитать нельзя");
        qWarning() << "Сводка отклонена: пустой набор";
        return false;
    }

    double total = 0.0;                      // инициализация обязательна
    double minimum = values.first();
    double maximum = values.first();

    for (int i = 0; i < values.size(); ++i) {   // строгое сравнение, без выхода за границу
        const double value = values.at(i);
        total += value;
        if (value < minimum)
            minimum = value;
        if (value > maximum)
            maximum = value;
    }

    Summary summary;
    summary.count = values.size();
    summary.total = total;
    summary.average = total / values.size();
    summary.minimum = minimum;
    summary.maximum = maximum;

    // Постусловие: число учтённых значений совпадает с размером набора.
    Q_ASSERT(summary.count == values.size());

    *out = summary;
    if (error)
        error->clear();
    qDebug() << "Сводка посчитана: значений" << summary.count << "сумма" << summary.total;
    return true;
}
