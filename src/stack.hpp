#ifndef STACK_HPP
#define STACK_HPP
#include <memory>
#include <stdexcept>
#include <utility>

/// Стек на односвязном списке. Последний добавленный элемент извлекается первым.
template<class T> class Stack
{
    struct Node
    {
        T value;
        std::unique_ptr<Node> next;
    };
    std::unique_ptr<Node> top_;

public:
    /// Проверить, остались ли элементы.
    [[nodiscard]] bool empty() const
    {
        return !top_;
    }
    /// Добавить элемент на вершину.
    void push(const T& value)
    {
        auto node = std::make_unique<Node>(value, nullptr);
        node->next = std::move(top_);
        top_ = std::move(node);
    }
    /// Найти значение без изменения стека.
    [[nodiscard]] bool contains(const T& value) const
    {
        for (auto* node = top_.get(); node; node = node->next.get()) {
            if (node->value == value) {
                return true;
            }
        }
        return false;
    }
    /// Снять вершину. Для пустого стека выбрасывает std::out_of_range.
    T pop()
    {
        if (empty()) {
            throw std::out_of_range("Стек пуст.");
        }
        auto node = std::move(top_);
        top_ = std::move(node->next);
        return node->value;
    }
};
#endif
