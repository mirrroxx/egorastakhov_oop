/// @file
/// @brief Создание демонстрационного журнала.
#pragma once

#include "attendance/RepositoryFactory.h"

namespace attendance {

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
