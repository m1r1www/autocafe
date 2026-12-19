#include "loan_registry.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <numeric>
#include <ranges>
#include <tuple>
#include <utility>

namespace campus_vending
{

Rubles DailyFine(Category category)
{
    return DAILY_FINE[static_cast<std::size_t>(category)];
}

Rubles Total(std::span<const Rubles> amounts)
{
    return std::accumulate(amounts.begin(), amounts.end(), Rubles{});
}

std::ostream& operator<<(std::ostream& out, const Loan& loan)
{
    return out << loan.customer << ": " << loan.item << ", просрочка " << loan.overdueDays << " дн., "
               << (loan.returned ? "возвращено" : "не возвращено");
}

LoanRegistry::LoanRegistry(int graceDays, FineCalculator fines)
    : m_graceDays{ std::max(graceDays, 0) }
    , m_fines{ std::move(fines) }
{
}

void LoanRegistry::SetFinePolicy(FineCalculator::Policy policy)
{
    m_fines.SetPolicy(std::move(policy));
}

// Дни, за которые начисляется штраф: льготные дни не считаются.
int LoanRegistry::ChargeableDays(const Loan& loan) const
{
    return std::max(0, loan.overdueDays - m_graceDays);
}

// Должник: упаковку не вернул, и просрочка больше льготных дней.
bool LoanRegistry::IsDebtor(const Loan& loan) const
{
    return !loan.returned && loan.overdueDays > m_graceDays;
}

void LoanRegistry::AddLoan(std::string_view customer, std::string_view item, int overdueDays)
{
    m_loans.push_back(Loan{ std::string{ customer }, std::string{ item }, std::max(overdueDays, 0), false });
}

bool LoanRegistry::MarkReturned(std::string_view customer, std::string_view item)
{
    // find_if возвращает итератор на найденную выдачу или end(); проверяем перед разыменованием.
    const auto found = std::ranges::find_if(m_loans, [customer, item](const Loan& loan) {
        return !loan.returned && loan.customer == customer && loan.item == item;
    });
    if (found == m_loans.end())
    {
        return false;
    }

    found->returned = true;
    return true;
}

std::size_t LoanRegistry::RemoveReturned()
{
    // remove_if только переносит оставшиеся выдачи в начало; хвост удаляет erase.
    const auto removed = std::ranges::remove_if(m_loans, [](const Loan& loan) { return loan.returned; });
    const auto count = static_cast<std::size_t>(std::ranges::distance(removed));
    m_loans.erase(removed.begin(), removed.end());
    return count;
}

void LoanRegistry::SortByCustomer()
{
    // Правило сравнения отвечает на вопрос «левая строго меньше правой?».
    std::ranges::sort(m_loans, [](const Loan& left, const Loan& right) {
        return std::tie(left.customer, left.item) < std::tie(right.customer, right.item);
    });
}

std::span<const Loan> LoanRegistry::GetLoans() const
{
    return m_loans;
}

long long LoanRegistry::CountDebtors() const
{
    // [this] нужен, чтобы лямбда видела поле m_graceDays (через IsDebtor).
    return std::ranges::count_if(m_loans, [this](const Loan& loan) { return IsDebtor(loan); });
}

const Loan* LoanRegistry::FindMostLate() const
{
    // Проекция &Loan::overdueDays: сравниваем выдачи по числу дней просрочки.
    const auto found = std::ranges::max_element(m_loans, {}, &Loan::overdueDays);
    return found == m_loans.end() ? nullptr : &*found;
}

bool LoanRegistry::HasLongOverdue(int days) const
{
    return std::ranges::any_of(m_loans, [days](const Loan& loan) { return loan.overdueDays > days; });
}

std::vector<Loan> LoanRegistry::OverdueLoans() const
{
    std::vector<Loan> overdue;
    // back_inserter при каждой записи вызывает push_back: вектор растёт сам.
    std::ranges::copy_if(m_loans, std::back_inserter(overdue), [](const Loan& loan) {
        return loan.overdueDays > 0 && !loan.returned;
    });
    return overdue;
}

std::vector<Loan> LoanRegistry::Archive() const
{
    std::vector<Loan> archive;
    archive.reserve(m_loans.size());
    std::ranges::copy(m_loans, std::back_inserter(archive));
    return archive;
}

std::vector<Rubles> LoanRegistry::CalculateFines() const
{
    std::vector<Rubles> fines;
    fines.reserve(m_loans.size());
    std::ranges::transform(m_loans, std::back_inserter(fines), [this](const Loan& loan) {
        return m_fines.FineFor(ChargeableDays(loan));
    });
    return fines;
}

void LoanRegistry::PrintLoans() const
{
    std::cout << "  Выдачи (" << m_loans.size() << "):\n";
    for (const Loan& loan : m_loans)
    {
        std::cout << "    " << loan << '\n';
    }
}

void LoanRegistry::PrintDebtors() const
{
    // Представление ленивое: ничего не копирует, фильтр и преобразование выполняются при обходе.
    auto debtors = m_loans
        | std::views::filter([this](const Loan& loan) { return IsDebtor(loan); })
        | std::views::transform([](const Loan& loan) { return loan.customer; });

    std::cout << "  Должники:\n";
    for (const std::string& name : debtors)
    {
        std::cout << "    " << name << '\n';
    }
}

void LoanRegistry::Enqueue(std::string_view customer)
{
    m_waitlist.emplace_back(customer);
}

bool LoanRegistry::LeaveQueue(std::string_view customer)
{
    // std::erase для списка = remove + erase: убирает все равные элементы и возвращает их число.
    return std::erase(m_waitlist, std::string{ customer }) > 0;
}

bool LoanRegistry::IsWaiting(std::string_view customer) const
{
    return std::ranges::find(m_waitlist, std::string{ customer }) != m_waitlist.end();
}

void LoanRegistry::SortQueue()
{
    // std::sort требует доступа по номеру и со списком не работает: у списка свой метод.
    m_waitlist.sort();
}

void LoanRegistry::PrintQueue() const
{
    std::cout << "  Очередь на упаковку (" << m_waitlist.size() << "):\n";
    for (const std::string& name : m_waitlist)
    {
        std::cout << "    " << name << '\n';
    }
}

void LoanRegistry::AccrueFines()
{
    // Штрафы начисляются по текущему состоянию выдач один раз за расчётный период.
    auto debtors = m_loans | std::views::filter([this](const Loan& loan) { return IsDebtor(loan); });
    std::ranges::for_each(debtors, [this](const Loan& loan) {
        m_debts[loan.customer] += m_fines.FineFor(ChargeableDays(loan)); // operator[] создаёт запись, если ключа нет
    });
}

void LoanRegistry::Reduce(DebtMap::iterator debt, Rubles amount)
{
    if (amount >= debt->second)
    {
        std::cout << "      долг погашен полностью";
        if (amount > debt->second)
        {
            std::cout << ", сдача " << amount - debt->second;
        }
        std::cout << '\n';
        m_debts.erase(debt); // после erase итератор недействителен и не используется
        return;
    }

    debt->second -= amount;
    std::cout << "      остаток долга " << debt->second << '\n';
}

bool LoanRegistry::Settle(std::string_view customer, const Payment& payment)
{
    const auto debt = m_debts.find(customer);
    if (debt == m_debts.end())
    {
        std::cout << "    " << customer << ": долга нет, оплата не требуется\n";
        return false;
    }

    std::cout << "    " << debt->first << ": " << payment << '\n';
    std::visit(Overloaded{
        [this, debt](const Cash& cash) { Reduce(debt, cash.amount); },
        [this, debt](const Card& card) { Reduce(debt, card.amount); },
        [this, debt](const Waiver&) {
            std::cout << "      долг списан\n";
            m_debts.erase(debt);
        },
    }, payment);
    return true;
}

void LoanRegistry::PrintDebts() const
{
    std::cout << "  Долги по фамилии (" << m_debts.size() << "):\n";
    for (const auto& [customer, debt] : m_debts) // структурное связывание: пара «ключ — значение»
    {
        std::cout << "    " << customer << ": " << debt << '\n';
    }
}

} // namespace campus_vending
