#include "attendance/Journal.h"

#include <algorithm>
#include <stdexcept>

namespace attendance {
namespace {

QString requiredText(const QString& value, const char* message) {
    const QString text = value.simplified();
    if (text.isEmpty()) {
        throw std::invalid_argument(message);
    }
    return text;
}

bool validDate(QDate date) {
    return date.isValid() && date.year() >= 1 && date.year() <= 9999;
}

} // namespace

Journal::Journal(Repository& repository) : repository_(repository) {}

Id Journal::addGroup(const QString& name) {
    return repository_.addGroup(requiredText(name, "Введите название группы."));
}

Id Journal::addStudent(Id group, const QString& name, const QString& number) {
    return repository_.addStudent(group, requiredText(name, "Введите ФИО."),
                                requiredText(number, "Введите номер зачётной книжки."));
}

void Journal::removeStudent(Id group, Id student) {
    repository_.removeStudent(group, student);
}

Id Journal::addLesson(Id group, const QString& subject, QDate date, QTime time) {
    if (!validDate(date) || !time.isValid() || time.second() != 0 || time.msec() != 0) {
        throw std::invalid_argument("Укажите допустимую дату и время с точностью до минуты.");
    }
    return repository_.addLesson(group, requiredText(subject, "Введите название дисциплины."),
                                date, time);
}

void Journal::setStatus(Id lesson, Id student, Status status) {
    if (status < Status::Unmarked || status > Status::Excused) {
        throw std::invalid_argument("Недопустимый статус посещения.");
    }
    repository_.setStatus(lesson, student, status);
}

std::vector<Group> Journal::groups() const { return repository_.groups(); }

std::vector<Student> Journal::students(Id group) const {
    auto students = repository_.students(group);
    std::sort(students.begin(), students.end(), [](const Student& left, const Student& right) {
        return left.name == right.name ? left.number < right.number : left.name < right.name;
    });
    return students;
}

std::vector<Lesson> Journal::lessons(Id group) const { return repository_.lessons(group); }
std::vector<Mark> Journal::marks(Id lesson) const { return repository_.marks(lesson); }

std::vector<Summary> Journal::report(Id group, QDate from, QDate to) const {
    if (!validDate(from) || !validDate(to) || from > to) {
        throw std::invalid_argument("Укажите корректный период: дата начала не позже даты окончания.");
    }
    return repository_.report(group, from, to);
}

} // namespace attendance
