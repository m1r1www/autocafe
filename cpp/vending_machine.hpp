#pragma once
#include "file_storage.hpp"
#include "stock_batch.hpp"
#include <vector>
#include <memory>
#include <string>
#include <ostream>
#include <array>

namespace cafe {
class VendingMachine {
    FileStorage storage_;
    std::vector<std::shared_ptr<BaseProduct>> products_;
    std::vector<Ingredient> ingredients_;
    std::vector<Sale> sales_;
    std::vector<StockBatch> productBatches_;
    std::vector<StockBatch> ingredientBatches_;
    long long cash_{530000}, revenue_{};
    std::array<int, 11> denominations_{{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
    bool working_{true};
    void saveAll() const;
    bool makeChange(long long amount, std::array<int, 11>& counts) const;
    void addBanknotes(long long amount, std::array<int, 11>& counts) const;
    void addChangeBanknotes(long long amount, std::array<int, 11>& counts) const;
    void refreshProductStock();
    void refreshIngredientStock();
    int availableIngredientAmount(std::size_t index) const;
    bool consumeBatches(std::vector<StockBatch>& batches, int ownerId, int amount);
public:
    explicit VendingMachine(FileStorage storage = FileStorage{});
    const auto& products() const { return products_; }
    const auto& ingredients() const { return ingredients_; }
    const auto& sales() const { return sales_; }
    bool working() const { return working_; }
    long long revenue() const { return revenue_; }
    long long cash() const { return cash_; }
    std::vector<std::shared_ptr<BaseProduct>> byCategory(Category c) const;
    bool buy(int id, Rubles paid, std::string& message);
    void restockProduct(int id, int amount, const std::string& expiryDate);
    void restockIngredient(std::size_t index, int amount, const std::string& expiryDate);
    void setPrice(int id, Rubles price);
    void setWorking(bool value);
    void addChange(Rubles amount);
    const std::array<int, 11>& denominations() const { return denominations_; }
    void printFinancialReport(std::ostream& out, const std::string& from, const std::string& to) const;
    void printSalesRanking(std::ostream& out) const;
    void addProduct(std::shared_ptr<BaseProduct> p);
    void addIngredient(Ingredient i);
    int removeExpired();
    int expiredBatchCount() const;
    void printSales(std::ostream& out) const;
    void printProducts(std::ostream& out) const;
    void printIngredients(std::ostream& out) const;
    void printStock(std::ostream& out) const;
    void printBatches(std::ostream& out) const;
    long long withdrawRevenue();
};
std::string currentDate();
std::string dateAfterDays(int days);
bool isValidDate(const std::string& date);
}
