#pragma once

#include <compare>
#include <iomanip>
#include <iostream>

namespace campus_vending
{

// Денежная сумма хранится в копейках, чтобы избежать ошибок double.
class Rubles
{
private:
    long long m_kopecks{0};

public:
    Rubles() = default;
    explicit Rubles(long long rubles, int kopecks = 0)
        : m_kopecks{rubles * 100 + kopecks}
    {
    }

    [[nodiscard]] long long GetKopecks() const noexcept { return m_kopecks; }

    Rubles& operator+=(Rubles other) noexcept
    {
        m_kopecks += other.m_kopecks;
        return *this;
    }

    Rubles& operator-=(Rubles other) noexcept
    {
        m_kopecks -= other.m_kopecks;
        return *this;
    }

    Rubles& operator*=(int count) noexcept
    {
        m_kopecks *= count;
        return *this;
    }

    friend Rubles operator+(Rubles left, Rubles right) noexcept
    {
        left += right;
        return left;
    }

    friend Rubles operator-(Rubles left, Rubles right) noexcept
    {
        left -= right;
        return left;
    }

    friend Rubles operator*(Rubles price, int count) noexcept
    {
        price *= count;
        return price;
    }

    friend Rubles operator*(int count, Rubles price) noexcept
    {
        return price * count;
    }

    auto operator<=>(const Rubles&) const = default;

    // Свободная функция получает доступ к закрытому полю только по разрешению класса.
    friend std::ostream& operator<<(std::ostream& out, Rubles money)
    {
        const auto oldFill = out.fill();
        out << money.m_kopecks / 100 << ','
            << std::setw(2) << std::setfill('0') << money.m_kopecks % 100
            << std::setfill(oldFill) << " руб.";
        return out;
    }
};

} // namespace campus_vending
