// Демонстрационная программа лабораторных работ 3–7. Университетский вендинг.
#include "base_product.hpp"
#include "coffee_product.hpp"
#include "fine_calculator.hpp"
#include "instant_meal_product.hpp"
#include "lendable_product.hpp"
#include "loan_registry.hpp"
#include "machine_operator.hpp"
#include "payment.hpp"
#include "snack_product.hpp"
#include "rubles.hpp"
#include "templates.hpp"
#include "vending_machine.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <list>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    using namespace campus_vending;

    std::cout << "=== УНИВЕРСИТЕТСКИЙ ВЕНДИНГ: ЛАБОРАТОРНАЯ РАБОТА 7 ===\n";

    std::cout << "\n1. unique_ptr: один владелец и передача владения (ЛР 3)\n";
    {
        auto sugar = std::make_unique<Ingredient>("Сахар", 300, 100, 60);
        sugar->Print(10);
        auto newOwner = std::move(sugar);
        std::cout << "Исходный unique_ptr пуст: " << std::boolalpha << (!sugar) << '\n';
        newOwner->Print(10);
    }
    std::cout << "Блок закрыт: сахар уничтожен автоматически.\n";

    std::cout << "\n2. Динамический массив unique_ptr<Ingredient[]> (ЛР 3)\n";
    {
        auto ingredients = std::make_unique<Ingredient[]>(2);
        ingredients[0].Setup("Какао", 200, 100, 50);
        ingredients[1].Setup("Чай", 150, 80, 50);
        ingredients[0].Print(10);
        ingredients[1].Print(10);
    }

    std::cout << "\n2а. Массив отдельных unique_ptr<Ingredient> (ЛР 3)\n";
    {
        std::array<std::unique_ptr<Ingredient>, 2> shelf{
            std::make_unique<Ingredient>("Лимонад", 300, 200, 20),
            std::make_unique<Ingredient>("Сироп", 100, 50, 40)
        };
        for (const auto& item : shelf) item->Print(10);
    }

    std::cout << "\n3. Создание товаров и полиморфизм (ЛР 4)\n";
    auto machine = std::make_shared<VendingMachine>("Вендинг в корпусе Б", 10);
    std::cout << "shared_ptr владельцев сначала: " << machine.use_count() << '\n';
    {
        auto secondOwner = machine;
        std::cout << "После копирования shared_ptr: " << machine.use_count() << '\n';
    }
    std::cout << "После уничтожения копии shared_ptr: " << machine.use_count() << '\n';
    std::weak_ptr<VendingMachine> machineWatcher = machine;
    auto coffee = std::make_shared<CoffeeProduct>("Капучино", 130, 8, 250, true,
        std::make_shared<ProductDetails>(ProductDetails{ "Кофейный напиток для короткого перерыва" }));
    auto snack = std::make_shared<SnackProduct>("Шоколадный батончик", 75, 12, 55,
        std::make_shared<ProductDetails>(ProductDetails{ "Сладкий перекус между парами" }));
    auto meal = std::make_shared<InstantMealProduct>("Лапша быстрого приготовления", 110, 6, 5,
        std::make_shared<ProductDetails>(ProductDetails{ "Горячее блюдо, готовится за пять минут" }));

    // RegisterIn передаёт текущий объект автомату через shared_from_this() (использование this).
    coffee->RegisterIn(*machine);
    snack->RegisterIn(*machine);
    meal->RegisterIn(*machine);
    machine->PrintProducts();
    if (const BaseProduct* byName = machine->FindProduct("Капучино"))
        std::cout << "Перегрузка FindProduct(string_view): " << *byName << '\n';
    if (const BaseProduct* byNumber = machine->FindProduct(coffee->GetInventoryNumber()))
        std::cout << "Перегрузка FindProduct(int): " << *byNumber << '\n';

    std::cout << "\n4. Конструкторы: по умолчанию, копирования, перемещения\n";
    CoffeeProduct defaultCoffee;
    CoffeeProduct copyCoffee(*coffee); // копирующий конструктор делает глубокую копию деталей
    CoffeeProduct movedCoffee(std::move(copyCoffee));
    std::cout << "Перемещённый товар: " << movedCoffee.Describe() << '\n';

    std::cout << "\n5. Поверхностная копия через shared_ptr\n";
    auto commonDetails = std::make_shared<ProductDetails>();
    commonDetails->description = "Одна общая карточка товара";
    CoffeeProduct shallowA("Американо", 100, 4, 200, false, commonDetails);
    CoffeeProduct shallowB(shallowA, ShallowCopyTag{});
    shallowB.SetDetailsDescription("Изменено через второй товар: общая карточка");
    std::cout << "Первый товар: " << shallowA.Describe() << '\n';
    std::cout << "Второй товар: " << shallowB.Describe() << '\n';

    std::cout << "\n6. Глубокая копия и Clone()\n";
    CoffeeProduct deepCopy(shallowA); // конструктор копирования создаёт собственный ProductDetails
    deepCopy.SetDetailsDescription("Отдельное описание глубокой копии");
    std::unique_ptr<BaseProduct> cloned = shallowA.Clone();
    std::cout << "Оригинал: " << shallowA.Describe() << '\n';
    std::cout << "Глубокая копия: " << deepCopy.Describe() << '\n';
    std::cout << "Clone() через BaseProduct: " << cloned->Describe() << '\n';

    std::cout << "\n7. Переопределение, строки и this\n";
    std::string label = std::string(coffee->GetName()) + " / " + std::string(snack->GetName());
    const auto found = label.find("батончик");
    std::cout << "Конкатенация: " << label << '\n';
    std::cout << "find(\"Батончик\"): " << (found != std::string::npos ? "найдено" : "не найдено") << '\n';
    std::cout << "substr: " << label.substr(0, label.find(" / ")) << '\n';
    std::cout << "Сравнение строк: " << (std::string(coffee->GetName()) == "Капучино" ? "название совпало" : "не совпало") << '\n';
    coffee->SetPrice(135).SetPrice(140); // метод возвращает *this
    *coffee = *coffee;                  // самоприсваивание безопасно: проверка this != &other
    std::cout << "Цена после цепочки вызовов: " << coffee->GetPrice() << " руб.\n";
    std::cout << "Создано объектов BaseProduct: " << BaseProduct::GetCreatedCount() << '\n';

    std::cout << "\n8. Вектор unique_ptr<BaseProduct> и виртуальный деструктор (массив из ЛР 4, переведён в std::vector в ЛР 7)\n";
    {
        // Список инициализации здесь не подходит: он копирует элементы, а unique_ptr копировать нельзя.
        std::vector<std::unique_ptr<BaseProduct>> shelf;
        shelf.push_back(std::make_unique<CoffeeProduct>("Латте", 145, 5, 300, true));
        shelf.push_back(std::make_unique<SnackProduct>("Ореховый батончик", 90, 7, 45));
        shelf.push_back(std::make_unique<InstantMealProduct>("Овсяная каша", 95, 4, 3));
        for (const auto& item : shelf)
        {
            std::cout << item->Describe() << '\n';
        }
        std::cout << "-- выходим из блока: сначала деструктор наследника, затем BaseProduct\n";
    }

    std::cout << "\n9. Продажа товаров через автомат\n";
    MachineOperator operatorOnDuty("Дежурный оператор", machine);
    operatorOnDuty.LoadIngredient(machine, "Кофе", 100, 60, 40);
    operatorOnDuty.LoadIngredient(machine, "Вода", 2000, 1000, 40);
    operatorOnDuty.AddCups(machine, 5);
    operatorOnDuty.AddChange(machine, 500);
    operatorOnDuty.FinishMaintenance(machine);

    machine->SellProduct("Капучино", 50);  // отказ: недостаточно денег, остаток не меняется
    machine->SellProduct("Капучино", 700); // отказ: автомат не может выдать такую сдачу
    machine->SellProduct("Капучино", 150); // цена 140 руб., сдача 10 руб.
    machine->SellProduct("Шоколадный батончик", 100); // цена 75 руб., сдача 25 руб.
    machine->SellProduct("Лапша быстрого приготовления", 120); // цена 110 руб., сдача 10 руб.
    machine->SellProduct("Шоколадный батончик", 75); // без сдачи
    machine->PrintProducts();
    machine->PrintJournal();

    std::cout << "\n10. Сохранённый сценарий приготовления напитка из ЛР 3\n";
    const Recipe coffeeRecipe{ { "Кофе", 15 }, { "Вода", 100 } };
    machine->OrderDrink("Кофе", coffeeRecipe, 100, 120);
    machine->PrintState();

    std::cout << "\n11. weak_ptr: наблюдение без владения (ЛР 3)\n";
    if (auto locked = machineWatcher.lock())
        std::cout << "Пока владелец существует, lock() работает: " << locked->GetName() << '\n';
    machine.reset();
    if (machineWatcher.lock())
        std::cout << "Автомат ещё существует\n";
    else
        std::cout << "После сброса последнего shared_ptr lock() вернул пустой указатель\n";


    std::cout << "\n12. Интерфейс, множественное наследование и связывание (ЛР 5)\n";
    LendableCoffee reusableCoffee("Капучино в возвратном стакане", 140, 3, 250, true);
    LendableSnack reusableSnack("Батончик в возвратном контейнере", 80, 4, 50);

    BaseProduct& baseReference = reusableCoffee;
    std::cout << "Вызов через LendableCoffee: " << reusableCoffee.GetName() << '\n';
    std::cout << "Раннее связывание через BaseProduct::GetName(): " << baseReference.GetName() << '\n';
    std::cout << "Позднее связывание, виртуальный Describe(): " << baseReference.Describe() << '\n';

    IssueToCustomer(reusableCoffee, "Студент");
    reusableCoffee.Return();
    IssueToCustomer(reusableSnack, "Посетитель");

    BaseProduct* checkedProduct = &reusableCoffee;
    if (dynamic_cast<ILendable*>(checkedProduct) != nullptr)
        std::cout << "dynamic_cast: товар реализует ILendable, выдача разрешена\n";
    else
        std::cout << "dynamic_cast: товар не поддерживает возвратную упаковку\n";

    std::cout << "\n13. Динамическое конфигурирование цены (ЛР 5)\n";
    PriceCalculator calculator(std::make_unique<RegularPricePolicy>());
    std::cout << "Обычная цена: " << calculator.Calculate(140) << " руб.\n";
    calculator.SetPolicy(std::make_unique<StudentPricePolicy>());
    std::cout << "Студенческая цена со скидкой 10%: " << calculator.Calculate(140) << " руб.\n";

    std::cout << "\n14. Предметные исключения (ЛР 5)\n";
    try
    {
        const int charged = SellWithPolicy(reusableCoffee, 100, calculator);
        std::cout << "Продажа выполнена за " << charged << " руб.\n";
    }
    catch (const PaymentRequiredError& error)
    {
        std::cout << "Перехвачено исключение оплаты: " << error.what() << '\n';
    }
    catch (const ProductUnavailableError& error)
    {
        std::cout << "Перехвачено исключение наличия: " << error.what() << '\n';
    }
    catch (const std::exception& error)
    {
        std::cout << "Перехвачена стандартная ошибка: " << error.what() << '\n';
    }

    std::cout << "\n15. Статический полиморфизм (ЛР 6)\n";
    const Rubles cupPrice{45, 50};
    Rubles totalPrice = cupPrice * 2 + Rubles{10};
    totalPrice += Rubles{0, 99};
    Rubles multipliedPrice = 2 * cupPrice;
    multipliedPrice *= 2;
    std::cout << "Операторы +, +=, * и *=: " << cupPrice << " * 2 + 10 руб. + 0,99 руб. = "
              << totalPrice << "; 2 * цена * 2 = " << multipliedPrice << '\n';
    std::cout << std::boolalpha
              << "Операторы сравнения == и <: " << (cupPrice == Rubles{45, 50})
              << ", " << (cupPrice < totalPrice) << '\n';

    std::cout << "Шаблонная функция Percent<int>: " << Percent(3, 12) << "%\n";
    std::cout << "Шаблонная функция Percent<double>: " << Percent(1.5, 6.0) << "%\n";
    // Percent(std::string{"3"}, std::string{"12"}); // не компилируется: string не удовлетворяет Numeric.

    LendingCatalog<ILendable> allLendable;
    LendingCatalog<LendableCoffee> coffeeCatalog;
    LendingCatalog<LendableSnack> snackCatalog;
    coffeeCatalog.Add(std::make_unique<LendableCoffee>("Кофе в возвратном стакане", 140, 2, 250, true));
    snackCatalog.Add(std::make_unique<LendableSnack>("Снек в возвратном контейнере", 80, 3, 50));
    std::cout << "Каталог кофе: " << coffeeCatalog.Size()
              << ", доступно: " << coffeeCatalog.CountAvailable() << '\n';
    std::cout << "Каталог снеков: " << snackCatalog.Size()
              << ", доступно: " << snackCatalog.CountAvailable() << '\n';
    std::cout << "Оператор [] возвращает объект конкретного типа: "
              << coffeeCatalog[0].GetName() << '\n';
    allLendable.TakeAll(coffeeCatalog);
    allLendable.TakeAll(snackCatalog);
    std::cout << "Общий каталог после шаблонного метода TakeAll<U>: " << allLendable.Size() << '\n';

    std::cout << "\n16. Контейнеры: каталог автомата хранит базовый и производные классы (ЛР 7)\n";
    auto hall = std::make_shared<VendingMachine>("Вендинг в корпусе А", 1);
    {
        auto latte = std::make_shared<CoffeeProduct>("Латте", 145, 5, 300, true);
        auto bar = std::make_shared<SnackProduct>("Ореховый батончик", 90, 7, 45);
        auto porridge = std::make_shared<InstantMealProduct>("Овсяная каша", 95, 4, 3);
        auto reusableLatte = std::make_shared<LendableCoffee>("Латте в возвратном стакане", 160, 2, 250, true);
        auto crisps = std::make_shared<SnackProduct>("Сухарики", 60, 0, 40); // уже закончились
        latte->RegisterIn(*hall);
        bar->RegisterIn(*hall);
        porridge->RegisterIn(*hall);
        reusableLatte->RegisterIn(*hall);
        crisps->RegisterIn(*hall);
    }

    // span — окно на вектор автомата: ничего не копируется, вектор наружу не отдаётся.
    const std::span<const std::shared_ptr<BaseProduct>> catalog = hall->GetProducts();
    std::cout << "Товаров в каталоге (vector<shared_ptr<BaseProduct>>): " << catalog.size() << '\n';
    // GetCategory() виртуальный: по указателю на базу вызывается версия наследника.
    for (const auto& item : catalog.first(3)) // первые три элемента
    {
        std::cout << "  " << item->GetCategory() << ": " << item->GetName() << '\n';
    }
    const auto lendableCount = std::ranges::count_if(catalog, [](const auto& item) {
        return dynamic_cast<const ILendable*>(item.get()) != nullptr; // объект производного класса с интерфейсом
    });
    std::cout << "Из них с возвратной упаковкой (dynamic_cast): " << lendableCount << '\n';

    std::cout << "\n17. Алгоритмы над каталогом: sort, min/max_element, copy_if, any_of, views, erase_if (ЛР 7)\n";
    std::cout << "Порядок по возрастанию цены (copy + sort):\n";
    for (const auto& item : hall->SortedByPrice())
    {
        std::cout << "  " << item->GetPrice() << " руб. — " << item->GetName() << '\n';
    }
    if (const BaseProduct* cheapest = hall->FindCheapest())
        std::cout << "min_element, самый дешёвый: " << cheapest->GetName() << '\n';
    if (const BaseProduct* priciest = hall->FindMostExpensive())
        std::cout << "max_element, самый дорогой: " << priciest->GetName() << '\n';
    std::cout << "copy_if, товары до 100 руб.:";
    for (const auto& item : hall->ProductsUpTo(100))
    {
        std::cout << " «" << item->GetName() << "»";
    }
    std::cout << '\n';
    std::cout << std::boolalpha << "any_of, есть закончившийся товар: " << hall->HasSoldOut() << '\n';
    std::cout << "map, остаток по категориям:\n";
    for (const auto& [category, stock] : hall->StockByCategory())
    {
        std::cout << "  " << category << ": " << stock << '\n';
    }
    hall->PrintAvailableProducts(); // views::filter + views::transform
    const std::size_t removedProducts = hall->RemoveSoldOut();
    std::cout << "erase_if убрал закончившихся: " << removedProducts << ", в каталоге осталось: "
              << hall->GetProducts().size() << ", закончившиеся есть: " << hall->HasSoldOut() << '\n';

    std::cout << "\n18. Реестр выдач: vector, list, map и алгоритмы (ЛР 7)\n";
    LoanRegistry registry{ 3, FineCalculator{ [](int days) { return DailyFine(Category::eRegular) * days; } } };
    registry.AddLoan("Иванов", "Кофе в возвратном стакане");
    registry.AddLoan("Петров", "Снек в возвратном контейнере", 12);
    registry.AddLoan("Сидорова", "Кофе в возвратном стакане", 40);
    registry.AddLoan("Козлов", "Кофе в возвратном стакане", 2);
    registry.PrintLoans();
    std::cout << "find_if, Иванов вернул стакан: " << registry.MarkReturned("Иванов", "Кофе в возвратном стакане")
              << "; повторно: " << registry.MarkReturned("Иванов", "Кофе в возвратном стакане") << '\n';
    registry.SortByCustomer();
    std::cout << "После sort по фамилии:\n";
    registry.PrintLoans();
    if (const Loan* mostLate = registry.FindMostLate()) // используем сразу, пока реестр не менялся
        std::cout << "max_element, дольше всех не возвращает: " << mostLate->customer << '\n';
    std::cout << "copy_if, невозвращённых просрочек: " << registry.OverdueLoans().size()
              << "; copy, копия всех выдач: " << registry.Archive().size() << '\n';

    const std::vector<Rubles> fines = registry.CalculateFines(); // transform
    std::cout << "transform, штраф по каждой выдаче:";
    for (const Rubles fine : fines)
    {
        std::cout << ' ' << fine << ';';
    }
    std::cout << '\n';
    std::cout << "span, сумма штрафов: " << Total(fines)
              << "; первые три: " << Total(std::span{ fines }.first(3))
              << "; суточные тарифы (array): " << Total(DAILY_FINE) << '\n';
    std::cout << "any_of, просрочка больше 30 дней: " << registry.HasLongOverdue(30) << '\n';
    registry.PrintDebtors(); // views::filter + views::transform
    std::cout << "remove_if + erase, убрано возвращённых выдач: " << registry.RemoveReturned() << '\n';

    registry.Enqueue("Сидорова");
    registry.Enqueue("Иванов");
    registry.Enqueue("Петров");
    std::cout << "list, Петров в очереди: " << registry.IsWaiting("Петров")
              << "; ушёл из очереди (std::erase): " << registry.LeaveQueue("Петров")
              << "; ещё раз: " << registry.LeaveQueue("Петров") << '\n';
    registry.SortQueue(); // list::sort: std::sort со списком не работает
    registry.PrintQueue();

    registry.AccrueFines();
    registry.PrintDebts();

    std::cout << "\n19. std::variant и std::visit: оплата штрафа (ЛР 7)\n";
    {
        const std::vector<Payment> payments{
            Cash{ Rubles{ 50 } },
            Card{ Rubles{ 400 }, "4421" },
            Waiver{ "сотрудник" },
        };
        std::cout << "Способы оплаты:\n";
        for (const Payment& payment : payments)
        {
            std::cout << "  " << payment << '\n'; // std::visit с набором лямбд Overloaded
        }
        Rubles paidTotal{};
        std::ranges::for_each(payments, [&paidTotal](const Payment& payment) {
            paidTotal += PaidAmount(payment); // обобщённая лямбда в std::visit, ветка if constexpr
        });
        std::cout << "Сумма денег по всем способам (списание — без суммы): " << paidTotal << '\n';

        std::cout << "Погашение долгов:\n";
        registry.Settle("Петров", payments[0]);   // наличные: долг уменьшается
        registry.Settle("Сидорова", payments[1]); // карта: долг покрыт с запасом
        registry.Settle("Петров", payments[2]);   // списание: остаток долга убран
        registry.Settle("Козлов", payments[0]);   // долга у Козлова нет
        registry.PrintDebts();
    }

    std::cout << "\n20. Захват переменных в лямбдах (ЛР 7)\n";
    {
        int limit = 10;
        auto byValue = [limit](const Loan& loan) { return loan.overdueDays > limit; };      // копия: 10
        auto byReference = [&limit](const Loan& loan) { return loan.overdueDays > limit; }; // ссылка на limit
        limit = 30; // меняем переменную уже после создания обеих лямбд
        const auto loans = registry.GetLoans();
        std::cout << "limit = " << limit << ", по значению (видит 10): " << std::ranges::count_if(loans, byValue)
                  << ", по ссылке (видит 30): " << std::ranges::count_if(loans, byReference) << '\n';
        // Обе лямбды живут только в этом блоке, а limit объявлена раньше них: ссылка не повиснет.
        std::cout << "[this] в методе класса, CountDebtors() использует поле m_graceDays: "
                  << registry.CountDebtors() << '\n';
    }

    std::cout << "\n21. std::function в поле: поведение меняется лямбдой (ЛР 7)\n";
    {
        FineCalculator fineCalculator{ [](int days) { return DailyFine(Category::eRegular) * days; } };
        std::cout << "Обычный посетитель, 12 дн.: " << fineCalculator.FineFor(12) << '\n';
        // Студенческое правило: 5 руб. в день, но не больше 100 руб.
        fineCalculator.SetPolicy([](int days) { return std::min(DailyFine(Category::eStudent) * days, Rubles{ 100 }); });
        std::cout << "Студент, 12 дн.: " << fineCalculator.FineFor(12) << ", 40 дн.: " << fineCalculator.FineFor(40) << '\n';
        fineCalculator.SetPolicy([](int days) { return DailyFine(Category::eStaff) * days; });
        std::cout << "Сотрудник, 40 дн.: " << fineCalculator.FineFor(40) << '\n';

        // Для сравнения, ЛР 5: то же «сменное поведение», но объектом и отдельным классом на правило.
        std::cout << "ЛР 5, объект поведения StudentPricePolicy: цена 140 -> " << calculator.Calculate(140) << " руб.\n";

        try
        {
            FineCalculator broken{ FineCalculator::Policy{} };
            std::cout << broken.FineFor(1) << '\n';
        }
        catch (const std::invalid_argument& error)
        {
            std::cout << "Пустое правило отклонено: " << error.what() << '\n';
        }

        registry.SetFinePolicy([](int days) { return std::min(DailyFine(Category::eStudent) * days, Rubles{ 100 }); });
        std::cout << "Штрафы реестра после смены правила на студенческое: " << Total(registry.CalculateFines()) << '\n';
    }

    std::cout << "\n22. Обобщённая лямбда (ЛР 7)\n";
    {
        auto printAll = [](const auto& container) {
            for (const auto& element : container)
            {
                std::cout << element << "; ";
            }
            std::cout << '\n';
        };
        const std::vector<Rubles> sample{ Rubles{ 120 }, Rubles{ 45, 50 }, Rubles{ 15 } };
        const std::list<std::string> names{ "Иванов", "Петров", "Сидорова" };
        std::cout << "vector<Rubles>:      ";
        printAll(sample);
        std::cout << "list<string>:        ";
        printAll(names);
        std::cout << "array<Rubles, 3>:    ";
        printAll(DAILY_FINE);

        // C++20: имя параметра шаблона позволяет потребовать именно вектор.
        auto describeVector = []<typename T>(const std::vector<T>& values) {
            std::cout << "вектор из " << values.size() << " элем., наибольший: " << *std::ranges::max_element(values) << '\n';
        };
        describeVector(sample);
        describeVector(std::vector<int>{ 7, 42, 13 });
        // describeVector(names); // не компилируется: list не является vector
    }

    std::cout << "\n=== Конец программы ===\n";
    return 0;
}
