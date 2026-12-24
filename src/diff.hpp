#ifndef DIFF_HPP
#define DIFF_HPP
#include <ostream>

/// Сравнить два снимка, отмечая удалённые и добавленные строки.
void printDiff(std::ostream& out, int from, int to);
#endif
