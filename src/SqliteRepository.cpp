#include "attendance/SqliteRepository.h"

#include "attendance/exceptions/DuplicateRecordException.h"
#include "attendance/exceptions/EmptyGroupException.h"
#include "attendance/exceptions/StudentNotFoundException.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

#include <initializer_list>
#include <type_traits>

namespace attendance {
namespace {

void execute(QSqlQuery& query, const QString& sql,
             std::initializer_list<QVariant> arguments = {}) {
    if (!query.prepare(sql)) {
        throw JournalException(query.lastError().text().toStdString());
    }
    for (const auto& value : arguments) {
        query.addBindValue(value);
    }
    if (!query.exec()) {
        throw JournalException(query.lastError().text().toStdString());
    }
}

/// Откатывает изменения, если создание занятия или схемы не завершилось.
class Transaction {
public:
    explicit Transaction(QSqlDatabase& database) : database_(database) {
        if (!database_.transaction()) {
            throw JournalException(database_.lastError().text().toStdString());
        }
    }

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    ~Transaction() {
        if (!committed_) {
            database_.rollback();
        }
    }

    void commit() {
        if (!database_.commit()) {
            throw JournalException(database_.lastError().text().toStdString());
        }
        committed_ = true;
    }

private:
    QSqlDatabase& database_;
    bool committed_ = false;
};

static_assert(!std::is_copy_constructible_v<Transaction>);
static_assert(!std::is_move_constructible_v<Transaction>);

Id insert(const QSqlDatabase& database, const QString& sql,
          std::initializer_list<QVariant> arguments, const char* duplicateMessage) {
    QSqlQuery query(database);
    try {
        execute(query, sql, arguments);
    } catch (const JournalException&) {
        // В зависимости от версии драйвера SQLite сообщает расширенный или общий код.
        const auto error = query.lastError();
        if (error.nativeErrorCode() == "2067" ||
            (error.nativeErrorCode() == "19" && error.databaseText().contains("UNIQUE constraint failed"))) {
            throw DuplicateRecordException(duplicateMessage);
        }
        throw;
    }
    return query.lastInsertId().toLongLong();
}

Student readStudent(const QSqlQuery& query) {
    return {query.value(0).toLongLong(), query.value(1).toString(), query.value(2).toString()};
}

} // namespace

SqliteRepository::SqliteRepository(const QString& path)
    : database_(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString())) {
    try {
        database_.setDatabaseName(path);
        if (!database_.open()) {
            throw JournalException(database_.lastError().text().toStdString());
        }

        QSqlQuery query(database_);
        execute(query, "PRAGMA foreign_keys = ON");
        Transaction transaction(database_);
        execute(query, R"(
            CREATE TABLE IF NOT EXISTS groups (
                id INTEGER PRIMARY KEY,
                name TEXT NOT NULL UNIQUE
            ))");
        execute(query, R"(
            CREATE TABLE IF NOT EXISTS students (
                id INTEGER PRIMARY KEY,
                group_id INTEGER NOT NULL REFERENCES groups(id),
                name TEXT NOT NULL,
                number TEXT NOT NULL UNIQUE,
                active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1))
            ))");

        // Добавляем признак активности в базы, созданные предыдущей версией.
        execute(query, "SELECT name FROM pragma_table_info('students') WHERE name = 'active'");
        const bool hasActiveColumn = query.next();
        query.finish();
        if (!hasActiveColumn) {
            execute(query, R"(
                ALTER TABLE students ADD COLUMN active INTEGER NOT NULL DEFAULT 1
                CHECK (active IN (0, 1)))");
        }
        execute(query, R"(
            CREATE TABLE IF NOT EXISTS lessons (
                id INTEGER PRIMARY KEY,
                group_id INTEGER NOT NULL REFERENCES groups(id),
                subject TEXT NOT NULL,
                day TEXT NOT NULL,
                start_time TEXT NOT NULL,
                UNIQUE (group_id, day, start_time)
            ))");
        execute(query, R"(
            CREATE TABLE IF NOT EXISTS marks (
                lesson_id INTEGER NOT NULL REFERENCES lessons(id),
                student_id INTEGER NOT NULL REFERENCES students(id),
                status INTEGER NOT NULL DEFAULT 0 CHECK (status BETWEEN 0 AND 3),
                PRIMARY KEY (lesson_id, student_id)
            ))");
        transaction.commit();
    } catch (...) {
        close();
        throw;
    }
}

SqliteRepository::~SqliteRepository() { close(); }

void SqliteRepository::close() {
    const QString connection = database_.connectionName();
    database_.close();
    database_ = QSqlDatabase();
    QSqlDatabase::removeDatabase(connection);
}

