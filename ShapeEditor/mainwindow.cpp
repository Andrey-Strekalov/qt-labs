#include "mainwindow.h"

#include "drawingcanvas.h"

#include <QCheckBox>
#include <QDebug>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_canvas(nullptr)
    , m_status(nullptr)
    , m_aaCheck(nullptr)
    , m_lineBtn(nullptr)
    , m_rectBtn(nullptr)
    , m_ellipseBtn(nullptr)
    , m_clearBtn(nullptr)
    , m_rootLayout(nullptr)
    , m_toolRow(nullptr)
    , m_colorRow(nullptr)
{
    setupUi();
    refreshStatus();
    qDebug() << "[INIT] редактор готов: рисуйте ЛКМ, инструмент и цвет - на панели";
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

QString MainWindow::toolName(Tool t)
{
    switch (t) {
    case Tool::Line:    return QStringLiteral("линия");
    case Tool::Rect:    return QStringLiteral("прямоугольник");
    case Tool::Ellipse: return QStringLiteral("эллипс");
    }
    return {};
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Графический редактор – QPainter"));
    resize(680, 560);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    // Холст тянется (stretch = 1, закрепление ЛР4).
    m_canvas = new DrawingCanvas(this);
    m_rootLayout->addWidget(m_canvas, 1);

    // Панель инструментов: три проверяемые кнопки-«тумблера».
    m_toolRow = new QHBoxLayout();
    m_lineBtn    = new QPushButton(QStringLiteral("Линия"), this);
    m_rectBtn    = new QPushButton(QStringLiteral("Прямоугольник"), this);
    m_ellipseBtn = new QPushButton(QStringLiteral("Эллипс"), this);
    for (QPushButton *b : {m_lineBtn, m_rectBtn, m_ellipseBtn})
        b->setCheckable(true);
    m_lineBtn->setChecked(true);
    m_toolRow->addWidget(m_lineBtn);
    m_toolRow->addWidget(m_rectBtn);
    m_toolRow->addWidget(m_ellipseBtn);
    m_toolRow->addStretch();
    m_rootLayout->addLayout(m_toolRow);

    // Панель цвета: кнопки-образцы; обработчики – лямбды с контекстом this (ЛР3).
    m_colorRow = new QHBoxLayout();
    auto makeColorButton = [this](const QColor &c) {
        auto *b = new QPushButton(this);
        b->setFixedSize(36, 24);
        b->setStyleSheet(QStringLiteral("background-color:%1; border:1px solid #888;")
                         .arg(c.name()));
        b->setToolTip(c.name());
        connect(b, &QPushButton::clicked, this, [this, c] { setColor(c); });
        m_colorRow->addWidget(b);
        return b;
    };
    makeColorButton(Qt::black);
    makeColorButton(QColor("#e74c3c"));
    makeColorButton(QColor("#2ecc71"));
    makeColorButton(QColor("#3498db"));
    m_colorRow->addStretch();
    m_rootLayout->addLayout(m_colorRow);

    // Сглаживание + очистка.
    auto *miscRow = new QHBoxLayout();
    m_aaCheck = new QCheckBox(QStringLiteral("Сглаживание (Antialiasing)"), this);
    m_aaCheck->setChecked(true);
    m_clearBtn = new QPushButton(QStringLiteral("Очистить"), this);
    miscRow->addWidget(m_aaCheck);
    miscRow->addStretch();
    miscRow->addWidget(m_clearBtn);
    m_rootLayout->addLayout(miscRow);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    // Соединения: указатели на методы + контекст this (правила ЛР1/ЛР3).
    connect(m_lineBtn,    &QPushButton::clicked, this, &MainWindow::selectLine);
    connect(m_rectBtn,    &QPushButton::clicked, this, &MainWindow::selectRect);
    connect(m_ellipseBtn, &QPushButton::clicked, this, &MainWindow::selectEllipse);
    connect(m_aaCheck,    &QCheckBox::toggled,   this, &MainWindow::toggleAntialiasing);
    connect(m_clearBtn,   &QPushButton::clicked, this, &MainWindow::clearCanvas);

    // Сигнал холста -> обновление статуса (лямбда с контекстом, ЛР3).
    connect(m_canvas, &DrawingCanvas::shapesChanged, this, [this](int) {
        refreshStatus();
    });
}

void MainWindow::setTool(Tool t)
{
    m_tool = t;
    m_canvas->setTool(t);
    m_lineBtn->setChecked(t == Tool::Line);
    m_rectBtn->setChecked(t == Tool::Rect);
    m_ellipseBtn->setChecked(t == Tool::Ellipse);
    refreshStatus();
}

void MainWindow::setColor(const QColor &c)
{
    m_color = c;
    m_canvas->setColor(c);
    refreshStatus();
}

void MainWindow::selectLine()    { setTool(Tool::Line); }
void MainWindow::selectRect()    { setTool(Tool::Rect); }
void MainWindow::selectEllipse() { setTool(Tool::Ellipse); }

void MainWindow::toggleAntialiasing(bool on)
{
    m_canvas->setAntialiasing(on);   // внутри уже есть update()
    refreshStatus();
}

void MainWindow::clearCanvas()
{
    m_canvas->clear();               // внутри уже есть update() и shapesChanged
    refreshStatus();
}

void MainWindow::refreshStatus()
{
    if (m_status) {
        m_status->setText(QStringLiteral("Инструмент: %1 | Цвет: %2 | Фигур: %3 | AA: %4")
                          .arg(toolName(m_tool),
                               m_color.name(),
                               QString::number(m_canvas->shapeCount()),
                               m_aaCheck->isChecked() ? QStringLiteral("вкл")
                                                      : QStringLiteral("выкл")));
    }
}
