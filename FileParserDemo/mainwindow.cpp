#include "mainwindow.h"

#include <QDebug>
#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    qDebug() << "[GUI] окно создано";
}

MainWindow::~MainWindow()
{
    qDebug() << "[GUI] MainWindow уничтожено";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Парсер файла в отдельном потоке – QThread + moveToThread"));
    resize(760, 640);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    m_status = new QLabel(QStringLiteral("Каркас приложения готов"), this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);
}
