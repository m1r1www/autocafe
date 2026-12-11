namespace CampusVending;

/// <summary>Демонстрация коллекций, LINQ, делегатов и лямбда-выражений для ЛР 7.</summary>
public static class Lab07Demonstration
{
    private static readonly Rubles[] DailyFine =
    {
        new Rubles(10), new Rubles(5), new Rubles(0)
    };

    private abstract record Payment;
    private sealed record CashPayment(Rubles Amount) : Payment;
    private sealed record CardPayment(Rubles Amount, string LastDigits) : Payment;
    private sealed record WaiverPayment(string Reason) : Payment;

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

        public Rubles Calculate(int days) => _policy(days);
    }

    public static void Run(BaseProduct[] products, VendingMachine machine)
    {
        Console.WriteLine("\n--- Коллекции, LINQ и лямбда-выражения (ЛР 7) ---");

        Console.WriteLine("\n6. Массивы и Span<T>");
        Console.WriteLine("Дневные ставки: " + string.Join(", ", DailyFine));
        PrintSpan(DailyFine.AsSpan(0, 2));

        Console.WriteLine("\n7. List<BaseProduct> и полиморфизм");
        var catalog = new List<BaseProduct>(products);
        foreach (BaseProduct product in catalog)
            Console.WriteLine(product.Describe());

        Console.WriteLine("\n8. LinkedList<string> — очередь покупателей");
        var waitlist = new LinkedList<string>(new[] { "Иванов", "Петров", "Сидорова" });
        Console.WriteLine("Очередь: " + string.Join(", ", waitlist));
        waitlist.AddLast("Кузнецов");
        string first = waitlist.First!.Value;
        waitlist.RemoveFirst();
        Console.WriteLine($"Обслужен: {first}; осталось: {string.Join(", ", waitlist)}");

        Console.WriteLine("\n9. SortedDictionary<string, Rubles> — задолженности");
        var debts = new SortedDictionary<string, Rubles>
        {
            ["Петров"] = new Rubles(120),
            ["Иванов"] = new Rubles(30)
        };
        debts["Сидорова"] = debts.TryGetValue("Сидорова", out Rubles oldDebt)
            ? oldDebt + new Rubles(15) : new Rubles(15);
        foreach (var debt in debts)
            Console.WriteLine($"{debt.Key}: {debt.Value}");

        Console.WriteLine("\n10. Поиск, минимумы и максимумы");
        BaseProduct cheapest = catalog.MinBy(item => item.Price)!;
        BaseProduct mostExpensive = catalog.MaxBy(item => item.Price)!;
        Console.WriteLine($"Min: {catalog.Min(item => item.Price)} руб.; {cheapest.Name}");
        Console.WriteLine($"Max: {catalog.Max(item => item.Price)} руб.; {mostExpensive.Name}");
        Console.WriteLine($"IndexOf: {catalog.IndexOf(products[0])}");
        Console.WriteLine($"Contains: {catalog.Contains(products[0])}");
        Console.WriteLine($"Find: {catalog.Find(item => item.Price > 100)?.Name ?? "не найден"}");
        Console.WriteLine($"FindIndex: {catalog.FindIndex(item => item.Price > 100)}");
        Console.WriteLine($"FirstOrDefault (перекус): {catalog.FirstOrDefault(item => item.Category == "перекус")?.Name ?? "не найден"}");
        Console.WriteLine($"Any (Капучино): {catalog.Any(item => item.Name == "Капучино")}");

        Console.WriteLine("\n11. Копирование, фильтрация, удаление и сортировка");
        List<BaseProduct> copy = catalog.ToList();
        List<BaseProduct> expensive = catalog.Where(item => item.Price >= 100).ToList();
        Console.WriteLine("ToList: создана копия из " + copy.Count + " товаров");
        Console.WriteLine("Where: " + string.Join(", ", expensive.Select(item => item.Name)));
        copy.Remove(products[0]);
        int removed = copy.RemoveAll(item => item.Stock <= 0);
        Console.WriteLine($"Remove и RemoveAll: удалено товаров без остатка — {removed}");
        copy.Sort((left, right) => left.Price.CompareTo(right.Price));
        Console.WriteLine("List.Sort: " + string.Join(", ", copy.Select(item => item.Name)));
        Console.WriteLine("OrderBy: " + string.Join(", ", catalog.OrderBy(item => item.Name).Select(item => item.Name)));
        string[] labels = catalog.Select(item => $"{item.Name}: {item.Price} руб.").ToArray();
        Console.WriteLine("Select: " + string.Join("; ", labels));

        Console.WriteLine("\n12. Варианты оплаты: record и switch");
        Payment[] payments =
        {
            new CashPayment(new Rubles(120)),
            new CardPayment(new Rubles(250), "4421"),
            new WaiverPayment("служебная выдача")
        };
        foreach (Payment payment in payments)
            Console.WriteLine(DescribePayment(payment));

        Console.WriteLine("\n13. Func<int, Rubles> в поле");
        var calculator = new FineCalculator(days => new Rubles(10) * days);
        Console.WriteLine("Обычный тариф, 12 дней: " + calculator.Calculate(12));
        calculator.SetPolicy(days =>
        {
            Rubles amount = new Rubles(5) * days;
            return amount > new Rubles(100) ? new Rubles(100) : amount;
        });
        Console.WriteLine("Льготный тариф, 12 дней: " + calculator.Calculate(12));
        Console.WriteLine("Льготный тариф, 40 дней: " + calculator.Calculate(40));

        Console.WriteLine("\n14. Захват переменной лямбда-выражением");
        int limit = 1;
        Func<BaseProduct, bool> isExpensive = item => item.Price > limit; // лямбда захватывает саму переменную
        Console.WriteLine($"limit = {limit}, дорогих товаров: {catalog.Count(isExpensive)}");
        limit = 100;
        Console.WriteLine($"limit = {limit}, дорогих товаров: {catalog.Count(isExpensive)} (лямбда видит новое значение)");
        // В Java такая лямбда не скомпилировалась бы: захватывать можно только «эффективно финальные» переменные.
        Console.WriteLine($"Неявный захват this в методе класса: за 150 руб. можно купить {machine.CountAffordable(150)} " +
                          $"товара при размене {machine.ChangeBox} руб.");

        Console.WriteLine("\n15. Замена обобщённой лямбды обобщённым методом");
        PrintItems(catalog);
        PrintItems(waitlist);
    }

    private static void PrintSpan(ReadOnlySpan<Rubles> amounts)
    {
        Rubles total = new Rubles(0);
        foreach (Rubles amount in amounts)
            total += amount;
        Console.WriteLine($"Span: обработано {amounts.Length} значений, сумма {total}");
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
