/// @file
/// @brief Запись расписания.
#pragma once

#include "attendance/Id.h"
#include <QDate>
#include <QTime>
#include <QString>

namespace attendance {

/// Занятие выбранной группы.
struct Lesson {
    Id id;           ///< Идентификатор занятия.
    QString subject; ///< Дисциплина.
    QDate date;      ///< Дата.
    QTime time;      ///< Время начала.
};

} // namespace attendance
