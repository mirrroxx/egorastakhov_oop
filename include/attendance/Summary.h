/// @file
/// @brief Показатели посещаемости за период.
#pragma once

#include "attendance/Student.h"
#include <optional>

namespace attendance {

/// Индивидуальная статистика за выбранный период.
struct Summary {
    Student student; ///< Студент.
    int present;     ///< Число посещений.
    int absent;      ///< Число обычных пропусков.
    int excused;     ///< Число уважительных пропусков.
    int unmarked;    ///< Число занятий без отметки.

    /// @return Доля присутствий в процентах или std::nullopt, если отметок нет.
    std::optional<double> attendancePercent() const;
};

} // namespace attendance
