#pragma once

#include "fine_calculator.hpp"
#include "payment.hpp"
#include "rubles.hpp"

#include <array>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <list>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace campus_vending
{

// Категория посетителя определяет суточный штраф за просроченную возвратную упаковку.
enum class Category
{
    eRegular,
    eStudent,
    eStaff
};

// Штраф в день для каждой категории: значений всегда три, размер известен при компиляции.
inline const std::array<Rubles, 3> DAILY_FINE{ Rubles{ 10 }, Rubles{ 5 }, Rubles{ 0 } };

[[nodiscard]] Rubles DailyFine(Category category);

// Сумма любого непрерывного набора сумм: принимает и vector, и array, и их часть.
[[nodiscard]] Rubles Total(std::span<const Rubles> amounts);

// Выдача возвратного стакана или контейнера посетителю.
struct Loan
{
    std::string customer{};
    std::string item{};
    int overdueDays{ 0 }; // дней просрочки возврата
    bool returned{ false };
};

std::ostream& operator<<(std::ostream& out, const Loan& loan);

// Реестр выдач возвратной упаковки (продолжает ILendable и LendingCatalog из ЛР 5–6).
// Контейнеры подобраны под операции, которые нужны чаще всего:
//   vector — выдачи: добавление в конец, обход и сортировка;
//   list   — очередь на упаковку: посетитель уходит из середины очереди;
//   map    — долги по фамилии: поиск по ключу и вывод в алфавитном порядке.
class LoanRegistry
{
private:
    using DebtMap = std::map<std::string, Rubles, std::less<>>; // std::less<> — поиск по string_view

    int m_graceDays{ 3 }; // льготные дни без штрафа
    FineCalculator m_fines;
    std::vector<Loan> m_loans{};
    std::list<std::string> m_waitlist{};
    DebtMap m_debts{};

    [[nodiscard]] int ChargeableDays(const Loan& loan) const;
    [[nodiscard]] bool IsDebtor(const Loan& loan) const;
    void Reduce(DebtMap::iterator debt, Rubles amount);

public:
    LoanRegistry(int graceDays, FineCalculator fines);

    void SetFinePolicy(FineCalculator::Policy policy);

    // Выдачи (vector).
    void AddLoan(std::string_view customer, std::string_view item, int overdueDays = 0);
    bool MarkReturned(std::string_view customer, std::string_view item);
    std::size_t RemoveReturned();
    void SortByCustomer();
    [[nodiscard]] std::span<const Loan> GetLoans() const;
    [[nodiscard]] long long CountDebtors() const;
    [[nodiscard]] const Loan* FindMostLate() const; // указатель действует до следующего изменения реестра
    [[nodiscard]] bool HasLongOverdue(int days) const;
    [[nodiscard]] std::vector<Loan> OverdueLoans() const;
    [[nodiscard]] std::vector<Loan> Archive() const;
    [[nodiscard]] std::vector<Rubles> CalculateFines() const;
    void PrintLoans() const;
    void PrintDebtors() const;

    // Очередь на упаковку (list).
    void Enqueue(std::string_view customer);
    bool LeaveQueue(std::string_view customer);
    [[nodiscard]] bool IsWaiting(std::string_view customer) const;
    void SortQueue();
    void PrintQueue() const;

    // Долги (map) и оплата (variant).
    void AccrueFines();
    bool Settle(std::string_view customer, const Payment& payment);
    void PrintDebts() const;
};

} // namespace campus_vending
