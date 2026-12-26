#pragma once
#include "base_product.hpp"
namespace cafe {
class InstantMealProduct final : public BaseProduct {
    int minutes_;
public:
    InstantMealProduct(int id, std::string name, Rubles price, int stock, int shelfLife, int minutes);
    Category category() const override { return Category::Meals; }
    std::string kind() const override { return "meal"; }
    std::string details() const override;
    int minutes() const { return minutes_; }
};
}
