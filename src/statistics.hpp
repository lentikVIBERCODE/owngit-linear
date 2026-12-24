#ifndef STATISTICS_HPP
#define STATISTICS_HPP
#include "history.hpp"
#include <ostream>

/// Суммарный объём содержимого без метаданных и расходов файловой системы.
struct Statistics
{
    std::size_t versions{};
    std::size_t copies{};
    std::size_t uniqueNames{};
    std::size_t totalBytes{};
    std::size_t latestBytes{};
    std::size_t latestFiles{};
    std::size_t largestBytes{};
    int largestId{};
};

/// Собрать данные по всем снимкам, не загружая содержимое файлов.
Statistics statistics(const History& list);
/// Вывести сводку по хранилищу и последнему снимку.
void printStatistics(std::ostream& out, const Statistics& stats);
#endif
