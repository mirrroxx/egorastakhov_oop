/// @file
/// @brief Группа в списке преподавателя.
#pragma once

#include "attendance/Id.h"
#include <QString>

namespace attendance {

/// Учебная группа.
struct Group {
    Id id;        ///< Идентификатор группы.
    QString name; ///< Название группы.
};

} // namespace attendance
