#pragma once

/// @file
/// @brief Реализация хранилища на SQLite.

#include "attendance/Repository.h"
#include <QSqlDatabase>

namespace attendance {

/// Хранилище SQLite. Владеет отдельным подключением Qt SQL.
class SqliteRepository final : public Repository {
public:
    /// @brief Открывает базу и при необходимости создаёт таблицы.
    /// @param path Путь к файлу SQLite или @c :memory: для временной базы.
    /// @throws std::runtime_error При ошибке подключения или создания таблиц.
    explicit SqliteRepository(const QString& path);
    ~SqliteRepository() override; ///< Закрывает и удаляет подключение Qt SQL.

    SqliteRepository(const SqliteRepository&) = delete; ///< Подключение имеет одного владельца.
    SqliteRepository& operator=(const SqliteRepository&) = delete; ///< Подключение имеет одного владельца.

    Id addGroup(const QString& name) override;
    Id addStudent(Id group, const QString& name, const QString& number) override;
    void removeStudent(Id group, Id student) override;
    Id addLesson(Id group, const QString& subject, QDate date, QTime time) override;
    void setStatus(Id lesson, Id student, Status status) override;
    std::vector<Group> groups() const override;
    std::vector<Student> students(Id group) const override;
    std::vector<Lesson> lessons(Id group) const override;
    std::vector<Mark> marks(Id lesson) const override;
    std::vector<Summary> report(Id group, QDate from, QDate to) const override;

private:
    QSqlDatabase database_;
    void close();
};

} // namespace attendance
