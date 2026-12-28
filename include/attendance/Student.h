/// @file
/// @brief Карточка студента.
#pragma once

#include "attendance/Id.h"
#include <QString>

namespace attendance {

/// Студент выбранной учебной группы.
struct Student {
    Id id;          ///< Идентификатор студента.
    QString name;   ///< ФИО.
    QString number; ///< Номер зачётной книжки.
};

} // namespace attendance
