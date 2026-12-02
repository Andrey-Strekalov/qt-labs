#include "purchase_delegate.h"

#include <QDebug>
#include <QLineEdit>
#include <QPainter>
#include <QPen>        // явный: используем QPen в paint()
#include <QColor>      // явный: QColor в paint()
#include <QPalette>    // явный: option.palette + роли Highlight/HighlightedText
#include <QStyle>      // явный: QStyle::State_Selected

PurchaseDelegate::PurchaseDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
    qDebug() << "[DELEGATE] создан PurchaseDelegate";
}

QWidget *PurchaseDelegate::createEditor(QWidget *parent,
                                        const QStyleOptionViewItem & /*option*/,
                                        const QModelIndex & /*index*/) const
{
    // View возьмёт владение этим виджетом и удалит его сам (дерево объектов, ЛР2).
    qDebug() << "[EDITOR] createEditor: открыт QLineEdit для редактирования";
    return new QLineEdit(parent);
}

void PurchaseDelegate::setEditorData(QWidget *editor,
                                     const QModelIndex &index) const
{
    // Берём текущее значение ячейки с ролью редактирования и кладём в редактор.
    // Без этого редактор открылся бы пустым и старый текст «потерялся».
    const QString value = index.data(Qt::EditRole).toString();
    if (auto *le = qobject_cast<QLineEdit*>(editor)) {
        le->setText(value);
        qDebug() << "[EDITOR] setEditorData:" << value;
    }
}

void PurchaseDelegate::setModelData(QWidget *editor,
                                    QAbstractItemModel *model,
                                    const QModelIndex &index) const
{
    // По завершении редактирования забираем текст из редактора и пишем в МОДЕЛЬ.
    // Именно запись в модель (а не в view) сохраняет изменение и заставляет
    // QListView перерисоваться через сигнал dataChanged.
    if (auto *le = qobject_cast<QLineEdit*>(editor)) {
        const QString newValue = le->text();
        model->setData(index, newValue, Qt::EditRole);
        qDebug() << "[EDITOR] setModelData: сохранено в модель:" << newValue;
    }
}

void PurchaseDelegate::updateEditorGeometry(QWidget *editor,
                                            const QStyleOptionViewItem &option,
                                            const QModelIndex & /*index*/) const
{
    // Критично: без позиционирования редактор ляжет в угол окна и будет
    // казаться «не работающим» двойным кликом. Ставим его ровно на ячейку.
    editor->setGeometry(option.rect);
}

void PurchaseDelegate::paint(QPainter *painter,
                             const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    const int gutter = 18;   // ширина левой полосы под маркер

    // 1. Фон/выделение на ВСЮ ширину ячейки рисуем сами, чтобы в полосе слева
    //    не осталось щели цвета окна (дальше мы сузим rect для базового paint).
    //    Чередование строк у нашего QListView по умолчанию выключено, поэтому
    //    отдельной ветки для невыделенных строк не нужно.
    if (option.state & QStyle::State_Selected) {
        painter->save();
        painter->fillRect(option.rect,
                          option.palette.brush(QPalette::Highlight));
        painter->restore();
    }

    // 2. Базовая отрисовка ТЕКСТА в суженном слева rect:
    //    текст уедет вправо и освободит полосу под точку (решение наложения).
    QStyleOptionViewItem opt = option;       // копия: option приходит const&
    opt.rect.adjust(gutter, 0, 0, 0);        // сдвигаем левый край вправо
    QStyledItemDelegate::paint(painter, opt, index);

    // 3. Маркер в освобождённой полосе + рамка по границе ячейки.
    //    Все мутации painter – в save()/restore(), чтобы состояние НЕ утекло
    //    на следующую ячейку (view переиспользует один QPainter для всех строк).
    painter->save();

    const QRect r = option.rect;
    const int dot = 6;
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Точка-маркер: контрастный цвет на выделении, зелёный в остальном.
    painter->setBrush(option.state & QStyle::State_Selected
                          ? option.palette.color(QPalette::HighlightedText)
                          : QColor("#2ecc71"));
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(r.left() + (gutter - dot) / 2,   // точка по центру полосы
                         r.center().y() - dot / 2,
                         dot, dot);

    // Тонкая рамка вокруг ячейки (вторая мутация painter – тоже в save/restore).
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(QColor(0, 0, 0, 40), 1));
    painter->drawRect(r.adjusted(1, 1, -1, -1));

    painter->restore();

    qDebug() << "[PAINT] ячейка row=" << index.row()
             << " текст=" << index.data(Qt::DisplayRole).toString();
}
