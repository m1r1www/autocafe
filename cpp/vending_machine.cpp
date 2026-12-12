#include "vending_machine.hpp"
#include "base_product.hpp"

#include <iostream>

namespace campus_vending
{

std::string_view ToString(MachineState state)
{
    switch (state)
    {
    case MachineState::eWorking:
        return "работает";
    case MachineState::eBroken:
        return "неисправен";
    case MachineState::eMaintenance:
        return "на обслуживании";
    }
    return "неизвестно";
}

std::string_view ToString(OrderResult result)
{
    switch (result)
    {
    case OrderResult::eOk:
        return "заказ выполнен";
    case OrderResult::eMachineNotWorking:
        return "заказ принимается только в рабочем состоянии";
    case OrderResult::eInvalidOrder:
        return "некорректный заказ";
    case OrderResult::eIngredientMissing:
        return "ингредиент отсутствует в автомате";
    case OrderResult::eIngredientExpired:
        return "ингредиент просрочен";
    case OrderResult::eIngredientShortage:
        return "недостаточно ингредиента";
    case OrderResult::eNoCups:
        return "нет стаканов, выдача без стакана недопустима";
    case OrderResult::eInsufficientPayment:
        return "внесённая сумма меньше цены, оплата не принята";
    case OrderResult::eNoChange:
        return "недостаточно размена";
    }
    return "неизвестно";
}

VendingMachine::VendingMachine(std::string_view name, int day)
    : m_name{ name }
    , m_day{ day }
{
    std::cout << "  [VendingMachine] создан: " << m_name << " (состояние: " << ToString(m_state) << ")\n";
}

VendingMachine::~VendingMachine() noexcept
{
    std::cout << "  [VendingMachine] уничтожается: " << m_name << '\n';

    // Массив уничтожил бы элементы с конца; освобождаем их в порядке добавления.
    for (auto& product : m_products)
    {
        product.reset();
    }
    for (auto& ingredient : m_ingredients)
    {
        ingredient.reset();
    }
}

const Ingredient* VendingMachine::FindIngredient(std::string_view name) const
{
    for (std::size_t i = 0; i < m_ingredientCount; ++i)
    {
        if (m_ingredients[i]->GetName() == name) return m_ingredients[i].get();
    }
    return nullptr;
}

Ingredient* VendingMachine::FindMutable(std::string_view name)
{
    for (std::size_t i = 0; i < m_ingredientCount; ++i)
    {
        if (m_ingredients[i]->GetName() == name) return m_ingredients[i].get();
    }
    return nullptr;
}

// Товар по названию; указатель на объект не меняется, пока товар лежит в каталоге.
BaseProduct* VendingMachine::LocateProduct(std::string_view name) const
{
    for (std::size_t i = 0; i < m_productCount; ++i)
    {
        if (m_products[i]->GetName() == name) return m_products[i].get();
    }
    return nullptr;
}

// Журнал хранит последние MAX_JOURNAL_ENTRIES записей: при переполнении самая старая вытесняется.
void VendingMachine::AddJournalEntry(std::string entry)
{
    if (m_journalCount == m_journal.size())
    {
        for (std::size_t i = 1; i < m_journalCount; ++i)
        {
            m_journal[i - 1] = std::move(m_journal[i]);
        }
        --m_journalCount;
    }
    m_journal[m_journalCount] = std::move(entry);
    ++m_journalCount;
}


bool VendingMachine::AddProduct(const std::shared_ptr<BaseProduct>& product)
{
    if (!product)
    {
        return false;
    }
    for (std::size_t i = 0; i < m_productCount; ++i)
    {
        if (m_products[i]->GetInventoryNumber() == product->GetInventoryNumber())
        {
            std::cout << "  [VendingMachine] товар уже есть в каталоге: " << product->GetName() << '\n';
            return false;
        }
    }
    if (m_productCount == m_products.size())
    {
        std::cout << "  [VendingMachine] ОТКАЗ: каталог заполнен, товар не добавлен: " << product->GetName() << '\n';
        return false;
    }
    m_products[m_productCount] = product;
    ++m_productCount;
    std::cout << "  [VendingMachine] в каталог добавлен: " << product->GetName() << '\n';
    return true;
}

const BaseProduct* VendingMachine::FindProduct(std::string_view name) const
{
    return LocateProduct(name);
}

const BaseProduct* VendingMachine::FindProduct(int inventoryNumber) const
{
    for (std::size_t i = 0; i < m_productCount; ++i)
    {
        if (m_products[i]->GetInventoryNumber() == inventoryNumber) return m_products[i].get();
    }
    return nullptr;
}

bool VendingMachine::SellProduct(std::string_view name, int paid)
{
    if (m_state != MachineState::eWorking)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: автомат не работает\n";
        return false;
    }

