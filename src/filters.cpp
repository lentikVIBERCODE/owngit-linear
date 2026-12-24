#include "filters.hpp"
#include "inspector.hpp"
#include <ctime>
#include <iomanip>
#include <optional>
#include <sstream>

namespace {
/// Проверяем календарную дату обратным преобразованием после нормализации.
std::time_t midnight(const std::string& date)
{
    std::tm parts{};
    parts.tm_isdst = -1;
    std::istringstream input(date);
    if (!(input >> std::get_time(&parts, "%Y-%m-%d"))) {
        throw std::invalid_argument("Нужна дата ГГГГ-ММ-ДД");
    }
    auto start = std::mktime(&parts);
    std::ostringstream normalized;
    normalized << std::put_time(&parts, "%Y-%m-%d");
    if (start == -1 || normalized.str() != date) {
        throw std::invalid_argument("Неверная дата: " + date);
    }
    return start;
}
} // namespace

History filterHistory(const History& list, const std::vector<std::string>& options)
{
    std::optional<std::time_t> since;
    std::optional<size_t> limit;
    for (size_t i = 0; i < options.size(); i += 2) {
        if (i + 1 == options.size()) {
            throw std::invalid_argument("Не задано значение " + options[i]);
        }
        if (options[i] == "--since" && !since) {
            since = midnight(options[i + 1]);
        } else if (options[i] == "--limit" && !limit) {
            limit = positiveNumber(options[i + 1]);
        } else {
            throw std::invalid_argument("Неизвестный или повторный параметр: " + options[i]);
        }
    }
    History result;
    for (const auto& item : list) {
        if (since && std::stoll(item.date) < *since) {
            continue;
        }
        result.push_back(item);
        if (result.size() == limit) {
            break;
        }
    }
    return result;
}
