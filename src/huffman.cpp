#include "huffman.hpp"
#include "integrity.hpp"
#include "repository.hpp"
#include <array>
#include <cstdint>
#include <queue>
#include <sstream>
#include <string_view>
#include <utility>

namespace {
constexpr std::string_view MAGIC = "OGH1";
constexpr unsigned ALPHABET = 256;
constexpr unsigned BYTE_BITS = 8;
constexpr unsigned MAX_SIZE = 128 * 1024 * 1024;
constexpr unsigned MAX_FILES = 100000;
using Frequencies = std::array<unsigned, ALPHABET>;
using Codes = std::array<std::string, ALPHABET>;

void require(bool valid)
{
    if (!valid) {
        throw std::runtime_error("Повреждён архив Хаффмана");
    }
}

// Числа в архиве занимают четыре байта, младший идёт первым.
void writeNumber(std::ostream& out, std::uint32_t value)
{
    for (size_t i = 0; i < sizeof(value); ++i) {
        out.put(static_cast<char>(value));
        value >>= BYTE_BITS;
    }
}

std::uint32_t readNumber(std::istream& in)
{
    std::uint32_t value = 0;
    for (size_t i = 0; i < sizeof(value); ++i) {
        int byte = in.get();
        require(byte != EOF);
        value |= static_cast<std::uint32_t>(byte) << (i * BYTE_BITS);
    }
    return value;
}

std::uint32_t checksum(const std::string& data)
{
    constexpr std::uint32_t OFFSET = 2166136261U;
    constexpr std::uint32_t PRIME = 16777619U;
    auto result = OFFSET;
    for (unsigned char byte : data) {
        result = (result ^ byte) * PRIME;
    }
    return result;
}

struct Node
{
    unsigned symbol;
    int left = -1;
    int right = -1;
};
using Tree = std::vector<Node>;

/// При равной частоте первым берём узел с меньшим индексом.
/// Так при чтении восстанавливается то же дерево, что и при записи.
Tree buildTree(const Frequencies& freq)
{
    using Entry = std::pair<unsigned, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> queue;
    Tree tree;
    for (unsigned i = 0; i < ALPHABET; ++i) {
        if (freq[i]) {
            queue.emplace(freq[i], tree.size());
            tree.push_back({i});
        }
    }
    while (queue.size() > 1) {
        auto [a, left] = queue.top();
        queue.pop();
        auto [b, right] = queue.top();
        queue.pop();
        queue.emplace(a + b, tree.size());
        tree.push_back({0, left, right});
    }
    return tree;
}

void makeCodes(const Tree& tree, int index, const std::string& prefix, Codes& codes)
{
    const auto& node = tree[index];
    if (node.left < 0) {
        codes[node.symbol] = prefix.empty() ? "0" : prefix;
        return;
    }
    makeCodes(tree, node.left, prefix + "0", codes);
    makeCodes(tree, node.right, prefix + "1", codes);
}

void encode(std::ostream& out, const std::string& data)
{
    Frequencies freq{};
    for (unsigned char byte : data) {
        ++freq[byte];
    }
    out << MAGIC;
    writeNumber(out, checksum(data));
    for (auto count : freq) {
        writeNumber(out, count);
    }
    auto tree = buildTree(freq);
    Codes codes;
    makeCodes(tree, static_cast<int>(tree.size()) - 1, "", codes);
    unsigned byte = 0;
    unsigned used = 0;
    for (unsigned char symbol : data) {
        for (char bit : codes[symbol]) {
            byte = (byte << 1) | (bit == '1');
            if (++used == BYTE_BITS) {
                out.put(static_cast<char>(byte));
                used = 0;
                byte = 0;
            }
        }
    }
    if (used) {
        out.put(static_cast<char>(byte << (BYTE_BITS - used)));
    }
}

std::string decode(std::istream& in)
{
    std::string magic(MAGIC.size(), '\0');
    in.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    require(magic == MAGIC);
    auto expected = readNumber(in);
    Frequencies freq{};
    unsigned size = 0;
    for (auto& count : freq) {
        count = readNumber(in);
        require(count <= MAX_SIZE - size);
        size += count;
    }
    require(size >= sizeof(std::uint32_t));
    auto tree = buildTree(freq);
    int root = static_cast<int>(tree.size()) - 1;
    int index = root;
    std::string data;
    while (data.size() < size) {
        int byte = in.get();
        require(byte != EOF);
        for (unsigned mask = 1U << (BYTE_BITS - 1); mask; mask >>= 1) {
            bool bit = (byte & mask) != 0;
            if (tree[index].left >= 0) {
                index = bit ? tree[index].right : tree[index].left;
            } else {
                require(!bit);
            }
            if (tree[index].left < 0) {
                auto symbol = tree[index].symbol;
                require(freq[symbol] > 0);
                --freq[symbol];
                data.push_back(static_cast<char>(symbol));
                index = root;
                if (data.size() == size) {
                    require((byte & (mask - 1)) == 0);
                    break;
                }
            }
        }
    }
    require(in.peek() == EOF && !in.bad() && checksum(data) == expected);
    return data;
}

void writeField(std::ostream& out, const std::string& value)
{
    if (value.size() > MAX_SIZE
        || static_cast<size_t>(out.tellp()) + sizeof(std::uint32_t) + value.size() > MAX_SIZE) {
        throw std::runtime_error("Снимок превышает 128 МиБ");
    }
    writeNumber(out, static_cast<std::uint32_t>(value.size()));
    out << value;
}

std::string readField(std::istream& in)
{
    auto size = readNumber(in);
    require(std::cmp_less_equal(size, in.rdbuf()->in_avail()));
    std::string value(size, '\0');
    in.read(value.data(), size);
    require(in.good());
    return value;
}

void checkDestination(const fs::path& path)
{
    if (path.empty() || fs::exists(fs::symlink_status(path))) {
        throw std::runtime_error("Укажите новый путь");
    }
    auto relative = fs::weakly_canonical(fs::absolute(path))
                        .lexically_relative(fs::weakly_canonical(fs::absolute(ROOT)));
    if (!relative.empty() && *relative.begin() != "..") {
        throw std::runtime_error("Выберите путь вне .owngit");
    }
}
} // namespace

