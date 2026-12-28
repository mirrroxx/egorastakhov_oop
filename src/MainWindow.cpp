#include "attendance/MainWindow.h"

#include <QComboBox>
#include <QDateEdit>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <exception>

namespace attendance {
namespace {

const QStringList statusNames = {
    "Не отмечен", "Присутствовал", "Отсутствовал", "Уважительная причина"
};

QTableWidget* table(QWidget* parent, const QStringList& headers) {
    auto* widget = new QTableWidget(0, static_cast<int>(headers.size()), parent);
    widget->setHorizontalHeaderLabels(headers);
    widget->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    widget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    widget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    widget->setSelectionBehavior(QAbstractItemView::SelectRows);
    widget->setSelectionMode(QAbstractItemView::SingleSelection);
    widget->setAlternatingRowColors(true);
    widget->verticalHeader()->hide();
    return widget;
}

void addRow(QTableWidget* table, const QStringList& values, Id id = 0) {
    const int row = table->rowCount();
    table->insertRow(row);
    for (int column = 0; column < values.size(); ++column) {
        table->setItem(row, column, new QTableWidgetItem(values[column]));
    }
    table->item(row, 0)->setData(Qt::UserRole, id);
}

QDateEdit* dateInput(QWidget* parent, QDate date) {
    auto* field = new QDateEdit(date, parent);
    field->setDisplayFormat("dd.MM.yyyy");
    field->setCalendarPopup(true);
    return field;
}

Id currentId(const QComboBox* combo) {
    return combo->currentData().toLongLong();
}

void selectId(QComboBox* combo, Id id) {
    const int index = combo->findData(id);
    combo->setCurrentIndex(index > 0 ? index : 0);
}

} // namespace

MainWindow::MainWindow(Journal& journal) : journal_(journal) {
    setWindowTitle("Учёт посещаемости");
    resize(850, 500);

    auto* layout = new QVBoxLayout(this);
    auto* groupBar = new QHBoxLayout;
    groups_ = new QComboBox(this);
    auto* addGroup = new QPushButton("Новая группа", this);
    groupBar->addWidget(new QLabel("Учебная группа", this));
    groupBar->addWidget(groups_, 1);
    groupBar->addWidget(addGroup);
    layout->addLayout(groupBar);

    tabs_ = new QTabWidget(this);
    tabs_->addTab(studentsPage(), "Студенты");
    tabs_->addTab(lessonsPage(), "Занятия");
    auto* reports = reportPage();
    tabs_->addTab(reports, "Отчёт");
    layout->addWidget(tabs_);

    connect(addGroup, &QPushButton::clicked, this, [this] {
        bool accepted = false;
        const QString name = QInputDialog::getText(this, "Новая группа", "Название",
                                                   QLineEdit::Normal, {}, &accepted);
        if (accepted) {
            safely([this, name] { refreshGroups(journal_.addGroup(name)); });
        }
    });
    connect(groups_, &QComboBox::currentIndexChanged, this, [this] {
        safely([this] { refreshGroup(); });
    });
    connect(tabs_, &QTabWidget::currentChanged, this, [this, reports](int index) {
        if (tabs_->widget(index) == reports) {
            safely([this] { refreshReport(); });
        }
    });
    refreshGroups();
}

QWidget* MainWindow::studentsPage() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    auto* form = new QHBoxLayout;
    auto* name = new QLineEdit(page);
    auto* number = new QLineEdit(page);
    auto* add = new QPushButton("Добавить студента", page);
    name->setPlaceholderText("ФИО");
    number->setPlaceholderText("Номер зачётной книжки");
    form->addWidget(name, 2);
    form->addWidget(number, 1);
    form->addWidget(add);
    layout->addLayout(form);

    students_ = table(page, {"ФИО", "№ зачётной книжки"});
    layout->addWidget(students_);

    auto* remove = new QPushButton("Удалить студента", page);
    remove->setEnabled(false);
    layout->addWidget(remove, 0, Qt::AlignRight);

    connect(students_, &QTableWidget::itemSelectionChanged, this, [this, remove] {
        remove->setEnabled(!students_->selectedItems().isEmpty());
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        const auto selected = students_->selectionModel()->selectedRows();
        if (selected.isEmpty()) {
            return;
        }

        const auto* name = students_->item(selected.front().row(), 0);
        const Id student = name->data(Qt::UserRole).toLongLong();
        const Id group = currentId(groups_);
        const auto answer = QMessageBox::question(
            this, "Удаление студента",
            QString("Удалить студента «%1» из группы? Отметки за прошлые занятия сохранятся.")
                .arg(name->text()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer == QMessageBox::Yes) {
            safely([this, group, student] {
                journal_.removeStudent(group, student);
                refreshGroup(currentId(lessons_));
            });
        }
    });
    connect(add, &QPushButton::clicked, this, [this, name, number] {
        safely([this, name, number] {
            journal_.addStudent(currentId(groups_), name->text(), number->text());
            name->clear();
            number->clear();
            refreshGroup(currentId(lessons_));
        });
    });
    return page;
}

QWidget* MainWindow::lessonsPage() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    auto* form = new QHBoxLayout;
    auto* subject = new QLineEdit(page);
    auto* date = dateInput(page, QDate::currentDate());
    auto* time = new QTimeEdit(QTime(9, 0), page);
    auto* add = new QPushButton("Добавить занятие", page);
    subject->setPlaceholderText("Дисциплина");
    time->setDisplayFormat("HH:mm");
    form->addWidget(subject, 1);
    form->addWidget(date);
    form->addWidget(time);
    form->addWidget(add);
    layout->addLayout(form);

