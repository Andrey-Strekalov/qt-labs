#include "mainwindow.h"

#include <QDebug>
#include <QLabel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_rootLayout(nullptr)
{
    setupUi();
    qDebug() << "[INIT] окно создано";
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow (виджеты удалятся автоматически, ЛР2)";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Менеджер списка покупок – Model-View"));
    resize(520, 560);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(16, 16, 16, 16);
    m_rootLayout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("<b>Список покупок</b>"), this);
    m_rootLayout->addWidget(title);
}
