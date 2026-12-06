#include "database.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QVariant>

Database::Database(const QString &connectionName)
    : m_name(connectionName)
{
}

Database::~Database()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_name, false);
        if (db.isOpen())
            db.close();
    }   // локальная копия уничтожена, ссылка на соединение освобождена
    QSqlDatabase::removeDatabase(m_name);
    qDebug() << "[DB] соединение закрыто и удалено:" << m_name;
}

void Database::setError(QString *error, const QString &text)
{
    if (error)
        *error = text;
}

QString Database::defaultPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath(QStringLiteral("phonebook.db"));
}

QString Database::fallbackPath()
{
    // AppLocalDataLocation на Windows указывает в %LOCALAPPDATA% и не участвует
    // в перемещаемом профиле, поэтому годится как запасное место.
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return QDir(dir).filePath(QStringLiteral("phonebook.db"));
}

QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database(m_name);
}

bool Database::open(QString *error)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        setError(error, QStringLiteral("Драйвер QSQLITE недоступен. Доступные: %1")
                        .arg(QSqlDatabase::drivers().join(", ")));
        return false;
    }

    // Основное место - каталог данных пользователя, запасное - локальный каталог.
    // Если профиль перемещаемый или каталог защищён политикой, второе сработает.
    const QStringList candidates = { defaultPath(), fallbackPath() };
    QStringList attempts;

    for (const QString &candidate : candidates) {
        QString reason;
        if (openAt(candidate, &reason)) {
            m_path = candidate;
            qDebug() << "[DB] база открыта:" << m_path;
            return true;
        }
        attempts << QStringLiteral("%1 — %2").arg(candidate, reason);
    }

    setError(error, QStringLiteral("Не удалось открыть базу.\n%1").arg(attempts.join(QLatin1Char('\n'))));
    return false;
}

bool Database::openAt(const QString &path, QString *reason)
{
    const QString dir = QFileInfo(path).absolutePath();

    if (!QDir().mkpath(dir)) {
        *reason = QStringLiteral("каталог не создан (нет прав или места)");
        return false;
    }

    QSqlDatabase db = QSqlDatabase::contains(m_name)
        ? QSqlDatabase::database(m_name)
        : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_name);
    db.setDatabaseName(path);

    if (db.open())
        return true;

    const QSqlError sqlError = db.lastError();
    const QFileInfo dirInfo(dir);
    const QStorageInfo storage(dir);

    *reason = QStringLiteral(
                  "ошибка: %1; тип: %2; код: %3; каталог для записи: %4; свободно: %5")
                  .arg(sqlError.text().trimmed())
                  .arg(int(sqlError.type()))
                  .arg(sqlError.nativeErrorCode())
                  .arg(dirInfo.isWritable() ? QStringLiteral("доступен")
                                            : QStringLiteral("запрещён"))
                  .arg(storage.isValid()
                           ? QLocale().formattedDataSize(storage.bytesAvailable())
                           : QStringLiteral("неизвестно"));
    return false;
}

bool Database::ensureSchema(QString *error)
{
    QSqlQuery query(connection());

    const QString createTable = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS contacts ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "phone TEXT NOT NULL UNIQUE,"
        "email TEXT,"
        "grp TEXT NOT NULL DEFAULT 'Общие')");

    if (!query.exec(createTable)) {
        setError(error, QStringLiteral("Не удалось создать таблицу: %1")
                        .arg(query.lastError().text()));
        return false;
    }

    const QString createIndex = QStringLiteral(
        "CREATE INDEX IF NOT EXISTS idx_contacts_name ON contacts(name)");
    if (!query.exec(createIndex)) {
        setError(error, QStringLiteral("Не удалось создать индекс: %1")
                        .arg(query.lastError().text()));
        return false;
    }
    return true;
}

int Database::contactCount() const
{
    QSqlQuery query(connection());
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM contacts")) && query.next())
        return query.value(0).toInt();
    return -1;
}

QStringList Database::groups() const
{
    QStringList result;
    QSqlQuery query(connection());
    if (query.exec(QStringLiteral("SELECT DISTINCT grp FROM contacts ORDER BY grp"))) {
        while (query.next())
            result << query.value(0).toString();
    }
    return result;
}

QString Database::firstPhone() const
{
    QSqlQuery query(connection());
    if (query.exec(QStringLiteral("SELECT phone FROM contacts ORDER BY id LIMIT 1"))
        && query.next())
        return query.value(0).toString();
    return QString();
}

bool Database::bulkInsert(const QList<Contact> &contacts, QString *error)
{
    QSqlDatabase db = connection();
    if (!db.isOpen()) {
        setError(error, QStringLiteral("База не открыта"));
        return false;
    }
    if (!db.transaction()) {
        setError(error, QStringLiteral("Не удалось начать транзакцию: %1")
                        .arg(db.lastError().text()));
        return false;
    }

    QSqlQuery query(db);
    if (!query.prepare(QStringLiteral(
            "INSERT INTO contacts (name, phone, email, grp) VALUES (?, ?, ?, ?)"))) {
        const QString message = query.lastError().text();
        db.rollback();
        setError(error, message);
        return false;
    }

    for (const Contact &contact : contacts) {
        query.bindValue(0, contact.name);
        query.bindValue(1, contact.phone);
        query.bindValue(2, contact.email);
        query.bindValue(3, contact.group);
        if (!query.exec()) {
            const QString message = query.lastError().text();
            db.rollback();          // откатываем весь пакет, а не только последнюю строку
            setError(error, QStringLiteral("Откат пакета: %1").arg(message));
            return false;
        }
    }

    if (!db.commit()) {
        const QString message = db.lastError().text();
        db.rollback();
        setError(error, QStringLiteral("Не удалось зафиксировать транзакцию: %1").arg(message));
        return false;
    }
    return true;
}

bool Database::seedIfEmpty(QString *error)
{
    if (contactCount() != 0)
        return true;                // база уже содержит данные, ничего не делаем

    const QList<Contact> demo = {
        { QStringLiteral("Иванов Иван"),   QStringLiteral("+79001112233"),
          QStringLiteral("ivanov@example.com"),  QStringLiteral("Работа") },
        { QStringLiteral("Петрова Анна"),  QStringLiteral("+79002223344"),
          QStringLiteral("petrova@example.com"), QStringLiteral("Работа") },
        { QStringLiteral("Сидоров Пётр"),  QStringLiteral("+79003334455"),
          QStringLiteral("sidorov@example.com"), QStringLiteral("Семья") },
        { QStringLiteral("Кузнецова Ольга"), QStringLiteral("+79004445566"),
          QStringLiteral("kuznetsova@example.com"), QStringLiteral("Друзья") },
        { QStringLiteral("Смирнов Алексей"), QStringLiteral("+79005556677"),
          QStringLiteral("smirnov@example.com"), QStringLiteral("Друзья") }
    };
    return bulkInsert(demo, error);
}
