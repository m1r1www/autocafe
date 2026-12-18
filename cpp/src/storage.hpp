#pragma once
#include "domain.hpp"
#include <filesystem>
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
    bool loadSales(std::vector<Sale>& sales) const;
    void appendSale(const Sale& sale) const;
    bool loadMachine(long long& cash, long long& revenue, bool& working) const;
    void saveMachine(long long cash, long long revenue, bool working) const;
    bool loadPasswordHash(std::string& hash) const;
    void savePasswordHash(const std::string& hash) const;
};
std::string hashPassword(const std::string& password);
}
