#ifndef INSPECTOR_HPP
#define INSPECTOR_HPP
#include "repository.hpp"
#include <ostream>

/// Положительное десятичное число без знака и ведущих нулей.
int positiveNumber(const std::string& value);

/// Найти версию в истории, упорядоченной от новой к старой.
const Commit& version(const History& list, const std::string& number);

/// Имена изменённых файлов и вид изменения, в алфавитном порядке.
std::map<fs::path, char> changes(const Files& before, const Files& after);

/// Сравнить рабочую папку с последним коммитом.
void printStatus(std::ostream& out, int count);

/// Показать метаданные версии и полный список файлов с размерами.
void printVersion(std::ostream& out, const Commit& item);
#endif
