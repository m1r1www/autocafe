#pragma once
#include "coffee_product.hpp"
#include "snack_product.hpp"
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
namespace campus_vending {
class ILendable {
public:
    virtual ~ILendable() noexcept = default;
    virtual void Lend(std::string_view customer) = 0;
    virtual void Return() = 0;
    [[nodiscard]] virtual bool IsAvailable() const noexcept = 0;
};
class LendableCoffee final : public CoffeeProduct, public ILendable {
    bool m_available{true};
public:
    LendableCoffee(std::string_view name, int price, int stock, int volumeMl, bool hasMilk);
    void Lend(std::string_view customer) override;
    void Return() override;
    [[nodiscard]] bool IsAvailable() const noexcept override { return m_available; }
    [[nodiscard]] std::string_view GetName() const { return "Кофе в возвратном стакане"; }
    [[nodiscard]] std::unique_ptr<BaseProduct> Clone() const override;
};
class LendableSnack final : public SnackProduct, public ILendable {
    bool m_available{true};
public:
    LendableSnack(std::string_view name, int price, int stock, int weightGrams);
    void Lend(std::string_view customer) override;
    void Return() override;
    [[nodiscard]] bool IsAvailable() const noexcept override { return m_available; }
    [[nodiscard]] std::string_view GetName() const { return "Перекус в возвратном контейнере"; }
    [[nodiscard]] std::unique_ptr<BaseProduct> Clone() const override;
};
void IssueToCustomer(ILendable& item, std::string_view customer);
class IPricePolicy {
public:
    virtual ~IPricePolicy() noexcept = default;
    [[nodiscard]] virtual int Calculate(int basePrice) const = 0;
};
class RegularPricePolicy final : public IPricePolicy {
public: [[nodiscard]] int Calculate(int basePrice) const override;
};
class StudentPricePolicy final : public IPricePolicy {
public: [[nodiscard]] int Calculate(int basePrice) const override;
};
class PriceCalculator {
    std::unique_ptr<IPricePolicy> m_policy;
public:
    explicit PriceCalculator(std::unique_ptr<IPricePolicy> policy);
    PriceCalculator(PriceCalculator&&) noexcept = default;
    PriceCalculator& operator=(PriceCalculator&&) noexcept = default;
    PriceCalculator(const PriceCalculator&) = delete;
    PriceCalculator& operator=(const PriceCalculator&) = delete;
    ~PriceCalculator() noexcept = default;
    void SetPolicy(std::unique_ptr<IPricePolicy> policy);
    [[nodiscard]] int Calculate(int basePrice) const;
};
class ProductUnavailableError : public std::runtime_error {
public: explicit ProductUnavailableError(std::string_view name);
};
class PaymentRequiredError : public std::runtime_error {
public: PaymentRequiredError(int required, int paid);
};
int SellWithPolicy(BaseProduct& product, int paid, const PriceCalculator& calculator);
}
