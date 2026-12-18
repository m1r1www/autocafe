#pragma once
#include "base_product.hpp"
namespace cafe {
class CoffeeProduct final : public BaseProduct {
    int coffee_, water_, milk_, cup_;
public:
    CoffeeProduct(int id, std::string name, Rubles price, int stock, int shelfLife,
                  int coffee, int water, int milk, int cup);
    Category category() const override { return Category::Drinks; }
    std::string kind() const override { return "coffee"; }
    std::string details() const override;
    int coffeeUnits() const override { return coffee_; }
    int waterUnits() const override { return water_; }
    int milkUnits() const override { return milk_; }
    int cups() const override { return cup_; }
};
}
