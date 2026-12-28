/// @file
/// @brief Студент отсутствует в текущей группе или в списке занятия.
#pragma once

#include "attendance/exceptions/JournalException.h"

namespace attendance {

/// Студент отсутствует в текущей группе или в списке занятия.
class StudentNotFoundException : public JournalException {
public:
    using JournalException::JournalException;
};

} // namespace attendance
