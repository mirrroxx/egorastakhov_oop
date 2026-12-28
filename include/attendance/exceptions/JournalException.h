/// @file
/// @brief Ошибка при выполнении операции журнала или обращении к базе.
#pragma once

#include <stdexcept>

namespace attendance {

/// Ошибка при выполнении операции журнала или обращении к базе.
class JournalException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace attendance
