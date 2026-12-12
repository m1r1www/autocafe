#pragma once

#include "ingredient.hpp"

#include <array>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace campus_vending
{

class MachineOperator;
class BaseProduct;

enum class MachineState
{
    eWorking,
    eBroken,
    eMaintenance
};

enum class OrderResult
{
    eOk,
    eMachineNotWorking,
    eInvalidOrder,
    eIngredientMissing,
    eIngredientExpired,
    eIngredientShortage,
    eNoCups,
    eInsufficientPayment,
    eNoChange
};

[[nodiscard]] std::string_view ToString(MachineState state);
[[nodiscard]] std::string_view ToString(OrderResult result);

// Размеры массивов автомата. Контейнеры стандартной библиотеки не используются: данные лежат в массивах
// фиксированного размера, а число занятых элементов хранится в отдельном счётчике.
inline constexpr std::size_t MAX_INGREDIENTS = 16;
inline constexpr std::size_t MAX_PRODUCTS = 32;
inline constexpr std::size_t MAX_JOURNAL_ENTRIES = 64;
inline constexpr std::size_t MAX_RECIPE_LINES = 8;

// Рецепт: массив строк «название ингредиента — количество».
class Recipe
{
public:
    struct Line
    {
        std::string ingredient{};
        int amount{ 0 };
    };

private:
    std::array<Line, MAX_RECIPE_LINES> m_lines{};
    std::size_t m_size{ 0 };

public:
    Recipe() = default;

    Recipe(std::initializer_list<Line> lines)
    {
        if (lines.size() > MAX_RECIPE_LINES)
        {
            throw std::length_error{ "В рецепте слишком много строк" };
        }
        for (const Line& line : lines)
        {
            m_lines[m_size] = line;
            ++m_size;
        }
    }

    [[nodiscard]] std::size_t Size() const noexcept
    {
        return m_size;
    }

    [[nodiscard]] const Line& operator[](std::size_t index) const
    {
        if (index >= m_size)
        {
            throw std::out_of_range{ "Нет такой строки рецепта" };
        }
        return m_lines[index];
    }
};

// Автомат: хранит ингредиенты (композиция), стаканы и размен, принимает заказы, ведёт журнал.
// Следит за правилами: заказ только в рабочем состоянии; нет ингредиента, стакана, оплаты или размена — отказ;
// из «неисправен» нельзя сразу в «работает»; в штатном сценарии обслуживание выполняет оператор.
class VendingMachine
{
private:

    std::string m_name{};
    MachineState m_state{ MachineState::eMaintenance }; // новый автомат ждёт загрузки оператором
    std::array<std::unique_ptr<Ingredient>, MAX_INGREDIENTS> m_ingredients{}; // композиция: автомат единолично владеет ингредиентами
    std::size_t m_ingredientCount{ 0 };
    std::array<std::string, MAX_JOURNAL_ENTRIES> m_journal{};
    std::size_t m_journalCount{ 0 };
    std::array<std::shared_ptr<BaseProduct>, MAX_PRODUCTS> m_products{};
    std::size_t m_productCount{ 0 };
    int m_cups{ 0 };
    int m_changeBox{ 0 };
    int m_revenue{ 0 };
    int m_day{ 0 };

    [[nodiscard]] Ingredient* FindMutable(std::string_view name);
    [[nodiscard]] BaseProduct* LocateProduct(std::string_view name) const;
    void AddJournalEntry(std::string entry);
    OrderResult Reject(std::string_view drinkName, int price, OrderResult result, std::string_view detail = {});

public:
    VendingMachine(std::string_view name, int day);
    ~VendingMachine() noexcept;

    // Операции обслуживания доступны через публичный API и сами проверяют состояние автомата.
    // MachineOperator дополнительно проверяет, закреплён ли за ним этот автомат.
    bool LoadIngredient(std::string_view name, int capacity, int amount, int expiryDay);
    bool Restock(std::string_view name, int amount);
    bool AddCups(int count);
    bool AddChange(int amount);
    bool SwitchToMaintenance();
    bool SwitchToWorking();

    // Каталог готовых товаров: напитки, снеки и блюда быстрого приготовления.
    bool AddProduct(const std::shared_ptr<BaseProduct>& product);
    [[nodiscard]] const BaseProduct* FindProduct(std::string_view name) const;
    [[nodiscard]] const BaseProduct* FindProduct(int inventoryNumber) const;
    bool SellProduct(std::string_view name, int paid);
    void PrintProducts() const;

    // Оформить заказ напитка по рецепту: проверки, оплата, сдача, списание, журнал.
    OrderResult OrderDrink(std::string_view drinkName, const Recipe& recipe, int price, int paid);

    // Автомат сам переходит в «неисправен» при сбое.
    void ReportFault();

    void AdvanceDay(int days);

    [[nodiscard]] const Ingredient* FindIngredient(std::string_view name) const;

    void PrintState() const;
    void PrintJournal() const;

    [[nodiscard]] std::string_view GetName() const
    {
        return m_name;
    }

    [[nodiscard]] MachineState GetState() const
    {
        return m_state;
    }

    [[nodiscard]] int GetDay() const
    {
        return m_day;
    }

    [[nodiscard]] int GetCups() const
    {
        return m_cups;
    }

    [[nodiscard]] int GetChangeBox() const
    {
        return m_changeBox;
    }

    [[nodiscard]] int GetRevenue() const
    {
        return m_revenue;
    }

    [[nodiscard]] std::size_t GetIngredientCount() const noexcept
    {
        return m_ingredientCount;
    }

    [[nodiscard]] std::size_t GetJournalSize() const noexcept
    {
        return m_journalCount;
    }
};

} // namespace campus_vending
