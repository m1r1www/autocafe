#pragma once

#include "vending_machine.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

namespace campus_vending
{

inline constexpr std::size_t MAX_MACHINES = 8; // сколько автоматов можно закрепить за одним оператором

// Оператор агрегирует автоматы: хранит слабые ссылки и не владеет ими.
class MachineOperator
{
private:
    std::string m_name{};
    std::array<std::weak_ptr<VendingMachine>, MAX_MACHINES> m_machines{};
    std::size_t m_machineCount{ 0 };

    [[nodiscard]] bool CheckAssigned(const std::shared_ptr<VendingMachine>& machine) const;

public:
    explicit MachineOperator(std::string_view name);
    MachineOperator(std::string_view name, const std::shared_ptr<VendingMachine>& machine);
    ~MachineOperator() noexcept;

    bool Assign(const std::shared_ptr<VendingMachine>& machine);
    bool Unassign(const std::shared_ptr<VendingMachine>& machine);
    [[nodiscard]] bool IsAssigned(const std::shared_ptr<VendingMachine>& machine) const;

    bool LoadIngredient(const std::shared_ptr<VendingMachine>& machine, std::string_view name,
                        int capacity, int amount, int expiryDay);
    bool Restock(const std::shared_ptr<VendingMachine>& machine, std::string_view name, int amount);
    bool AddCups(const std::shared_ptr<VendingMachine>& machine, int count);
    bool AddChange(const std::shared_ptr<VendingMachine>& machine, int amount);
    bool StartMaintenance(const std::shared_ptr<VendingMachine>& machine);
    bool FinishMaintenance(const std::shared_ptr<VendingMachine>& machine);

    void PrintInfo() const;
};

} // namespace campus_vending
