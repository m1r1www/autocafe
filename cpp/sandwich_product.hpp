#pragma once
#include "base_product.hpp"
namespace cafe {
class SandwichProduct final : public BaseProduct {
    std::string filling_;
public:
    SandwichProduct(int id, std::string name, Rubles price, int stock, int shelfLife, std::string filling);
    Category category() const override { return Category::Sandwiches; }
    std::string kind() const override { return "sandwich"; }
    std::string details() const override;
    const std::string& filling() const { return filling_; }
};
}
