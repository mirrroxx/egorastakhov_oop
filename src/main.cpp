#include "MainWindow.h"
#include "SqliteRepository.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

#include <exception>
#include <stdexcept>

namespace {

void fillDemo(attendance::Journal& journal) {
    using attendance::Status;
    const auto group = journal.addGroup("ИВТ-101");
    const auto anna = journal.addStudent(group, "Анна Белова", "10101");
    const auto ivan = journal.addStudent(group, "Иван Зорин", "10102");
    const auto maria = journal.addStudent(group, "Мария Соколова", "10103");
    const auto today = QDate::currentDate();

    const auto lesson = journal.addLesson(group, "Объектно-ориентированное программирование",
                                        today.addDays(-1), QTime(9, 0));
    journal.setStatus(lesson, anna, Status::Present);
    journal.setStatus(lesson, ivan, Status::Absent);
    journal.setStatus(lesson, maria, Status::Excused);

    const auto next = journal.addLesson(group, "Дискретная математика", today, QTime(10, 40));
    journal.setStatus(next, anna, Status::Present);
    journal.setStatus(next, ivan, Status::Present);
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Attendance");

    QCommandLineParser parser;
    parser.setApplicationDescription("Система учёта посещаемости учебных занятий");
    parser.addHelpOption();
    const QCommandLineOption demo("demo", "Открыть временный журнал с учебными данными.");
    const QCommandLineOption database("database", "Использовать указанный файл SQLite.", "path");
    parser.addOption(demo);
    parser.addOption(database);
    parser.process(app);
    if (parser.isSet(demo) && parser.isSet(database)) {
        parser.showHelp(1);
    }

    try {
        QString path = parser.value(database);
        if (parser.isSet(demo)) {
            path = ":memory:";
        } else if (path.isEmpty()) {
            const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
            if (dir.isEmpty() || !QDir().mkpath(dir)) {
                throw std::runtime_error("Не удалось создать каталог журнала.");
            }
            path = QDir(dir).filePath("attendance.sqlite");
        }

        attendance::SqliteRepository storage(path);
        attendance::Journal journal(storage);
        if (parser.isSet(demo)) {
            fillDemo(journal);
        }
        attendance::MainWindow window(journal);
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Учёт посещаемости", QString::fromUtf8(error.what()));
        return 1;
    }
}
