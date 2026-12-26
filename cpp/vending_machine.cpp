#include "vending_machine.hpp"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace cafe {
namespace {
std::size_t utf8Length(const std::string& value) {
    std::size_t count = 0;
    for (unsigned char ch : value) if ((ch & 0xC0) != 0x80) ++count;
    return count;
}
void printCell(std::ostream& out, const std::string& value, std::size_t width, bool right = false) {
    const std::size_t length = utf8Length(value);
    if (right && length < width) out << std::string(width - length, ' ');
    out << value;
    if (!right && length < width) out << std::string(width - length, ' ');
}
std::string defaultExpiry(int days) { return days <= 0 ? "2099-12-31" : dateAfterDays(days); }
}

std::string currentDate() {
    const auto now=std::chrono::system_clock::now(); const std::time_t value=std::chrono::system_clock::to_time_t(now); std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm,&value);
#else
    localtime_r(&value,&tm);
#endif
    std::ostringstream out; out<<std::put_time(&tm,"%Y-%m-%d"); return out.str();
}
std::string dateAfterDays(int days) {
    const auto now=std::chrono::system_clock::now()+std::chrono::hours(24LL*days); const std::time_t value=std::chrono::system_clock::to_time_t(now); std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm,&value);
#else
    localtime_r(&value,&tm);
#endif
    std::ostringstream out; out<<std::put_time(&tm,"%Y-%m-%d"); return out.str();
}
bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
    }

    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year < 2020 || month < 1 || month > 12 || day < 1) return false;

    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    const bool leap = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
    if (month == 2 && leap) maxDay = 29;
    return day <= maxDay;
}

