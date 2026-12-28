/// @file
/// @brief Создание рабочего и демонстрационного хранилищ.
#pragma once

#include "attendance/Repository.h"
#include <memory>

namespace attendance {

/// Фабричный метод для разных режимов работы приложения.
class RepositoryFactory {
public:
    virtual ~RepositoryFactory() = default; ///< Допускает удаление через базовый тип.
    /// @return Готовое к работе хранилище, которым владеет вызывающий код.
    virtual std::unique_ptr<Repository> create() const = 0;
};

/// Открывает постоянную базу по указанному пути.
class FileRepositoryFactory final : public RepositoryFactory {
public:
    /// @param path Путь к существующему или новому файлу SQLite.
    explicit FileRepositoryFactory(const QString& path);
    std::unique_ptr<Repository> create() const override;

private:
    QString path_;
};

/// Создаёт независимую базу в памяти с двумя занятиями.
class DemoRepositoryFactory final : public RepositoryFactory {
public:
    /// @param today Дата второго занятия. Первое проходит накануне.
    explicit DemoRepositoryFactory(QDate today = QDate::currentDate());
    std::unique_ptr<Repository> create() const override;

private:
    QDate today_;
};

} // namespace attendance
