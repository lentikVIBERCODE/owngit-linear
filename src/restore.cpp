#include "restore.hpp"
#include "integrity.hpp"
#include "repository.hpp"
#include <algorithm>
#include <array>

namespace {
/// Разрешены только имена первого уровня. Каталоги и ссылки не заменяем.
void validateName(const fs::path& name)
{
    if (name.empty() || name.has_parent_path() || name == "." || name == ".." || name == ROOT) {
        throw std::invalid_argument("Укажите имя файла без пути");
    }
    auto status = fs::symlink_status(name);
    if (fs::exists(status) && !fs::is_regular_file(status)) {
        throw std::runtime_error("Путь занят: " + name.string());
    }
}

/// Сравниваем только выбранный файл. Содержимое соседних файлов не нужно.
bool sameContent(const fs::path& left, const fs::path& right)
{
    if (fs::file_size(left) != fs::file_size(right)) {
        return false;
    }
    std::ifstream current(left, std::ios::binary);
    std::ifstream saved(right, std::ios::binary);
    if (!current || !saved) {
        throw std::runtime_error("Не удалось открыть файлы для сравнения");
    }
    constexpr size_t BLOCK_SIZE = 8192;
    std::array<char, BLOCK_SIZE> a{};
    std::array<char, BLOCK_SIZE> b{};
    while (current && saved) {
        current.read(a.data(), a.size());
        saved.read(b.data(), b.size());
        if (current.bad() || saved.bad()) {
            throw std::runtime_error("Ошибка сравнения файлов");
        }
        if (current.gcount() != saved.gcount()
            || !std::equal(a.begin(), a.begin() + current.gcount(), b.begin())) {
            return false;
        }
    }
    return current.eof() && saved.eof();
}

void protectChanges(int count, const fs::path& name)
{
    if (!fs::exists(name)) {
        return;
    }
    auto original = snapshot(count) / "data" / name;
    if (!fs::exists(original)) {
        throw std::runtime_error("В папке уже есть новый файл: " + name.string());
    }
    if (!sameContent(name, original)) {
        throw std::runtime_error("В файле есть несохранённые изменения: " + name.string());
    }
}

/// Копируем во временный каталог, чтобы при ошибке не обрезать рабочий файл.
void replaceFile(const fs::path& source, const fs::path& name)
{
    auto temp = ROOT / "restore-tmp";
    if (!fs::create_directory(temp)) {
        throw std::runtime_error("Восстановление уже выполняется");
    }
    try {
        fs::copy_file(source, temp / "copy");
        fs::rename(temp / "copy", name);
    } catch (...) {
        fs::remove_all(temp);
        throw;
    }
    fs::remove(temp);
}
} // namespace

void restoreFile(int count, int id, const fs::path& name)
{
    validateName(name);
    checkSequence(count);
    if (!checkSnapshot(id) || (id != count && !checkSnapshot(count))) {
        throw std::runtime_error("Для старых снимков сначала выполните verify --init");
    }
    auto source = snapshot(id) / "data" / name;
    if (!fs::is_regular_file(fs::symlink_status(source))) {
        throw std::runtime_error("В снимке нет файла: " + name.string());
    }
    protectChanges(count, name);
    replaceFile(source, name);
}
