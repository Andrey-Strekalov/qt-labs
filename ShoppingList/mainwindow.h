#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QVBoxLayout;

class MainWindow : public QWidget
{
    Q_OBJECT   // нужен: здесь слоты кнопок CRUD (в отличие от delegate)

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void setupUi();

    QVBoxLayout *m_rootLayout;
};

#endif // MAINWINDOW_H
