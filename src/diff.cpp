#include "diff.hpp"
#include "inspector.hpp"
#include <algorithm>
#include <string_view>

namespace {
using Lines = std::vector<std::string_view>;

/// Сохраняем перевод строки, чтобы отличать файл без завершающего LF.
Lines split(std::string_view text)
{
    Lines result;
    while (!text.empty()) {
        auto end = text.find('\n');
        if (end == text.npos) {
            result.push_back(text);
            break;
        }
        result.push_back(text.substr(0, end + 1));
        text.remove_prefix(end + 1);
    }
    return result;
}

void printLine(std::ostream& out, char sign, std::string_view line)
{
    out << sign << ' ' << line;
    if (line.back() != '\n') {
        out << "\n\\ Нет перевода строки\n";
    }
}

/// Длины общих подпоследовательностей для каждой пары суффиксов.
void compareLines(std::ostream& out, const Lines& a, const Lines& b)
{
    constexpr size_t MAX_CELLS = 4000000;
    const size_t width = b.size() + 1;
    if (a.size() + 1 > MAX_CELLS / width) {
        out << "Большой файл: показана полная замена\n";
        for (auto line : a) {
            printLine(out, '-', line);
        }
        for (auto line : b) {
            printLine(out, '+', line);
        }
        return;
    }
    std::vector<unsigned> lengths((a.size() + 1) * width);
    auto cell = [&](size_t i, size_t j) -> unsigned& { return lengths[i * width + j]; };
    for (size_t i = a.size(); i > 0; --i) {
        for (size_t j = b.size(); j > 0; --j) {
            if (a[i - 1] == b[j - 1]) {
                cell(i - 1, j - 1) = 1 + cell(i, j);
            } else {
                cell(i - 1, j - 1) = std::max(cell(i, j - 1), cell(i - 1, j));
            }
        }
    }
    size_t i = 0;
    size_t j = 0;
    while (i < a.size() || j < b.size()) {
        if (i < a.size() && j < b.size() && a[i] == b[j]) {
            printLine(out, ' ', a[i]);
            ++i;
            ++j;
        } else if (j == b.size() || (i < a.size() && cell(i + 1, j) >= cell(i, j + 1))) {
            printLine(out, '-', a[i++]);
        } else {
            printLine(out, '+', b[j++]);
        }
    }
}
} // namespace

void printDiff(std::ostream& out, int from, int to)
{
    auto before = latest(from);
    auto after = latest(to);
    auto changed = changes(before, after);
    if (changed.empty()) {
        out << "Различий нет\n";
    }
    const std::string empty;
    for (const auto& [name, kind] : changed) {
        const auto& a = kind == 'A' ? empty : before.at(name);
        const auto& b = kind == 'D' ? empty : after.at(name);
        out << "--- " << name.string() << " (v" << from << ")\n"
            << "+++ " << name.string() << " (v" << to << ") " << kind << '\n';
        if (a.find('\0') != a.npos || b.find('\0') != b.npos) {
            out << "Бинарный файл: " << a.size() << " -> " << b.size() << " байт\n";
        } else {
            compareLines(out, split(a), split(b));
        }
    }
}
