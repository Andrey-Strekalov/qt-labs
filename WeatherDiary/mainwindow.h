#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QDateTime>
#include <QList>
#include <QPair>
#include <QWidget>

#include "weatherdata.h"

class WeatherClient;
class QLineEdit;
class QPushButton;
class QLabel;
class QTableWidget;
class QPlainTextEdit;
class QVBoxLayout;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void fetchFromNetwork();
    void showFromCache();
    void showDemo();
    void clearDiary();

    void onWeatherReceived(const WeatherData &data, bool fromCache);
    void onRequestFailed(const QString &message);

private:
    void setupUi();
    void log(const QString &line);
    void displayWeather(const WeatherData &data, const QString &source,
                        const QDateTime &receivedAt);
    void addDiaryEntry(const WeatherData &data);
    void refreshDiaryTable();
    void saveDiary();
    void loadDiary();
    void saveSettings();
    static QString diaryPath();

    WeatherClient *m_client = nullptr;

    QLineEdit *m_cityEdit = nullptr;
    QPushButton *m_fetchBtn = nullptr;
    QPushButton *m_cacheBtn = nullptr;
    QPushButton *m_demoBtn = nullptr;
    QPushButton *m_clearBtn = nullptr;

    QLabel *m_headline = nullptr;
    QLabel *m_details = nullptr;
    QLabel *m_status = nullptr;
    QTableWidget *m_diary = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QVBoxLayout *m_rootLayout = nullptr;

    QList<QPair<QDateTime, WeatherData>> m_entries;
};

#endif // MAINWINDOW_H
