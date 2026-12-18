#include "machine.hpp"
#include <limits>
#include <string>
#include <filesystem>
#include <clocale>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace cafe;
namespace {
int readInt(const std::string& prompt,int min=0,int max=1000000){for(;;){std::cout<<prompt;int x;if(std::cin>>x&&x>=min&&x<=max)return x;if(std::cin.eof())return 0;std::cout<<"Некорректный ввод. Повторите попытку.\n";std::cin.clear();std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');}}
std::string readLine(const std::string& prompt){std::cout<<prompt;std::string s;std::getline(std::cin>>std::ws,s);return s;}
void showCategory(const VendingMachine&m,Category c){auto list=m.byCategory(c);std::cout<<"\n--- "<<categoryName(c)<<" ---\n";if(list.empty()){std::cout<<"Товаров нет.\n";return;}for(auto&p:list)std::cout<<p->id()<<". "<<p->name()<<" — "<<p->price()<<" | осталось: "<<p->stock()<<" | "<<p->details()<<'\n';}
void customerMenu(VendingMachine&m){for(;;){std::cout<<"\n========== ПОКУПАТЕЛЬ ==========\n1. Кофе и напитки\n2. Снеки и сладости\n3. Сэндвичи\n4. Готовая еда\n5. Весь ассортимент\n0. Назад\n";int c=readInt("Ваш выбор: ",0,5);if(c==0)return;if(c==5)m.printStock(std::cout);else showCategory(m,categoryFromInt(c-1));if(c==5)continue;
 int id=readInt("Введите номер товара (0 — назад): ",0);if(id==0)continue;int paid=readInt("Внесите сумму в рублях: ",0);std::string result;if(m.buy(id,Rubles(paid),result))std::cout<<result<<'\n';else std::cout<<"Покупка не выполнена: "<<result<<'\n';}}
std::string ensurePassword(FileStorage&st){std::string h;if(st.loadPasswordHash(h))return h;std::cout<<"Первый запуск: задайте пароль оператора.\n";std::string p;do{p=readLine("Новый пароль (не менее 4 символов): ");if(p.size()<4)std::cout<<"Пароль слишком короткий.\n";}while(p.size()<4);st.savePasswordHash(hashPassword(p));std::cout<<"Пароль сохранён.\n";return hashPassword(p);}
bool operatorLogin(const std::string&h){for(int i=0;i<3;++i){auto p=readLine("Пароль оператора: ");if(hashPassword(p)==h)return true;std::cout<<"Неверный пароль. Осталось попыток: "<<2-i<<'\n';}return false;}
void operatorMenu(VendingMachine&m){for(;;){std::cout<<"\n========== ПАНЕЛЬ ОПЕРАТОРА ==========\n1. Просмотреть товары и ингредиенты\n2. Пополнить товар\n3. Пополнить ингредиент\n4. Изменить цену\n5. Пополнить кассету размена\n6. Журнал продаж\n7. Статистика выручки\n8. Перевести автомат на обслуживание\n9. Возобновить работу\n10. Изъять выручку\n0. Выход из панели\n";int c=readInt("Ваш выбор: ",0,10);try{switch(c){case 0:return;case 1:m.printStock(std::cout);break;case 2:{m.printStock(std::cout);int id=readInt("Номер товара: ",1);int n=readInt("Количество для пополнения: ",1);m.restockProduct(id,n);std::cout<<"Остаток пополнен.\n";break;}case 3:{m.printStock(std::cout);int i=readInt("Номер ингредиента: ",1)-1;int n=readInt("Количество для пополнения: ",1);m.restockIngredient(static_cast<std::size_t>(i),n);std::cout<<"Ингредиент пополнен.\n";break;}case 4:{m.printStock(std::cout);int id=readInt("Номер товара: ",1);int p=readInt("Новая цена (руб.): ",1);m.setPrice(id,Rubles(p));std::cout<<"Цена изменена.\n";break;}case 5:{int p=readInt("Сумма пополнения кассеты (руб.): ",1);m.addChange(Rubles(p));std::cout<<"Кассета пополнена.\n";break;}case 6:m.printSales(std::cout);break;case 7:std::cout<<"Выручка: "<<Rubles::fromKopecks(m.revenue())<<"\nСредства в кассете: "<<Rubles::fromKopecks(m.cash())<<'\n';break;case 8:m.setWorking(false);std::cout<<"Автомат остановлен.\n";break;case 9:m.setWorking(true);std::cout<<"Автомат снова работает.\n";break;case 10:m.withdrawRevenue();std::cout<<"Выручка изъята и обнулена в учёте.\n";break;}}catch(const std::exception&e){std::cout<<"Ошибка: "<<e.what()<<'\n';}}}
}
void configureConsole() {
    // Исходники и строки программы хранятся в UTF-8.
    std::setlocale(LC_ALL, "");
#ifdef _WIN32
    // Переключаем консоль Windows на UTF-8 для корректного ввода и вывода кириллицы.
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
}
int main(int argc, char* argv[]){
    configureConsole();
    try {
        // Папка data всегда располагается рядом с исполняемым файлом, внутри cpp.
        if (argc > 0 && argv[0] != nullptr) {
            const auto executablePath = std::filesystem::absolute(argv[0]);
            if (executablePath.has_parent_path()) {
                std::filesystem::current_path(executablePath.parent_path());
            }
        }
        FileStorage storage;VendingMachine machine(storage);auto passwordHash=ensurePassword(storage);for(;;){std::cout<<"\n========================================\n       УНИВЕРСИТЕТСКОЕ КАФЕ-АВТОМАТ\n========================================\nСостояние: "<<(machine.working()?"РАБОТАЕТ":"ОБСЛУЖИВАНИЕ")<<"\n1. Купить товар\n2. Посмотреть ассортимент\n3. Войти как оператор\n0. Выход\n";int c=readInt("Ваш выбор: ",0,3);if(c==0){std::cout<<"До свидания!\n";break;}if(c==1)customerMenu(machine);else if(c==2)machine.printStock(std::cout);else if(c==3){if(operatorLogin(passwordHash))operatorMenu(machine);else std::cout<<"Доступ запрещён.\n";}}}catch(const std::exception&e){std::cerr<<"Критическая ошибка: "<<e.what()<<'\n';return 1;}return 0;}
