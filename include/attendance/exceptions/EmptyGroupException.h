/// @file
/// @brief В группе нет студентов для создания занятия.
#pragma once

#include "attendance/exceptions/JournalException.h"

namespace attendance {

/// В группе нет студентов для создания занятия.
class EmptyGroupException : public JournalException {
public:
    using JournalException::JournalException;
};

} // namespace attendance
