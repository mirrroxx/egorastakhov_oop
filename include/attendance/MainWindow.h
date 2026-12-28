#pragma once

/// @file
/// @brief Главное окно приложения Qt Widgets.

#include "attendance/Journal.h"
#include <QWidget>

#include <functional>

class QComboBox;
class QDateEdit;
class QTableWidget;
class QTabWidget;

namespace attendance {

/// Главное окно с учебной группой, расписанием и отчётом.
class MainWindow final : public QWidget {
public:
    /// @param journal Журнал, который существует дольше окна.
    explicit MainWindow(Journal& journal);

private:
    QWidget* studentsPage();
    QWidget* lessonsPage();
    QWidget* reportPage();
    void refreshGroups(Id selected = 0);
    void refreshGroup(Id selectedLesson = 0);
    void refreshLessons(Id selected = 0);
    void refreshMarks();
    void refreshReport();
    void safely(const std::function<void()>& action);

    Journal& journal_;
    QComboBox* groups_;
    QTabWidget* tabs_;
    QTableWidget* students_;
    QComboBox* lessons_;
    QTableWidget* marks_;
    QComboBox* status_;
    QDateEdit* from_;
    QDateEdit* to_;
    QTableWidget* report_;
};

} // namespace attendance
