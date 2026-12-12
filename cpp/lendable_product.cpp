#include "lendable_product.hpp"
#include <iostream>
#include <utility>
namespace campus_vending {
LendableCoffee::LendableCoffee(std::string_view name,int price,int stock,int volumeMl,bool hasMilk)
    : CoffeeProduct{name,price,stock,volumeMl,hasMilk} {}
void LendableCoffee::Lend(std::string_view customer) {
    if (!m_available) throw ProductUnavailableError("возвратный стакан уже выдан");
    m_available=false; std::cout<<"Выдан возвратный стакан посетителю: "<<customer<<'\n';
}
void LendableCoffee::Return() {
    if (m_available) throw std::logic_error("Стакан уже находится в автомате");
    m_available=true; std::cout<<"Возвратный стакан принят\n";
}
std::unique_ptr<BaseProduct> LendableCoffee::Clone() const { return std::make_unique<LendableCoffee>(*this); }
LendableSnack::LendableSnack(std::string_view name,int price,int stock,int weightGrams)
    : SnackProduct{name,price,stock,weightGrams} {}
void LendableSnack::Lend(std::string_view customer) {
    if (!m_available) throw ProductUnavailableError("возвратный контейнер уже выдан");
    m_available=false; std::cout<<"Выдан возвратный контейнер посетителю: "<<customer<<'\n';
}
void LendableSnack::Return() {
    if (m_available) throw std::logic_error("Контейнер уже находится в автомате");
    m_available=true; std::cout<<"Возвратный контейнер принят\n";
}
std::unique_ptr<BaseProduct> LendableSnack::Clone() const { return std::make_unique<LendableSnack>(*this); }
void IssueToCustomer(ILendable& item,std::string_view customer) {
    if (!item.IsAvailable()) throw ProductUnavailableError("возвратная упаковка недоступна");
    item.Lend(customer);
}
int RegularPricePolicy::Calculate(int price) const {
    if (price < 0) throw std::invalid_argument("Цена не может быть отрицательной");
    return price;
}
int StudentPricePolicy::Calculate(int price) const {
    if (price < 0) throw std::invalid_argument("Цена не может быть отрицательной");
    return price - price / 10;
}
PriceCalculator::PriceCalculator(std::unique_ptr<IPricePolicy> policy):m_policy{std::move(policy)} {
    if(!m_policy) throw std::invalid_argument("Политика цены не задана");
}
void PriceCalculator::SetPolicy(std::unique_ptr<IPricePolicy> policy) {
    if (!policy) throw std::invalid_argument("Новая политика цены не задана");
    m_policy = std::move(policy);
}
int PriceCalculator::Calculate(int price) const { return m_policy->Calculate(price); }
ProductUnavailableError::ProductUnavailableError(std::string_view name)
    :std::runtime_error{"товар или упаковка недоступны: "+std::string(name)} {}
PaymentRequiredError::PaymentRequiredError(int required,int paid)
    :std::runtime_error{"недостаточная оплата: требуется "+std::to_string(required)+
                        " руб., внесено "+std::to_string(paid)+" руб."} {}
int SellWithPolicy(BaseProduct& product,int paid,const PriceCalculator& calculator) {
    if(product.GetStock()<=0) throw ProductUnavailableError(product.GetName());
    const int price=calculator.Calculate(product.GetPrice());
    if(paid<price) throw PaymentRequiredError(price,paid);
    if(!product.SellOne()) throw ProductUnavailableError(product.GetName());
    return price;
}
}
