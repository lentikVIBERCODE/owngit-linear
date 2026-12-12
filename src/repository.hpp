#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP
#include "history.hpp"
#include "stack.hpp"
#include <ctime>
#include <fstream>
#include <map>
namespace fs = std::filesystem;
using Files = std::map<fs::path, std::string>;
const fs::path ROOT = ".owngit";

/// Читаем только обычные файлы первого уровня.
inline Files files(const fs::path& dir)
{
    Files result;
    for (const auto& entry : fs::directory_iterator(dir)) {
        if (fs::is_regular_file(entry.symlink_status())) {
            std::ifstream in(entry.path(), std::ios::binary);
            in.exceptions(std::ios::badbit);
            if (!in) {
                throw std::runtime_error("Ошибка чтения файла");
            }
            result[entry.path().filename()] = std::string(std::istreambuf_iterator<char>(in), {});
        }
    }
    return result;
}

inline fs::path snapshot(int id)
{
    return ROOT / std::to_string(id);
}
/// Номер каталога задаёт и номер версии, и место в единственной цепочке.
inline History history()
{
    if (!fs::is_directory(ROOT)) {
        throw std::runtime_error("Сначала выполните init");
    }
    History list;
    for (int id = 1; fs::exists(snapshot(id)); ++id) {
        auto c = TextFile().loadRecord(snapshot(id) / "info");
        if (c.id != id) {
            throw std::runtime_error("Неверный номер версии");
        }
        list.push_back(c);
    }
    return {list.rbegin(), list.rend()};
}
inline Files latest(int count)
{
    return count ? files(snapshot(count) / "data") : Files{};
}

/// Публикуем каталог только после записи всех файлов.
inline void commit(int count, const std::string& message)
{
    if (files(".") == latest(count)) {
        throw std::runtime_error("Нет изменений");
    }
    auto temp = ROOT / "pending";
    if (!fs::create_directory(temp)) {
        throw std::runtime_error("Хранилище занято");
    }
    try {
        fs::create_directory(temp / "data");
        TextFile().save(temp / "info",
                        {{count + 1, count, std::to_string(std::time(nullptr)), message}});
        for (const auto& entry : fs::directory_iterator(".")) {
            if (fs::is_regular_file(entry.symlink_status())) {
                fs::copy_file(entry, temp / "data" / entry.path().filename());
            }
        }
        fs::rename(temp, snapshot(count + 1));
    } catch (...) {
        fs::remove_all(temp);
        throw;
    }
}

/// Вернуть содержимое версии как рабочие изменения. История остаётся на месте.
inline void checkout(int count, const std::string& number)
{
    int id = std::stoi(number);
    if (id < 1 || id > count || std::to_string(id) != number) {
        throw std::runtime_error("Нет такой версии");
    }
    auto current = files(".");
    if (current != latest(count)) {
        throw std::runtime_error("Сначала сохраните изменения");
    }
    auto dir = snapshot(id) / "data";
    auto target = files(dir);
    Stack<fs::path> obsolete;
    for (const auto& [name, data] : current) {
        if (!target.contains(name)) {
            obsolete.push(name);
        }
    }
    for (const auto& [name, data] : target) {
        if (!current.contains(name)
            && fs::symlink_status(name).type() != fs::file_type::not_found) {
            throw std::runtime_error("Путь занят: " + name.string());
        }
    }
    for (const auto& [name, data] : target) {
        fs::copy_file(dir / name, name, fs::copy_options::overwrite_existing);
    }
    while (!obsolete.empty()) {
        fs::remove(obsolete.pop());
    }
}
#endif
