/// @file
/// @brief Операции преподавателя с журналом.
#pragma once

#include "attendance/Repository.h"

namespace attendance {

/// Проверяет пользовательский ввод и выполняет операции журнала.
class Journal {
public:
    /// @brief Создаёт журнал без передачи владения хранилищем.
    /// @param repository Хранилище, которое существует дольше журнала.
    explicit Journal(Repository& repository);

    /// @brief Добавляет группу с уникальным названием.
    /// @throws std::invalid_argument Если название пустое.
    /// @throws DuplicateRecordException Если название занято.
    Id addGroup(const QString& name);

    /// @brief Зачисляет студента в группу по уникальному номеру зачётной книжки.
    /// @throws std::invalid_argument Если ФИО или номер пусты.
    /// @throws DuplicateRecordException Если номер уже использован.
    Id addStudent(Id group, const QString& name, const QString& number);

    /// @brief Удаляет студента из списка группы и будущих занятий, сохраняя историю.
    /// @throws StudentNotFoundException Если в этой группе нет активного студента с таким идентификатором.
    void removeStudent(Id group, Id student);

    /// @brief Добавляет занятие и фиксирует текущий список группы.
    /// @throws std::invalid_argument Если название, дата или время некорректны.
    /// @throws EmptyGroupException Если у группы нет активных студентов.
    /// @throws DuplicateRecordException Если время начала занято.
    Id addLesson(Id group, const QString& subject, QDate date, QTime time);

    /// @brief Ставит, исправляет или сбрасывает отметку.
    /// @throws StudentNotFoundException Если студента нет в списке занятия.
    /// @throws std::invalid_argument Если статус не предусмотрен в журнале.
    void setStatus(Id lesson, Id student, Status status);
    std::vector<Group> groups() const; ///< Список зарегистрированных групп.
    std::vector<Student> students(Id group) const; ///< Студенты выбранной группы.
    std::vector<Lesson> lessons(Id group) const; ///< Расписание выбранной группы.
    std::vector<Mark> marks(Id lesson) const; ///< Журнал выбранного занятия.

    /// @brief Считает отметки каждого студента за период, включая обе даты.
    /// @throws std::invalid_argument Если границы периода некорректны.
    std::vector<Summary> report(Id group, QDate from, QDate to) const;

private:
    Repository& repository_;
};

} // namespace attendance
