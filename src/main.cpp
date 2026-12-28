#include "attendance/MainWindow.h"
#include "attendance/DemoRepositoryFactory.h"
#include "attendance/FileRepositoryFactory.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

#include <exception>
#include <stdexcept>

namespace {

int run(QApplication& app, const attendance::RepositoryFactory& factory) {
    auto storage = factory.create();
    attendance::Journal journal(*storage);
    attendance::MainWindow window(journal);
    window.show();
    return app.exec();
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
            return run(app, attendance::DemoRepositoryFactory{});
        }
        if (path.isEmpty()) {
            const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
            if (dir.isEmpty() || !QDir().mkpath(dir)) {
                throw std::runtime_error("Не удалось создать каталог журнала.");
            }
            path = QDir(dir).filePath("attendance.sqlite");
        }

        return run(app, attendance::FileRepositoryFactory(path));
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Учёт посещаемости", QString::fromUtf8(error.what()));
        return 1;
    }
}