VendingMachine::VendingMachine(FileStorage st):storage_(std::move(st)) {
    storage_.ensure();
    bool migrateProductIds = false;
    if(!storage_.loadProducts(products_)) {
        products_={
            std::make_shared<CoffeeProduct>(1,"Американо",Rubles(90),15,0,10,180,0,1),
            std::make_shared<CoffeeProduct>(2,"Капучино",Rubles(140),12,0,10,150,100,1),
            std::make_shared<CoffeeProduct>(3,"Латте",Rubles(155),10,0,10,10,180,1),
            std::make_shared<CoffeeProduct>(4,"Чай",Rubles(70),15,0,0,200,0,1),
            std::make_shared<SnackProduct>(5,"Шоколадный батончик",Rubles(75),20,120,55),
            std::make_shared<SnackProduct>(6,"Чипсы",Rubles(95),15,150,80),
            std::make_shared<SandwichProduct>(7,"Сэндвич с курицей",Rubles(180),8,2,"курица и сыр"),
            std::make_shared<SandwichProduct>(8,"Сэндвич с сыром",Rubles(150),8,2,"сыр и овощи"),
            std::make_shared<InstantMealProduct>(9,"Лапша быстрого приготовления",Rubles(110),12,180,5),
            std::make_shared<InstantMealProduct>(10,"Овсяная каша",Rubles(95),10,180,3)
        };
        storage_.saveProducts(products_);
    } else {
        // В предыдущей версии стандартный каталог имел номера 10–19.
        // Возвращаем привычную нумерацию 1–10 и сохраняем связь с партиями.
        bool hasShiftedIds = products_.size() == 10;
        for (int id = 10; id <= 19 && hasShiftedIds; ++id)
            hasShiftedIds = std::any_of(products_.begin(), products_.end(), [id](const auto& product) { return product->id() == id; });
        if (hasShiftedIds) {
            for (auto& product : products_) product->setId(product->id() - 9);
            migrateProductIds = true;
        }
    }
    if(!storage_.loadIngredients(ingredients_)) {
        ingredients_={{"Кофе",1000,"г",30},{"Вода",20000,"мл",30},{"Молоко",5000,"мл",3},{"Стаканы",100,"шт",0}};
        storage_.saveIngredients(ingredients_);
    }
    if (!storage_.loadProductBatches(productBatches_)) {
        for (const auto& product : products_)
            if (product->stock() > 0)
                productBatches_.push_back({product->id(), product->stock(), defaultExpiry(product->shelfLife())});
    } else if (migrateProductIds) {
        for (auto& batch : productBatches_)
            if (batch.ownerId >= 10 && batch.ownerId <= 19) batch.ownerId -= 9;
    }
    if(!storage_.loadIngredientBatches(ingredientBatches_))
        for(std::size_t i=0;i<ingredients_.size();++i) if(ingredients_[i].amount>0) ingredientBatches_.push_back({static_cast<int>(i),ingredients_[i].amount,defaultExpiry(ingredients_[i].expiryDay)});
    productBatches_.erase(std::remove_if(productBatches_.begin(), productBatches_.end(),
        [&](const StockBatch& batch) {
            return !isValidDate(batch.expiryDate) || std::none_of(products_.begin(), products_.end(),
                [&](const auto& product) { return product->id() == batch.ownerId; });
        }), productBatches_.end());
    ingredientBatches_.erase(std::remove_if(ingredientBatches_.begin(), ingredientBatches_.end(),
        [&](const StockBatch& batch) {
            return !isValidDate(batch.expiryDate) || batch.ownerId < 0 ||
                static_cast<std::size_t>(batch.ownerId) >= ingredients_.size();
        }), ingredientBatches_.end());
    storage_.loadSales(sales_); storage_.loadMachine(cash_,revenue_,working_);
    std::vector<int> savedDenominations;
    bool validDenominations = storage_.loadDenominations(savedDenominations);
    if (validDenominations) {
        static constexpr long long values[] = {5000, 2000, 1000, 500, 200, 100, 50, 10, 5, 2, 1};
        long long denominationTotal = 0;
        for (std::size_t i = 0; i < denominations_.size(); ++i)
            denominationTotal += static_cast<long long>(savedDenominations[i]) * values[i] * 100;
        validDenominations = denominationTotal == cash_;
    }
    if (validDenominations) {
        for (std::size_t i = 0; i < denominations_.size(); ++i) denominations_[i] = savedDenominations[i];
    } else {
        // Начальная кассета содержит и крупные купюры, и мелочь для сдачи.
        if (cash_ == 530000) {
            denominations_ = {{0, 0, 3, 0, 0, 15, 10, 20, 20, 0, 0}};
        } else {
            addBanknotes(cash_ / 100, denominations_);
        }
    }
    refreshProductStock(); refreshIngredientStock(); saveAll();
}
void VendingMachine::saveAll() const {
    storage_.saveProducts(products_); storage_.saveIngredients(ingredients_);
    storage_.saveProductBatches(productBatches_); storage_.saveIngredientBatches(ingredientBatches_);
    storage_.saveMachine(cash_,revenue_,working_);
    storage_.saveDenominations(std::vector<int>(denominations_.begin(), denominations_.end()));
}
void VendingMachine::refreshProductStock() {
    const auto today=currentDate();
    for(auto& p:products_) { int total=0; for(const auto& b:productBatches_) if(b.ownerId==p->id()&&b.expiryDate>=today) total+=b.quantity; p->setStock(total); }
}
void VendingMachine::refreshIngredientStock() {
    const auto today=currentDate();
    for(std::size_t i=0;i<ingredients_.size();++i) { int total=0; for(const auto& b:ingredientBatches_) if(b.ownerId==static_cast<int>(i)&&b.expiryDate>=today) total+=b.quantity; ingredients_[i].amount=total; }
}
int VendingMachine::availableIngredientAmount(std::size_t index) const {
    int total=0; const auto today=currentDate();
    for(const auto& b:ingredientBatches_) if(b.ownerId==static_cast<int>(index)&&b.expiryDate>=today) total+=b.quantity;
    return total;
}
bool VendingMachine::consumeBatches(std::vector<StockBatch>& batches,int ownerId,int amount) {
    const auto today=currentDate(); std::vector<std::size_t> order;
    for(std::size_t i=0;i<batches.size();++i) if(batches[i].ownerId==ownerId&&batches[i].expiryDate>=today&&batches[i].quantity>0) order.push_back(i);
    std::sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b){return batches[a].expiryDate<batches[b].expiryDate;});
    int total=0; for(auto i:order) total+=batches[i].quantity; if(total<amount) return false;
    for(auto i:order) { const int used=std::min(amount,batches[i].quantity); batches[i].quantity-=used; amount-=used; if(amount==0) break; }
    return true;
}
void VendingMachine::addBanknotes(long long amount, std::array<int, 11>& counts) const {
    static constexpr int values[] = {5000, 2000, 1000, 500, 200, 100, 50, 10, 5, 2, 1};
    for (std::size_t i = 0; i < counts.size(); ++i) {
        const int pieces = static_cast<int>(amount / values[i]);
        counts[i] += pieces;
        amount -= static_cast<long long>(pieces) * values[i];
    }
}
void VendingMachine::addChangeBanknotes(long long amount, std::array<int, 11>& counts) const {
    // При пополнении кассеты сразу раскладываем деньги по мелким номиналам.
    // Пример: 5000 рублей -> 3x1000, 15x100 и 10x50.
    const long long thousands = (amount * 60 / 100 / 1000) * 1000;
    const long long hundreds = (amount * 30 / 100 / 100) * 100;
    const long long fifties = (amount * 10 / 100 / 50) * 50;

    counts[2] += static_cast<int>(thousands / 1000);
    counts[5] += static_cast<int>(hundreds / 100);
    counts[6] += static_cast<int>(fifties / 50);
    amount -= thousands + hundreds + fifties;

    // Остаток, который не попал в основные доли, также раскладывается
    // по доступным небольшим номиналам, без банкнот 2000 и 5000 рублей.
    static constexpr int values[] = {1000, 500, 200, 100, 50, 10, 5, 2, 1};
    static constexpr std::size_t indices[] = {2, 3, 4, 5, 6, 7, 8, 9, 10};
    for (std::size_t i = 0; i < std::size(values); ++i) {
        const int pieces = static_cast<int>(amount / values[i]);
        counts[indices[i]] += pieces;
        amount -= static_cast<long long>(pieces) * values[i];
    }
}
bool VendingMachine::makeChange(long long amount, std::array<int, 11>& counts) const {
    static constexpr int values[] = {5000, 2000, 1000, 500, 200, 100, 50, 10, 5, 2, 1};
    if (amount < 0 || amount > 1000000) return false;
    if (amount == 0) return true;

    struct CoinGroup { int value; int count; std::size_t denominationIndex; };
    std::vector<CoinGroup> groups;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        int remaining = counts[i];
        int power = 1;
        while (remaining > 0) {
            const int part = std::min(power, remaining);
            groups.push_back({values[i] * part, part, i});
            remaining -= part;
            power *= 2;
        }
    }

    const int target = static_cast<int>(amount);
    const int unreachable = -1;
    std::vector<int> previous(target + 1, unreachable);
    std::vector<int> usedGroup(target + 1, unreachable);
    previous[0] = 0;
    for (std::size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex) {
        const int groupValue = groups[groupIndex].value;
        for (int sum = target; sum >= groupValue; --sum) {
            if (previous[sum] == unreachable && previous[sum - groupValue] != unreachable) {
                previous[sum] = sum - groupValue;
                usedGroup[sum] = static_cast<int>(groupIndex);
            }
        }
    }
    if (previous[target] == unreachable) return false;

    std::array<int, 11> result{};
    for (int sum = target; sum > 0; sum = previous[sum]) {
        const int groupIndex = usedGroup[sum];
        if (groupIndex < 0) return false;
        const auto& group = groups[static_cast<std::size_t>(groupIndex)];
        result[group.denominationIndex] += group.count;
    }
    for (std::size_t i = 0; i < counts.size(); ++i) counts[i] -= result[i];
    return true;
}

