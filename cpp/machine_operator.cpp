#include "machine_operator.hpp"

#include <algorithm>
#include <iostream>
#include <ranges>

namespace campus_vending
{

MachineOperator::MachineOperator(std::string_view name)
    : m_name{ name }
{
    std::cout << "[MachineOperator] создан: " << m_name << " (автоматов нет)\n";
}

MachineOperator::MachineOperator(std::string_view name, const std::shared_ptr<VendingMachine>& machine)
    : m_name{ name }
{
    std::cout << "[MachineOperator] создан: " << m_name << '\n';
    Assign(machine);
}

MachineOperator::~MachineOperator() noexcept
{
    std::cout << "[MachineOperator] уничтожается: " << m_name << " (автоматы не удаляются)\n";
}

bool MachineOperator::IsAssigned(const std::shared_ptr<VendingMachine>& machine) const
{
    if (!machine) return false;

    // lock() у погасшей ссылки возвращает пустой указатель, он не равен непустому machine.
    return std::ranges::any_of(m_machines, [&machine](const auto& weakMachine) {
        return weakMachine.lock() == machine;
    });
}

bool MachineOperator::CheckAssigned(const std::shared_ptr<VendingMachine>& machine) const
{
    if (!IsAssigned(machine))
    {
        std::cout << "[MachineOperator] ОТКАЗ: автомат не закреплён за оператором " << m_name << '\n';
        return false;
    }
    return true;
}

bool MachineOperator::Assign(const std::shared_ptr<VendingMachine>& machine)
{
    if (!machine || IsAssigned(machine)) return false;

    m_machines.push_back(machine);
    std::cout << "[MachineOperator] " << m_name << " закреплён за автоматом '" << machine->GetName() << "'\n";
    return true;
}

bool MachineOperator::Unassign(const std::shared_ptr<VendingMachine>& machine)
{
    if (!machine) return false;

    // remove_if переносит оставшиеся автоматы в начало, а erase удаляет хвост.
    const auto removed = std::ranges::remove_if(m_machines, [&machine](const auto& weakMachine) {
        const auto current = weakMachine.lock();
        return !current || current == machine;
    });
    const bool wasRemoved = !removed.empty();
    m_machines.erase(removed.begin(), removed.end());
    return wasRemoved;
}

bool MachineOperator::LoadIngredient(const std::shared_ptr<VendingMachine>& machine, std::string_view name,
                                     int capacity, int amount, int expiryDay)
{
    return CheckAssigned(machine) && machine->LoadIngredient(name, capacity, amount, expiryDay);
}

bool MachineOperator::Restock(const std::shared_ptr<VendingMachine>& machine, std::string_view name, int amount)
{
    return CheckAssigned(machine) && machine->Restock(name, amount);
}

bool MachineOperator::AddCups(const std::shared_ptr<VendingMachine>& machine, int count)
{
    return CheckAssigned(machine) && machine->AddCups(count);
}

bool MachineOperator::AddChange(const std::shared_ptr<VendingMachine>& machine, int amount)
{
    return CheckAssigned(machine) && machine->AddChange(amount);
}

bool MachineOperator::StartMaintenance(const std::shared_ptr<VendingMachine>& machine)
{
    return CheckAssigned(machine) && machine->SwitchToMaintenance();
}

bool MachineOperator::FinishMaintenance(const std::shared_ptr<VendingMachine>& machine)
{
    return CheckAssigned(machine) && machine->SwitchToWorking();
}

void MachineOperator::PrintInfo() const
{
    // Только живые автоматы: преобразуем слабые ссылки в shared_ptr и отбрасываем пустые.
    auto alive = m_machines
        | std::views::transform([](const auto& weakMachine) { return weakMachine.lock(); })
        | std::views::filter([](const auto& machine) { return machine != nullptr; });

    std::cout << "  Оператор " << m_name << ", автоматы:\n";
    for (const auto& machine : alive)
    {
        std::cout << "    - " << machine->GetName() << '\n';
    }
    std::cout << "    всего живых автоматов: "
              << std::ranges::count_if(m_machines, [](const auto& weakMachine) { return !weakMachine.expired(); })
              << '\n';
}

} // namespace campus_vending
