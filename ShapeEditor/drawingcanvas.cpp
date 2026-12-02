#include "drawingcanvas.h"

#include <QDebug>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>

DrawingCanvas::DrawingCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(480, 360);
    // Белый фон холста: без этого виджет был бы серым фоном окна.
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::white);
    setPalette(pal);
    setAutoFillBackground(true);
    qDebug() << "[CREATE] DrawingCanvas";
}

void DrawingCanvas::setTool(Tool t)
{
    m_tool = t;
    qDebug() << "[TOOL] инструмент:" << int(t);
}

void DrawingCanvas::setColor(const QColor &c)
{
    m_color = c;
    qDebug() << "[COLOR] цвет:" << c.name();
}

void DrawingCanvas::setAntialiasing(bool on)
{
    m_antialiasing = on;
    update();   // эффект виден только после перерисовки
    qDebug() << "[AA] сглаживание:" << on;
}

void DrawingCanvas::clear()
{
    m_shapes.clear();
    m_drawing = false;
    update();
    emit shapesChanged(0);
    qDebug() << "[CLEAR] холст очищен";
}

void DrawingCanvas::paintEvent(QPaintEvent * /*event*/)
{
    // QPainter создаётся ЛОКАЛЬНО и только здесь (теория, п. 1).
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, m_antialiasing);  // до примитивов!

    // 1. Завершённые фигуры: картина воспроизводится из данных.
    for (const Shape &s : m_shapes)
        drawShape(p, s);

    // 2. «Резиновая нить»: фигура, которая тянется прямо сейчас.
    if (m_drawing)
        drawShape(p, m_current);

    qDebug() << "[PAINT] фигур:" << m_shapes.size()
             << (m_drawing ? "+ резина" : "")
             << "| AA:" << m_antialiasing;
}

void DrawingCanvas::drawShape(QPainter &p, const Shape &s) const
{
    // Перо и кисть выставляются перед КАЖДЫМ примитивом:
    // это состояние painter'а, и оно не должно протекать на следующую фигуру.
    p.setPen(QPen(s.penColor, s.penWidth));

    // normalized(): корректный QRect при любом направлении протяжки
    // (вправо-вниз, влево-вверх и т. д.).
    const QRect rect = QRect(s.start, s.end).normalized();

    switch (s.tool) {
    case Tool::Line:
        p.setBrush(Qt::NoBrush);          // линия не заливается
        p.drawLine(s.start, s.end);
        break;
    case Tool::Rect:
        p.setBrush(QBrush(s.fillColor));  // полупрозрачная заливка
        p.drawRect(rect);
        break;
    case Tool::Ellipse:
        p.setBrush(QBrush(s.fillColor));
        p.drawEllipse(rect);
        break;
    }
}

void DrawingCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    // Начало фигуры: заполняем временные данные.
    m_drawing = true;
    m_current = Shape();
    m_current.tool = m_tool;
    m_current.penColor = m_color;
    m_current.fillColor = m_color;
    m_current.fillColor.setAlpha(60);      // «стеклянная» заливка (QColor::setAlpha)
    m_current.start = event->position().toPoint();  // Qt 6: pos() устарел!
    m_current.end = m_current.start;
    qDebug() << "[MOUSE] press в" << m_current.start << "tool:" << int(m_tool);
    update();   // показать резиновую нить «точка-в-точку»
}

void DrawingCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_drawing) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    m_current.end = event->position().toPoint();
    update();   // каждое движение -> планируем ОДНУ перерисовку (update схлопывает)
    // Лог здесь НЕ пишем: move приходит десятки раз в секунду и затопит консоль.
}

void DrawingCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_drawing) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    m_current.end = event->position().toPoint();
    m_shapes.append(m_current);   // фигура становится постоянной (данные!)
    m_drawing = false;
    qDebug() << "[MOUSE] release в" << m_current.end
             << "| фигур в списке:" << m_shapes.size();
    update();                     // финальная перерисовка без «резины»
    emit shapesChanged(m_shapes.size());
}
