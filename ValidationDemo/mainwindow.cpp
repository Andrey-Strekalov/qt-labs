#include "mainwindow.h"

#include "codevalidator.h"
#include "logger.h"
#include "statistics.h"

#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QDoubleValidator>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QStandardPaths>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refreshList();
    qInfo() << "Окно создано, поля ввода готовы";
}

MainWindow::~MainWindow() = default;

QString MainWindow::dataPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("records.json"));
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Валидация и журнал – форма регистрации"));
    resize(880, 720);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    auto *form = new QFormLayout();

    // Имя: буквы, пробелы и дефис, длина от двух символов.
    m_name = new QLineEdit(this);
    m_name->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[А-Яа-яЁёA-Za-z][А-Яа-яЁёA-Za-z \\-]{1,49}$")),
        m_name));
    form->addRow(QStringLiteral("Имя:"), m_name);

    // Адрес почты: упрощённый, но практичный шаблон.
    m_email = new QLineEdit(this);
    m_email->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[A-Za-z0-9._%+\\-]+@[A-Za-z0-9.\\-]+\\.[A-Za-z]{2,}$")),
        m_email));
    form->addRow(QStringLiteral("Почта:"), m_email);

    // Телефон: плюс и от десяти до пятнадцати цифр.
    m_phone = new QLineEdit(this);
    m_phone->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^\\+[0-9]{10,15}$")), m_phone));
    m_phone->setPlaceholderText(QStringLiteral("+79001234567"));
    form->addRow(QStringLiteral("Телефон:"), m_phone);

    // Возраст: целое в диапазоне.
    m_age = new QLineEdit(this);
    m_age->setValidator(new QIntValidator(1, 120, m_age));
    form->addRow(QStringLiteral("Возраст (1–120):"), m_age);

    // Сумма: вещественное с двумя знаками и нейтральной локалью (точка).
    m_amount = new QLineEdit(this);
    auto *amountValidator = new QDoubleValidator(0.0, 1000000.0, 2, m_amount);
    amountValidator->setNotation(QDoubleValidator::StandardNotation);
    amountValidator->setLocale(QLocale::c());
    m_amount->setValidator(amountValidator);
    m_amount->setPlaceholderText(QStringLiteral("1234.56"));
    form->addRow(QStringLiteral("Сумма:"), m_amount);

    // Код подразделения: свой валидатор.
    m_code = new QLineEdit(this);
    m_code->setValidator(new CodeValidator(m_code));
    m_code->setPlaceholderText(QStringLiteral("AB-1234"));
    form->addRow(QStringLiteral("Код:"), m_code);

    m_rootLayout->addLayout(form);

    auto *buttons = new QHBoxLayout();
    m_addBtn = new QPushButton(QStringLiteral("Добавить запись"), this);
    m_removeBtn = new QPushButton(QStringLiteral("Удалить выбранную"), this);
    m_saveBtn = new QPushButton(QStringLiteral("Сохранить в файл"), this);
    m_openBtn = new QPushButton(QStringLiteral("Открыть файл"), this);
    m_summaryBtn = new QPushButton(QStringLiteral("Сводка по суммам"), this);
    m_logBtn = new QPushButton(QStringLiteral("Путь журнала"), this);
    buttons->addWidget(m_addBtn);
    buttons->addWidget(m_removeBtn);
    buttons->addWidget(m_saveBtn);
    buttons->addWidget(m_openBtn);
    buttons->addWidget(m_summaryBtn);
    buttons->addWidget(m_logBtn);
    m_rootLayout->addLayout(buttons);

    m_list = new QListWidget(this);
    m_rootLayout->addWidget(m_list, 1);

    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    m_rootLayout->addWidget(m_summary);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addRecord);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeRecord);
    connect(m_saveBtn, &QPushButton::clicked, this, &MainWindow::saveToFile);
    connect(m_openBtn, &QPushButton::clicked, this, &MainWindow::openFromFile);
    connect(m_summaryBtn, &QPushButton::clicked, this, &MainWindow::showSummary);
    connect(m_logBtn, &QPushButton::clicked, this, &MainWindow::showLogPath);

    // Отклонённый ввод дополнительно заносится в журнал: видно, какие символы
    // пытался ввести пользователь.
    connect(m_name, &QLineEdit::inputRejected, this, [this] {
        logRejected(QStringLiteral("Имя")); });
    connect(m_email, &QLineEdit::inputRejected, this, [this] {
        logRejected(QStringLiteral("Почта")); });
    connect(m_phone, &QLineEdit::inputRejected, this, [this] {
        logRejected(QStringLiteral("Телефон")); });
    connect(m_age, &QLineEdit::inputRejected, this, [this] {
        logRejected(QStringLiteral("Возраст")); });
    connect(m_amount, &QLineEdit::inputRejected, this, [this] {
        logRejected(QStringLiteral("Сумма")); });
    connect(m_code, &QLineEdit::inputRejected, this, [this] {
        logRejected(QStringLiteral("Код")); });
}