    auto* choose = new QHBoxLayout;
    lessons_ = new QComboBox(page);
    choose->addWidget(new QLabel("Журнал занятия", page));
    choose->addWidget(lessons_, 1);
    layout->addLayout(choose);

    marks_ = table(page, {"ФИО", "№ зачётной книжки", "Отметка"});
    layout->addWidget(marks_);

    auto* markBar = new QHBoxLayout;
    status_ = new QComboBox(page);
    status_->addItems(statusNames);
    auto* save = new QPushButton("Сохранить отметку", page);
    save->setEnabled(false);
    markBar->addStretch();
    markBar->addWidget(status_);
    markBar->addWidget(save);
    layout->addLayout(markBar);

    connect(add, &QPushButton::clicked, this, [this, subject, date, time] {
        safely([this, subject, date, time] {
            const Id lesson = journal_.addLesson(currentId(groups_), subject->text(),
                                                 date->date(), time->time());
            subject->clear();
            refreshLessons(lesson);
        });
    });
    connect(lessons_, &QComboBox::currentIndexChanged, this, [this] {
        safely([this] { refreshMarks(); });
    });
    connect(marks_, &QTableWidget::itemSelectionChanged, this, [this, save] {
        const int row = marks_->currentRow();
        const bool selected = !marks_->selectedItems().isEmpty();
        save->setEnabled(selected);
        if (selected) {
            status_->setCurrentIndex(marks_->item(row, 2)->data(Qt::UserRole).toInt());
        }
    });
    connect(save, &QPushButton::clicked, this, [this] {
        safely([this] {
            const int row = marks_->currentRow();
            const Id student = marks_->item(row, 0)->data(Qt::UserRole).toLongLong();
            const int status = status_->currentIndex();
            journal_.setStatus(currentId(lessons_), student, static_cast<Status>(status));
            marks_->item(row, 2)->setText(statusNames[status]);
            marks_->item(row, 2)->setData(Qt::UserRole, status);
        });
    });
    return page;
}

QWidget* MainWindow::reportPage() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    auto* period = new QHBoxLayout;
    const QDate today = QDate::currentDate();
    from_ = dateInput(page, today.addDays(-30));
    to_ = dateInput(page, today);
    auto* update = new QPushButton("Показать отчёт", page);
    period->addWidget(new QLabel("С", page));
    period->addWidget(from_);
    period->addWidget(new QLabel("по", page));
    period->addWidget(to_);
    period->addWidget(update);
    period->addStretch();
    layout->addLayout(period);

    report_ = table(page, {"ФИО", "№ зачётки", "Присутствовал", "Отсутствовал", "Уважительная",
                           "Без отметки", "Посещаемость"});
    layout->addWidget(report_);
    layout->addWidget(new QLabel("Посещаемость — доля присутствий среди занятий с отметкой.", page));
    connect(update, &QPushButton::clicked, this, [this] {
        safely([this] { refreshReport(); });
    });
    return page;
}

void MainWindow::refreshGroups(Id selected) {
    const QSignalBlocker blocker(groups_);
    groups_->clear();
    for (const auto& group : journal_.groups()) {
        groups_->addItem(group.name, group.id);
    }
    selectId(groups_, selected);
    refreshGroup();
}

void MainWindow::refreshGroup(Id selectedLesson) {
    const Id group = currentId(groups_);
    students_->setRowCount(0);
    for (const auto& student : journal_.students(group)) {
        addRow(students_, {student.name, student.number}, student.id);
    }
    tabs_->setEnabled(group != 0);

    refreshLessons(selectedLesson);
    report_->setRowCount(0);
    if (from_->date() <= to_->date()) {
        refreshReport();
    }
}

void MainWindow::refreshLessons(Id selected) {
    const QSignalBlocker blocker(lessons_);
    lessons_->clear();
    for (const auto& lesson : journal_.lessons(currentId(groups_))) {
        lessons_->addItem(QString("%1 %2  ·  %3")
                              .arg(lesson.date.toString("dd.MM.yyyy"),
                                   lesson.time.toString("HH:mm"), lesson.subject),
                          lesson.id);
    }
    selectId(lessons_, selected);
    refreshMarks();
}

void MainWindow::refreshMarks() {
    marks_->setRowCount(0);
    for (const auto& mark : journal_.marks(currentId(lessons_))) {
        const int status = static_cast<int>(mark.status);
        addRow(marks_, {mark.student.name, mark.student.number, statusNames[status]}, mark.student.id);
        marks_->item(marks_->rowCount() - 1, 2)->setData(Qt::UserRole, status);
    }
    if (marks_->rowCount() > 0) {
        marks_->setCurrentCell(0, 0);
    }
}

void MainWindow::refreshReport() {
    report_->setRowCount(0);
    for (const auto& line : journal_.report(currentId(groups_), from_->date(), to_->date())) {
        const auto rate = line.attendancePercent();
        const QString percent = !rate ? "—"
            : QString::number(*rate, 'f', 1) + " %";
        addRow(report_, {line.student.name, line.student.number, QString::number(line.present),
                         QString::number(line.absent),
                         QString::number(line.excused), QString::number(line.unmarked), percent});
    }
}

void MainWindow::safely(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, "Учёт посещаемости", QString::fromUtf8(error.what()));
    }
}

} // namespace attendance
