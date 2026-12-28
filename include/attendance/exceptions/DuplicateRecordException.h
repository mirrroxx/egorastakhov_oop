/// @file
/// @brief Повтор имени группы, номера зачётки или времени занятия в группе.
#pragma once

#include "attendance/exceptions/JournalException.h"

namespace attendance {

/// Повтор имени группы, номера зачётки или времени занятия в группе.
class DuplicateRecordException : public JournalException {
public:
    using JournalException::JournalException;
};

} // namespace attendance
