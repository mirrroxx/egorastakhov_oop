/// @file
/// @brief Границы периода и правила расчёта посещаемости.
#include "JournalFixture.h"

namespace attendance {
using ReportTest = RosterFixture;

TEST_F(ReportTest, RejectsInvalidPeriod) {
    EXPECT_THROW(journal.report(group, day.addDays(1), day), std::invalid_argument);
    EXPECT_THROW(journal.report(group, QDate(), day), std::invalid_argument);
    EXPECT_THROW(journal.report(group, day, QDate()), std::invalid_argument);
}

TEST_F(ReportTest, IncludesBothBoundaryDatesOnly) {
    journal.setStatus(lesson(-1), anna, Status::Excused);
    journal.setStatus(lesson(), anna, Status::Present);
    journal.setStatus(lesson(1), anna, Status::Absent);
    journal.setStatus(lesson(2), anna, Status::Excused);
    const auto rows = journal.report(group, day, day.addDays(1));
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].present, 1);
    EXPECT_EQ(rows[0].absent, 1);
    EXPECT_EQ(rows[0].excused, 0);
    EXPECT_EQ(rows[0].attendancePercent(), 50.0);
}

TEST_F(ReportTest, NoLessonsKeepsActiveStudentsWithoutPercentage) {
    const auto rows = journal.report(group, day, day);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].student.id, anna);
    EXPECT_EQ(rows[0].unmarked, 0);
    EXPECT_FALSE(rows[0].attendancePercent().has_value());
}

TEST_F(ReportTest, LateEnrollmentIsNotAnUnmarkedLesson) {
    lesson();
    const Id ivan = journal.addStudent(group, "Иван", "02");
    const auto rows = journal.report(group, day, day);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_EQ(rows[0].unmarked, 1);
    EXPECT_FALSE(rows[0].attendancePercent().has_value());
    EXPECT_EQ(rows[1].student.id, ivan);
    EXPECT_EQ(rows[1].unmarked, 0);
}

TEST_F(ReportTest, CountsExcusedButExcludesUnmarkedFromDenominator) {
    journal.setStatus(lesson(), anna, Status::Present);
    journal.setStatus(lesson(1), anna, Status::Absent);
    journal.setStatus(lesson(2), anna, Status::Excused);
    lesson(3);
    const auto rows = journal.report(group, day, day.addDays(3));
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].unmarked, 1);
    const auto percent = rows[0].attendancePercent();
    ASSERT_TRUE(percent.has_value());
    EXPECT_NEAR(*percent, 100.0 / 3.0, 1e-10);
}

TEST_F(ReportTest, ZeroAndFullAttendanceAreDistinct) {
    const Id ivan = journal.addStudent(group, "Иван", "02");
    const Id first = lesson();
    journal.setStatus(first, anna, Status::Absent);
    journal.setStatus(first, ivan, Status::Present);
    const auto rows = journal.report(group, day, day);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_EQ(rows[0].attendancePercent(), 0.0);
    EXPECT_EQ(rows[1].attendancePercent(), 100.0);
}

TEST_F(ReportTest, RemovedStudentAppearsOnlyForHistoricalLessons) {
    journal.setStatus(lesson(), anna, Status::Excused);
    journal.removeStudent(group, anna);
    const auto past = journal.report(group, day, day);
    ASSERT_EQ(past.size(), 1u);
    EXPECT_EQ(past[0].student.id, anna);
    EXPECT_EQ(past[0].excused, 1);
    EXPECT_TRUE(journal.report(group, day.addDays(1), day.addDays(2)).empty());
}

TEST_F(ReportTest, OtherGroupCannotAffectTotals) {
    const Id other = journal.addGroup("ИВТ-102");
    const Id student = journal.addStudent(other, "Анна Белова", "02");
    journal.setStatus(journal.addLesson(other, "ООП", day, morning), student, Status::Present);
    lesson();
    const auto rows = journal.report(group, day, day);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].student.id, anna);
    EXPECT_EQ(rows[0].unmarked, 1);
    EXPECT_EQ(rows[0].present, 0);
}

} // namespace attendance
