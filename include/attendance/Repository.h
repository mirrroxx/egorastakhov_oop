/// @file
/// @brief Контракт хранения журнала.
#pragma once

#include "attendance/Group.h"
#include "attendance/Lesson.h"
#include "attendance/Mark.h"
#include "attendance/Summary.h"
#include <vector>

namespace attendance {

/// Абстрактный интерфейс хранения групп, занятий и журнала.
class Repository {
public:
    virtual ~Repository() = default; ///< Полиморфное разрушение хранилища.

    virtual Id addGroup(const QString& name) = 0; ///< Сохраняет группу.
    virtual Id addStudent(Id group, const QString& name, const QString& number) = 0; ///< Сохраняет студента.
    virtual void removeStudent(Id group, Id student) = 0; ///< Убирает студента из текущего состава группы.
    virtual Id addLesson(Id group, const QString& subject, QDate date, QTime time) = 0; ///< Сохраняет занятие и его список студентов.
    virtual void setStatus(Id lesson, Id student, Status status) = 0; ///< Обновляет существующую отметку.
    virtual std::vector<Group> groups() const = 0; ///< Возвращает список групп.
    virtual std::vector<Student> students(Id group) const = 0; ///< Возвращает студентов группы.
    virtual std::vector<Lesson> lessons(Id group) const = 0; ///< Возвращает занятия группы.
    virtual std::vector<Mark> marks(Id lesson) const = 0; ///< Возвращает журнал занятия.
    virtual std::vector<Summary> report(Id group, QDate from, QDate to) const = 0; ///< Возвращает сводку за период включительно.
};

} // namespace attendance
