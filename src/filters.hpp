#ifndef FILTERS_HPP
#define FILTERS_HPP
#include "history.hpp"

/// Выбрать последние N записей после указанной даты включительно.
History filterHistory(const History& list, const std::vector<std::string>& options);
#endif
