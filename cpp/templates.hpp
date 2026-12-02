#pragma once

#include "lendable_product.hpp"

#include <concepts>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace campus_vending
{

template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

// Шаблонная функция вне класса: вычисляет процент для целых и вещественных чисел.
template <Numeric T>
[[nodiscard]] double Percent(T part, T whole)
{
    if (whole == 0)
    {
        throw std::invalid_argument{"Percent: whole не может быть равен нулю"};
    }
    return 100.0 * static_cast<double>(part) / static_cast<double>(whole);
}

// Каталог принимает только конкретные классы, реализующие ILendable.
template <typename T>
    requires std::derived_from<T, ILendable>
class LendingCatalog
{
private:
    std::vector<std::unique_ptr<T>> m_items{};

public:
    void Add(std::unique_ptr<T> item)
    {
        if (!item) throw std::invalid_argument{"Нельзя добавить пустой товар"};
        m_items.push_back(std::move(item));
    }

    [[nodiscard]] std::size_t Size() const noexcept
    {
        return m_items.size();
    }

    [[nodiscard]] std::size_t CountAvailable() const
    {
        std::size_t count = 0;
        for (const auto& item : m_items)
            if (item->IsAvailable()) ++count;
        return count;
    }

    T& operator[](std::size_t index)
    {
        return *m_items.at(index);
    }

    std::vector<std::unique_ptr<T>> ReleaseAll()
    {
        std::vector<std::unique_ptr<T>> released;
        released.swap(m_items);
        return released;
    }

    // U — отдельный параметр шаблона метода; элементы U должны быть T или наследниками T.
    template <typename U>
        requires std::derived_from<U, T>
    void TakeAll(LendingCatalog<U>& other)
    {
        for (auto& item : other.ReleaseAll())
            m_items.push_back(std::move(item));
    }
};

} // namespace campus_vending
