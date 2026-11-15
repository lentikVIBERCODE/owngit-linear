#include "history.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace fs = std::filesystem;
namespace {
constexpr int MAX_LENGTH = 4096;
void validate(const Commit& item)
{
    if (item.parent < 0 || item.id <= 0 || item.id - 1 != item.parent || item.date.empty()
        || item.message.find_first_not_of(" \t") == std::string::npos
        || item.message.size() > MAX_LENGTH || item.date.size() > MAX_LENGTH
        || item.message.find_first_of("\r\n") != std::string::npos
        || item.date.find_first_of("\r\n") != std::string::npos) {
        throw std::runtime_error("Некорректная запись истории или слишком длинное сообщение.");
    }
}

void writeNumber(std::ostream& out, int value)
{
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

int readNumber(std::istream& in)
{
    int value = 0;
    in.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

void writeString(std::ostream& out, const std::string& value)
{
    writeNumber(out, static_cast<int>(value.size()));
    out << value;
}

std::string readString(std::istream& in)
{
    int size = readNumber(in);
    if (!in || size < 1 || size > MAX_LENGTH) {
        throw std::runtime_error("Неверная длина строки.");
    }
    std::string value(size, '\0');
    in.read(value.data(), size);
    return value;
}

} // namespace
void HistoryFile::save(const fs::path& path, const History& history) const
{
    if (fs::symlink_status(path).type() != fs::file_type::not_found) {
        throw std::runtime_error("Файл уже существует.");
    }
    std::ranges::for_each(history, validate);
    std::ofstream out(path, std::ios::binary);
    for (const auto& item : history) {
        write(out, item);
    }
    out.close();
    if (!out) {
        throw std::runtime_error("Ошибка записи истории.");
    }
}

History HistoryFile::load(const fs::path& path) const
{
    auto history = readRecords(path);
    if (!history.empty() && history.back().parent != 0) {
        throw std::runtime_error("История обрывается до первой версии.");
    }
    return history;
}

Commit HistoryFile::loadRecord(const fs::path& path) const
{
    auto records = readRecords(path);
    if (records.size() != 1) {
        throw std::runtime_error("Ожидалась одна запись снимка.");
    }
    return records.front();
}

History HistoryFile::readRecords(const fs::path& path) const
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Не удалось открыть историю.");
    }
    History history;
    while (in.peek() != std::char_traits<char>::eof()) {
        auto item = read(in);
        if (!in || (!history.empty() && history.back().parent != item.id)) {
            throw std::runtime_error("История повреждена.");
        }
        validate(item);
        history.push_back(item);
    }
    if (in.bad()) {
        throw std::runtime_error("Ошибка чтения истории.");
    }
    return history;
}

void TextFile::write(std::ostream& out, const Commit& item) const
{
    out << item.id << ' ' << item.parent << ' ' << std::quoted(item.date) << ' '
        << std::quoted(item.message) << '\n';
}

Commit TextFile::read(std::istream& in) const
{
    std::string line;
    std::getline(in, line);
    std::istringstream row(line);
    Commit item;
    if (!(row >> item.id >> item.parent >> std::quoted(item.date) >> std::quoted(item.message))
        || !(row >> std::ws).eof()) {
        throw std::runtime_error("Неверный формат строки.");
    }
    return item;
}

void BinaryFile::write(std::ostream& out, const Commit& item) const
{
    writeNumber(out, item.id);
    writeNumber(out, item.parent);
    writeString(out, item.date);
    writeString(out, item.message);
}

Commit BinaryFile::read(std::istream& in) const
{
    return {.id = readNumber(in),
            .parent = readNumber(in),
            .date = readString(in),
            .message = readString(in)};
}
