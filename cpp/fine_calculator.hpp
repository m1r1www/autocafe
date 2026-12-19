#pragma once

#include "rubles.hpp"

#include <functional>
#include <stdexcept>
#include <utility>

namespace campus_vending
{

// Штраф за просроченную возвратную упаковку.
// Правило хранится в поле std::function: принимает дни просрочки, возвращает сумму.
// В ЛР 5 то же самое сделано объектом поведения (IPricePolicy и по классу на каждое правило).
class FineCalculator
{
public:
    using Policy = std::function<Rubles(int)>;

private:
    Policy m_policy{};

    // Пустой std::function при вызове бросает bad_function_call, поэтому проверяем заранее.
    static Policy Checked(Policy policy)
    {
        if (!policy)
        {
            throw std::invalid_argument{ "Правило штрафа не задано" };
        }
        return policy;
    }

public:
    explicit FineCalculator(Policy policy)
        : m_policy{ Checked(std::move(policy)) }
    {
    }

    // Поведение можно заменить во время работы другой лямбдой.
    void SetPolicy(Policy policy)
    {
        m_policy = Checked(std::move(policy));
    }

    [[nodiscard]] Rubles FineFor(int overdueDays) const
    {
        return m_policy(overdueDays);
    }
};

} // namespace campus_vending
