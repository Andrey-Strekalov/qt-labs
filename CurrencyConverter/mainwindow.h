#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QWidget>

#include "exchangeio.h"
#include "ratesdata.h"

class RatesClient;
class QDoubleSpinBox;
class QComboBox;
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
    void refreshRates();
    void showCachedRates();
    void useDemoRates();
    void convert();

    void exportJson();
    void exportXml();
    void exportCsv();
    void importJson();
    void importXml();
    void importCsv();
    void compareFormats();
    void clearJournal();

    void onRatesReady(const RateTable &table, bool fromCache);
    void onRatesFailed(const QString &message);

private:
    void setupUi();
    void log(const QString &line);
    void fillCurrencyBoxes();
    void refreshRatesInfo(const QString &source);
    void addRecord(const ConversionRecord &record);
    void refreshJournal();
    void saveJournal();
    void loadJournal();
    void doExport(int format);
    void doImport(int format);
    static QString journalPath();

    RatesClient *m_client = nullptr;
    RateTable m_rates;

    QDoubleSpinBox *m_amount = nullptr;
    QComboBox *m_from = nullptr;
    QComboBox *m_to = nullptr;
    QPushButton *m_convertBtn = nullptr;
    QPushButton *m_refreshBtn = nullptr;
    QPushButton *m_cacheBtn = nullptr;
    QPushButton *m_demoBtn = nullptr;
    QPushButton *m_compareBtn = nullptr;
    QPushButton *m_clearBtn = nullptr;

    QLabel *m_result = nullptr;
    QLabel *m_ratesInfo = nullptr;
    QLabel *m_status = nullptr;
    QTableWidget *m_journal = nullptr;
    QTableWidget *m_comparison = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QVBoxLayout *m_rootLayout = nullptr;

    QList<ConversionRecord> m_records;
    QString m_source;
};

#endif // MAINWINDOW_H
