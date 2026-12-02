#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QListView;
class QStringListModel;
class QLineEdit;
class QPushButton;
class QLabel;
class QHBoxLayout;
class QVBoxLayout;

class MainWindow : public QWidget
{
    Q_OBJECT   // нужен: здесь слоты кнопок CRUD (в отличие от delegate)

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void addItem();        // CRUD: добавить из поля ввода
    void removeSelected(); // CRUD: удалить выделенную строку
    void clearAll();       // CRUD: очистить список

private:
    void setupUi();
    void refreshStatus();  // обновить счётчик элементов

    QStringListModel *m_model;   // ЕДИНСТВЕННЫЙ источник данных
    QListView        *m_view;    // представление, привязанное к модели
    QLineEdit        *m_input;   // поле для нового элемента
    QLabel           *m_status;  // счётчик / подсказка
    QPushButton      *m_addBtn;
    QPushButton      *m_removeBtn;
    QPushButton      *m_clearBtn;

    QVBoxLayout *m_rootLayout;
    QHBoxLayout *m_inputRow;
    QHBoxLayout *m_btnRow;
};

#endif // MAINWINDOW_H
