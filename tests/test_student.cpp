/// @file
/// @brief Состав группы и сохранение истории студента.
#include "JournalFixture.h"

namespace attendance {
using StudentTest = RosterFixture;

TEST_F(StudentTest, SortsByNameThenByNumber) {
    journal.addStudent(group, "Яна Титова", "03");
    journal.addStudent(group, " Анна   Белова ", " 00 ");
    const auto students = journal.students(group);
    ASSERT_EQ(students.size(), 3u);
    EXPECT_EQ(students[0].number, "00");
    EXPECT_EQ(students[0].name, "Анна Белова");
    EXPECT_EQ(students[1].id, anna);
    EXPECT_EQ(students[2].number, "03");
}

TEST_F(StudentTest, RequiresNameAndNumber) {
    EXPECT_THROW(journal.addStudent(group, " ", "02"), std::invalid_argument);
    EXPECT_THROW(journal.addStudent(group, "Иван", ""), std::invalid_argument);
    EXPECT_EQ(journal.students(group).size(), 1u);
}

TEST_F(StudentTest, RejectsUnknownGroup) {
    EXPECT_THROW(journal.addStudent(999, "Иван", "02"), JournalException);
    EXPECT_TRUE(journal.students(999).empty());
}

TEST_F(StudentTest, NumberIsUniqueAcrossGroupsEvenAfterRemoval) {
    const Id other = journal.addGroup("ИВТ-102");
    EXPECT_THROW(journal.addStudent(other, "Иван", "01"), DuplicateRecordException);
    journal.removeStudent(group, anna);
    EXPECT_THROW(journal.addStudent(other, "Иван", "01"), DuplicateRecordException);
}

TEST_F(StudentTest, CannotRemoveStudentFromWrongGroup) {
    const Id other = journal.addGroup("ИВТ-102");
    EXPECT_THROW(journal.removeStudent(other, anna), StudentNotFoundException);
    EXPECT_EQ(journal.students(group).size(), 1u);
}

TEST_F(StudentTest, CannotRemoveTwice) {
    journal.removeStudent(group, anna);
    EXPECT_TRUE(journal.students(group).empty());
    EXPECT_THROW(journal.removeStudent(group, anna), StudentNotFoundException);
    EXPECT_THROW(lesson(), EmptyGroupException);
}

TEST_F(StudentTest, RemovalOnlyChangesFutureRosters) {
    const Id first = lesson();
    journal.removeStudent(group, anna);
    const Id ivan = journal.addStudent(group, "Иван", "02");
    const auto before = journal.marks(first);
    const auto after = journal.marks(lesson(1));
    ASSERT_EQ(before.size(), 1u);
    ASSERT_EQ(after.size(), 1u);
    EXPECT_EQ(before.front().student.id, anna);
    EXPECT_EQ(after.front().student.id, ivan);
}

} // namespace attendance
