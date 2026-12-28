#pragma once

#include "attendance/Journal.h"
#include "attendance/SqliteRepository.h"
#include "attendance/exceptions/DuplicateRecordException.h"
#include "attendance/exceptions/EmptyGroupException.h"
#include "attendance/exceptions/StudentNotFoundException.h"
#include <gtest/gtest.h>

namespace attendance {

/// GoogleTest создаёт новый объект и отдельную базу для каждого теста.
class JournalFixture : public testing::Test {
protected:
    SqliteRepository storage{":memory:"};
    Journal journal{storage};
    const QDate day{2024, 2, 29};
    const QTime morning{9, 0};
};

/// Базовый сценарий для операций, которым нужен непустой список группы.
class RosterFixture : public JournalFixture {
protected:
    const Id group = journal.addGroup("ИВТ-101");
    const Id anna = journal.addStudent(group, "Анна Белова", "01");

    Id lesson(int offset = 0) {
        return journal.addLesson(group, "ООП", day.addDays(offset), morning);
    }
};

} // namespace attendance
