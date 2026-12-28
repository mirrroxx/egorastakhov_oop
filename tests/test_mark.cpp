/// @file
/// @brief Изменение, исправление и сброс отметок.
#include "JournalFixture.h"

namespace attendance {

class MarkTest : public RosterFixture {
protected:
    const Id first = lesson();
};

TEST_F(MarkTest, StartsUnmarked) {
    const auto marks = journal.marks(first);
    ASSERT_EQ(marks.size(), 1u);
    EXPECT_EQ(marks.front().student.id, anna);
    EXPECT_EQ(marks.front().status, Status::Unmarked);
}

TEST_F(MarkTest, RepeatSaveDoesNotDuplicateRow) {
    journal.setStatus(first, anna, Status::Present);
    journal.setStatus(first, anna, Status::Present);
    const auto marks = journal.marks(first);
    ASSERT_EQ(marks.size(), 1u);
    EXPECT_EQ(marks.front().status, Status::Present);
}

TEST_F(MarkTest, CorrectionReplacesAbsence) {
    journal.setStatus(first, anna, Status::Absent);
    journal.setStatus(first, anna, Status::Excused);
    const auto rows = journal.report(group, day, day);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows.front().absent, 0);
    EXPECT_EQ(rows.front().excused, 1);
}

TEST_F(MarkTest, ResetRestoresUnmarkedCount) {
    journal.setStatus(first, anna, Status::Absent);
    journal.setStatus(first, anna, Status::Unmarked);
    const auto rows = journal.report(group, day, day);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows.front().unmarked, 1);
    EXPECT_EQ(rows.front().absent, 0);
}

TEST_F(MarkTest, RejectsUnknownStatus) {
    EXPECT_THROW(journal.setStatus(first, anna, static_cast<Status>(4)), std::invalid_argument);
    EXPECT_THROW(journal.setStatus(first, anna, static_cast<Status>(-1)), std::invalid_argument);
}

TEST_F(MarkTest, RejectsStudentOutsideLessonRoster) {
    const Id other = journal.addGroup("ИВТ-102");
    const Id outsider = journal.addStudent(other, "Иван", "02");
    EXPECT_THROW(journal.setStatus(first, outsider, Status::Present), StudentNotFoundException);
    EXPECT_THROW(journal.setStatus(999, anna, Status::Present), StudentNotFoundException);
}

} // namespace attendance
