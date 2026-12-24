#include "integrity.hpp"
#include "repository.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <iomanip>
#include <sstream>

namespace {
const fs::path CHECKS = ROOT / "checksums";

fs::path report(int id)
{
    return CHECKS / std::to_string(id);
}

void requireDirectory(const fs::path& path)
{
    if (!fs::is_directory(fs::symlink_status(path))) {
        throw std::runtime_error("Ожидался каталог: " + path.string());
    }
}

/// В старых репозиториях каталог сумм может отсутствовать.
bool hasChecks()
{
    auto status = fs::symlink_status(CHECKS);
    if (!fs::exists(status)) {
        return false;
    }
    requireDirectory(CHECKS);
    return true;
}

void requireFile(const fs::path& path)
{
    if (!fs::is_regular_file(fs::symlink_status(path))) {
        throw std::runtime_error("Ожидался обычный файл: " + path.string());
    }
}

/// FNV-1a для обнаружения случайных повреждений. Читаем блоками.
std::uint64_t checksum(const fs::path& path)
{
    constexpr std::uint64_t OFFSET = 14695981039346656037ULL;
    constexpr std::uint64_t PRIME = 1099511628211ULL;
    constexpr size_t BLOCK_SIZE = 8192;
    requireFile(path);
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Ошибка открытия: " + path.string());
    }
    std::array<char, BLOCK_SIZE> block{};
    std::uint64_t hash = OFFSET;
    while (input.read(block.data(), block.size()) || input.gcount() > 0) {
        for (std::streamsize i = 0; i < input.gcount(); ++i) {
            hash ^= static_cast<unsigned char>(block[i]);
            hash *= PRIME;
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Ошибка чтения: " + path.string());
    }
    return hash;
}

/// Стабильный порядок позволяет сравнивать отчёты без разбора имён из файла.
std::string manifest(int id)
{
    auto dir = snapshot(id);
    requireDirectory(dir);
    requireDirectory(dir / "data");
    std::map<std::string, std::uint64_t> sums;
    for (const auto& entry : fs::directory_iterator(dir / "data")) {
        sums.emplace(entry.path().filename().string(), checksum(entry.path()));
    }
    std::ostringstream result;
    result << "FNV1a-64 " << id << ' ' << checksum(dir / "info") << '\n';
    for (const auto& [name, value] : sums) {
        result << std::quoted(name) << ' ' << value << '\n';
    }
    return result.str();
}

void checkNumbers(const fs::path& dir, int count)
{
    for (const auto& entry : fs::directory_iterator(dir)) {
        auto name = entry.path().filename().string();
        if (name.find_first_not_of("0123456789") != std::string::npos) {
            continue;
        }
        if (name.front() == '0' || std::stoll(name) > count) {
            throw std::runtime_error("Нарушена последовательность версий: "
                                     + entry.path().string());
        }
    }
}
} // namespace

void checkSequence(int count)
{
    requireDirectory(ROOT);
    checkNumbers(ROOT, count);
    if (hasChecks()) {
        checkNumbers(CHECKS, count);
    }
}

void saveChecksums(int id)
{
    auto content = manifest(id);
    if (!hasChecks()) {
        fs::create_directory(CHECKS);
    }
    if (fs::exists(fs::symlink_status(report(id)))) {
        throw std::runtime_error("Суммы уже записаны");
    }
    auto pending = CHECKS / "pending";
    if (!fs::create_directory(pending)) {
        throw std::runtime_error("Запись сумм занята");
    }
    try {
        std::ofstream out(pending / "report", std::ios::binary);
        out.exceptions(std::ios::badbit | std::ios::failbit);
        out << content;
        out.close();
        fs::rename(pending / "report", report(id));
    } catch (...) {
        fs::remove_all(pending);
        throw;
    }
    fs::remove(pending);
}

bool checkSnapshot(int id)
{
    auto content = manifest(id);
    auto path = report(id);
    if (!hasChecks() || !fs::exists(fs::symlink_status(path))) {
        return false;
    }
    requireFile(path);
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть " + path.string());
    }
    if (fs::file_size(path) != content.size()
        || !std::equal(content.begin(), content.end(), std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>())) {
        throw std::runtime_error("Повреждён снимок " + std::to_string(id));
    }
    return true;
}

void verifyHistory(std::ostream& out, const History& list, bool initialize)
{
    checkSequence(static_cast<int>(list.size()));
    std::vector<int> missing;
    for (const auto& item : list) {
        if (!checkSnapshot(item.id)) {
            missing.push_back(item.id);
            out << "Нет контрольных сумм: " << item.id << '\n';
        }
    }
    if (missing.empty()) {
        out << "Проверено снимков: " << list.size() << '\n';
        return;
    }
    if (!initialize) {
        throw std::runtime_error("Проверьте оригиналы перед verify --init");
    }
    // Не создаём новые отчёты, пока не проверены все существующие.
    for (int id : missing) {
        saveChecksums(id);
    }
    out << "Создано отчётов: " << missing.size()
        << "\nПроверено старых отчётов: " << list.size() - missing.size() << '\n';
}
