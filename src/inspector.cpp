#include "inspector.hpp"
#include <charconv>
#include <iomanip>

int positiveNumber(const std::string& value)
{
    int result = 0;
    auto end = value.data() + value.size();
    auto parsed = std::from_chars(value.data(), end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end || result < 1 || value.front() == '0') {
        throw std::invalid_argument("Ожидается положительное число: " + value);
    }
    return result;
}

const Commit& version(const History& list, const std::string& number)
{
    auto id = static_cast<size_t>(positiveNumber(number));
    if (id > list.size()) {
        throw std::out_of_range("Нет версии " + number);
    }
    return list[list.size() - id];
}

std::map<fs::path, char> changes(const Files& before, const Files& after)
{
    std::map<fs::path, char> result;
    for (const auto& [name, data] : before) {
        auto found = after.find(name);
        if (found == after.end()) {
            result[name] = 'D';
        } else if (found->second != data) {
            result[name] = 'M';
        }
    }
    for (const auto& entry : after) {
        if (!before.contains(entry.first)) {
            result[entry.first] = 'A';
        }
    }
    return result;
}

void printStatus(std::ostream& out, int count)
{
    auto changed = changes(latest(count), files("."));
    if (changed.empty()) {
        out << "Чисто\n";
        return;
    }
    out << "Есть изменения (A добавлен, M изменён, D удалён)\n";
    for (const auto& [name, kind] : changed) {
        out << kind << " " << name.string() << '\n';
    }
}

void printVersion(std::ostream& out, const Commit& item)
{
    auto data = latest(item.id);
    auto changed = changes(latest(item.parent), data);
    out << "Версия " << item.id << ", родитель " << item.parent << "\nВремя Unix: " << item.date
        << "\nСообщение: " << item.message << "\nФайлов: " << data.size() << '\n';
    for (const auto& [name, content] : data) {
        char kind = changed.contains(name) ? changed.at(name) : ' ';
        out << kind << " " << name.string() << " (" << content.size() << " байт)\n";
    }
    for (const auto& [name, kind] : changed) {
        if (kind == 'D') {
            out << "D " << name.string() << '\n';
        }
    }
}
