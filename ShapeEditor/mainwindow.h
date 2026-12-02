#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QColor>
#include <QWidget>

#include "shape.h"

class DrawingCanvas;
class QLabel;
class QCheckBox;
class QPushButton;
class QHBoxLayout;
class QVBoxLayout;

class MainWindow : public QWidget
{
    Q_OBJECT   // слоты панели инструментов

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void selectLine();
    void selectRect();
    void selectEllipse();
    void toggleAntialiasing(bool on);
    void clearCanvas();

private:
    void setupUi();
    void setTool(Tool t);
    void setColor(const QColor &c);
    void refreshStatus();
    static QString toolName(Tool t);

    DrawingCanvas *m_canvas;
    QLabel *m_status;
    QCheckBox *m_aaCheck;
    QPushButton *m_lineBtn;
    QPushButton *m_rectBtn;
    QPushButton *m_ellipseBtn;
    QPushButton *m_clearBtn;

    QVBoxLayout *m_rootLayout;
    QHBoxLayout *m_toolRow;
    QHBoxLayout *m_colorRow;

    Tool m_tool = Tool::Line;
    QColor m_color = Qt::black;
};

#endif // MAINWINDOW_H
