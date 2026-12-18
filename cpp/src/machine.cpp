#include "machine.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace cafe {
namespace { std::string today(){ auto t=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()); std::tm tm{};
#ifdef _WIN32
 localtime_s(&tm,&t);
#else
 localtime_r(&t,&tm);
#endif
 std::ostringstream s;s<<std::put_time(&tm,"%Y-%m-%d");return s.str(); } }
VendingMachine::VendingMachine(FileStorage st):storage_(std::move(st)) {
 storage_.ensure();
 if(!storage_.loadProducts(products_)) {
  products_={std::make_shared<CoffeeProduct>(1,"Американо",Rubles(90),15,0,10,180,0,1),std::make_shared<CoffeeProduct>(2,"Капучино",Rubles(140),12,0,10,150,100,1),std::make_shared<CoffeeProduct>(3,"Латте",Rubles(155),10,0,10,10,180,1),std::make_shared<CoffeeProduct>(4,"Чай",Rubles(70),15,0,0,200,0,1),std::make_shared<SnackProduct>(5,"Шоколадный батончик",Rubles(75),20,120,55),std::make_shared<SnackProduct>(6,"Чипсы",Rubles(95),15,150,80),std::make_shared<SandwichProduct>(7,"Сэндвич с курицей",Rubles(180),8,2,"курица и сыр"),std::make_shared<SandwichProduct>(8,"Сэндвич с сыром",Rubles(150),8,2,"сыр и овощи"),std::make_shared<InstantMealProduct>(9,"Лапша быстрого приготовления",Rubles(110),12,180,5),std::make_shared<InstantMealProduct>(10,"Овсяная каша",Rubles(95),10,180,3)};
  storage_.saveProducts(products_);
 }
 if(!storage_.loadIngredients(ingredients_)) { ingredients_={{"Кофе",1000,"г",30},{"Вода",20000,"мл",30},{"Молоко",5000,"мл",3},{"Стаканы",100,"шт",0}};storage_.saveIngredients(ingredients_); }
 storage_.loadSales(sales_); storage_.loadMachine(cash_,revenue_,working_);
}
void VendingMachine::saveAll() const { storage_.saveProducts(products_);storage_.saveIngredients(ingredients_);storage_.saveMachine(cash_,revenue_,working_); }
std::vector<std::shared_ptr<BaseProduct>> VendingMachine::byCategory(Category c) const { std::vector<std::shared_ptr<BaseProduct>> r;for(auto&p:products_)if(p->category()==c)r.push_back(p);return r; }
bool VendingMachine::buy(int id,Rubles paid,std::string&msg){
 if(!working_){msg="Автомат находится на обслуживании.";return false;} auto it=std::find_if(products_.begin(),products_.end(),[&](auto&p){return p->id()==id;});
 if(it==products_.end()){msg="Товар не найден.";return false;} auto&p=**it;
 if(!p.available()){msg="Товар закончился.";return false;} if(paid<p.price()){msg="Недостаточно средств. Цена: "+std::to_string(p.price().whole())+" руб.";return false;}
 auto change=paid-p.price(); if(change.kopecks()>cash_){msg="В автомате недостаточно сдачи. Обратитесь к оператору.";return false;}
 if(p.category()==Category::Drinks){ if(ingredients_[0].amount<p.coffeeUnits()||ingredients_[1].amount<p.waterUnits()||ingredients_[2].amount<p.milkUnits()||ingredients_[3].amount<p.cups()){msg="Недостаточно ингредиентов для приготовления.";return false;}
 ingredients_[0].amount-=p.coffeeUnits();ingredients_[1].amount-=p.waterUnits();ingredients_[2].amount-=p.milkUnits();ingredients_[3].amount-=p.cups(); }
 p.sellOne();cash_+=paid.kopecks()-change.kopecks();cash_-=change.kopecks();revenue_+=p.price().kopecks(); Sale s{today(),p.name(),p.price(),paid,change};sales_.push_back(s);storage_.appendSale(s);saveAll();
 msg="Покупка успешна! Получите: "+p.name()+". Сдача: "+std::to_string(change.whole())+" руб.";return true;
}
void VendingMachine::restockProduct(int id,int n){if(n<=0)throw std::invalid_argument("Количество должно быть положительным");for(auto&p:products_)if(p->id()==id){p->restock(n);saveAll();return;}throw std::runtime_error("Товар не найден");}
void VendingMachine::restockIngredient(std::size_t i,int n){if(i>=ingredients_.size()||n<=0)throw std::invalid_argument("Некорректное количество или номер ингредиента");ingredients_[i].amount+=n;saveAll();}
void VendingMachine::setPrice(int id,Rubles p){if(!p.positive())throw std::invalid_argument("Цена должна быть положительной");for(auto&x:products_)if(x->id()==id){x->setPrice(p);saveAll();return;}throw std::runtime_error("Товар не найден");}
void VendingMachine::setWorking(bool v){working_=v;saveAll();}
void VendingMachine::addChange(Rubles a){if(!a.positive())throw std::invalid_argument("Сумма должна быть положительной");cash_+=a.kopecks();saveAll();}
void VendingMachine::addProduct(std::shared_ptr<BaseProduct>p){if(!p)throw std::invalid_argument("Пустой товар");products_.push_back(std::move(p));saveAll();}
void VendingMachine::addIngredient(Ingredient i){ingredients_.push_back(std::move(i));saveAll();}
void VendingMachine::removeExpired(){for(auto&i:ingredients_)if(i.expiryDay>0&&i.expiryDay<=day_)i.amount=0;saveAll();}
void VendingMachine::printSales(std::ostream&o)const{if(sales_.empty()){o<<"Продаж пока нет.\n";return;}for(auto&s:sales_)o<<s.date<<" | "<<s.product<<" | "<<s.price<<" | оплата "<<s.paid<<" | сдача "<<s.change<<'\n';}
void VendingMachine::printStock(std::ostream&o)const{o<<"\nТОВАРЫ:\n";for(auto&p:products_)o<<p->id()<<". "<<p->name()<<" | "<<p->price()<<" | остаток: "<<p->stock()<<" | "<<p->details()<<'\n';o<<"\nИНГРЕДИЕНТЫ:\n";for(std::size_t i=0;i<ingredients_.size();++i)o<<i+1<<". "<<ingredients_[i].name<<": "<<ingredients_[i].amount<<' '<<ingredients_[i].unit<<" (годен до дня "<<ingredients_[i].expiryDay<<")\n";}
void VendingMachine::withdrawRevenue(){cash_=std::max(0LL,cash_-revenue_);revenue_=0;saveAll();}
void VendingMachine::advanceDay(){++day_;removeExpired();}
}
