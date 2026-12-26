#include "instant_meal_product.hpp"
namespace cafe {
InstantMealProduct::InstantMealProduct(int id, std::string name, Rubles price, int stock, int shelfLife, int minutes)
    : BaseProduct(id, std::move(name), price, stock, shelfLife), minutes_(minutes) {}
std::string InstantMealProduct::details() const { return "приготовление " + std::to_string(minutes_) + " мин."; }
}
