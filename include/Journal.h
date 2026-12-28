#pragma once

/// @file
/// @brief Модель посещаемости и интерфейс хранилища.

#include <QDate>
#include <QString>
#include <QTime>

#include <vector>

/// Учёт посещаемости учебных занятий.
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
};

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

/// Проверяет пользовательский ввод и выполняет операции журнала.
class Journal {
public:
    /// param repository Хранилище, которое существует дольше журнала.
    explicit Journal(Repository& repository);

    /// rief Добавляет группу с уникальным названием.
    /// 	hrows std::invalid_argument Если название пустое.
    Id addGroup(const QString& name);

    /// rief Зачисляет студента в группу по уникальному номеру зачётной книжки.
    /// 	hrows std::invalid_argument Если ФИО или номер пусты.
    Id addStudent(Id group, const QString& name, const QString& number);

    /// @brief Удаляет студента из списка группы и будущих занятий, сохраняя историю.
    /// @throws std::runtime_error Если в этой группе нет активного студента с таким идентификатором.
    void removeStudent(Id group, Id student);

    /// rief Добавляет занятие и фиксирует текущий список группы.
    /// 	hrows std::invalid_argument Если название, дата или время некорректны.
    Id addLesson(Id group, const QString& subject, QDate date, QTime time);

    /// Ставит, исправляет или сбрасывает отметку.
    void setStatus(Id lesson, Id student, Status status);
    std::vector<Group> groups() const; ///< Список зарегистрированных групп.
    std::vector<Student> students(Id group) const; ///< Студенты выбранной группы.
    std::vector<Lesson> lessons(Id group) const; ///< Расписание выбранной группы.
    std::vector<Mark> marks(Id lesson) const; ///< Журнал выбранного занятия.

    /// rief Считает отметки каждого студента за период, включая обе даты.
    /// 	hrows std::invalid_argument Если границы периода некорректны.
    std::vector<Summary> report(Id group, QDate from, QDate to) const;

private:
    Repository& repository_;
};

} // namespace attendance
