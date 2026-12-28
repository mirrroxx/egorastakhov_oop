/// @file
/// @brief Создание и выбор учебных групп.
#include "JournalFixture.h"

namespace attendance {
using GroupTest = JournalFixture;

TEST_F(GroupTest, NewJournalIsEmpty) {
    EXPECT_TRUE(journal.groups().empty());
}

TEST_F(GroupTest, NormalizesNamesAndSortsByName) {
    const Id second = journal.addGroup("  ИВТ   102 ");
    const Id first = journal.addGroup("ИВТ 101");
    const auto groups = journal.groups();
    ASSERT_EQ(groups.size(), 2u);
    EXPECT_EQ(groups[0].id, first);
    EXPECT_EQ(groups[1].id, second);
    EXPECT_EQ(groups[1].name, "ИВТ 102");
}

TEST_F(GroupTest, RejectsBlankName) {
    EXPECT_THROW(journal.addGroup(" \t "), std::invalid_argument);
    EXPECT_TRUE(journal.groups().empty());
}

TEST_F(GroupTest, DuplicateDoesNotReplaceOriginal) {
    const Id id = journal.addGroup("ИВТ-101");
    EXPECT_THROW(journal.addGroup(" ИВТ-101 "), DuplicateRecordException);
    const auto groups = journal.groups();
    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups.front().id, id);
}

} // namespace attendance
