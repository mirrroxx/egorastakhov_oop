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

    /// @brief Создаёт группу с уникальным названием.
    /// @param name Название группы.
    /// @return Идентификатор созданной группы.
    /// @throws std::invalid_argument Если название пустое.
    /// @throws DuplicateRecordException Если название занято.
    Id addGroup(const QString& name);

    /// @brief Зачисляет студента в группу.
    /// @param group Идентификатор группы.
    /// @param name ФИО студента.
    /// @param number Номер зачётной книжки, уникальный во всём журнале.
    /// @return Идентификатор добавленного студента.
    /// @throws std::invalid_argument Если ФИО или номер пусты.
    /// @throws DuplicateRecordException Если номер уже использован.
    Id addStudent(Id group, const QString& name, const QString& number);

    /// @brief Исключает студента из текущего состава, сохраняя историю.
    /// @param group Идентификатор группы.
    /// @param student Идентификатор исключаемого студента.
    /// @throws StudentNotFoundException Если студента нет в активном составе группы.
    void removeStudent(Id group, Id student);

    /// @brief Создаёт занятие и фиксирует текущий состав группы.
    /// @param group Идентификатор группы.
    /// @param subject Название дисциплины.
    /// @param date Календарная дата занятия.
    /// @param time Время начала с точностью до минуты.
    /// @return Идентификатор занятия.
    /// @throws std::invalid_argument Если название, дата или время некорректны.
    /// @throws EmptyGroupException Если в группе нет активных студентов.
    /// @throws DuplicateRecordException Если время начала в этот день уже занято группой.
    Id addLesson(Id group, const QString& subject, QDate date, QTime time);

    /// @brief Изменяет отметку в существующем списке занятия.
    /// @param lesson Идентификатор занятия.
    /// @param student Идентификатор студента.
    /// @param status Новая отметка или Status::Unmarked для сброса.
    /// @throws std::invalid_argument Если статус недопустим.
    /// @throws StudentNotFoundException Если студента нет в списке занятия.
    void setStatus(Id lesson, Id student, Status status);

    /// @brief Получает все зарегистрированные группы.
    /// @return Список групп в порядке названий.
    std::vector<Group> groups() const;

    /// @brief Получает текущий состав группы.
    /// @param group Идентификатор группы.
    /// @return Список активных студентов в порядке ФИО и номера зачётной книжки.
    std::vector<Student> students(Id group) const;

    /// @brief Получает расписание группы.
    /// @param group Идентификатор группы.
    /// @return Занятия от поздних к ранним.
    std::vector<Lesson> lessons(Id group) const;

    /// @brief Читает журнал занятия.
    /// @param lesson Идентификатор занятия.
    /// @return Студенты из сохранённого списка занятия и их отметки.
    std::vector<Mark> marks(Id lesson) const;

    /// @brief Считает отметки за период, включая обе даты.
    /// @param group Идентификатор группы.
    /// @param from Первый день периода.
    /// @param to Последний день периода.
    /// @return Сводка по активным студентам и выбывшим с записями за период.
    /// @throws std::invalid_argument Если даты некорректны или начало периода позже окончания.
    std::vector<Summary> report(Id group, QDate from, QDate to) const;

private:
    Repository& repository_;
};

} // namespace attendance
