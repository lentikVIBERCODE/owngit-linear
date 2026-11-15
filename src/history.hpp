#ifndef HISTORY_HPP
#define HISTORY_HPP
#include <filesystem>
#include <string>
#include <vector>

/// Описание одного снимка. Ноль вместо родителя означает начало истории.
struct Commit
{
    int id{};
    int parent{};
    std::string date;
    std::string message;
    bool operator==(const Commit&) const = default;
};
using History = std::vector<Commit>;

/// Формат одной записи. Общий код отвечает за открытие и проверку файлов.
class HistoryFile
{
public:
    virtual ~HistoryFile() = default;
    /// Сохранить последовательность коммитов в новый файл.
    void save(const std::filesystem::path& path, const History& history) const;
    /// Загрузить записи, начиная с самой новой.
    [[nodiscard]] History load(const std::filesystem::path& path) const;

    /// Прочитать отдельную запись снимка без загрузки её предков.
    [[nodiscard]] Commit loadRecord(const std::filesystem::path& path) const;

private:
    [[nodiscard]] History readRecords(const std::filesystem::path& path) const;
    virtual void write(std::ostream& out, const Commit& commit) const = 0;
    virtual Commit read(std::istream& in) const = 0;
};

/// Одна строка с полями в кавычках на каждый коммит.
class TextFile final : public HistoryFile
{
    void write(std::ostream& out, const Commit& commit) const override;
    Commit read(std::istream& in) const override;
};

/// Числа в машинном представлении, перед каждой строкой записана длина.
class BinaryFile final : public HistoryFile
{
    void write(std::ostream& out, const Commit& commit) const override;
    Commit read(std::istream& in) const override;
};
#endif
