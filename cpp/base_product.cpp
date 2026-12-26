#include "base_product.hpp"
#include <stdexcept>
namespace cafe {
BaseProduct::BaseProduct(int id, std::string name, Rubles price, int stock, int shelfLife)
    : id_(id), name_(std::move(name)), price_(price), stock_(stock), shelfLifeDays_(shelfLife) {
    if (id_ <= 0 || name_.empty() || !price_.positive() || stock_ < 0 || shelfLifeDays_ < 0)
        throw std::invalid_argument("Некорректные параметры товара");
}
void BaseProduct::restock(int amount) {
    if (amount <= 0) throw std::invalid_argument("Количество для пополнения должно быть положительным");
    stock_ += amount;
}
void BaseProduct::setStock(int amount) {
    if (amount < 0) throw std::invalid_argument("Остаток не может быть отрицательным");
    stock_ = amount;
}
void BaseProduct::sellOne() {
    if (stock_ <= 0) throw std::runtime_error("Товар закончился");
    --stock_;
}
}