    BaseProduct* product = LocateProduct(name);
    if (product == nullptr || product->GetStock() <= 0)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: товар отсутствует или закончился: " << name << '\n';
        return false;
    }

    const int price = product->GetPrice();
    if (paid < price)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: недостаточно денег, цена " << price << ", внесено " << paid << '\n';
        return false;
    }

    const int change = paid - price;
    if (change > m_changeBox)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: недостаточно размена, сдача " << change
                  << ", в кассете " << m_changeBox << '\n';
        return false;
    }

    // Списываем товар и деньги только после всех проверок.
    if (!product->SellOne())
    {
        return false;
    }
    m_changeBox -= change;
    m_revenue += price;
    AddJournalEntry("товар «" + std::string(name) + "» выдан за " + std::to_string(price) +
                    " руб., сдача " + std::to_string(change) + " руб.");
    std::cout << "  [VendingMachine] выдан товар: " << name << ", сдача " << change << " руб.\n";
    return true;
}

void VendingMachine::PrintProducts() const
{
    std::cout << "  Каталог товаров (" << m_productCount << "):\n";
    for (std::size_t i = 0; i < m_productCount; ++i)
    {
        std::cout << "    - " << m_products[i]->Describe() << '\n';
    }
}

OrderResult VendingMachine::Reject(std::string_view drinkName, int price, OrderResult result, std::string_view detail)
{
    std::string reason(ToString(result));
    if (!detail.empty())
    {
        reason += ": " + std::string(detail);
    }

    std::cout << "  [VendingMachine] ОТКАЗ: " << reason << '\n';
    AddJournalEntry("день " + std::to_string(m_day) + ": " + std::string(drinkName) + ", " + std::to_string(price) +
                    " руб. — ОТМЕНЁН (" + reason + ")");
    return result;
}

bool VendingMachine::LoadIngredient(std::string_view name, int capacity, int amount, int expiryDay)
{
    if (m_state != MachineState::eMaintenance)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: загрузка ингредиентов возможна только в режиме обслуживания\n";
        return false;
    }

    if (FindIngredient(name) != nullptr)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: ингредиент '" << name << "' уже загружен\n";
        return false;
    }

    if (const auto status = Ingredient::Validate(capacity, amount); status != IngredientStatus::eOk)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: ингредиент '" << name << "': " << ToString(status) << '\n';
        return false;
    }

    if (m_ingredientCount == m_ingredients.size())
    {
        std::cout << "  [VendingMachine] ОТКАЗ: все " << m_ingredients.size() << " отсеков для ингредиентов заняты\n";
        return false;
    }

    // Объект создаётся и принадлежит автомату (композиция).
    m_ingredients[m_ingredientCount] = std::make_unique<Ingredient>(name, capacity, amount, expiryDay);
    ++m_ingredientCount;
    return true;
}

bool VendingMachine::Restock(std::string_view name, int amount)
{
    if (m_state != MachineState::eMaintenance)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: пополнение возможно только в режиме обслуживания\n";
        return false;
    }

    Ingredient* ingredient = FindMutable(name);
    if (ingredient == nullptr)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: ингредиент '" << name << "' не найден\n";
        return false;
    }

    return ingredient->Load(amount) == IngredientStatus::eOk;
}

bool VendingMachine::AddCups(int count)
{
    if (m_state != MachineState::eMaintenance || count <= 0)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: стаканы добавляются только в режиме обслуживания, count > 0\n";
        return false;
    }

    m_cups += count;
    return true;
}

bool VendingMachine::AddChange(int amount)
{
    if (m_state != MachineState::eMaintenance || amount <= 0)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: размен пополняется только в режиме обслуживания, amount > 0\n";
        return false;
    }

    m_changeBox += amount;
    return true;
}

bool VendingMachine::SwitchToMaintenance()
{
    if (m_state == MachineState::eMaintenance)
    {
        std::cout << "  [VendingMachine] автомат уже на обслуживании\n";
        return false;
    }

    m_state = MachineState::eMaintenance;
    std::cout << "  [VendingMachine] состояние -> " << ToString(m_state) << '\n';
    return true;
}

