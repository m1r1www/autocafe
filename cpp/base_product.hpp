#pragma once
#include "rubles.hpp"
#include <memory>
#include <string>
#include <utility>

namespace cafe {
enum class Category { Drinks, Snacks, Sandwiches, Meals };
inline std::string categoryName(Category category) {
    switch (category) {
    case Category::Drinks: return "Напитки";
    case Category::Snacks: return "Снеки";
    case Category::Sandwiches: return "Сэндвичи";
    default: return "Готовая еда";
    }
}

class BaseProduct {
protected:
    int id_{};
    std::string name_;
    Rubles price_;
    int stock_{};
    int shelfLifeDays_{};
public:
    BaseProduct(int id, std::string name, Rubles price, int stock, int shelfLife);
    virtual ~BaseProduct() = default;
    int id() const { return id_; }
    void setId(int id) { id_ = id; }
    const std::string& name() const { return name_; }
    Rubles price() const { return price_; }
    int stock() const { return stock_; }
    int shelfLife() const { return shelfLifeDays_; }
    void setPrice(Rubles price) { price_ = price; }
    void restock(int amount);
    void setStock(int amount);
    bool available() const { return stock_ > 0; }
    void sellOne();
    virtual Category category() const = 0;
    virtual std::string kind() const = 0;
    virtual std::string details() const = 0;
    virtual int coffeeUnits() const { return 0; }
    virtual int waterUnits() const { return 0; }
    virtual int milkUnits() const { return 0; }
    virtual int cups() const { return 0; }
};
}
