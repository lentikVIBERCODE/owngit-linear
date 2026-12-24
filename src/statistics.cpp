#include "statistics.hpp"
#include "repository.hpp"
#include <set>

Statistics statistics(const History& list)
{
    Statistics stats;
    stats.versions = list.size();
    std::set<fs::path> names;
    for (const auto& item : list) {
        std::size_t bytes = 0;
        std::size_t count = 0;
        for (const auto& entry : fs::directory_iterator(snapshot(item.id) / "data")) {
            if (!fs::is_regular_file(entry.symlink_status())) {
                throw std::runtime_error("Необычный файл в снимке: " + entry.path().string());
            }
            names.insert(entry.path().filename());
            bytes += entry.file_size();
            ++count;
        }
        stats.copies += count;
        stats.totalBytes += bytes;
        if (item.id == list.front().id) {
            stats.latestBytes = bytes;
            stats.latestFiles = count;
        }
        if (!stats.largestId || bytes > stats.largestBytes) {
            stats.largestBytes = bytes;
            stats.largestId = item.id;
        }
    }
    stats.uniqueNames = names.size();
    return stats;
}

void printStatistics(std::ostream& out, const Statistics& stats)
{
    out << "Коммитов: " << stats.versions << "\nУникальных имён: " << stats.uniqueNames
        << "\nКопий файлов: " << stats.copies << "\nОбъём снимков: " << stats.totalBytes
        << " байт\n";
    if (stats.versions) {
        out << "Последний снимок: " << stats.latestFiles << " файлов, " << stats.latestBytes
            << " байт\n"
            << "Самый большой снимок: №" << stats.largestId << " (" << stats.largestBytes
            << " байт)\n";
    }
}
