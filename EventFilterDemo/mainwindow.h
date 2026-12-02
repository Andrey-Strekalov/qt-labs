#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QLineEdit;
class QPlainTextEdit;
class QLabel;
class QCheckBox;
class QVBoxLayout;
class QHBoxLayout;
class DigitFilter;

class MainWindow : public QWidget
{
    Q_OBJECT   // слот переключателя фильтра

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void toggleFilter(bool on);

private:
    void setupUi();
    void log(const QString &line);

    QLineEdit      *m_digitEdit;
    QLineEdit      *m_plainEdit;
    QPlainTextEdit *m_log;
    QLabel         *m_status;
    QCheckBox      *m_filterCheck;

    DigitFilter *m_digitFilter;

    QVBoxLayout *m_rootLayout;
    QHBoxLayout *m_fieldRow;

    int m_blockedCount = 0;
};

#endif // MAINWINDOW_H
