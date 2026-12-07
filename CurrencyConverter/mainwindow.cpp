#include "mainwindow.h"

#include <QDebug>
#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    qDebug() << "[INIT] окно создано";
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Конвертер валют – JSON, XML, CSV и кэш"));
    resize(1020, 780);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    m_status = new QLabel(QStringLiteral("Каркас приложения готов"), this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);
}
