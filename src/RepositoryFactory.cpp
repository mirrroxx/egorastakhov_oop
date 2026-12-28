#include "attendance/DemoRepositoryFactory.h"
#include "attendance/FileRepositoryFactory.h"
#include "attendance/Journal.h"
#include "attendance/SqliteRepository.h"

namespace attendance {

FileRepositoryFactory::FileRepositoryFactory(const QString& path) : path_(path) {}

std::unique_ptr<Repository> FileRepositoryFactory::create() const {
    return std::make_unique<SqliteRepository>(path_);
}

DemoRepositoryFactory::DemoRepositoryFactory(QDate today) : today_(today) {}

std::unique_ptr<Repository> DemoRepositoryFactory::create() const {
    auto storage = std::make_unique<SqliteRepository>(":memory:");
    Journal journal(*storage);
    const auto group = journal.addGroup("ИВТ-101");
    const auto anna = journal.addStudent(group, "Анна Белова", "10101");
    const auto ivan = journal.addStudent(group, "Иван Зорин", "10102");
    const auto maria = journal.addStudent(group, "Мария Соколова", "10103");

    const auto lesson = journal.addLesson(group, "Объектно-ориентированное программирование",
                                        today_.addDays(-1), QTime(9, 0));
    journal.setStatus(lesson, anna, Status::Present);
    journal.setStatus(lesson, ivan, Status::Absent);
    journal.setStatus(lesson, maria, Status::Excused);

    const auto next = journal.addLesson(group, "Дискретная математика", today_, QTime(10, 40));
    journal.setStatus(next, anna, Status::Present);
    journal.setStatus(next, ivan, Status::Present);
    return storage;
}

} // namespace attendance
