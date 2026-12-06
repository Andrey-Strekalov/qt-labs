#include "mainwindow.h"

#include "overlays.h"
#include "spinner.h"

#include <QComboBox>
#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QParallelAnimationGroup>
#include <QPauseAnimation>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QSequentialAnimationGroup>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_stage(nullptr)
    , m_demoBox(nullptr)
    , m_spinner(nullptr)
    , m_note(nullptr)
    , m_dialog(nullptr)
    , m_easingCombo(nullptr)
    , m_probeEdit(nullptr)
    , m_log(nullptr)
    , m_status(nullptr)
    , m_spinBtn(nullptr)
    , m_colorBtn(nullptr)
    , m_geomBtn(nullptr)
    , m_groupBtn(nullptr)
    , m_dialogBtn(nullptr)
    , m_noteBtn(nullptr)
    , m_rootLayout(nullptr)
    , m_ctrlRow1(nullptr)
    , m_ctrlRow2(nullptr)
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
    setWindowTitle(QStringLiteral("Анимации свойств: QPropertyAnimation / группы / спиннер"));
    resize(720, 620);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    // Сцена: контейнер фиксированной высоты для демо-бокса и спиннера.
    m_stage = new QFrame(this);
    m_stage->setFixedHeight(280);
    m_stage->setStyleSheet(QStringLiteral(
        "QFrame { background:#f5f6fa; border:1px solid #dcdde1; border-radius:6px; }"));
    m_rootLayout->addWidget(m_stage);

    // Демо-бокс: ВАЖНО - не в layout! Layout перезаписал бы geometry
    // и анимация положения/размера не работала бы.
    m_demoBox = new QWidget(m_stage);
    m_demoBox->setStyleSheet(QStringLiteral(
        "background:#e67e22; border-radius:8px;"));
    m_demoBox->setGeometry(20, 20, 90, 90);

    // Спиннер: центрируем на сцене (позиция пересчитывается в resizeEvent).
    m_spinner = new SpinnerWidget(m_stage);
    m_spinner->setGeometry(m_stage->width() / 2 - 48, m_stage->height() / 2 - 48, 96, 96);

    // Оверлеи.
    m_note = new NotificationWidget(this);
    m_note->hide();
    m_dialog = nullptr;   // создаётся лениво по кнопке

    // Панель управления 1: спиннер и кривые.
    m_ctrlRow1 = new QHBoxLayout();
    m_spinBtn  = new QPushButton(QStringLiteral("Спиннер: старт/стоп"), this);
    m_colorBtn = new QPushButton(QStringLiteral("Цвет спиннера (анимация)"), this);
    m_geomBtn  = new QPushButton(QStringLiteral("Геометрия бокса"), this);
    m_easingCombo = new QComboBox(this);
    m_easingCombo->addItems({"Linear", "InOutQuad", "OutBounce", "OutElastic"});
    m_easingCombo->setCurrentIndex(1);
    m_ctrlRow1->addWidget(m_spinBtn);
    m_ctrlRow1->addWidget(m_colorBtn);
    m_ctrlRow1->addWidget(m_geomBtn);
    m_ctrlRow1->addWidget(m_easingCombo);
    m_ctrlRow1->addStretch();
    m_rootLayout->addLayout(m_ctrlRow1);

    // Панель управления 2: группы, диалог, уведомление.
    m_ctrlRow2 = new QHBoxLayout();
    m_groupBtn  = new QPushButton(QStringLiteral("Группа (par+seq+pause)"), this);
    m_dialogBtn = new QPushButton(QStringLiteral("Диалог (fade)"), this);
    m_noteBtn   = new QPushButton(QStringLiteral("Уведомление (slide)"), this);
    m_ctrlRow2->addWidget(m_groupBtn);
    m_ctrlRow2->addWidget(m_dialogBtn);
    m_ctrlRow2->addWidget(m_noteBtn);
    m_ctrlRow2->addStretch();
    m_rootLayout->addLayout(m_ctrlRow2);

    // Поле-проба отзывчивости GUI.
    m_probeEdit = new QLineEdit(this);
    m_probeEdit->setPlaceholderText(
        QStringLiteral("Печатайте здесь во время анимаций - интерфейс не замерзает"));
    m_rootLayout->addWidget(m_probeEdit);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_rootLayout->addWidget(m_log, 1);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    connect(m_spinBtn,  &QPushButton::clicked, this, &MainWindow::toggleSpinner);
    connect(m_colorBtn, &QPushButton::clicked, this, &MainWindow::animateSpinColor);
    connect(m_geomBtn,  &QPushButton::clicked, this, &MainWindow::animateGeometry);
    connect(m_groupBtn, &QPushButton::clicked, this, &MainWindow::runGroupDemo);
    connect(m_dialogBtn,&QPushButton::clicked, this, &MainWindow::showDialog);
    connect(m_noteBtn,  &QPushButton::clicked, this, &MainWindow::showNotification);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // Держим спиннер по центру сцены (демо-бокс намеренно не трогаем:
    // его geometry - объект анимаций).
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

