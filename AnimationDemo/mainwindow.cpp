#include "mainwindow.h"

#include "spinner.h"

#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_stage(nullptr)
    , m_spinner(nullptr)
    , m_log(nullptr)
    , m_status(nullptr)
    , m_spinBtn(nullptr)
    , m_rootLayout(nullptr)
{
    setupUi();
    log(QStringLiteral("Готово. Анимации тикают в цикле событий - GUI остаётся отзывчивым."));
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Анимации свойств: QPropertyAnimation / спиннер"));
    resize(720, 620);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    // Сцена: контейнер фиксированной высоты для спиннера.
    m_stage = new QFrame(this);
    m_stage->setFixedHeight(280);
    m_stage->setStyleSheet(QStringLiteral(
        "QFrame { background:#f5f6fa; border:1px solid #dcdde1; border-radius:6px; }"));
    m_rootLayout->addWidget(m_stage);

    // Спиннер: центрируем на сцене (позиция пересчитывается в resizeEvent).
    m_spinner = new SpinnerWidget(m_stage);
    m_spinner->setGeometry(m_stage->width() / 2 - 48, m_stage->height() / 2 - 48, 96, 96);

    auto *ctrlRow = new QHBoxLayout();
    m_spinBtn = new QPushButton(QStringLiteral("Спиннер: старт/стоп"), this);
    ctrlRow->addWidget(m_spinBtn);
    ctrlRow->addStretch();
    m_rootLayout->addLayout(ctrlRow);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_rootLayout->addWidget(m_log, 1);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    connect(m_spinBtn, &QPushButton::clicked, this, &MainWindow::toggleSpinner);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // Держим спиннер по центру сцены.
    if (m_spinner && m_stage) {
        m_spinner->move(m_stage->width() / 2 - 48, m_stage->height() / 2 - 48);
    }
}

void MainWindow::log(const QString &line)
{
    if (m_log)
        m_log->appendPlainText(line);
    qDebug().noquote() << line;
    if (m_status)
        m_status->setText(line);
}

void MainWindow::toggleSpinner()
{
    if (m_spinner->spinning()) {
        m_spinner->stopSpin();
        m_spinner->fadeOut();
        log(QStringLiteral("[SPIN] останов + fade out"));
    } else {
        m_spinner->startSpin();
        m_spinner->fadeIn();
        log(QStringLiteral("[SPIN] старт + fade in"));
    }
}
