/// @file
/// @brief Выбор хранилища при запуске журнала.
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

} // namespace attendance
