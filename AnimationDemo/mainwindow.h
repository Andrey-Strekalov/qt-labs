#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;
class SpinnerWidget;

class MainWindow : public QWidget
{
    Q_OBJECT   // слот кнопки спиннера

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;   // центрируем спиннер на сцене

private slots:
    void toggleSpinner();       // старт/стоп вращения + fade in/out

private:
    void setupUi();
    void log(const QString &line);

    QFrame *m_stage;
    SpinnerWidget *m_spinner;

    QPlainTextEdit *m_log;
    QLabel *m_status;

    QPushButton *m_spinBtn;

    QVBoxLayout *m_rootLayout;
};

#endif // MAINWINDOW_H
