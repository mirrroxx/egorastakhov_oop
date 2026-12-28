/// @file
/// @brief Расписание, ограничения времени и фиксация списка группы.
#include "JournalFixture.h"

namespace attendance {
using LessonTest = RosterFixture;

TEST_F(LessonTest, RejectsMissingSubject) {
    EXPECT_THROW(journal.addLesson(group, " ", day, morning), std::invalid_argument);
}

TEST_F(LessonTest, ChecksDateAndMinutePrecision) {
    for (QDate invalid : {QDate(2025, 2, 29), QDate(-1, 1, 1), QDate(10000, 1, 1)}) {
        EXPECT_THROW(journal.addLesson(group, "ООП", invalid, morning), std::invalid_argument);
    }
    for (QTime invalid : {QTime(), QTime(9, 0, 1), QTime(9, 0, 0, 1)}) {
        EXPECT_THROW(journal.addLesson(group, "ООП", day, invalid), std::invalid_argument);
    }
    EXPECT_TRUE(journal.lessons(group).empty());
}

TEST_F(LessonTest, EmptyGroupRollsBackAndReleasesTimeSlot) {
    const Id empty = journal.addGroup("ИВТ-102");
    EXPECT_THROW(journal.addLesson(empty, "ООП", day, morning), EmptyGroupException);
    EXPECT_TRUE(journal.lessons(empty).empty());
    journal.addStudent(empty, "Иван", "02");
    EXPECT_NO_THROW(journal.addLesson(empty, "ООП", day, morning));
}

TEST_F(LessonTest, SameGroupCannotStartTwoLessonsTogether) {
    lesson();
    EXPECT_THROW(journal.addLesson(group, "Физика", day, morning), DuplicateRecordException);
    EXPECT_EQ(journal.lessons(group).size(), 1u);
}

TEST_F(LessonTest, DifferentGroupsCanShareStartTime) {
    const Id other = journal.addGroup("ИВТ-102");
    const Id ivan = journal.addStudent(other, "Иван", "02");
    lesson();
    const auto marks = journal.marks(journal.addLesson(other, "Физика", day, morning));
    ASSERT_EQ(marks.size(), 1u);
    EXPECT_EQ(marks.front().student.id, ivan);
}

TEST_F(LessonTest, OrdersByDescendingDateAndTime) {
    const Id tomorrow = lesson(1);
    const Id first = lesson();
    const Id later = journal.addLesson(group, "Физика", day, QTime(10, 40));
    const auto lessons = journal.lessons(group);
    ASSERT_EQ(lessons.size(), 3u);
    EXPECT_EQ(lessons[0].id, tomorrow);
    EXPECT_EQ(lessons[1].id, later);
    EXPECT_EQ(lessons[2].id, first);
    EXPECT_EQ(lessons[2].date, day);
    EXPECT_EQ(lessons[2].time, morning);
}

TEST_F(LessonTest, EnrollmentDoesNotRewritePastLessons) {
    const Id first = lesson();
    journal.addStudent(group, "Иван", "02");
    EXPECT_EQ(journal.marks(first).size(), 1u);
    EXPECT_EQ(journal.marks(lesson(1)).size(), 2u);
}

} // namespace attendance
