#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP
#include <filesystem>

/// Упаковать файлы одной версии в новый архив Хаффмана.
void compressSnapshot(int id, const std::filesystem::path& archive);

/// Проверить архив и извлечь его файлы в новую папку без изменения истории.
void decompressSnapshot(const std::filesystem::path& archive,
                        const std::filesystem::path& destination);
#endif
