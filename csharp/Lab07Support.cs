using System.Linq;

namespace CampusVending;

/// <summary>
/// Демонстрация коллекций, LINQ, делегатов и лямбда-выражений для ЛР 7.
/// </summary>
public static class Lab07Demonstration
{
    private static readonly Rubles[] DailyFine =
    {
        new Rubles(10), new Rubles(5), new Rubles(0)
    };

    private sealed record CashPayment(Rubles Amount) : Payment;
    private sealed record CardPayment(Rubles Amount, string LastDigits) : Payment;
    private sealed record WaiverPayment(string Reason) : Payment;

    private abstract record Payment;

    /// <summary>Поле с заменяемым правилом расчёта.</summary>
    private sealed class FineCalculator
    {
        private Func<int, Rubles> _policy;

        public FineCalculator(Func<int, Rubles> policy)
        {
            _policy = policy ?? throw new ArgumentNullException(nameof(policy));
        }

        public void SetPolicy(Func<int, Rubles> policy)
        {
            _policy = policy ?? throw new ArgumentNullException(nameof(policy));
        }

        public Rubles Calculate(int overdueDays) => _policy(overdueDays);
    }

    public static void Run(BaseProduct[] products)
    {
        Console.WriteLine("\n=== ЛАБОРАТОРНАЯ РАБОТА 7 (C#): КОЛЛЕКЦИИ, LINQ И ЛЯМБДА-ФУНКЦИИ ===");

        // Массив фиксированного размера — аналог std::array.
        Console.WriteLine("\n1. Массивы и Span<T>");
        Console.WriteLine("Дневные штрафы: " + string.Join(", ", DailyFine));
        PrintSpan(DailyFine.AsSpan(0, 2));

        // List<T> — динамическая коллекция C#, аналог std::vector.
        // В ней хранятся ссылки на объекты базового типа, включая наследников.
        Console.WriteLine("\n2. Коллекция List<BaseProduct> и полиморфизм");
        var catalog = new List<BaseProduct>(products);
        foreach (BaseProduct product in catalog)
            Console.WriteLine(product.Describe());

        // LinkedList<T> удобен для очереди с удалением первого элемента.
        Console.WriteLine("\n3. LinkedList<T> — очередь покупателей");
        var waitlist = new LinkedList<string>(new[] { "Иванов", "Петров", "Сидорова" });
        Console.WriteLine("Очередь: " + string.Join(", ", waitlist));
        waitlist.AddLast("Кузнецов");
        string firstInQueue = waitlist.First!.Value;
        waitlist.RemoveFirst();
        Console.WriteLine($"Обслужен: {firstInQueue}; осталось: {string.Join(", ", waitlist)}");

        // SortedDictionary<TKey,TValue> хранит пары ключ-значение в порядке ключей.
        Console.WriteLine("\n4. SortedDictionary<string, Rubles> — задолженности");
        var debts = new SortedDictionary<string, Rubles>
        {
            ["Петров"] = new Rubles(120),
            ["Иванов"] = new Rubles(30)
        };
        debts["Сидорова"] = debts.TryGetValue("Сидорова", out Rubles oldDebt)
            ? oldDebt + new Rubles(15)
            : new Rubles(15);
        foreach (var debt in debts)
            Console.WriteLine($"{debt.Key}: {debt.Value}");

        Console.WriteLine("\n5. Поиск, минимумы и максимумы");
        BaseProduct cheapest = catalog.MinBy(item => item.Price)!;
        BaseProduct mostExpensive = catalog.MaxBy(item => item.Price)!;
        Console.WriteLine($"Самый дешёвый товар: {cheapest.Name}, {cheapest.Price} руб.");
        Console.WriteLine($"Самый дорогой товар: {mostExpensive.Name}, {mostExpensive.Price} руб.");
        Console.WriteLine($"Минимальная цена: {catalog.Min(item => item.Price)} руб.");
        Console.WriteLine($"Максимальная цена: {catalog.Max(item => item.Price)} руб.");
        Console.WriteLine($"Есть товар с названием «Капучино»: {catalog.Any(item => item.Name == "Капучино")}");
        Console.WriteLine($"Индекс первого товара: {catalog.IndexOf(products[0])}");
        Console.WriteLine($"Find — первый товар дороже 100 руб.: {catalog.Find(item => item.Price > 100)?.Name ?? "не найден"}");
        Console.WriteLine($"FindIndex — индекс товара дороже 100 руб.: {catalog.FindIndex(item => item.Price > 100)}");
        Console.WriteLine($"Содержит первый товар: {catalog.Contains(products[0])}");
        Console.WriteLine($"Поиск снека: {catalog.FirstOrDefault(item => item.Category == "перекус")?.Name ?? "не найден"}");

        Console.WriteLine("\n6. Копирование, фильтрация, удаление и сортировка");
        List<BaseProduct> expensiveProducts = catalog.Where(item => item.Price >= 100).ToList();
        List<BaseProduct> copiedCatalog = catalog.ToList();
        Console.WriteLine("Копия каталога: " + copiedCatalog.Count + " позиций");
        Console.WriteLine("Товары от 100 руб.: " + string.Join(", ", expensiveProducts.Select(item => item.Name)));
        copiedCatalog.Remove(products[0]);
        int removed = copiedCatalog.RemoveAll(item => item.Stock <= 0);
        Console.WriteLine($"Удалён один выбранный товар; удалено товаров без остатка: {removed}");
        copiedCatalog.Sort((left, right) => left.Price.CompareTo(right.Price));
        Console.WriteLine("Сортировка List.Sort: " + string.Join(", ", copiedCatalog.Select(item => item.Name)));
        Console.WriteLine("Сортировка LINQ OrderBy: " +
            string.Join(", ", catalog.OrderBy(item => item.Name).Select(item => item.Name)));

        // Select преобразует каждый товар в строку с краткой информацией.
        string[] productLabels = catalog
            .Select(item => $"{item.Name}: {item.Price} руб.")
            .ToArray();
        Console.WriteLine("Результат Select: " + string.Join("; ", productLabels));

        Console.WriteLine("\n7. Варианты оплаты через record и switch");
        Payment[] payments =
        {
            new CashPayment(new Rubles(120)),
            new CardPayment(new Rubles(250), "4421"),
            new WaiverPayment("служебная выдача")
        };
        foreach (Payment payment in payments)
            Console.WriteLine(DescribePayment(payment));

        Console.WriteLine("\n8. Func<T, TResult> как поле поведения");
        var calculator = new FineCalculator(days => new Rubles(10) * days);
        Console.WriteLine("Обычный тариф, 12 дней: " + calculator.Calculate(12));
        calculator.SetPolicy(days =>
        {
            Rubles amount = new Rubles(5) * days;
            return amount > new Rubles(100) ? new Rubles(100) : amount;
        });
        Console.WriteLine("Льготный тариф, 12 дней: " + calculator.Calculate(12));
        Console.WriteLine("Льготный тариф, 40 дней: " + calculator.Calculate(40));

        Console.WriteLine("\n9. Захват переменной лямбда-выражением");
        int limit = 1;
        Func<BaseProduct, bool> isExpensive = item => item.Price > limit;
        limit = 100;
        Console.WriteLine($"После изменения limit = {limit}, дорогих товаров: {catalog.Count(isExpensive)}");
        Console.WriteLine("Лямбда захватила переменную limit, а не её первоначальное значение.");

        Console.WriteLine("\n10. Обобщённые лямбда-выражения");
        Console.WriteLine("В C# нет обобщённых лямбд с параметром auto, как в C++.");
        Console.WriteLine("Вместо них используется обобщённый метод PrintItems<T>.");
        PrintItems(catalog);
        PrintItems(waitlist);
    }

    private static void PrintSpan(ReadOnlySpan<Rubles> amounts)
    {
        Rubles total = new Rubles(0);
        foreach (Rubles amount in amounts)
            total += amount;
        Console.WriteLine($"Span<T> — первые {amounts.Length} значения, сумма: {total}");
    }

    private static string DescribePayment(Payment payment) => payment switch
    {
        CashPayment cash => $"Наличными: {cash.Amount}",
        CardPayment card => $"Картой *{card.LastDigits}: {card.Amount}",
        WaiverPayment waiver => $"Списание: {waiver.Reason}",
        _ => throw new ArgumentOutOfRangeException(nameof(payment))
    };

    private static void PrintItems<T>(IEnumerable<T> items)
    {
        Console.WriteLine(string.Join("; ", items));
    }
}
