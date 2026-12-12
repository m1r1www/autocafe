#pragma once

#include "rubles.hpp"

#include <iosfwd>
#include <string>
#include <variant>

namespace campus_vending
{

// Способы погасить штраф: у каждого свои данные.
struct Cash
{
    Rubles amount{};
};

struct Card
{
    Rubles amount{};
    std::string lastDigits{};
};

struct Waiver
{
    std::string reason{}; // долг списан, денег нет
};

// Значение ровно одного из трёх типов.
using Payment = std::variant<Cash, Card, Waiver>;

// Собирает несколько лямбд в один объект с набором перегрузок operator() для std::visit.
template <typename... Handlers>
struct Overloaded : Handlers...
{
    using Handlers::operator()...;
};

// Подсказка для вывода шаблонных аргументов: нужна компиляторам без вывода для агрегатов.
template <typename... Handlers>
Overloaded(Handlers...) -> Overloaded<Handlers...>;

// Сумма, которую принёс способ оплаты (для списания долга — ноль).
[[nodiscard]] Rubles PaidAmount(const Payment& payment);

// Вывод через std::visit: компилятор проверяет, что обработаны все варианты.
std::ostream& operator<<(std::ostream& out, const Payment& payment);

} // namespace campus_vending
