#pragma once
#include "base_product.hpp"
namespace cafe {
class SnackProduct final : public BaseProduct {
    int weight_;
public:
    SnackProduct(int id, std::string name, Rubles price, int stock, int shelfLife, int weight);
    Category category() const override { return Category::Snacks; }
    std::string kind() const override { return "snack"; }
    std::string details() const override;
    int weight() const { return weight_; }
};
}
