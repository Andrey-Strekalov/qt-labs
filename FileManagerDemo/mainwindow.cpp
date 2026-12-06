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
    setWindowTitle(QStringLiteral("Файловый менеджер и проект в JSON"));
    resize(1040, 700);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    m_status = new QLabel(QStringLiteral("Каркас приложения готов"), this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);
}
