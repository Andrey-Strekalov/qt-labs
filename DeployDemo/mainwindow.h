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
    void showAbout();

private:
    void setupUi();
    void report(const QString &line);

    QTextEdit *m_report = nullptr;
    QPushButton *m_checkBtn = nullptr;
    QPushButton *m_aboutBtn = nullptr;
};

#endif // MAINWINDOW_H
