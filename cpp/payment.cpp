#include "payment.hpp"

#include <ostream>

namespace campus_vending
{

Rubles PaidAmount(const Payment& payment)
{
    Rubles paid{};
    // Обобщённая лямбда: один обработчик для всех вариантов, у которых есть поле amount.
    std::visit([&paid](const auto& concrete) {
        if constexpr (requires { concrete.amount; })
        {
            paid += concrete.amount;
        }
    }, payment);
    return paid;
}

std::ostream& operator<<(std::ostream& out, const Payment& payment)
{
    std::visit(Overloaded{
        [&out](const Cash& cash) {
            out << "наличными " << cash.amount;
        },
        [&out](const Card& card) {
            out << "картой *" << card.lastDigits << ' ' << card.amount;
        },
        [&out](const Waiver& waiver) {
            out << "списание долга: " << waiver.reason;
        },
    }, payment);
    return out;
}

} // namespace campus_vending
