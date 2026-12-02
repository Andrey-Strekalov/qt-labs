#ifndef DRAWINGCANVAS_H
#define DRAWINGCANVAS_H

#include <QList>
#include <QWidget>

#include "shape.h"

class QPainter;
class QPaintEvent;
class QMouseEvent;

// Холст: хранит фигуры и воспроизводит их в paintEvent().
// Q_OBJECT появился здесь ТОЛЬКО вместе с собственным сигналом
// shapesChanged(int): переопределение paintEvent/mouse* макроса не требует
// (граница из ЛР4/ЛР5), а сигнал без MOC не работает.
class DrawingCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit DrawingCanvas(QWidget *parent = nullptr);

    void setTool(Tool t);
    Tool tool() const { return m_tool; }

    void setColor(const QColor &c);
    QColor color() const { return m_color; }

    void setAntialiasing(bool on);
    bool antialiasing() const { return m_antialiasing; }

    void clear();
    int shapeCount() const { return m_shapes.size(); }

signals:
    // Сигнал: количество фигур изменилось (окно обновляет статус).
    void shapesChanged(int count);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void drawShape(QPainter &p, const Shape &s) const;

    QList<Shape> m_shapes;    // завершённые фигуры (единственный источник картины)
    Shape m_current;          // фигура в процессе («резиновая нить»)
    bool m_drawing = false;   // кнопка мыши держится
    Tool m_tool = Tool::Line;
    QColor m_color = Qt::black;
    bool m_antialiasing = true;
};

#endif // DRAWINGCANVAS_H
