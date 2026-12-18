#include "file_storage.hpp"
#include <fstream>
#include <stdexcept>
namespace cafe {
void FileStorage::ensure() const { std::filesystem::create_directories(dir_); }
bool FileStorage::loadProducts(std::vector<std::shared_ptr<BaseProduct>>& v) const {
 std::ifstream f(dir_/"products.txt"); if(!f) return false; v.clear(); std::string type,name,extra; int id,price,stock,life,a,b,c,d;
 while(f>>type>>id>>std::quoted(name)>>price>>stock>>life) {
  if(type=="coffee" && f>>a>>b>>c>>d) v.push_back(std::make_shared<CoffeeProduct>(id,name,Rubles(price),stock,life,a,b,c,d));
  else if(type=="snack" && f>>a) v.push_back(std::make_shared<SnackProduct>(id,name,Rubles(price),stock,life,a));
  else if(type=="sandwich" && f>>std::quoted(extra)) v.push_back(std::make_shared<SandwichProduct>(id,name,Rubles(price),stock,life,extra));
  else if(type=="meal" && f>>a) v.push_back(std::make_shared<InstantMealProduct>(id,name,Rubles(price),stock,life,a));
  else { f.clear(); std::string rest; std::getline(f,rest); }
 }
 return !v.empty();
}
void FileStorage::saveProducts(const std::vector<std::shared_ptr<BaseProduct>>& v) const {
 ensure(); std::ofstream f(dir_/"products.txt",std::ios::trunc); if(!f) throw std::runtime_error("Не удалось сохранить каталог");
 for(auto&p:v) { f<<p->kind()<<' '<<p->id()<<' '<<std::quoted(p->name())<<' '<<p->price().whole()<<' '<<p->stock()<<' '<<p->shelfLife()<<' ';
  if(p->kind()=="coffee") f<<p->coffeeUnits()<<' '<<p->waterUnits()<<' '<<p->milkUnits()<<' '<<p->cups();
  else if(auto snack=std::dynamic_pointer_cast<SnackProduct>(p)) f<<snack->weight();
  else if(auto sandwich=std::dynamic_pointer_cast<SandwichProduct>(p)) f<<std::quoted(sandwich->filling());
  else if(auto meal=std::dynamic_pointer_cast<InstantMealProduct>(p)) f<<meal->minutes();
  f<<'\n';
 }
}
bool FileStorage::loadIngredients(std::vector<Ingredient>& v) const { std::ifstream f(dir_/"ingredients.txt"); if(!f)return false; v.clear(); Ingredient x; while(f>>std::quoted(x.name)>>x.amount>>x.unit>>x.expiryDay)v.push_back(x); return !v.empty(); }
void FileStorage::saveIngredients(const std::vector<Ingredient>& v) const { ensure(); std::ofstream f(dir_/"ingredients.txt"); for(auto&x:v)f<<std::quoted(x.name)<<' '<<x.amount<<' '<<x.unit<<' '<<x.expiryDay<<'\n'; }

bool FileStorage::loadProductBatches(std::vector<StockBatch>& batches) const {
 std::ifstream f(dir_/"product_batches.txt"); if(!f) return false;
 batches.clear(); StockBatch b;
 while(f>>b.ownerId>>b.quantity>>b.expiryDate) if(b.ownerId>0&&b.quantity>0) batches.push_back(b);
 return !batches.empty();
}
void FileStorage::saveProductBatches(const std::vector<StockBatch>& batches) const {
 ensure(); std::ofstream f(dir_/"product_batches.txt",std::ios::trunc);
 if(!f) throw std::runtime_error("Не удалось сохранить партии товаров");
 for(const auto& b:batches) f<<b.ownerId<<' '<<b.quantity<<' '<<b.expiryDate<<'\n';
}
bool FileStorage::loadIngredientBatches(std::vector<StockBatch>& batches) const {
 std::ifstream f(dir_/"ingredient_batches.txt"); if(!f) return false;
 batches.clear(); StockBatch b;
 while(f>>b.ownerId>>b.quantity>>b.expiryDate) if(b.ownerId>=0&&b.quantity>0) batches.push_back(b);
 return !batches.empty();
}
void FileStorage::saveIngredientBatches(const std::vector<StockBatch>& batches) const {
 ensure(); std::ofstream f(dir_/"ingredient_batches.txt",std::ios::trunc);
 if(!f) throw std::runtime_error("Не удалось сохранить партии ингредиентов");
 for(const auto& b:batches) f<<b.ownerId<<' '<<b.quantity<<' '<<b.expiryDate<<'\n';
}

bool FileStorage::loadSales(std::vector<Sale>& v) const { std::ifstream f(dir_/"sales.txt"); if(!f)return false; v.clear(); std::string date,name; long long p,paid,ch; while(f>>std::quoted(date)>>std::quoted(name)>>p>>paid>>ch)v.push_back({date,name,Rubles(p),Rubles(paid),Rubles(ch)}); return true; }
void FileStorage::appendSale(const Sale&s) const { ensure(); std::ofstream f(dir_/"sales.txt",std::ios::app); f<<std::quoted(s.date)<<' '<<std::quoted(s.product)<<' '<<s.price.whole()<<' '<<s.paid.whole()<<' '<<s.change.whole()<<'\n'; }
bool FileStorage::loadMachine(long long&c,long long&r,bool&w) const { std::ifstream f(dir_/"machine.txt"); int x; if(!(f>>c>>r>>x))return false; w=x!=0; return true; }
void FileStorage::saveMachine(long long c,long long r,bool w) const { ensure(); std::ofstream f(dir_/"machine.txt"); f<<c<<' '<<r<<' '<<(w?1:0)<<'\n'; }
bool FileStorage::loadDenominations(std::vector<int>& counts) const { std::ifstream f(dir_/"cash_denominations.txt"); if(!f) return false; counts.clear(); int value; while(f>>value) counts.push_back(value); return counts.size()==11; }
void FileStorage::saveDenominations(const std::vector<int>& counts) const { ensure(); std::ofstream f(dir_/"cash_denominations.txt",std::ios::trunc); for(int value:counts) f<<value<<' '; f<<'\n'; }
bool FileStorage::loadPasswordHash(std::string&h) const { std::ifstream f(dir_/"operator.txt"); return static_cast<bool>(f>>h); }
void FileStorage::savePasswordHash(const std::string&h) const { ensure(); std::ofstream f(dir_/"operator.txt",std::ios::trunc); f<<h<<'\n'; }
std::string hashPassword(const std::string&s) { std::uint64_t h=14695981039346656037ull; for(unsigned char c:s){h^=c;h*=1099511628211ull;} std::ostringstream o;o<<std::hex<<h;return o.str(); }
}