QEasingCurve MainWindow::selectedEasing() const
{
    switch (m_easingCombo->currentIndex()) {
    case 0:  return QEasingCurve(QEasingCurve::Linear);
    case 1:  return QEasingCurve(QEasingCurve::InOutQuad);
    case 2:  return QEasingCurve(QEasingCurve::OutBounce);
    default: return QEasingCurve(QEasingCurve::OutElastic);
    }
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

void MainWindow::animateSpinColor()
{
    // Анимация КАСТОМНОГО свойства spinColor (QColor интерполируется QVariant).
    m_colorAlt = !m_colorAlt;
    auto *a = new QPropertyAnimation(m_spinner, "spinColor", this);
    a->setDuration(800);
    a->setStartValue(m_spinner->spinColor());
    a->setEndValue(m_colorAlt ? QColor("#e74c3c") : QColor("#3498db"));
    a->setEasingCurve(QEasingCurve::InOutQuad);
    a->start(QAbstractAnimation::DeleteWhenStopped);
    log(QStringLiteral("[COLOR] анимация spinColor -> %1")
            .arg(m_colorAlt ? "#e74c3c" : "#3498db"));
}

void MainWindow::animateGeometry()
{
    // Стандартное свойство geometry + выбранная кривая.
    m_geomAlt = !m_geomAlt;
    const QRect from = m_demoBox->geometry();
    const QRect to = m_geomAlt
        ? QRect(m_stage->width() - 160, m_stage->height() - 160, 140, 140)
        : QRect(20, 20, 90, 90);

    auto *a = new QPropertyAnimation(m_demoBox, "geometry", this);
    a->setDuration(900);
    a->setStartValue(from);
    a->setEndValue(to);
    a->setEasingCurve(selectedEasing());
    a->start(QAbstractAnimation::DeleteWhenStopped);
    log(QStringLiteral("[GEOM] geometry -> (%1,%2,%3x%4), easing=%5")
            .arg(to.x()).arg(to.y()).arg(to.width()).arg(to.height())
            .arg(m_easingCombo->currentText()));
}

void MainWindow::runGroupDemo()
{
    // sequential( parallel(pos+size), pause, parallel(pos+size обратно) )
    auto *seq = new QSequentialAnimationGroup(this);

    auto *par1 = new QParallelAnimationGroup(seq);   // родитель = группа-владелец
    auto *posA = new QPropertyAnimation(m_demoBox, "pos");
    posA->setDuration(700);
    posA->setStartValue(m_demoBox->pos());
    posA->setEndValue(QPoint(m_stage->width() - 110, m_stage->height() - 110));
    posA->setEasingCurve(QEasingCurve::InOutQuad);
    auto *sizeA = new QPropertyAnimation(m_demoBox, "size");
    sizeA->setDuration(700);
    sizeA->setStartValue(m_demoBox->size());
    sizeA->setEndValue(QSize(90, 90));
    sizeA->setEasingCurve(QEasingCurve::InOutQuad);
    par1->addAnimation(posA);
    par1->addAnimation(sizeA);

    auto *pause = new QPauseAnimation(500);

    auto *par2 = new QParallelAnimationGroup(seq);
    auto *posB = new QPropertyAnimation(m_demoBox, "pos");
    posB->setDuration(700);
    posB->setStartValue(QPoint(m_stage->width() - 110, m_stage->height() - 110));
    posB->setEndValue(QPoint(20, 20));
    posB->setEasingCurve(QEasingCurve::OutCubic);
    auto *sizeB = new QPropertyAnimation(m_demoBox, "size");
    sizeB->setDuration(700);
    sizeB->setStartValue(QSize(90, 90));
    sizeB->setEndValue(QSize(140, 140));
    sizeB->setEasingCurve(QEasingCurve::OutCubic);
    par2->addAnimation(posB);
    par2->addAnimation(sizeB);

    seq->addAnimation(par1);
    seq->addAnimation(pause);
    seq->addAnimation(par2);

    connect(seq, &QSequentialAnimationGroup::finished, this, [this] {
        log(QStringLiteral("[GROUP] последовательность завершена"));
    });
    seq->start(QAbstractAnimation::DeleteWhenStopped);
    log(QStringLiteral("[GROUP] sequential(parallel(pos+size), pause 500, parallel(обратно))"));
}

void MainWindow::showDialog()
{
    if (!m_dialog)
        m_dialog = new FadeDialog(this);
    m_dialog->showAnimated();
    log(QStringLiteral("[DIALOG] показан с fade in"));
}

void MainWindow::showNotification()
{
    m_note->showAnimated(QStringLiteral("Операция завершена! Это уведомление: slide -> pause -> fade."));
    log(QStringLiteral("[NOTIFY] уведомление запущено"));
}
