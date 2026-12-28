/// @file
/// @brief Создание, открытие и обновление хранилища SQLite.
#include "JournalFixture.h"
#include "attendance/RepositoryFactory.h"

#include <QScopeGuard>
#include <QSqlQuery>
#include <QTemporaryDir>

namespace attendance {

TEST(RepositoryTest, FileKeepsHistoryAfterReopening) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    FileRepositoryFactory factory(directory.filePath("journal.sqlite"));
    const QDate day(2024, 2, 29);
    {
        auto storage = factory.create();
        Journal journal(*storage);
        const Id group = journal.addGroup("ИВТ-101");
        const Id anna = journal.addStudent(group, "Анна", "01");
        const Id first = journal.addLesson(group, "Математика '1'", day, QTime(9, 0));
        journal.setStatus(first, anna, Status::Present);
        journal.removeStudent(group, anna);
    }
    auto storage = factory.create();
    Journal journal(*storage);
    const auto groups = journal.groups();
    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups[0].name, "ИВТ-101");
    EXPECT_TRUE(journal.students(groups[0].id).empty());
    const auto lessons = journal.lessons(groups[0].id);
    ASSERT_EQ(lessons.size(), 1u);
    EXPECT_EQ(lessons[0].subject, "Математика '1'");
    const auto marks = journal.marks(lessons[0].id);
    ASSERT_EQ(marks.size(), 1u);
    EXPECT_EQ(marks[0].status, Status::Present);
}

TEST(RepositoryTest, MigratesStudentsWithoutActiveColumn) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const auto path = directory.filePath("legacy.sqlite");
    {
        // Объявляем до db и query, чтобы удалить подключение после их разрушения.
        const auto cleanup = qScopeGuard([] {
            QSqlDatabase::removeDatabase("legacy");
        });
        auto db = QSqlDatabase::addDatabase("QSQLITE", "legacy");
        db.setDatabaseName(path);
        ASSERT_TRUE(db.open());
        QSqlQuery query(db);
        ASSERT_TRUE(query.exec("CREATE TABLE groups (id INTEGER PRIMARY KEY, name TEXT UNIQUE NOT NULL)"));
        ASSERT_TRUE(query.exec(R"(
            CREATE TABLE students (
                id INTEGER PRIMARY KEY,
                group_id INTEGER NOT NULL REFERENCES groups(id),
                name TEXT NOT NULL,
                number TEXT NOT NULL UNIQUE
            ))"));
        ASSERT_TRUE(query.exec("INSERT INTO groups VALUES (1, 'ИВТ-101')"));
        ASSERT_TRUE(query.exec("INSERT INTO students VALUES (1, 1, 'Анна', '01')"));
    }
    ASSERT_FALSE(QSqlDatabase::contains("legacy"));
    SqliteRepository storage(path);
    Journal journal(storage);
    const auto students = journal.students(1);
    ASSERT_EQ(students.size(), 1u);
    EXPECT_EQ(students[0].number, "01");
    journal.removeStudent(1, 1);
    EXPECT_TRUE(journal.students(1).empty());
}

TEST(RepositoryTest, FailedOpenReleasesConnection) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const auto before = QSqlDatabase::connectionNames();
    EXPECT_THROW(FileRepositoryFactory(directory.filePath("missing/data.sqlite")).create(),
                 JournalException);
    EXPECT_EQ(QSqlDatabase::connectionNames(), before);
}

TEST(RepositoryTest, TwoOpenJournalsStayIndependent) {
    SqliteRepository first(":memory:");
    SqliteRepository second(":memory:");
    first.addGroup("ИВТ-101");
    EXPECT_TRUE(second.groups().empty());
    EXPECT_EQ(first.groups().size(), 1u);
}

TEST(RepositoryTest, DemoCreatesTwoDaysWithKnownTotals) {
    const QDate today(2026, 12, 10);
    auto storage = DemoRepositoryFactory(today).create();
    Journal journal(*storage);
    const auto groups = journal.groups();
    ASSERT_EQ(groups.size(), 1u);
    const auto rows = journal.report(groups[0].id, today.addDays(-1), today);
    ASSERT_EQ(rows.size(), 3u);
    EXPECT_EQ(rows[0].attendancePercent(), 100.0);
    EXPECT_EQ(rows[1].attendancePercent(), 50.0);
    EXPECT_EQ(rows[2].excused, 1);
    EXPECT_EQ(rows[2].unmarked, 1);
    EXPECT_EQ(rows[2].attendancePercent(), 0.0);
}

TEST(RepositoryTest, DemoRestartsWithFreshData) {
    DemoRepositoryFactory demo;
    auto first = demo.create();
    first->addGroup("Тестовая");
    auto second = demo.create();
    EXPECT_EQ(first->groups().size(), 2u);
    EXPECT_EQ(second->groups().size(), 1u);
}

} // namespace attendance
