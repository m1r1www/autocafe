#include "vending_machine.hpp"
#include "base_product.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <ranges>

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
}

std::deque<Ingredient>::const_iterator VendingMachine::FindIngredient(std::string_view name) const
{
    return std::find_if(m_ingredients.cbegin(), m_ingredients.cend(),
                        [name](const Ingredient& item) { return item.GetName() == name; });
}

std::deque<Ingredient>::iterator VendingMachine::FindMutable(std::string_view name)
{
    return std::find_if(m_ingredients.begin(), m_ingredients.end(),
                        [name](const Ingredient& item) { return item.GetName() == name; });
}


bool VendingMachine::AddProduct(const std::shared_ptr<BaseProduct>& product)
{
    if (!product)
    {
        return false;
    }
    const auto found = std::find_if(m_products.begin(), m_products.end(), [&](const auto& item) {
        return item && item->GetInventoryNumber() == product->GetInventoryNumber();
    });
    if (found != m_products.end())
    {
        std::cout << "  [VendingMachine] товар уже есть в каталоге: " << product->GetName() << '\n';
        return false;
    }
    m_products.push_back(product);
    std::cout << "  [VendingMachine] в каталог добавлен: " << product->GetName() << '\n';
    return true;
}

const BaseProduct* VendingMachine::FindProduct(std::string_view name) const
{
    const auto found = std::find_if(m_products.begin(), m_products.end(), [name](const auto& item) {
        return item && item->GetName() == name;
    });
    return found == m_products.end() ? nullptr : found->get();
}

const BaseProduct* VendingMachine::FindProduct(int inventoryNumber) const
{
    const auto found = std::find_if(m_products.begin(), m_products.end(), [inventoryNumber](const auto& item) {
        return item && item->GetInventoryNumber() == inventoryNumber;
    });
    return found == m_products.end() ? nullptr : found->get();
}

bool VendingMachine::SellProduct(std::string_view name, int paid)
{
    if (m_state != MachineState::eWorking)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: автомат не работает\n";
        return false;
    }

    const auto found = std::find_if(m_products.begin(), m_products.end(), [name](const auto& item) {
        return item && item->GetName() == name;
    });
    if (found == m_products.end() || (*found)->GetStock() <= 0)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: товар отсутствует или закончился: " << name << '\n';
        return false;
    }

    const int price = (*found)->GetPrice();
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
    if (!(*found)->SellOne())
    {
        return false;
    }
    m_changeBox -= change;
    m_revenue += price;
    m_journal.push_back("товар «" + std::string(name) + "» выдан за " + std::to_string(price) +
                        " руб., сдача " + std::to_string(change) + " руб.");
    std::cout << "  [VendingMachine] выдан товар: " << name << ", сдача " << change << " руб.\n";
    return true;
}

void VendingMachine::PrintProducts() const
{
    std::cout << "  Каталог товаров (" << m_products.size() << "):\n";
    for (const auto& product : m_products)
    {
        if (product) std::cout << "    - " << product->Describe() << '\n';
    }
}

std::span<const std::shared_ptr<BaseProduct>> VendingMachine::GetProducts() const
{
    return m_products; // окно на элементы вектора: ничего не копируется, вектор наружу не отдаётся
}

std::vector<std::shared_ptr<BaseProduct>> VendingMachine::SortedByPrice() const
{
    // Копируем указатели (не товары), чтобы не менять порядок каталога автомата.
    std::vector<std::shared_ptr<BaseProduct>> sorted;
    sorted.reserve(m_products.size());
    std::ranges::copy(m_products, std::back_inserter(sorted));

    std::ranges::sort(sorted, [](const auto& left, const auto& right) {
        if (left->GetPrice() != right->GetPrice())
        {
            return left->GetPrice() < right->GetPrice();
        }
        return left->GetName() < right->GetName();
    });
    return sorted;
}

const BaseProduct* VendingMachine::FindCheapest() const
{
    const auto found = std::ranges::min_element(m_products, [](const auto& left, const auto& right) {
        return left->GetPrice() < right->GetPrice();
    });
    return found == m_products.end() ? nullptr : found->get();
}

const BaseProduct* VendingMachine::FindMostExpensive() const
{
    const auto found = std::ranges::max_element(m_products, [](const auto& left, const auto& right) {
        return left->GetPrice() < right->GetPrice();
    });
    return found == m_products.end() ? nullptr : found->get();
}

std::vector<std::shared_ptr<BaseProduct>> VendingMachine::ProductsUpTo(int maxPrice) const
{
    std::vector<std::shared_ptr<BaseProduct>> selected;
    // maxPrice захвачен по значению: лямбда работает с копией и не зависит от параметра.
    std::ranges::copy_if(m_products, std::back_inserter(selected), [maxPrice](const auto& item) {
        return item->GetPrice() <= maxPrice;
    });
    return selected;
}

bool VendingMachine::HasSoldOut() const
{
    return std::ranges::any_of(m_products, [](const auto& item) { return item->GetStock() <= 0; });
}

