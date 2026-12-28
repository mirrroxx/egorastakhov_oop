/// @file
/// @brief Допустимые значения поля marks.status.
#pragma once

namespace attendance {

/// Состояние отметки в журнале занятия.
enum class Status {
    Unmarked = 0, ///< Преподаватель ещё не поставил отметку.
    Present,      ///< Студент присутствовал.
    Absent,       ///< Студент отсутствовал.
    Excused       ///< Студент отсутствовал по уважительной причине.
};

} // namespace attendance
