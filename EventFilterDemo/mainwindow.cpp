#include "mainwindow.h"

#include "digitfilter.h"

#include <QCheckBox>
#include <QDebug>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_digitEdit(nullptr)
    , m_plainEdit(nullptr)
    , m_log(nullptr)
    , m_status(nullptr)
    , m_filterCheck(nullptr)
    , m_digitFilter(nullptr)
    , m_rootLayout(nullptr)
    , m_fieldRow(nullptr)
{
    setupUi();
    log(QStringLiteral("Готово. Поле «цифры» защищено фильтром."));
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("EventFilter: валидация ввода"));
    resize(640, 520);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    // Два поля: защищённое и контрастное (без фильтра).
    m_fieldRow = new QHBoxLayout();
    m_digitEdit = new QLineEdit(this);
    m_digitEdit->setObjectName(QStringLiteral("digitEdit"));
    m_digitEdit->setPlaceholderText(QStringLiteral("только цифры (фильтр)"));
    m_plainEdit = new QLineEdit(this);
    m_plainEdit->setObjectName(QStringLiteral("plainEdit"));
    m_plainEdit->setPlaceholderText(QStringLiteral("обычное поле (без фильтра)"));
    m_fieldRow->addWidget(m_digitEdit);
    m_fieldRow->addWidget(m_plainEdit);
    m_rootLayout->addLayout(m_fieldRow);

    // Фильтр цифр: устанавливаем на защищённое поле.
    m_digitFilter = new DigitFilter(this);
    m_digitEdit->installEventFilter(m_digitFilter);

    // Переключатель фильтра: install/remove в рантайме.
    m_filterCheck = new QCheckBox(QStringLiteral("Фильтр цифр включён"), this);
    m_filterCheck->setChecked(true);
    connect(m_filterCheck, &QCheckBox::toggled, this, &MainWindow::toggleFilter);
    m_rootLayout->addWidget(m_filterCheck);

    // Экранный лог + статус.
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_rootLayout->addWidget(m_log, 1);
    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    // Подписка на блокировки: счётчик + статус + лог.
    connect(m_digitFilter, &DigitFilter::inputBlocked, this, [this](const QString &reason) {
        ++m_blockedCount;
        m_status->setText(QStringLiteral("Заблокировано: %1 (всего: %2)")
                          .arg(reason).arg(m_blockedCount));
        log(QStringLiteral("[BLOCK] %1").arg(reason));
    });
}

void MainWindow::log(const QString &line)
{
    if (m_log)
        m_log->appendPlainText(line);
    qDebug().noquote() << line;
}

void MainWindow::toggleFilter(bool on)
{
    if (on) {
        m_digitEdit->installEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] установлен на digitEdit"));
    } else {
        m_digitEdit->removeEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] снят с digitEdit (буквы снова проходят)"));
    }
}