std::map<std::string, int> VendingMachine::StockByCategory() const
{
    std::map<std::string, int> stock;
    // stock захвачен по ссылке: лямбда накапливает результат в локальной переменной.
    std::ranges::for_each(m_products, [&stock](const auto& item) {
        stock[std::string(item->GetCategory())] += item->GetStock();
    });
    return stock;
}

std::size_t VendingMachine::RemoveSoldOut()
{
    // std::erase_if = remove_if + erase одним вызовом; возвращает число удалённых товаров.
    return std::erase_if(m_products, [](const auto& item) { return item->GetStock() <= 0; });
}

void VendingMachine::PrintAvailableProducts() const
{
    auto available = m_products
        | std::views::filter([](const auto& item) { return item->GetStock() > 0; })
        | std::views::transform([](const auto& item) { return item->Describe(); });

    std::cout << "  В наличии:\n";
    for (const std::string& line : available)
    {
        std::cout << "    - " << line << '\n';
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
    m_journal.push_back("день " + std::to_string(m_day) + ": " + std::string(drinkName) + ", " + std::to_string(price) +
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

    if (FindIngredient(name) != m_ingredients.cend())
    {
        std::cout << "  [VendingMachine] ОТКАЗ: ингредиент '" << name << "' уже загружен\n";
        return false;
    }

    if (const auto status = Ingredient::Validate(capacity, amount); status != IngredientStatus::eOk)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: ингредиент '" << name << "': " << ToString(status) << '\n';
        return false;
    }

    // Объект создаётся на месте и принадлежит автомату (композиция).
    m_ingredients.emplace_back(name, capacity, amount, expiryDay);
    return true;
}

bool VendingMachine::Restock(std::string_view name, int amount)
{
    if (m_state != MachineState::eMaintenance)
    {
        std::cout << "  [VendingMachine] ОТКАЗ: пополнение возможно только в режиме обслуживания\n";
        return false;
    }

    auto ingredient = FindMutable(name);
    if (ingredient == m_ingredients.end())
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

OrderResult VendingMachine::CheckIngredient(std::string_view name, int amount) const
{
    const auto ingredient = FindIngredient(name);
    if (ingredient == m_ingredients.cend())
    {
        return OrderResult::eIngredientMissing;
    }
    if (ingredient->IsExpired(m_day))
    {
        return OrderResult::eIngredientExpired;
    }
    if (!ingredient->CanProvide(amount, m_day))
    {
        return OrderResult::eIngredientShortage;
    }
    return OrderResult::eOk;
}

OrderResult VendingMachine::OrderDrink(std::string_view drinkName, const Recipe& recipe, int price, int paid)
{
    std::cout << "  [VendingMachine] заказ: " << drinkName << ", цена " << price << ", внесено " << paid << '\n';

    if (m_state != MachineState::eWorking)
    {
        return Reject(drinkName, price, OrderResult::eMachineNotWorking, ToString(m_state));
    }

    if (price <= 0 || paid < 0 || recipe.empty())
    {
        return Reject(drinkName, price, OrderResult::eInvalidOrder);
    }

    const auto badLine = std::ranges::find_if(recipe, [](const auto& line) { return line.second <= 0; });
    if (badLine != recipe.end())
    {
        return Reject(drinkName, price, OrderResult::eInvalidOrder, badLine->first);
    }

    // Сначала проверяем всё, и только потом списываем (при неуспехе списания нет).
    // [this] нужен, чтобы лямбда вызвала метод автомата и увидела его ингредиенты и текущий день.
    const auto problem = std::ranges::find_if(recipe, [this](const auto& line) {
        return CheckIngredient(line.first, line.second) != OrderResult::eOk;
    });
    if (problem != recipe.end())
    {
        return Reject(drinkName, price, CheckIngredient(problem->first, problem->second), problem->first);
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
    std::ranges::for_each(recipe, [this](const auto& line) {
        const auto ingredient = FindMutable(line.first);
        if (ingredient != m_ingredients.end()) ingredient->Consume(line.second, m_day);
    });

    --m_cups;
    m_changeBox -= change;
    m_revenue += price;
    m_journal.push_back("день " + std::to_string(m_day) + ": " + std::string(drinkName) + ", " + std::to_string(price) +
                        " руб. — ВЫДАН (сдача " + std::to_string(change) + ")");

    std::cout << "  [VendingMachine] напиток выдан, сдача " << change << '\n';
    return OrderResult::eOk;
}

void VendingMachine::PrintState() const
{
    std::cout << "  Автомат '" << m_name << "': состояние: " << ToString(m_state) << ", день " << m_day << ", стаканов "
              << m_cups << ", размен " << m_changeBox << ", выручка " << m_revenue << '\n';
    for (const auto& ingredient : m_ingredients)
    {
        ingredient.Print(m_day);
    }
}

void VendingMachine::PrintJournal() const
{
    std::cout << "  Журнал продаж (" << m_journal.size() << " зап.):\n";
    for (const auto& line : m_journal)
    {
        std::cout << "    " << line << '\n';
    }
}

} // namespace campus_vending