std::vector<std::shared_ptr<BaseProduct>> VendingMachine::byCategory(Category c) const {
    std::vector<std::shared_ptr<BaseProduct>> result; for(auto& p:products_) if(p->category()==c) result.push_back(p); return result;
}
bool VendingMachine::buy(int id,Rubles paid,std::string& message) {
    if(!working_){message="Автомат находится на обслуживании.";return false;}
    auto it=std::find_if(products_.begin(),products_.end(),[&](const auto& p){return p->id()==id;});
    if(it==products_.end()){message="Товар не найден.";return false;} auto& product=**it;
    if(product.stock()<=0){message="Нет доступных товаров: остаток закончился или вся партия просрочена.";return false;}
    if(paid<product.price()){message="Недостаточно средств. Цена: "+std::to_string(product.price().whole())+" руб.";return false;}
    const Rubles change=paid-product.price();
    auto cashAfterPayment = denominations_;
    addBanknotes(paid.whole(), cashAfterPayment);
    if (!makeChange(change.whole(), cashAfterPayment)) { message="Недостаточно подходящих банкнот и монет для сдачи. Обратитесь к оператору."; return false; }
    if(product.category()==Category::Drinks) {
        const int need[]={product.coffeeUnits(),product.waterUnits(),product.milkUnits(),product.cups()};
        for(std::size_t i=0;i<ingredients_.size()&&i<4;++i) if(availableIngredientAmount(i)<need[i]) {message="Недостаточно пригодных ингредиентов: "+ingredients_[i].name+".";return false;}
        for(std::size_t i=0;i<ingredients_.size()&&i<4;++i) if(!consumeBatches(ingredientBatches_,static_cast<int>(i),need[i])) {message="Не удалось списать ингредиенты.";return false;}
    }
    if(!consumeBatches(productBatches_,id,1)){message="Не удалось списать товар из партии.";return false;}
    product.sellOne(); denominations_=cashAfterPayment; cash_+=paid.kopecks()-change.kopecks(); revenue_+=product.price().kopecks();
    Sale sale{currentDate(),product.name(),product.price(),paid,change}; sales_.push_back(sale); storage_.appendSale(sale);
    refreshProductStock(); refreshIngredientStock(); saveAll();
    message="Покупка успешна! Получите: "+product.name()+". Сдача: "+std::to_string(change.whole())+" руб."; return true;
}
void VendingMachine::restockProduct(int id,int amount,const std::string& expiryDate) {
    if (working_) throw std::runtime_error("Для пополнения товара сначала выключите автомат.");
    if(amount<=0||!isValidDate(expiryDate)||expiryDate<currentDate()) throw std::invalid_argument("Укажите положительное количество и корректную дату не раньше сегодняшней (ГГГГ-ММ-ДД)");
    auto it=std::find_if(products_.begin(),products_.end(),[&](const auto& p){return p->id()==id;}); if(it==products_.end()) throw std::runtime_error("Товар не найден");
    productBatches_.push_back({id,amount,expiryDate}); refreshProductStock(); saveAll();
}
void VendingMachine::restockIngredient(std::size_t index,int amount,const std::string& expiryDate) {
    if (working_) throw std::runtime_error("Для пополнения ингредиентов сначала выключите автомат.");
    if(index>=ingredients_.size()||amount<=0||!isValidDate(expiryDate)||expiryDate<currentDate()) throw std::invalid_argument("Укажите положительное количество и корректную дату не раньше сегодняшней (ГГГГ-ММ-ДД)");
    ingredientBatches_.push_back({static_cast<int>(index),amount,expiryDate}); refreshIngredientStock(); saveAll();
}
void VendingMachine::setPrice(int id,Rubles price) { if(!price.positive()) throw std::invalid_argument("Цена должна быть положительной"); for(auto& p:products_) if(p->id()==id){p->setPrice(price);saveAll();return;} throw std::runtime_error("Товар не найден"); }
void VendingMachine::setWorking(bool value){working_=value;saveAll();}
void VendingMachine::addChange(Rubles amount){
    if (working_) throw std::runtime_error("Для пополнения кассеты сначала выключите автомат.");
    if(!amount.positive())throw std::invalid_argument("Сумма должна быть положительной");
    addChangeBanknotes(amount.whole(),denominations_);cash_+=amount.kopecks();saveAll();
}
void VendingMachine::addProduct(std::shared_ptr<BaseProduct> p){if(!p)throw std::invalid_argument("Пустой товар");products_.push_back(std::move(p));saveAll();}
void VendingMachine::addIngredient(Ingredient i){ingredients_.push_back(std::move(i));saveAll();}
int VendingMachine::expiredBatchCount() const { const auto today=currentDate(); int count=0; for(const auto& b:productBatches_)if(b.quantity>0&&b.expiryDate<today)++count; for(const auto& b:ingredientBatches_)if(b.quantity>0&&b.expiryDate<today)++count; return count; }
int VendingMachine::removeExpired() {
    const auto today=currentDate(); int removed=0;
    for(const auto& b:productBatches_)if(b.quantity>0&&b.expiryDate<today)removed+=b.quantity;
    for(const auto& b:ingredientBatches_)if(b.quantity>0&&b.expiryDate<today)removed+=b.quantity;
    productBatches_.erase(std::remove_if(productBatches_.begin(),productBatches_.end(),[&](const StockBatch& b){return b.expiryDate<today;}),productBatches_.end());
    ingredientBatches_.erase(std::remove_if(ingredientBatches_.begin(),ingredientBatches_.end(),[&](const StockBatch& b){return b.expiryDate<today;}),ingredientBatches_.end());
    refreshProductStock(); refreshIngredientStock(); saveAll(); return removed;
}
void VendingMachine::printSales(std::ostream& out) const { if(sales_.empty()){out<<"Продаж пока нет.\n";return;} for(const auto& s:sales_)out<<s.date<<" | "<<s.product<<" | "<<s.price<<" | оплата "<<s.paid<<" | сдача "<<s.change<<'\n'; }
void VendingMachine::printProducts(std::ostream& out) const {
    out<<"\n";printCell(out,"№",5);printCell(out,"Наименование",30);printCell(out,"Категория",17);printCell(out,"Цена",13,true);printCell(out,"Остаток",10,true);out<<"  Характеристики\n";out<<std::string(100,'-')<<'\n';
    for(const auto& p:products_){printCell(out,std::to_string(p->id()),5);printCell(out,p->name(),30);printCell(out,categoryName(p->category()),17);std::ostringstream price;price<<p->price();printCell(out,price.str(),13,true);printCell(out,std::to_string(p->stock()),10,true);out<<"  "<<p->details()<<'\n';}out<<std::string(100,'-')<<'\n';
}
void VendingMachine::printIngredients(std::ostream& out) const {
    // Явные разделители не дают соседним столбцам сливаться даже при длинных значениях.
    constexpr std::size_t numberWidth = 5;
    constexpr std::size_t nameWidth = 25;
    constexpr std::size_t amountWidth = 20;
    constexpr std::size_t batchesWidth = 18;

    out << "\nИНГРЕДИЕНТЫ И РАСХОДНЫЕ МАТЕРИАЛЫ\n";
    printCell(out, "№", numberWidth); out << " | ";
    printCell(out, "Наименование", nameWidth); out << " | ";
    printCell(out, "Количество, ед.", amountWidth); out << " | ";
    printCell(out, "Доступные партии", batchesWidth); out << '\n';
    out << std::string(numberWidth + nameWidth + amountWidth + batchesWidth + 9, '-') << '\n';

    for (std::size_t i = 0; i < ingredients_.size(); ++i) {
        int batches = 0;
        for (const auto& batch : ingredientBatches_) {
            if (batch.ownerId == static_cast<int>(i) && batch.quantity > 0 && batch.expiryDate >= currentDate()) ++batches;
        }
        printCell(out, std::to_string(i + 1), numberWidth); out << " | ";
        printCell(out, ingredients_[i].name, nameWidth); out << " | ";
        printCell(out, std::to_string(ingredients_[i].amount) + " " + ingredients_[i].unit, amountWidth, true); out << " | ";
        printCell(out, std::to_string(batches), batchesWidth, true); out << '\n';
    }
    out << std::string(numberWidth + nameWidth + amountWidth + batchesWidth + 9, '-') << '\n';
}
void VendingMachine::printBatches(std::ostream& out) const {
    const auto today = currentDate();
    out << "\nПАРТИИ ТОВАРОВ\n";
    printCell(out, "№ товара", 11);
    printCell(out, "Наименование", 34);
    printCell(out, "Количество", 14, true);
    out << "  ";
    printCell(out, "Годен до", 16);
    out << "Статус\n" << std::string(88, '-') << '\n';
    if (productBatches_.empty()) out << "Партии товаров отсутствуют.\n";
    for (const auto& batch : productBatches_) {
        auto it = std::find_if(products_.begin(), products_.end(), [&](const auto& p) { return p->id() == batch.ownerId; });
        const std::string name = it == products_.end() ? "Неизвестный товар" : (*it)->name();
        const std::string status = batch.expiryDate < today ? "ПРОСРОЧЕН" :
            (batch.expiryDate == today ? "ИСТЕКАЕТ СЕГОДНЯ" :
            (batch.expiryDate <= dateAfterDays(3) ? "СКОРО ИСТЕКАЕТ" : "ГОДЕН"));
        printCell(out, std::to_string(batch.ownerId), 11);
        printCell(out, name, 34);
        printCell(out, std::to_string(batch.quantity), 14, true);
        out << "  ";
        printCell(out, batch.expiryDate, 16);
        out << status << '\n';
    }

    out << "\nПАРТИИ ИНГРЕДИЕНТОВ\n";
    printCell(out, "№", 6);
    printCell(out, "Ингредиент", 30);
    printCell(out, "Количество, ед.", 16, true);
    out << "  ";
    printCell(out, "Годен до", 16);
    out << "Статус\n" << std::string(88, '-') << '\n';
    if (ingredientBatches_.empty()) out << "Партии ингредиентов отсутствуют.\n";
    for (const auto& batch : ingredientBatches_) {
        const bool validIndex = batch.ownerId >= 0 && static_cast<std::size_t>(batch.ownerId) < ingredients_.size();
        const std::string name = validIndex ? ingredients_[static_cast<std::size_t>(batch.ownerId)].name : "Неизвестный ингредиент";
        const std::string unit = validIndex ? ingredients_[static_cast<std::size_t>(batch.ownerId)].unit : "";
        const std::string status = batch.expiryDate < today ? "ПРОСРОЧЕН" :
            (batch.expiryDate == today ? "ИСТЕКАЕТ СЕГОДНЯ" :
            (batch.expiryDate <= dateAfterDays(3) ? "СКОРО ИСТЕКАЕТ" : "ГОДЕН"));
        printCell(out, std::to_string(batch.ownerId + 1), 6);
        printCell(out, name, 30);
        printCell(out, std::to_string(batch.quantity) + " " + unit, 16, true);
        out << "  ";
        printCell(out, batch.expiryDate, 16);
        out << status << '\n';
    }
    out << std::string(88, '-') << '\n';
}

