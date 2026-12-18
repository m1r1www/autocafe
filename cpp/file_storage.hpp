#pragma once
#include "base_product.hpp"
#include "coffee_product.hpp"
#include "snack_product.hpp"
#include "sandwich_product.hpp"
#include "instant_meal_product.hpp"
#include "ingredient.hpp"
#include "stock_batch.hpp"
#include "payment.hpp"
#include <filesystem>
#include <memory>
#include <vector>
#include <string>
namespace cafe {
class FileStorage {
    std::filesystem::path dir_;
public:
    explicit FileStorage(std::filesystem::path dir = "data") : dir_(std::move(dir)) {}
    void ensure() const;
    bool loadProducts(std::vector<std::shared_ptr<BaseProduct>>& products) const;
    void saveProducts(const std::vector<std::shared_ptr<BaseProduct>>& products) const;
    bool loadIngredients(std::vector<Ingredient>& items) const;
    void saveIngredients(const std::vector<Ingredient>& items) const;
    bool loadProductBatches(std::vector<StockBatch>& batches) const;
    void saveProductBatches(const std::vector<StockBatch>& batches) const;
    bool loadIngredientBatches(std::vector<StockBatch>& batches) const;
    void saveIngredientBatches(const std::vector<StockBatch>& batches) const;
    bool loadSales(std::vector<Sale>& sales) const;
    void appendSale(const Sale& sale) const;
    bool loadMachine(long long& cash, long long& revenue, bool& working) const;
    void saveMachine(long long cash, long long revenue, bool working) const;
    bool loadDenominations(std::vector<int>& counts) const;
    void saveDenominations(const std::vector<int>& counts) const;
    bool loadPasswordHash(std::string& hash) const;
    void savePasswordHash(const std::string& hash) const;
};
std::string hashPassword(const std::string& password);
}