Id SqliteRepository::addGroup(const QString& name) {
    return insert(database_, "INSERT INTO groups(name) VALUES (?)", {name},
                  "Группа с таким названием уже существует.");
}

Id SqliteRepository::addStudent(Id group, const QString& name, const QString& number) {
    return insert(database_, "INSERT INTO students(group_id, name, number) VALUES (?, ?, ?)",
                  {group, name, number}, "Этот номер зачётной книжки уже используется.");
}

void SqliteRepository::removeStudent(Id group, Id student) {
    QSqlQuery query(database_);
    execute(query, "UPDATE students SET active = 0 WHERE id = ? AND group_id = ? AND active = 1",
            {student, group});
    if (query.numRowsAffected() == 0) {
        throw StudentNotFoundException("Студента нет в списке этой группы.");
    }
}

Id SqliteRepository::addLesson(Id group, const QString& subject, QDate date, QTime time) {
    Transaction transaction(database_);
    const Id lesson = insert(database_,
        "INSERT INTO lessons(group_id, subject, day, start_time) VALUES (?, ?, ?, ?)",
        {group, subject, date.toString(Qt::ISODate), time.toString("HH:mm")},
        "У группы уже есть занятие на эту дату и время.");

    QSqlQuery query(database_);
    execute(query, R"(
        INSERT INTO marks(lesson_id, student_id)
        SELECT ?, id FROM students WHERE group_id = ? AND active = 1)", {lesson, group});
    if (query.numRowsAffected() == 0) {
        throw EmptyGroupException("Перед созданием занятия добавьте в группу хотя бы одного студента.");
    }
    transaction.commit();
    return lesson;
}

void SqliteRepository::setStatus(Id lesson, Id student, Status status) {
    QSqlQuery query(database_);
    execute(query, "UPDATE marks SET status = ? WHERE lesson_id = ? AND student_id = ?",
            {static_cast<int>(status), lesson, student});
    if (query.numRowsAffected() == 0) {
        throw StudentNotFoundException("Студента нет в журнале этого занятия.");
    }
}

std::vector<Group> SqliteRepository::groups() const {
    QSqlQuery query(database_);
    execute(query, "SELECT id, name FROM groups ORDER BY name");
    std::vector<Group> result;
    while (query.next()) {
        result.push_back({query.value(0).toLongLong(), query.value(1).toString()});
    }
    return result;
}

std::vector<Student> SqliteRepository::students(Id group) const {
    QSqlQuery query(database_);
    execute(query, "SELECT id, name, number FROM students WHERE group_id = ? AND active = 1", {group});
    std::vector<Student> result;
    while (query.next()) {
        result.push_back(readStudent(query));
    }
    return result;
}

std::vector<Lesson> SqliteRepository::lessons(Id group) const {
    QSqlQuery query(database_);
    execute(query, R"(
        SELECT id, subject, day, start_time FROM lessons WHERE group_id = ?
        ORDER BY day DESC, start_time DESC)", {group});
    std::vector<Lesson> result;
    while (query.next()) {
        result.push_back({query.value(0).toLongLong(), query.value(1).toString(),
                          QDate::fromString(query.value(2).toString(), Qt::ISODate),
                          QTime::fromString(query.value(3).toString(), "HH:mm")});
    }
    return result;
}

std::vector<Mark> SqliteRepository::marks(Id lesson) const {
    QSqlQuery query(database_);
    execute(query, R"(
        SELECT s.id, s.name, s.number, m.status FROM marks m
        JOIN students s ON s.id = m.student_id
        WHERE m.lesson_id = ? ORDER BY s.name, s.number)", {lesson});
    std::vector<Mark> result;
    while (query.next()) {
        result.push_back({readStudent(query), static_cast<Status>(query.value(3).toInt())});
    }
    return result;
}

std::vector<Summary> SqliteRepository::report(Id group, QDate from, QDate to) const {
    QSqlQuery query(database_);
    execute(query, R"(
        SELECT s.id, s.name, s.number,
               SUM(m.status = 1), SUM(m.status = 2), SUM(m.status = 3), SUM(m.status = 0)
        FROM students s
        LEFT JOIN lessons l ON l.group_id = s.group_id AND l.day BETWEEN ? AND ?
        LEFT JOIN marks m ON m.lesson_id = l.id AND m.student_id = s.id
        WHERE s.group_id = ?
        GROUP BY s.id HAVING s.active = 1 OR COUNT(m.student_id) > 0
        ORDER BY s.name, s.number)",
        {from.toString(Qt::ISODate), to.toString(Qt::ISODate), group});
    std::vector<Summary> result;
    while (query.next()) {
        result.push_back({readStudent(query), query.value(3).toInt(), query.value(4).toInt(),
                          query.value(5).toInt(), query.value(6).toInt()});
    }
    return result;
}

} // namespace attendance
