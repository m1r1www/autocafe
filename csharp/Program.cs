using static System.Console;
using CampusVending;

internal static class Program
{
    private static void Main()
    {
        OutputEncoding = System.Text.Encoding.UTF8;
        WriteLine("=== УНИВЕРСИТЕТСКИЙ ВЕНДИНГ: ЛАБОРАТОРНАЯ РАБОТА 7 (C#) ===");

        var machine = new VendingMachine("Вендинг в корпусе Б");
        var coffee = new CoffeeProduct("Капучино", 140, 8, 250, true,
            new ProductDetails("Кофе с молоком для короткого перерыва"));
        var snack = new SnackProduct("Шоколадный батончик", 75, 12, 55);
        var meal = new InstantMealProduct("Лапша быстрого приготовления", 110, 6, 5,
            new ProductDetails("Горячее блюдо за 5 минут"));

        coffee.RegisterIn(machine);
        snack.RegisterIn(machine);
        meal.RegisterIn(machine);
        machine.PrintProducts();

        WriteLine("\n1. Поверхностное и глубокое копирование");
        var shallow = coffee.ShallowCopy();
        shallow.SetDetailsDescription("Описание изменено через поверхностную копию");
        WriteLine("Оригинал после изменения общей карточки: " + coffee.Describe());
        var deep = new CoffeeProduct(coffee);
        deep.SetDetailsDescription("Собственное описание глубокой копии");
        WriteLine("Глубокая копия: " + deep.Describe());

        WriteLine("\n2. Продажа товаров через автомат");
        var operatorOnDuty = new MachineOperator("Дежурный оператор", machine);
        operatorOnDuty.AddCoffee(20);
        operatorOnDuty.AddChange(500);
        operatorOnDuty.StartMachine();
        machine.SellProduct("Капучино", 150);
        machine.SellProduct("Шоколадный батончик", 100);
        machine.SellProduct("Лапша быстрого приготовления", 120);
        machine.PrintProducts();
        machine.PrintJournal();
        WriteLine(machine);
        operatorOnDuty.StopMachine();

        WriteLine("\n3. Интерфейс и возвратная упаковка");
        var reusableCoffee = new LendableCoffee("Капучино в возвратном стакане", 140, 3, 250, true);
        var reusableSnack = new LendableSnack("Батончик в возвратном контейнере", 80, 4, 50);
        BaseProduct baseReference = reusableCoffee;
        WriteLine("Вызов виртуального Describe(): " + baseReference.Describe());
        LendingService.IssueToCustomer(reusableCoffee, "Студент");
        reusableCoffee.Return();
        LendingService.IssueToCustomer(reusableSnack, "Посетитель");
        WriteLine("Проверка as: " + (baseReference as ILendable is not null ? "успешна" : "не поддерживается"));

        WriteLine("\n4. Обобщённые вычисления и каталоги (ЛР 6)");
        Rubles cupPrice = new(45, 50);
        Rubles total = 2 * cupPrice + new Rubles(10);
        WriteLine($"Перегрузка операторов: 2 * {cupPrice} + 10 руб. = {total}");
        WriteLine("Сравнение <: " + (cupPrice < total));
        WriteLine("Копейки внутри сборки: " + total.Kopecks);

        WriteLine("Percent<int>: " + StaticPolymorphism.Percent(3, 12) + "%");
        WriteLine("Percent<double>: " + StaticPolymorphism.Percent(1.5, 6.0) + "%");
        // Ошибка компиляции: типы аргументов должны совпадать и реализовывать INumber<T>.
        // StaticPolymorphism.Percent("3", "12");

        var coffeeCatalog = new LendingCatalog<LendableCoffee>();
        var snackCatalog = new LendingCatalog<LendableSnack>();
        coffeeCatalog.Add(reusableCoffee);
        snackCatalog.Add(reusableSnack);
        var allLendable = new LendingCatalog<ILendable>();
        allLendable.TakeAll(coffeeCatalog);
        allLendable.TakeAll(snackCatalog);
        WriteLine("Общий каталог после TakeAll<U>: " + allLendable.Count);

        // Ошибка компиляции: InstantMealProduct не реализует интерфейс ILendable.
        // var invalidCatalog = new LendingCatalog<InstantMealProduct>();

        WriteLine("\n5. Статическая и динамическая цена");
        var calculator = new PriceCalculator(new RegularPricePolicy());
        WriteLine("Обычная цена: " + calculator.Calculate(140) + " руб.");
        calculator.SetPolicy(new StudentPricePolicy());
        WriteLine("Студенческая цена: " + calculator.Calculate(140) + " руб.");

        Lab07Demonstration.Run(new BaseProduct[] { coffee, snack, meal }, machine);

        WriteLine("\n=== Конец программы ===");
    }
}
