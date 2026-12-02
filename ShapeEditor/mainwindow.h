#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QVBoxLayout;

class MainWindow : public QWidget
{
    Q_OBJECT   // слоты панели инструментов

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void setupUi();

    QVBoxLayout *m_rootLayout;
};

#endif // MAINWINDOW_H
