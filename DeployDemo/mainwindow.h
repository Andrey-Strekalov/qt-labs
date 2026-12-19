#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QTextEdit;
class QPushButton;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void checkEnvironment();

private:
    void setupUi();
    void report(const QString &line);

    QTextEdit *m_report = nullptr;
    QPushButton *m_checkBtn = nullptr;
};

#endif // MAINWINDOW_H
