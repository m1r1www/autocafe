#include "coffee_product.hpp"
namespace cafe {
CoffeeProduct::CoffeeProduct(int id, std::string name, Rubles price, int stock, int shelfLife,
                             int coffee, int water, int milk, int cup)
    : BaseProduct(id, std::move(name), price, stock, shelfLife),
      coffee_(coffee), water_(water), milk_(milk), cup_(cup) {}
std::string CoffeeProduct::details() const {
    return "кофе " + std::to_string(coffee_) + " г, вода " + std::to_string(water_) +
           " мл, молоко " + std::to_string(milk_) + " мл";
}
}
