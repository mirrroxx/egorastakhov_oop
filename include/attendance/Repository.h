/// @file
/// @brief Контракт хранения журнала.
#pragma once

#include "attendance/Model.h"
#include <vector>

namespace attendance {

/// Абстрактный интерфейс хранения групп, занятий и журнала.
/// @details Ввод проверяет Journal. При сбое хранилища операции могут вызвать JournalException.
class Repository {
public:
    virtual ~Repository() = default; ///< Полиморфное разрушение хранилища.

    /// @brief Создаёт группу с уникальным названием.
    /// @param name Название группы.
    /// @return Идентификатор созданной группы.
    /// @throws DuplicateRecordException Если название занято.
    virtual Id addGroup(const QString& name) = 0;

    /// @brief Зачисляет студента в группу.
    /// @param group Идентификатор группы.
    /// @param name ФИО студента.
    /// @param number Номер зачётной книжки, уникальный во всём журнале.
    /// @return Идентификатор добавленного студента.
    /// @throws DuplicateRecordException Если номер уже использован.
    virtual Id addStudent(Id group, const QString& name, const QString& number) = 0;

    /// @brief Исключает студента из текущего состава, сохраняя историю.
    /// @param group Идентификатор группы.
    /// @param student Идентификатор исключаемого студента.
    /// @throws StudentNotFoundException Если студента нет в активном составе группы.
    virtual void removeStudent(Id group, Id student) = 0;

    /// @brief Создаёт занятие и фиксирует текущий состав группы.
    /// @param group Идентификатор группы.
    /// @param subject Название дисциплины.
    /// @param date Календарная дата занятия.
    /// @param time Время начала с точностью до минуты.
    /// @return Идентификатор занятия.
    /// @throws EmptyGroupException Если в группе нет активных студентов.
    /// @throws DuplicateRecordException Если время начала в этот день уже занято группой.
    virtual Id addLesson(Id group, const QString& subject, QDate date, QTime time) = 0;

    /// @brief Изменяет отметку в существующем списке занятия.
    /// @param lesson Идентификатор занятия.
    /// @param student Идентификатор студента.
    /// @param status Новая отметка или Status::Unmarked для сброса.
    /// @throws StudentNotFoundException Если студента нет в списке занятия.
    virtual void setStatus(Id lesson, Id student, Status status) = 0;

    /// @brief Получает все зарегистрированные группы.
    /// @return Список групп в порядке названий.
    virtual std::vector<Group> groups() const = 0;

    /// @brief Получает текущий состав группы.
    /// @param group Идентификатор группы.
    /// @return Список активных студентов без гарантии порядка.
    virtual std::vector<Student> students(Id group) const = 0;

    /// @brief Получает расписание группы.
    /// @param group Идентификатор группы.
    /// @return Занятия от поздних к ранним.
    virtual std::vector<Lesson> lessons(Id group) const = 0;

    /// @brief Читает журнал занятия.
    /// @param lesson Идентификатор занятия.
    /// @return Студенты из сохранённого списка занятия и их отметки.
    virtual std::vector<Mark> marks(Id lesson) const = 0;

    /// @brief Считает отметки за период, включая обе даты.
    /// @param group Идентификатор группы.
    /// @param from Первый день периода.
    /// @param to Последний день периода.
    /// @return Сводка по активным студентам и выбывшим с записями за период.
    virtual std::vector<Summary> report(Id group, QDate from, QDate to) const = 0;
};

} // namespace attendance
