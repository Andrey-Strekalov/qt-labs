#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QCheckBox;
class QLabel;
class QShortcut;
class QTextEdit;
class PlatformServices;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr, PlatformServices *services = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void showPaths();
    void showEncodings();
    void sendNotification();
    void hideToTray();
    void showHotkeyHelp();
    void saveReport();

private:
    void setupUi();
    void report(const QString &line);

    PlatformServices *m_services = nullptr;
    QLabel *m_platformCard = nullptr;
    QTextEdit *m_report = nullptr;
    QCheckBox *m_trayOnClose = nullptr;
    QShortcut *m_saveShortcut = nullptr;
    QShortcut *m_toggleShortcut = nullptr;
    QShortcut *m_helpShortcut = nullptr;
    bool m_forceQuit = false;
};

#endif // MAINWINDOW_H
