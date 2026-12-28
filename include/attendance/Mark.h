/// @file
/// @brief Отметка в списке занятия.
#pragma once

#include "attendance/Status.h"
#include "attendance/Student.h"

namespace attendance {

/// Строка журнала конкретного занятия.
struct Mark {
    Student student; ///< Студент, включённый в журнал при создании занятия.
    Status status;   ///< Текущая отметка.
};

} // namespace attendance
