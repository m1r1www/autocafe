#pragma once

#include "lendable_product.hpp"

#include <concepts>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <array>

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
// Товары хранятся в массиве фиксированного размера Capacity; число занятых мест лежит в счётчике.
template <typename T, std::size_t Capacity = 16>
    requires std::derived_from<T, ILendable>
class LendingCatalog
{
private:
    std::array<std::unique_ptr<T>, Capacity> m_items{};
    std::size_t m_count{ 0 };

public:
    LendingCatalog() = default;
    LendingCatalog(const LendingCatalog&) = delete;
    LendingCatalog& operator=(const LendingCatalog&) = delete;

    // Массив уничтожил бы товары с конца; освобождаем их в порядке добавления.
    ~LendingCatalog()
    {
        for (auto& item : m_items)
            item.reset();
    }

    void Add(std::unique_ptr<T> item)
    {
        if (!item) throw std::invalid_argument{"Нельзя добавить пустой товар"};
        if (m_count == Capacity) throw std::length_error{"Каталог заполнен"};
        m_items[m_count] = std::move(item);
        ++m_count;
    }

    [[nodiscard]] std::size_t Size() const noexcept
    {
        return m_count;
    }

    [[nodiscard]] std::size_t CountAvailable() const
    {
        std::size_t count = 0;
        for (std::size_t i = 0; i < m_count; ++i)
            if (m_items[i]->IsAvailable()) ++count;
        return count;
    }

    T& operator[](std::size_t index)
    {
        if (index >= m_count) throw std::out_of_range{"Нет товара с таким номером"};
        return *m_items[index];
    }

    // Передаёт все товары вызывающему и оставляет каталог пустым (свободные места массива — nullptr).
    std::array<std::unique_ptr<T>, Capacity> ReleaseAll()
    {
        std::array<std::unique_ptr<T>, Capacity> released = std::move(m_items);
        m_count = 0;
        return released;
    }

    // U — отдельный параметр шаблона метода; элементы U должны быть T или наследниками T.
    template <typename U, std::size_t OtherCapacity>
        requires std::derived_from<U, T>
    void TakeAll(LendingCatalog<U, OtherCapacity>& other)
    {
        if (m_count + other.Size() > Capacity) throw std::length_error{"В каталоге не хватает места"};

        auto released = other.ReleaseAll();
        for (auto& item : released)
        {
            if (item) Add(std::move(item));
        }
    }
};

} // namespace campus_vending