void VendingMachine::printStock(std::ostream& out) const {printProducts(out);printIngredients(out);}
void VendingMachine::printFinancialReport(std::ostream& out, const std::string& from, const std::string& to) const {
    long long total = 0; int count = 0;
    out << "ФИНАНСОВЫЙ ОТЧЁТ: " << from << " — " << to << "\n";
    for (const auto& sale : sales_) if (sale.date >= from && sale.date <= to) { total += sale.price.kopecks(); ++count; }
    out << "Количество продаж: " << count << "\nВыручка за период: " << Rubles::fromKopecks(total) << "\n";
    out << "Текущая выручка (не изъята): " << Rubles::fromKopecks(revenue_) << "\n";
    out << "Наличные в кассете: " << Rubles::fromKopecks(cash_) << "\n";
}
void VendingMachine::printSalesRanking(std::ostream& out) const {
    std::vector<std::pair<std::string, int>> ranking;
    for (const auto& sale : sales_) {
        auto it = std::find_if(ranking.begin(), ranking.end(), [&](const auto& item) { return item.first == sale.product; });
        if (it == ranking.end()) ranking.push_back({sale.product, 1}); else ++it->second;
    }
    std::sort(ranking.begin(), ranking.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    out << "РЕЙТИНГ ПРОДАЖ ТОВАРОВ\n";
    if (ranking.empty()) { out << "Продаж пока нет.\n"; return; }
    int place = 1; for (const auto& item : ranking) out << place++ << ". " << item.first << " — " << item.second << " шт.\n";
}
long long VendingMachine::withdrawRevenue(){
    const long long amount = revenue_;
    if (amount <= 0) return 0;
    auto remaining = denominations_;
    if (!makeChange(amount / 100, remaining)) throw std::runtime_error("Невозможно изъять выручку: кассета не содержит нужного набора номиналов.");
    denominations_ = remaining; cash_ = std::max(0LL, cash_ - amount); revenue_ = 0; saveAll(); return amount;
}
}
