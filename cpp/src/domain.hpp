#pragma once
#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace cafe {
class Rubles {
    std::int64_t kopecks_{};
public:
    Rubles() = default;
    explicit Rubles(std::int64_t rubles) : kopecks_(rubles * 100) {}
    static Rubles fromKopecks(std::int64_t value) { Rubles r; r.kopecks_ = value; return r; }
    std::int64_t kopecks() const { return kopecks_; }
    std::int64_t whole() const { return kopecks_ / 100; }
    bool positive() const { return kopecks_ > 0; }
    friend Rubles operator+(Rubles a, Rubles b) { return fromKopecks(a.kopecks_ + b.kopecks_); }
    friend Rubles operator-(Rubles a, Rubles b) { return fromKopecks(a.kopecks_ - b.kopecks_); }
    friend bool operator<(Rubles a, Rubles b) { return a.kopecks_ < b.kopecks_; }
    friend bool operator>=(Rubles a, Rubles b) { return a.kopecks_ >= b.kopecks_; }
    friend std::ostream& operator<<(std::ostream& out, Rubles r) {
        return out << r.kopecks_ / 100 << ',' << std::setw(2) << std::setfill('0') << std::llabs(r.kopecks_ % 100) << std::setfill(' ') << " руб.";
    }
};

enum class Category { Drinks, Snacks, Sandwiches, Meals };
inline std::string categoryName(Category c) {
    switch (c) { case Category::Drinks: return "Напитки"; case Category::Snacks: return "Снеки"; case Category::Sandwiches: return "Сэндвичи"; default: return "Готовая еда"; }
}
inline Category categoryFromInt(int n) { return n == 0 ? Category::Drinks : n == 1 ? Category::Snacks : n == 2 ? Category::Sandwiches : Category::Meals; }

class BaseProduct {
protected:
    int id_{}; std::string name_; Rubles price_; int stock_{}; int shelfLifeDays_{};
public:
    BaseProduct(int id, std::string name, Rubles price, int stock, int shelfLife)
        : id_(id), name_(std::move(name)), price_(price), stock_(stock), shelfLifeDays_(shelfLife) {}
    virtual ~BaseProduct() = default;
    int id() const { return id_; } const std::string& name() const { return name_; }
    Rubles price() const { return price_; } int stock() const { return stock_; }
    int shelfLife() const { return shelfLifeDays_; }
    void setPrice(Rubles p) { price_ = p; }
    void restock(int amount) { if (amount > 0) stock_ += amount; }
    bool available() const { return stock_ > 0; }
    void sellOne() { if (stock_ > 0) --stock_; }
    virtual Category category() const = 0;
    virtual std::string kind() const = 0;
    virtual std::string details() const = 0;
    virtual int coffeeUnits() const { return 0; }
    virtual int waterUnits() const { return 0; }
    virtual int milkUnits() const { return 0; }
    virtual int cups() const { return 0; }
};
class CoffeeProduct final : public BaseProduct {
    int coffee_, water_, milk_, cup_;
public:
    CoffeeProduct(int id, std::string n, Rubles p, int s, int life, int coffee, int water, int milk, int cup)
      : BaseProduct(id,std::move(n),p,s,life), coffee_(coffee),water_(water),milk_(milk),cup_(cup) {}
    Category category() const override { return Category::Drinks; }
    std::string kind() const override { return "coffee"; }
    std::string details() const override { return "кофе " + std::to_string(coffee_) + " г, вода " + std::to_string(water_) + " мл, молоко " + std::to_string(milk_) + " мл"; }
    int coffeeUnits() const override { return coffee_; } int waterUnits() const override { return water_; }
    int milkUnits() const override { return milk_; } int cups() const override { return cup_; }
};
class SnackProduct final : public BaseProduct {
    int weight_;
public:
    SnackProduct(int id,std::string n,Rubles p,int s,int life,int weight):BaseProduct(id,std::move(n),p,s,life),weight_(weight){}
    Category category() const override { return Category::Snacks; } std::string kind() const override { return "snack"; }
    std::string details() const override { return "вес " + std::to_string(weight_) + " г"; }
    int weight() const { return weight_; }
};
class SandwichProduct final : public BaseProduct {
    std::string filling_;
public:
    SandwichProduct(int id,std::string n,Rubles p,int s,int life,std::string filling):BaseProduct(id,std::move(n),p,s,life),filling_(std::move(filling)){}
    Category category() const override { return Category::Sandwiches; } std::string kind() const override { return "sandwich"; }
    std::string details() const override { return "начинка: " + filling_; }
    const std::string& filling() const { return filling_; }
};
class InstantMealProduct final : public BaseProduct {
    int minutes_;
public:
    InstantMealProduct(int id,std::string n,Rubles p,int s,int life,int minutes):BaseProduct(id,std::move(n),p,s,life),minutes_(minutes){}
    Category category() const override { return Category::Meals; } std::string kind() const override { return "meal"; }
    std::string details() const override { return "приготовление " + std::to_string(minutes_) + " мин."; }
    int minutes() const { return minutes_; }
};
struct Ingredient { std::string name; int amount{}; std::string unit; int expiryDay{}; };
struct Sale { std::string date; std::string product; Rubles price; Rubles paid; Rubles change; };
}
