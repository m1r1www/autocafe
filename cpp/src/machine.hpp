#pragma once
#include "storage.hpp"
#include <optional>
namespace cafe {
class VendingMachine {
 FileStorage storage_; std::vector<std::shared_ptr<BaseProduct>> products_; std::vector<Ingredient> ingredients_; std::vector<Sale> sales_;
 long long cash_{10000}, revenue_{}; bool working_{true}; int day_{1};
 void saveAll() const;
public:
 explicit VendingMachine(FileStorage storage = FileStorage{});
 const auto& products() const { return products_; } const auto& ingredients() const { return ingredients_; }
 const auto& sales() const { return sales_; } bool working() const { return working_; }
 long long revenue() const { return revenue_; } long long cash() const { return cash_; }
 std::vector<std::shared_ptr<BaseProduct>> byCategory(Category c) const;
 bool buy(int id, Rubles paid, std::string& message);
 void restockProduct(int id,int amount); void restockIngredient(std::size_t index,int amount);
 void setPrice(int id,Rubles price); void setWorking(bool value); void addChange(Rubles amount);
 void addProduct(std::shared_ptr<BaseProduct> p); void addIngredient(Ingredient i);
 void removeExpired(); void printSales(std::ostream& out) const; void printStock(std::ostream& out) const;
 void withdrawRevenue(); void advanceDay();
};
}
