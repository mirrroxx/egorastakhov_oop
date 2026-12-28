/// @file
/// @brief Создание рабочего журнала.
#pragma once

#include "attendance/RepositoryFactory.h"

namespace attendance {

/// Открывает постоянную базу по указанному пути.
class FileRepositoryFactory final : public RepositoryFactory {
public:
    /// @param path Путь к существующему или новому файлу SQLite.
    explicit FileRepositoryFactory(const QString& path);
    std::unique_ptr<Repository> create() const override;

private:
    QString path_;
};

} // namespace attendance