void MainWindow::logRejected(const QString &fieldName)
{
    qWarning() << "Отклонён ввод в поле" << fieldName;
    m_status->setText(QStringLiteral("Отклонён ввод в поле «%1»").arg(fieldName));
}

bool MainWindow::acceptable(const QValidator *validator, const QString &text)
{
    if (!validator)
        return !text.isEmpty();
    QString copy = text;
    int position = copy.size();
    return validator->validate(copy, position) == QValidator::Acceptable;
}

bool MainWindow::collectForm(Record *record)
{
    Q_ASSERT_X(record != nullptr, "MainWindow::collectForm", "указатель записи не задан");

    // Валидатор ограничивает ввод, но содержимое могло быть установлено программно
    // или вставлено целиком, поэтому проверяем всё заново.
    if (!acceptable(m_name->validator(), m_name->text())) {
        qWarning() << "Проверка не пройдена: имя";
        m_status->setText(QStringLiteral("Имя заполнено неверно"));
        return false;
    }
    if (!acceptable(m_email->validator(), m_email->text())) {
        qWarning() << "Проверка не пройдена: почта";
        m_status->setText(QStringLiteral("Адрес почты заполнен неверно"));
        return false;
    }
    if (!acceptable(m_phone->validator(), m_phone->text())) {
        qWarning() << "Проверка не пройдена: телефон";
        m_status->setText(QStringLiteral("Телефон заполнен неверно"));
        return false;
    }

    bool okAge = false;
    const int age = m_age->text().toInt(&okAge);
    if (!okAge || age < 1 || age > 120) {
        qWarning() << "Проверка не пройдена: возраст, текст =" << m_age->text();
        m_status->setText(QStringLiteral("Возраст должен быть целым от 1 до 120"));
        return false;
    }

    bool okAmount = false;
    const double amount = QLocale::c().toDouble(m_amount->text(), &okAmount);
    if (!okAmount || amount < 0.0 || amount > 1000000.0) {
        qWarning() << "Проверка не пройдена: сумма, текст =" << m_amount->text();
        m_status->setText(QStringLiteral("Сумма должна быть числом от 0 до 1000000"));
        return false;
    }

    if (!acceptable(m_code->validator(), m_code->text())) {
        qWarning() << "Проверка не пройдена: код";
        m_status->setText(QStringLiteral("Код должен иметь вид AB-1234"));
        return false;
    }

    record->name = m_name->text();
    record->email = m_email->text();
    record->phone = m_phone->text();
    record->code = m_code->text();
    record->age = age;
    record->amount = amount;
    return true;
}

void MainWindow::addRecord()
{
    Record record;
    if (!collectForm(&record)) {
        QMessageBox::warning(this, QStringLiteral("Проверка"), m_status->text());
        return;
    }

    m_records.append(record);
    refreshList();
    qInfo() << "Запись добавлена:" << record.name << record.code << "возраст" << record.age;
    m_status->setText(QStringLiteral("Запись добавлена, всего: %1").arg(m_records.size()));
}

void MainWindow::removeRecord()
{
    const int row = m_list->currentRow();
    if (row < 0 || row >= m_records.size()) {
        qWarning() << "Удаление отклонено: строка не выбрана";
        QMessageBox::information(this, QStringLiteral("Удаление"),
                                 QStringLiteral("Выберите строку в списке"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Удаление"),
                              QStringLiteral("Удалить выбранную запись?"))
        != QMessageBox::Yes) {
        qInfo() << "Удаление отменено пользователем";
        return;
    }

    const QString name = m_records.at(row).name;
    m_records.removeAt(row);
    refreshList();
    qInfo() << "Запись удалена:" << name;
    m_status->setText(QStringLiteral("Запись удалена, всего: %1").arg(m_records.size()));
}

void MainWindow::refreshList()
{
    m_list->clear();
    for (const Record &record : m_records) {
        m_list->addItem(QStringLiteral("%1 | %2 | %3 | %4 | возраст %5 | сумма %6")
                        .arg(record.name, record.email, record.phone, record.code)
                        .arg(record.age)
                        .arg(QLocale::c().toString(record.amount, 'f', 2)));
    }
}

void MainWindow::saveToFile()
{
    const QString path = QFileDialog::getSaveFileName(this,
                             QStringLiteral("Сохранить записи"), dataPath(),
                             QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) {
        qInfo() << "Сохранение отменено пользователем";
        return;
    }

    QJsonArray array;
    for (const Record &record : m_records) {
        QJsonObject object;
        object[QStringLiteral("name")] = record.name;
        object[QStringLiteral("email")] = record.email;
        object[QStringLiteral("phone")] = record.phone;
        object[QStringLiteral("code")] = record.code;
        object[QStringLiteral("age")] = record.age;
        object[QStringLiteral("amount")] = record.amount;
        array.append(object);
    }
    QJsonObject root;
    root[QStringLiteral("formatVersion")] = 1;
    root[QStringLiteral("records")] = array;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qCritical() << "Файл не открыт для записи:" << path << file.errorString();
        QMessageBox::warning(this, QStringLiteral("Сохранение"), file.errorString());
        return;
    }
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        qCritical() << "Запись не завершена:" << path << file.errorString();
        QMessageBox::warning(this, QStringLiteral("Сохранение"), file.errorString());
        return;
    }
    file.close();

    qInfo() << "Сохранено записей:" << m_records.size() << "в файл" << path;
    m_status->setText(QStringLiteral("Сохранено: %1").arg(path));
}

