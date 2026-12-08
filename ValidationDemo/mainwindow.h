#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QWidget>

class QLineEdit;
class QPushButton;
class QLabel;
class QListWidget;
class QVBoxLayout;
class QValidator;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void addRecord();
    void removeRecord();
    void saveToFile();
    void openFromFile();
    void showSummary();
    void showLogPath();

private:
    struct Record
    {
        QString name;
        QString email;
        QString phone;
        QString code;
        int age = 0;
        double amount = 0.0;
    };

    void setupUi();
    void refreshList();
    bool collectForm(Record *record);       // финальная проверка при отправке

    void logRejected(const QString &fieldName);
    static bool acceptable(const QValidator *validator, const QString &text);
    static QString dataPath();

    QLineEdit *m_name = nullptr;
    QLineEdit *m_email = nullptr;
    QLineEdit *m_phone = nullptr;
    QLineEdit *m_age = nullptr;
    QLineEdit *m_amount = nullptr;
    QLineEdit *m_code = nullptr;

    QPushButton *m_addBtn = nullptr;
    QPushButton *m_removeBtn = nullptr;
    QPushButton *m_saveBtn = nullptr;
    QPushButton *m_openBtn = nullptr;
    QPushButton *m_summaryBtn = nullptr;
    QPushButton *m_logBtn = nullptr;

    QLabel *m_status = nullptr;
    QLabel *m_summary = nullptr;
    QListWidget *m_list = nullptr;
    QVBoxLayout *m_rootLayout = nullptr;

    QList<Record> m_records;
};

#endif // MAINWINDOW_H
