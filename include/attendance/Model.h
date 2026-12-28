/// @file
/// @brief Данные журнала и расчёт посещаемости за период.
#pragma once

#include <QDate>
#include <QString>
#include <QTime>
#include <QtGlobal>
#include <optional>

namespace attendance {

/// Идентификатор записи SQLite.
using Id = qint64;

/// Состояние отметки в журнале занятия.
enum class Status {
    Unmarked = 0, ///< Преподаватель ещё не поставил отметку.
    Present,      ///< Студент присутствовал.
    Absent,       ///< Студент отсутствовал.
    Excused       ///< Студент отсутствовал по уважительной причине.
};

/// Учебная группа.
struct Group {
    Id id;        ///< Идентификатор группы.
    QString name; ///< Название группы.
};

/// Студент выбранной учебной группы.
struct Student {
    Id id;          ///< Идентификатор студента.
    QString name;   ///< ФИО.
    QString number; ///< Номер зачётной книжки.
};

/// Занятие выбранной группы.
struct Lesson {
    Id id;           ///< Идентификатор занятия.
    QString subject; ///< Дисциплина.
    QDate date;      ///< Дата.
    QTime time;      ///< Время начала.
};

/// Строка журнала конкретного занятия.
struct Mark {
    Student student; ///< Студент, включённый в журнал при создании занятия.
    Status status;   ///< Текущая отметка.
};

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
