#ifndef PURCHASE_DELEGATE_H
#define PURCHASE_DELEGATE_H

#include <QStyledItemDelegate>

// Делегат для ячеек списка покупок.
// Q_OBJECT НЕ объявлен намеренно: класс только переопределяет виртуальные
// методы QStyledItemDelegate (paint / createEditor / setEditorData /
// setModelData / updateEditorGeometry) и не вводит собственных сигналов,
// слотов или свойств. Это та же граница применимости макроса, что и в ЛР4
// (resizeEvent не требует Q_OBJECT). Если позже понадобится собственный
// сигнал – макрос добавляют, и тогда без него линковка упадёт с
// undefined reference to vtable (урок ЛР1/ЛР3).
class PurchaseDelegate : public QStyledItemDelegate
{
public:
    explicit PurchaseDelegate(QObject *parent = nullptr);

    // 1. Создание редактора ячейки (двойной клик -> QLineEdit).
    QWidget *createEditor(QWidget *parent,
                          const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;

    // 2. Перенос данных ИЗ модели В редактор при открытии.
    void setEditorData(QWidget *editor,
                       const QModelIndex &index) const override;

    // 3. Перенос данных ИЗ редактора В модель при закрытии (сохранение).
    void setModelData(QWidget *editor,
                      QAbstractItemModel *model,
                      const QModelIndex &index) const override;

    // 4. Позиционирование редактора ровно поверх ячейки.
    void updateEditorGeometry(QWidget *editor,
                              const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;

    // 5. Отрисовка ячейки: базовая реализация + декоративный оверлей
    //    с обязательным save()/restore() состояния QPainter.
    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
};

#endif // PURCHASE_DELEGATE_H