void compressSnapshot(int id, const fs::path& archive)
{
    checkDestination(archive);
    checkSnapshot(id);
    auto contents = latest(id);
    if (contents.size() > MAX_FILES) {
        throw std::runtime_error("Слишком много файлов");
    }
    std::ostringstream data;
    writeNumber(data, static_cast<std::uint32_t>(contents.size()));
    for (const auto& [name, bytes] : contents) {
        writeField(data, name.string());
        writeField(data, bytes);
    }
    std::ofstream out(archive, std::ios::binary);
    if (!out) {
        throw std::runtime_error("Не удалось создать архив");
    }
    try {
        out.exceptions(std::ios::badbit | std::ios::failbit);
        encode(out, data.str());
        out.close();
    } catch (...) {
        fs::remove(archive);
        throw;
    }
}

void decompressSnapshot(const fs::path& archive, const fs::path& destination)
{
    checkDestination(destination);
    std::ifstream in(archive, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Не удалось открыть архив");
    }
    std::istringstream data(decode(in));
    auto count = readNumber(data);
    require(count <= MAX_FILES);
    if (!fs::create_directory(destination)) {
        throw std::runtime_error("Не удалось создать каталог");
    }
    try {
        for (unsigned i = 0; i < count; ++i) {
            auto name = readField(data);
            require(!name.empty() && name.find('\0') == name.npos
                    && !fs::path(name).has_parent_path() && name != "." && name != ".."
                    && name != ROOT);
            auto path = destination / name;
            require(!fs::exists(fs::symlink_status(path)));
            std::ofstream out(path, std::ios::binary);
            out.exceptions(std::ios::badbit | std::ios::failbit);
            out << readField(data);
            out.close();
        }
        require(data.peek() == EOF);
    } catch (...) {
        fs::remove_all(destination);
        throw;
    }
}
