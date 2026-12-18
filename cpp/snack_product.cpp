#include "snack_product.hpp"
namespace cafe {
SnackProduct::SnackProduct(int id, std::string name, Rubles price, int stock, int shelfLife, int weight)
    : BaseProduct(id, std::move(name), price, stock, shelfLife), weight_(weight) {}
std::string SnackProduct::details() const { return "вес " + std::to_string(weight_) + " г"; }
}
