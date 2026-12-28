#include "Journal.h"
#include "SqliteRepository.h"

#include <QCoreApplication>
#include <QSqlQuery>
#include <QTemporaryDir>

#include <iostream>
#include <stdexcept>

using namespace attendance;

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template<class Error, class Action>
void rejects(Action action) {
    try {
        action();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error("Expected operation to fail");
}

void checkJournal(const QString& path) {
    const QDate day(2024, 2, 29);
    const QTime morning(9, 0);
    {
        SqliteRepository repository(path);
        Journal journal(repository);
        rejects<std::invalid_argument>([&] { journal.addGroup("  "); });
        const Id group = journal.addGroup(" ИВТ-101 ");
        const Id other = journal.addGroup("ИВТ-102");
        rejects<std::runtime_error>([&] { journal.addGroup("ИВТ-101"); });
        rejects<std::runtime_error>([&] { journal.addLesson(group, "Математика", day, morning); });
        require(journal.lessons(group).empty(), "Empty roster must roll back lesson");
        rejects<std::runtime_error>([&] { journal.addStudent(999, "Анна Белова", "01"); });

        const Id anna = journal.addStudent(group, "Анна Белова", "01");
        const Id ivan = journal.addStudent(group, "Иван Зорин", "02");
        rejects<std::runtime_error>([&] { journal.addStudent(other, "Другой студент", "01"); });
        const Id outsider = journal.addStudent(other, "Олег Смирнов", "03");

        rejects<std::invalid_argument>([&] {
            journal.addLesson(group, "Математика", QDate(2025, 2, 29), morning);
        });
        const Id first = journal.addLesson(group, "Математика '1'", day, morning);
        rejects<std::runtime_error>([&] { journal.addLesson(group, "Физика", day, morning); });
        journal.addLesson(other, "Физика", day, morning);
        const Id lateStudent = journal.addStudent(group, "Яна Титова", "04");
        const Id second = journal.addLesson(group, "ООП", day.addDays(1), morning);
        require(journal.lessons(group).front().id == second, "Newest lesson should be first");
        require(journal.marks(first).size() == 2, "Old lesson must keep its original roster");
        require(journal.marks(second).size() == 3, "New lesson must include the new student");

        rejects<std::runtime_error>([&] { journal.setStatus(first, outsider, Status::Present); });
        rejects<std::invalid_argument>([&] { journal.setStatus(first, anna, static_cast<Status>(4)); });
        journal.setStatus(first, anna, Status::Present);
        journal.setStatus(first, anna, Status::Present);
        journal.setStatus(first, ivan, Status::Absent);
        journal.setStatus(first, ivan, Status::Excused);
        journal.setStatus(second, lateStudent, Status::Absent);
        journal.setStatus(second, lateStudent, Status::Unmarked);

        rejects<std::invalid_argument>([&] { journal.report(group, day.addDays(1), day); });
        const auto report = journal.report(group, day, day);
        require(report.size() == 3, "Report must include the current roster of the selected group");
        require(report[0].student.id == anna && report[0].present == 1 && report[0].unmarked == 0,
                "Present mark missing from inclusive report");
        require(report[1].student.id == ivan && report[1].excused == 1 && report[1].absent == 0,
                "Corrected mark must replace the previous value");
        require(report[2].student.id == lateStudent && report[2].unmarked == 0,
                "A student outside an old roster must not count as unmarked");

        const auto extended = journal.report(group, day, day.addDays(1));
        require(extended[2].unmarked == 1 && extended[2].absent == 0, "Reset mark must count as unmarked");

        rejects<std::runtime_error>([&] { journal.removeStudent(other, ivan); });
        journal.removeStudent(group, ivan);
        rejects<std::runtime_error>([&] { journal.removeStudent(group, ivan); });
        rejects<std::runtime_error>([&] { journal.addStudent(other, "Другой студент", "02"); });
        require(journal.students(group).size() == 2, "Removed student must leave current roster");
        require(journal.marks(first).size() == 2, "Removed student must stay in old journal");
        const auto historicalReport = journal.report(group, day, day);
        require(historicalReport.size() == 3 && historicalReport[1].student.id == ivan
                    && historicalReport[1].excused == 1,
                "Removed student must stay in the historical report");
        const QDate future = day.addDays(2);
        const Id third = journal.addLesson(group, "Информатика", future, morning);
        const auto futureMarks = journal.marks(third);
        require(futureMarks.size() == 2 && futureMarks[0].student.id == anna
                    && futureMarks[1].student.id == lateStudent,
                "Removed student must be excluded from lessons created later");
        require(journal.report(group, future, future).size() == 2,
                "Removed student must be excluded from a period without their lessons");
        journal.removeStudent(other, outsider);
        rejects<std::runtime_error>([&] { journal.addLesson(other, "ООП", future, morning); });
    }
    {
        SqliteRepository repository(path);
        Journal journal(repository);
        const auto group = journal.groups().front();
        const auto lessons = journal.lessons(group.id);
        require(group.name == "ИВТ-101" && lessons.size() == 3, "Groups and lessons must persist");
        require(journal.students(group.id).size() == 2, "Removal must survive reopening");
        require(lessons.back().subject == "Математика '1'", "Subject must survive reopening");
        require(journal.marks(lessons.back().id).front().status == Status::Present,
                "Attendance must survive reopening");
    }
}

void checkLegacyRoster(const QString& path) {
    {
        auto database = QSqlDatabase::addDatabase("QSQLITE", "legacy");
        database.setDatabaseName(path);
        require(database.open(), "Could not open legacy database fixture");
        QSqlQuery query(database);
        require(query.exec("CREATE TABLE groups (id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE)"),
                "Could not create legacy groups table");
        require(query.exec(R"(
            CREATE TABLE students (
                id INTEGER PRIMARY KEY,
                group_id INTEGER NOT NULL REFERENCES groups(id),
                name TEXT NOT NULL,
                number TEXT NOT NULL UNIQUE
            ))"), "Could not create legacy students table");
        require(query.exec("INSERT INTO groups VALUES (1, 'ИВТ-101')"), "Legacy group missing");
        require(query.exec("INSERT INTO students VALUES (1, 1, 'Анна Белова', '01')"),
                "Legacy student missing");
    }
    QSqlDatabase::removeDatabase("legacy");

    SqliteRepository repository(path);
    Journal journal(repository);
    require(journal.students(1).size() == 1, "Migration must keep old students active");
    journal.removeStudent(1, 1);
    require(journal.students(1).empty(), "Removal must work in migrated database");
}

} // namespace

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    try {
        QTemporaryDir directory;
        require(directory.isValid(), "Could not create temporary directory");
        checkJournal(directory.filePath("journal.sqlite"));
        checkLegacyRoster(directory.filePath("legacy.sqlite"));
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