void MainWindow::openFromFile()
{
    const QString path = QFileDialog::getOpenFileName(this,
                             QStringLiteral("Открыть записи"), dataPath(),
                             QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) {
        qInfo() << "Открытие отменено пользователем";
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "Файл не открыт для чтения:" << path << file.errorString();
        QMessageBox::warning(this, QStringLiteral("Открытие"), file.errorString());
        return;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        qCritical() << "Неверный формат файла:" << path << parseError.errorString();
        QMessageBox::warning(this, QStringLiteral("Открытие"), parseError.errorString());
        return;
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("formatVersion")).toInt() != 1) {
        qCritical() << "Неподдерживаемая версия формата:" << path;
        QMessageBox::warning(this, QStringLiteral("Открытие"),
                             QStringLiteral("Неподдерживаемая версия формата"));
        return;
    }

    QList<Record> loaded;
    int skipped = 0;
    const QJsonArray array = root.value(QStringLiteral("records")).toArray();
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        Record record;
        record.name = object.value(QStringLiteral("name")).toString();
        record.email = object.value(QStringLiteral("email")).toString();
        record.phone = object.value(QStringLiteral("phone")).toString();
        record.code = object.value(QStringLiteral("code")).toString();
        record.age = object.value(QStringLiteral("age")).toInt(-1);
        record.amount = object.value(QStringLiteral("amount")).toDouble(-1.0);

        if (record.name.isEmpty() || record.age < 1 || record.age > 120 || record.amount < 0.0) {
            ++skipped;
            continue;
        }
        loaded.append(record);
    }

    m_records = loaded;          // присваиваем только после успешного разбора

    refreshList();
    if (skipped > 0)
        qWarning() << "Пропущено повреждённых записей:" << skipped;
    qInfo() << "Открыт файл:" << path << "записей:" << m_records.size();
    m_status->setText(QStringLiteral("Открыто записей: %1, пропущено: %2")
                      .arg(m_records.size()).arg(skipped));
}

void MainWindow::showSummary()
{
    QList<double> amounts;
    for (const Record &record : m_records)
        amounts.append(record.amount);

    Summary summary;
    QString problem;
    if (!Statistics::summarize(amounts, &summary, &problem)) {
        m_summary->setText(problem);
        QMessageBox::information(this, QStringLiteral("Сводка"), problem);
        return;
    }

    m_summary->setText(QStringLiteral(
        "Записей: %1 | сумма: %2 | среднее: %3 | минимум: %4 | максимум: %5")
        .arg(summary.count)
        .arg(QLocale::c().toString(summary.total, 'f', 2))
        .arg(QLocale::c().toString(summary.average, 'f', 2))
        .arg(QLocale::c().toString(summary.minimum, 'f', 2))
        .arg(QLocale::c().toString(summary.maximum, 'f', 2)));
    qInfo() << "Сводка показана по" << summary.count << "записям";

    // Учебная проверка контракта: раскомментируйте, чтобы увидеть срабатывание
    // отладочной проверки в отладочной сборке (в итоговой она исчезнет).
    // Statistics::summarize(amounts, nullptr, &problem);
}

void MainWindow::showLogPath()
{
    const QString path = Logger::filePath();
    if (path.isEmpty()) {
        qWarning() << "Журнал не установлен: путь пуст";
        QMessageBox::warning(this, QStringLiteral("Журнал"),
                             QStringLiteral("Журнал не открыт: файл недоступен для записи.\n"
                                            "Подробности выводились при запуске приложения."));
        return;
    }
    qInfo() << "Пользователь запросил путь журнала:" << path;
    QMessageBox::information(this, QStringLiteral("Журнал"),
                             QStringLiteral("Файл журнала:\n%1").arg(path));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    qInfo() << "Окно закрывается, записей в памяти:" << m_records.size();
    event->accept();
}
