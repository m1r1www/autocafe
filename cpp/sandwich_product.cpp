#include "sandwich_product.hpp"
namespace cafe {
SandwichProduct::SandwichProduct(int id, std::string name, Rubles price, int stock, int shelfLife, std::string filling)
    : BaseProduct(id, std::move(name), price, stock, shelfLife), filling_(std::move(filling)) {}
std::string SandwichProduct::details() const { return "начинка: " + filling_; }
}