bool VendingMachine::SwitchToWorking()
{
    if (m_state == MachineState::eBroken)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: из «неисправен» нельзя сразу в «работает», сначала обслуживание\n";
        return false;
    }

    if (m_state == MachineState::eWorking)
    {
        std::cout << "  [VendingMachine] автомат уже работает\n";
        return false;
    }

    m_state = MachineState::eWorking;
    std::cout << "  [VendingMachine] состояние -> " << ToString(m_state) << '\n';
    return true;
}

void VendingMachine::ReportFault()
{
    if (m_state != MachineState::eWorking)
    {
        return;
    }

    m_state = MachineState::eBroken;
    std::cout << "  [VendingMachine] обнаружен сбой! состояние -> " << ToString(m_state) << '\n';
}

void VendingMachine::AdvanceDay(int days)
{
    if (days > 0)
    {
        m_day += days;
    }
}

OrderResult VendingMachine::OrderDrink(std::string_view drinkName, const Recipe& recipe, int price, int paid)
{
    std::cout << "  [VendingMachine] заказ: " << drinkName << ", цена " << price << ", внесено " << paid << '\n';

    if (m_state != MachineState::eWorking)
    {
        return Reject(drinkName, price, OrderResult::eMachineNotWorking, ToString(m_state));
    }

    if (price <= 0 || paid < 0 || recipe.Size() == 0)
    {
        return Reject(drinkName, price, OrderResult::eInvalidOrder);
    }

    for (std::size_t i = 0; i < recipe.Size(); ++i)
    {
        if (recipe[i].amount <= 0)
        {
            return Reject(drinkName, price, OrderResult::eInvalidOrder, recipe[i].ingredient);
        }
    }

    // Сначала проверяем всё, и только потом списываем (при неуспехе списания нет).
    for (std::size_t i = 0; i < recipe.Size(); ++i)
    {
        const std::string& ingredientName = recipe[i].ingredient;
        const Ingredient* ingredient = FindIngredient(ingredientName);
        if (ingredient == nullptr)
        {
            return Reject(drinkName, price, OrderResult::eIngredientMissing, ingredientName);
        }
        if (ingredient->IsExpired(m_day))
        {
            return Reject(drinkName, price, OrderResult::eIngredientExpired, ingredientName);
        }
        if (!ingredient->CanProvide(recipe[i].amount, m_day))
        {
            return Reject(drinkName, price, OrderResult::eIngredientShortage, ingredientName);
        }
    }

    if (m_cups <= 0)
    {
        return Reject(drinkName, price, OrderResult::eNoCups);
    }

    if (paid < price)
    {
        return Reject(drinkName, price, OrderResult::eInsufficientPayment);
    }

    const int change = paid - price;
    if (change > m_changeBox)
    {
        return Reject(drinkName, price, OrderResult::eNoChange,
                      "сумма " + std::to_string(paid) + " возвращена полностью");
    }

    std::cout << "  [VendingMachine] приготовление...\n";
    for (std::size_t i = 0; i < recipe.Size(); ++i)
    {
        Ingredient* ingredient = FindMutable(recipe[i].ingredient);
        if (ingredient != nullptr) ingredient->Consume(recipe[i].amount, m_day);
    }

    --m_cups;
    m_changeBox -= change;
    m_revenue += price;
    AddJournalEntry("день " + std::to_string(m_day) + ": " + std::string(drinkName) + ", " + std::to_string(price) +
                    " руб. — ВЫДАН (сдача " + std::to_string(change) + ")");

    std::cout << "  [VendingMachine] напиток выдан, сдача " << change << '\n';
    return OrderResult::eOk;
}

void VendingMachine::PrintState() const
{
    std::cout << "  Автомат '" << m_name << "': состояние: " << ToString(m_state) << ", день " << m_day << ", стаканов "
              << m_cups << ", размен " << m_changeBox << ", выручка " << m_revenue << '\n';
    for (std::size_t i = 0; i < m_ingredientCount; ++i)
    {
        m_ingredients[i]->Print(m_day);
    }
}

void VendingMachine::PrintJournal() const
{
    std::cout << "  Журнал продаж (" << m_journalCount << " зап.):\n";
    for (std::size_t i = 0; i < m_journalCount; ++i)
    {
        std::cout << "    " << m_journal[i] << '\n';
    }
}

} // namespace campus_vending
