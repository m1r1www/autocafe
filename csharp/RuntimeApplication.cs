using System.Globalization;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace CampusVending;

/// <summary>Полноценная консольная программа университетского вендингового автомата.</summary>
internal sealed class RuntimeApplication
{
    private const string DefaultPassword = "1234";
    private const int FirstProductNumber = 10;
    private readonly JsonSerializerOptions _jsonOptions = new() { WriteIndented = true, PropertyNameCaseInsensitive = true };
    private readonly string _dataDirectory;
    private readonly string _statePath;
    private readonly string _salesPath;
    private MachineState _state;
    private List<SaleRecord> _sales;
    private string _operatorPassword = DefaultPassword;

    public RuntimeApplication()
    {
        _dataDirectory = ResolveDataDirectory();
        Directory.CreateDirectory(_dataDirectory);
        _statePath = Path.Combine(_dataDirectory, "machine.json");
        _salesPath = Path.Combine(_dataDirectory, "sales.json");
        _state = LoadOrCreateState();
        _sales = LoadSales();
    }

    public void Run()
    {
        while (true)
        {
            Console.Clear();
            PrintBuyerScreen();
            Console.Write("Ваш выбор (номер товара, 1 — оператор, 0 — выход): ");
            string choice = (Console.ReadLine() ?? "").Trim();

            if (choice == "0")
            {
                if (ConfirmExit()) return;
                continue;
            }
            if (choice == "1")
            {
                OperatorLogin();
                continue;
            }
            if (int.TryParse(choice, out int number) && number >= FirstProductNumber)
            {
                Product? product = _state.Products.FirstOrDefault(p => p.Number == number);
                if (product is null)
                {
                    Pause("Товар с таким номером не найден.");
                    continue;
                }
                Purchase(product);
                continue;
            }
            Pause("Некорректный пункт меню.");
        }
    }

    private void PrintBuyerScreen()
    {
        Console.WriteLine("===============================================================");
        Console.WriteLine("                 УНИВЕРСИТЕТСКИЙ АВТОМАТ                       ");
        Console.WriteLine("===============================================================");
        Console.WriteLine($"Состояние: {(_state.IsWorking ? "РАБОТАЕТ" : "ВРЕМЕННО НЕ РАБОТАЕТ")}");
        Console.WriteLine();
        Console.WriteLine("Ассортимент:");
        PrintTable(
            new[] { "№", "Наименование", "Категория", "Цена, руб.", "Остаток, шт." },
            new[] { 4, 34, 20, 12, 13 },
            _state.Products.OrderBy(p => p.Number).Select(p => new[]
            {
                p.Number.ToString(), p.Name, p.Category, p.Price.ToString(), AvailableProductQuantity(p).ToString()
            }));
        Console.WriteLine("1  — режим обслуживания оператора");
        Console.WriteLine("0  — выход из программы");
        Console.WriteLine("Для покупки введите номер товара (начиная с 10).");
    }

    private void Purchase(Product product)
    {
        Console.Clear();
        Console.WriteLine($"Покупка: {product.Name}");
        Console.WriteLine($"Цена: {product.Price} руб.");
        if (!_state.IsWorking)
        {
            Pause("Автомат сейчас выключен. Обратитесь к оператору.");
            return;
        }
        if (AvailableProductQuantity(product) <= 0)
        {
            Pause("Товар закончился или все его партии просрочены.");
            return;
        }

        int paid = ReadWholeRubles("Внесите сумму целыми рублями (0 — отмена): ", allowZero: true);
        if (paid == 0) return;
        if (paid < product.Price)
        {
            Pause($"Недостаточно средств. Цена — {product.Price} руб., внесено — {paid} руб.");
            return;
        }

        int change = paid - product.Price;
        Dictionary<int, int>? changePlan = FindChange(change, _state.ChangeCash);
        if (changePlan is null)
        {
            Pause($"Автомат не может выдать сдачу {change} руб. Попробуйте оплатить без сдачи или обратитесь к оператору.");
            return;
        }

        Dictionary<string, int> recipe = product.Recipe ?? new Dictionary<string, int>();
        foreach (var requirement in recipe)
        {
            Ingredient? ingredient = _state.Ingredients.FirstOrDefault(i => i.Name == requirement.Key);
            if (ingredient is null || AvailableIngredientAmount(ingredient) < requirement.Value)
            {
                Pause($"Недостаточно ингредиента «{requirement.Key}». Продажа отменена, ресурсы не списаны.");
                return;
            }
        }

        // Сначала проверены все условия. Только после этого изменяются остатки и касса.
        ConsumeProduct(product, 1);
        foreach (var requirement in recipe)
            ConsumeIngredient(_state.Ingredients.First(i => i.Name == requirement.Key), requirement.Value);

        Dictionary<int, int> paymentPlan = SplitPayment(paid);
        AddNotes(_state.RevenueCash, paymentPlan);
        SubtractNotes(_state.ChangeCash, changePlan);
        _state.Revenue += product.Price;
        SaleRecord sale = new()
        {
            Date = DateTime.Now,
            ProductNumber = product.Number,
            ProductName = product.Name,
            Price = product.Price,
            Paid = paid,
            Change = change
        };
        _sales.Add(sale);
        SaveAll();

        Console.WriteLine();
        Console.WriteLine($"Покупка успешно завершена: {product.Name}.");
        Console.WriteLine($"Оплачено: {paid} руб.; стоимость: {product.Price} руб.; сдача: {change} руб.");
        if (changePlan.Count > 0)
            Console.WriteLine("Выданная сдача: " + FormatNotes(changePlan));
        Pause("Спасибо за покупку!");
    }

    private void OperatorLogin()
    {
        Console.Clear();
        Console.WriteLine("=== ВХОД ОПЕРАТОРА ===");
        Console.Write("Пароль: ");
        string password = Console.ReadLine() ?? "";
        if (password != _operatorPassword)
        {
            Pause("Неверный пароль.");
            return;
        }
        OperatorMenu();
    }

    private void OperatorMenu()
    {
        while (true)
        {
            Console.Clear();
            Console.WriteLine("================ РЕЖИМ ОБСЛУЖИВАНИЯ ================");
            Console.WriteLine($"Автомат: {(_state.IsWorking ? "работает" : "выключен")}");
            Console.WriteLine("1. Включить автомат");
            Console.WriteLine("2. Выключить автомат");
            Console.WriteLine("3. Просмотреть ассортимент и партии товаров");
            Console.WriteLine("4. Добавить партию товара");
            Console.WriteLine("5. Просмотреть ингредиенты и партии");
            Console.WriteLine("6. Добавить партию ингредиента");
            Console.WriteLine("7. Списать просроченные партии");
            Console.WriteLine("8. Пополнить кассету размена");
            Console.WriteLine("9. Просмотреть состояние кассы");
            Console.WriteLine("10. Изъять выручку");
            Console.WriteLine("11. Отчёт о продажах за сегодня");
            Console.WriteLine("12. Отчёт о продажах за период");
            Console.WriteLine("13. Рейтинг популярных товаров");
            Console.WriteLine("14. Изменить пароль оператора");
            Console.WriteLine("0. Вернуться к меню покупателя");
            Console.Write("Выберите действие: ");
            string choice = (Console.ReadLine() ?? "").Trim();
            switch (choice)
            {
                case "1": _state.IsWorking = true; SaveAll(); Pause("Автомат включён."); break;
                case "2": _state.IsWorking = false; SaveAll(); Pause("Автомат выключен."); break;
                case "3": ShowProductsAndBatches(); break;
                case "4": AddProductBatch(); break;
                case "5": ShowIngredients(); break;
                case "6": AddIngredientBatch(); break;
                case "7": WriteOffExpired(); break;
                case "8": RefillChange(); break;
                case "9": ShowCash(); break;
                case "10": WithdrawRevenue(); break;
                case "11": ShowDailyReport(); break;
                case "12": ShowPeriodReport(); break;
                case "13": ShowRating(); break;
                case "14": ChangePassword(); break;
                case "0": return;
                default: Pause("Неизвестная команда."); break;
            }
        }
    }

    private void ShowProductsAndBatches()
    {
        Console.Clear();
        var rows = new List<string[]>();
        foreach (Product p in _state.Products.OrderBy(p => p.Number))
        {
            if (p.Batches.Count == 0)
                rows.Add(new[] { p.Number.ToString(), p.Name, p.Category, p.Price.ToString(), "0", "—", "НЕТ ПАРТИЙ" });
            foreach (StockBatch batch in p.Batches.OrderBy(b => b.Expiry))
                rows.Add(new[] { p.Number.ToString(), p.Name, p.Category, p.Price.ToString(), batch.Quantity.ToString(), batch.Expiry.ToString("dd.MM.yyyy"), batch.Expiry.Date < DateTime.Today ? "ПРОСРОЧЕНА" : "годна" });
        }
        PrintTable(new[] { "№", "Товар", "Категория", "Цена", "Кол-во", "Годен до", "Статус" },
            new[] { 4, 22, 14, 8, 8, 12, 12 }, rows);
        Pause();
    }

    private void AddProductBatch()
    {
        Console.Clear();
        ShowProductChoices();
        Product? product = FindProductByNumber(ReadInt("Номер товара: ", FirstProductNumber, 9999));
        if (product is null) { Pause("Товар не найден."); return; }
        int quantity = ReadInt("Количество: ", 1, 1000000);
        DateTime expiry = ReadDate("Срок годности (ГГГГ-ММ-ДД): ");
        product.Batches.Add(new StockBatch { Quantity = quantity, Expiry = expiry });
        SaveAll();
        Pause("Партия товара добавлена.");
    }

    private void ShowIngredients()
    {
        Console.Clear();
        var rows = new List<string[]>();
        for (int i = 0; i < _state.Ingredients.Count; i++)
        {
            Ingredient item = _state.Ingredients[i];
            if (item.Batches.Count == 0)
                rows.Add(new[] { (i + 1).ToString(), item.Name, $"{AvailableIngredientAmount(item)} {item.Unit}", "—", "0", "НЕТ ПАРТИЙ" });
            foreach (StockBatch batch in item.Batches.OrderBy(b => b.Expiry))
                rows.Add(new[] { (i + 1).ToString(), item.Name, $"{AvailableIngredientAmount(item)} {item.Unit}", batch.Quantity.ToString(), batch.Expiry.ToString("dd.MM.yyyy"), batch.Expiry.Date < DateTime.Today ? "ПРОСРОЧЕНА" : "годна" });
        }
        PrintTable(new[] { "№", "Ингредиент", "Доступно, ед.", "В партии", "Годен до", "Статус" },
            new[] { 4, 22, 18, 12, 13, 14 }, rows);
        Pause();
    }

    private void AddIngredientBatch()
    {
        Console.Clear();
        PrintTable(new[] { "№", "Ингредиент", "Единица" }, new[] { 4, 28, 12 },
            _state.Ingredients.Select((item, index) => new[] { (index + 1).ToString(), item.Name, item.Unit }));
        int index = ReadInt("Номер ингредиента: ", 1, _state.Ingredients.Count) - 1;
        Ingredient ingredient = _state.Ingredients[index];
        int quantity = ReadInt($"Количество ({ingredient.Unit}): ", 1, 10000000);
        DateTime expiry = ReadDate("Срок годности (ГГГГ-ММ-ДД): ");
        ingredient.Batches.Add(new StockBatch { Quantity = quantity, Expiry = expiry });
        SaveAll();
        Pause("Партия ингредиента добавлена.");
    }

    private void WriteOffExpired()
    {
        Console.Clear();
        DateTime today = DateTime.Today;
        int writtenOff = 0;
        var rows = new List<string[]>();
        foreach (Product product in _state.Products)
        {
            int expired = product.Batches.Where(b => b.Expiry.Date < today).Sum(b => b.Quantity);
            if (expired > 0) rows.Add(new[] { "Товар", product.Name, expired.ToString(), "шт." });
            writtenOff += WriteOff(product.Batches, today);
        }
        foreach (Ingredient ingredient in _state.Ingredients)
        {
            int expired = ingredient.Batches.Where(b => b.Expiry.Date < today).Sum(b => b.Quantity);
            if (expired > 0) rows.Add(new[] { "Ингредиент", ingredient.Name, expired.ToString(), ingredient.Unit });
            writtenOff += WriteOff(ingredient.Batches, today);
        }
        if (rows.Count > 0) PrintTable(new[] { "Тип", "Наименование", "Списано", "Ед." }, new[] { 14, 30, 12, 8 }, rows);
        else Console.WriteLine("Просроченных остатков нет.");
        SaveAll();
        Pause($"Списано просроченных единиц: {writtenOff}.");
    }

    private void RefillChange()
    {
        Console.Clear();
        if (_state.IsWorking) { Pause("Для пополнения кассеты сначала выключите автомат."); return; }
        int amount = ReadWholeRubles("Сумма пополнения (целые рубли): ", allowZero: false);
        Dictionary<int, int> plan = AllocateRefill(amount);
        if (plan.Count == 0) { Pause("Сумма должна быть кратна 10 рублям."); return; }
        AddNotes(_state.ChangeCash, plan);
        SaveAll();
        Pause($"Кассета пополнена на {amount} руб.\nРаспределение: {FormatNotes(plan)}");
    }

    private void ShowCash()
    {
        Console.Clear();
        Console.WriteLine("Кассета размена:");
        PrintNotes(_state.ChangeCash);
        Console.WriteLine($"Итого размен: {SumNotes(_state.ChangeCash)} руб.");
        Console.WriteLine();
        Console.WriteLine("Накопленная выручка:");
        PrintNotes(_state.RevenueCash);
        Console.WriteLine($"Выручка по продажам: {_state.Revenue} руб.");
        Pause();
    }

    private void WithdrawRevenue()
    {
        Console.Clear();
        int amount = SumNotes(_state.RevenueCash);
        if (amount == 0) { Pause("Выручка для изъятия отсутствует."); return; }
        PrintNotes(_state.RevenueCash);
        Console.WriteLine($"К изъятию: {amount} руб.");
        if (!Confirm("Изъять всю выручку? (д/н): ")) { Pause("Операция отменена."); return; }
        _state.RevenueCash.Clear();
        _state.Revenue = 0;
        SaveAll();
        Pause($"Изъято {amount} руб.");
    }

    private void ShowDailyReport()
    {
        DateTime today = DateTime.Today;
        ShowReport(_sales.Where(s => s.Date.Date == today).ToList(), $"Отчёт за {today:dd.MM.yyyy}");
    }

    private void ShowPeriodReport()
    {
        Console.Clear();
        DateTime from = ReadDate("Начальная дата (ГГГГ-ММ-ДД): ");
        DateTime to = ReadDate("Конечная дата (ГГГГ-ММ-ДД): ");
        if (to < from) { Pause("Конечная дата не может быть раньше начальной."); return; }
        ShowReport(_sales.Where(s => s.Date.Date >= from.Date && s.Date.Date <= to.Date).ToList(), $"Отчёт за период {from:dd.MM.yyyy} — {to:dd.MM.yyyy}");
    }

    private void ShowReport(List<SaleRecord> records, string title)
    {
        Console.Clear();
        Console.WriteLine(title);
        PrintTable(new[] { "Дата и время", "№ товара", "Наименование", "Цена, руб.", "Оплачено", "Сдача" },
            new[] { 18, 10, 30, 12, 12, 10 },
            records.OrderBy(s => s.Date).Select(s => new[]
            {
                s.Date.ToString("dd.MM.yyyy HH:mm"), s.ProductNumber.ToString(), s.ProductName,
                s.Price.ToString(), s.Paid.ToString(), s.Change.ToString()
            }));
        Console.WriteLine();
        PrintTable(new[] { "Показатель", "Значение" }, new[] { 24, 18 }, new[]
        {
            new[] { "Количество продаж", records.Count.ToString() },
            new[] { "Сумма продаж, руб.", records.Sum(s => s.Price).ToString() }
        });
        Pause();
    }

    private void ShowRating()
    {
        Console.Clear();
        Console.WriteLine("Рейтинг товаров по количеству продаж:");
        var rating = _sales.GroupBy(s => s.ProductName)
            .Select(g => new { Name = g.Key, Count = g.Count(), Total = g.Sum(s => s.Price) })
            .OrderByDescending(g => g.Count).ThenBy(g => g.Name).ToList();
        if (rating.Count == 0) Console.WriteLine("Продаж пока нет.");
        else PrintTable(new[] { "Место", "Товар", "Продано, шт.", "Выручка, руб." },
            new[] { 8, 34, 15, 17 },
            rating.Select((item, index) => new[] { (index + 1).ToString(), item.Name, item.Count.ToString(), item.Total.ToString() }));
        Pause();
    }

    private void ChangePassword()
    {
        Console.Clear();
        Console.Write("Текущий пароль: ");
        if ((Console.ReadLine() ?? "") != _operatorPassword) { Pause("Неверный пароль."); return; }
        Console.Write("Новый пароль: ");
        string next = Console.ReadLine() ?? "";
        if (string.IsNullOrWhiteSpace(next)) { Pause("Пароль не может быть пустым."); return; }
        Console.Write("Повторите новый пароль: ");
        if ((Console.ReadLine() ?? "") != next) { Pause("Пароли не совпадают."); return; }
        _operatorPassword = next;
        Pause("Пароль изменён. Он действует до завершения программы; после перезапуска используется пароль 1234.");
    }

    private MachineState LoadOrCreateState()
    {
        if (File.Exists(_statePath))
        {
            try
            {
                MachineState? loaded = JsonSerializer.Deserialize<MachineState>(File.ReadAllText(_statePath), _jsonOptions);
                if (loaded is not null && loaded.Products.Count > 0) return loaded;
            }
            catch { Console.WriteLine("Файл состояния повреждён. Созданы начальные данные."); }
        }
        MachineState state = CreateInitialState();
        File.WriteAllText(_statePath, JsonSerializer.Serialize(state, _jsonOptions));
        return state;
    }

    private List<SaleRecord> LoadSales()
    {
        if (!File.Exists(_salesPath)) return new List<SaleRecord>();
        try { return JsonSerializer.Deserialize<List<SaleRecord>>(File.ReadAllText(_salesPath), _jsonOptions) ?? new(); }
        catch { return new List<SaleRecord>(); }
    }

    private void SaveAll()
    {
        File.WriteAllText(_statePath, JsonSerializer.Serialize(_state, _jsonOptions));
        File.WriteAllText(_salesPath, JsonSerializer.Serialize(_sales, _jsonOptions));
    }

    private static MachineState CreateInitialState()
    {
        DateTime expiry = DateTime.Today.AddMonths(6);
        MachineState state = new() { IsWorking = true };
        state.Products.Add(new Product { Number = 10, Name = "Эспрессо", Category = "Кофе", Price = 90, Recipe = new() { ["Кофе"] = 8, ["Вода"] = 30 }, Batches = new() { new() { Quantity = 30, Expiry = expiry } } });
        state.Products.Add(new Product { Number = 11, Name = "Американо", Category = "Кофе", Price = 110, Recipe = new() { ["Кофе"] = 8, ["Вода"] = 120 }, Batches = new() { new() { Quantity = 25, Expiry = expiry } } });
        state.Products.Add(new Product { Number = 12, Name = "Капучино", Category = "Кофе", Price = 140, Recipe = new() { ["Кофе"] = 8, ["Вода"] = 80, ["Молоко"] = 100, ["Стаканы"] = 1 }, Batches = new() { new() { Quantity = 25, Expiry = expiry } } });
        state.Products.Add(new Product { Number = 13, Name = "Чай", Category = "Напиток", Price = 70, Recipe = new() { ["Вода"] = 200, ["Стаканы"] = 1 }, Batches = new() { new() { Quantity = 20, Expiry = expiry } } });
        state.Products.Add(new Product { Number = 14, Name = "Шоколадный батончик", Category = "Снек", Price = 75, Recipe = new(), Batches = new() { new() { Quantity = 40, Expiry = expiry } } });
        state.Products.Add(new Product { Number = 15, Name = "Сэндвич", Category = "Готовая еда", Price = 160, Recipe = new(), Batches = new() { new() { Quantity = 12, Expiry = DateTime.Today.AddDays(4) } } });
        state.Products.Add(new Product { Number = 16, Name = "Лапша быстрого приготовления", Category = "Быстрое блюдо", Price = 110, Recipe = new() { ["Вода"] = 250 }, Batches = new() { new() { Quantity = 18, Expiry = expiry } } });
        state.Products.Add(new Product { Number = 17, Name = "Овсяная каша", Category = "Быстрое блюдо", Price = 95, Recipe = new() { ["Вода"] = 180 }, Batches = new() { new() { Quantity = 15, Expiry = expiry } } });
        state.Ingredients.Add(new Ingredient { Name = "Кофе", Unit = "г", Batches = new() { new() { Quantity = 2000, Expiry = expiry } } });
        state.Ingredients.Add(new Ingredient { Name = "Вода", Unit = "мл", Batches = new() { new() { Quantity = 30000, Expiry = expiry } } });
        state.Ingredients.Add(new Ingredient { Name = "Молоко", Unit = "мл", Batches = new() { new() { Quantity = 5000, Expiry = DateTime.Today.AddDays(7) } } });
        state.Ingredients.Add(new Ingredient { Name = "Стаканы", Unit = "шт", Batches = new() { new() { Quantity = 100, Expiry = expiry } } });
        state.ChangeCash = new() { [1000] = 3, [100] = 15, [50] = 10, [10] = 20, [5] = 20 };
        state.RevenueCash = new();
        state.Revenue = 0;
        return state;
    }

    private static string ResolveDataDirectory()
    {
        string current = Directory.GetCurrentDirectory();
        if (Directory.Exists(Path.Combine(current, "csharp")) && File.Exists(Path.Combine(current, "csharp", "CampusVending.csproj")))
            return Path.Combine(current, "csharp", "data");
        if (File.Exists(Path.Combine(current, "CampusVending.csproj"))) return Path.Combine(current, "data");
        string baseDir = AppContext.BaseDirectory;
        DirectoryInfo? dir = new(baseDir);
        while (dir is not null)
        {
            if (File.Exists(Path.Combine(dir.FullName, "CampusVending.csproj"))) return Path.Combine(dir.FullName, "data");
            if (Directory.Exists(Path.Combine(dir.FullName, "csharp")) && File.Exists(Path.Combine(dir.FullName, "csharp", "CampusVending.csproj"))) return Path.Combine(dir.FullName, "csharp", "data");
            dir = dir.Parent;
        }
        return Path.Combine(current, "data");
    }

    private static int AvailableProductQuantity(Product product) => product.Batches.Where(b => b.Expiry.Date >= DateTime.Today).Sum(b => b.Quantity);
    private static int AvailableIngredientAmount(Ingredient ingredient) => ingredient.Batches.Where(b => b.Expiry.Date >= DateTime.Today).Sum(b => b.Quantity);

    private static void ConsumeProduct(Product product, int quantity) => ConsumeBatches(product.Batches, quantity);
    private static void ConsumeIngredient(Ingredient ingredient, int quantity) => ConsumeBatches(ingredient.Batches, quantity);

    private static void ConsumeBatches(List<StockBatch> batches, int quantity)
    {
        foreach (StockBatch batch in batches.Where(b => b.Expiry.Date >= DateTime.Today && b.Quantity > 0).OrderBy(b => b.Expiry).ToList())
        {
            int take = Math.Min(batch.Quantity, quantity);
            batch.Quantity -= take;
            quantity -= take;
            if (quantity == 0) return;
        }
        if (quantity > 0) throw new InvalidOperationException("Недостаточно остатка при списании партии.");
    }

    private static int WriteOff(List<StockBatch> batches, DateTime today)
    {
        int total = 0;
        foreach (StockBatch batch in batches.Where(b => b.Expiry.Date < today)) { total += batch.Quantity; batch.Quantity = 0; }
        return total;
    }

    private static Dictionary<int, int>? FindChange(int amount, Dictionary<int, int> cash)
    {
        if (amount == 0) return new Dictionary<int, int>();
        int[] denominations = cash.Keys.Where(d => d > 0 && cash[d] > 0).OrderByDescending(d => d).ToArray();
        Dictionary<int, int> result = new();
        bool Search(int index, int remaining)
        {
            if (remaining == 0) return true;
            if (index >= denominations.Length) return false;
            int denomination = denominations[index];
            int max = Math.Min(cash[denomination], remaining / denomination);
            for (int count = max; count >= 0; count--)
            {
                result[denomination] = count;
                if (Search(index + 1, remaining - count * denomination)) return true;
            }
            result.Remove(denomination);
            return false;
        }
        return Search(0, amount) ? result.Where(x => x.Value > 0).ToDictionary(x => x.Key, x => x.Value) : null;
    }

    // Покупатель вводит только общую сумму. Для учебной модели она автоматически раскладывается на номиналы.
    private static Dictionary<int, int> SplitPayment(int amount)
    {
        int[] denominations = { 5000, 2000, 1000, 500, 200, 100, 50, 10, 5, 2, 1 };
        Dictionary<int, int> result = new();
        int rest = amount;
        foreach (int denomination in denominations)
        {
            int count = rest / denomination;
            if (count > 0) result[denomination] = count;
            rest %= denomination;
        }
        return result;
    }

    // Раскладка пополнения кассеты: 60% по 1000, 30% по 100 и 10% по 50.
    private static Dictionary<int, int> AllocateRefill(int amount)
    {
        if (amount <= 0 || amount % 10 != 0) return new();
        int thousands = (int)((long)amount * 60 / 100 / 1000);
        int hundreds = (int)((long)amount * 30 / 100 / 100);
        int fifties = (int)((long)amount * 10 / 100 / 50);
        Dictionary<int, int> plan = new();
        if (thousands > 0) plan[1000] = thousands;
        if (hundreds > 0) plan[100] = hundreds;
        if (fifties > 0) plan[50] = fifties;
        int rest = amount - SumNotes(plan);
        int[] smaller = { 1000, 500, 200, 100, 50, 10 };
        foreach (int denomination in smaller)
        {
            int count = rest / denomination;
            if (count > 0) plan[denomination] = plan.GetValueOrDefault(denomination) + count;
            rest %= denomination;
        }
        return rest == 0 ? plan : new();
    }

    private static void AddNotes(Dictionary<int, int> target, Dictionary<int, int> addition)
    {
        foreach (var pair in addition) target[pair.Key] = target.GetValueOrDefault(pair.Key) + pair.Value;
    }

    private static void SubtractNotes(Dictionary<int, int> target, Dictionary<int, int> subtraction)
    {
        foreach (var pair in subtraction)
        {
            target[pair.Key] -= pair.Value;
            if (target[pair.Key] <= 0) target.Remove(pair.Key);
        }
    }

    private static int SumNotes(Dictionary<int, int> notes) => notes.Sum(x => x.Key * x.Value);
    private static string FormatNotes(Dictionary<int, int> notes) => notes.OrderByDescending(x => x.Key).Select(x => $"{x.Key} руб. × {x.Value}").Aggregate((a, b) => a + ", " + b);
    private static void PrintNotes(Dictionary<int, int> notes)
    {
        if (notes.Count == 0) { Console.WriteLine("Купюр нет."); return; }
        PrintTable(new[] { "Номинал, руб.", "Количество", "Сумма, руб." }, new[] { 16, 14, 16 },
            notes.OrderByDescending(x => x.Key).Select(item => new[] { item.Key.ToString(), item.Value.ToString(), (item.Key * item.Value).ToString() }));
    }

    private static void PrintTable(string[] headers, int[] widths, IEnumerable<string[]> rows)
    {
        if (headers.Length != widths.Length) throw new ArgumentException("Количество заголовков и ширин столбцов не совпадает.");
        string border = "+" + string.Join("+", widths.Select(width => new string('-', width + 2))) + "+";
        Console.WriteLine(border);
        PrintTableRow(headers, widths);
        Console.WriteLine(border);
        bool hasRows = false;
        foreach (string[] row in rows)
        {
            hasRows = true;
            PrintTableRow(row, widths);
        }
        if (!hasRows) PrintTableRow(new[] { "Нет данных" }.Concat(Enumerable.Repeat("", headers.Length - 1)).ToArray(), widths);
        Console.WriteLine(border);
    }

    private static void PrintTableRow(string[] values, int[] widths)
    {
        Console.Write("|");
        for (int i = 0; i < widths.Length; i++)
        {
            string value = i < values.Length ? values[i] : "";
            if (value.Length > widths[i]) value = TrimTo(value, widths[i]);
            Console.Write(" " + value.PadRight(widths[i]) + " |");
        }
        Console.WriteLine();
    }

    private static void PrintBatches(List<StockBatch> batches)
    {
        PrintTable(new[] { "Количество", "Годен до", "Статус" }, new[] { 12, 14, 16 },
            batches.OrderBy(b => b.Expiry).Select(batch => new[]
            {
                batch.Quantity.ToString(), batch.Expiry.ToString("dd.MM.yyyy"),
                batch.Expiry.Date < DateTime.Today ? "ПРОСРОЧЕНА" : "годна"
            }));
    }

    private void ShowProductChoices()
    {
        PrintTable(new[] { "№", "Товар", "Категория", "Цена, руб." }, new[] { 5, 32, 20, 12 },
            _state.Products.OrderBy(p => p.Number).Select(p => new[] { p.Number.ToString(), p.Name, p.Category, p.Price.ToString() }));
    }

    private Product? FindProductByNumber(int number) => _state.Products.FirstOrDefault(p => p.Number == number);

    private static int ReadWholeRubles(string prompt, bool allowZero)
    {
        while (true)
        {
            Console.Write(prompt);
            string input = (Console.ReadLine() ?? "").Trim();
            if (allowZero && input == "0") return 0;
            if (int.TryParse(input, NumberStyles.None, CultureInfo.InvariantCulture, out int value) && value > 0) return value;
            if (input.Contains('.') || input.Contains(',')) Console.WriteLine("Автомат не принимает копейки. Введите сумму целым числом рублей.");
            else Console.WriteLine("Введите положительную сумму целым числом рублей без лишних символов.");
        }
    }

    private static int ReadInt(string prompt, int min, int max)
    {
        while (true)
        {
            Console.Write(prompt);
            if (int.TryParse(Console.ReadLine(), out int value) && value >= min && value <= max) return value;
            Console.WriteLine($"Введите целое число от {min} до {max}.");
        }
    }

    private static DateTime ReadDate(string prompt)
    {
        while (true)
        {
            Console.Write(prompt);
            if (DateTime.TryParseExact(Console.ReadLine(), "yyyy-MM-dd", CultureInfo.InvariantCulture, DateTimeStyles.None, out DateTime value)) return value.Date;
            Console.WriteLine("Неверная дата. Используйте формат ГГГГ-ММ-ДД.");
        }
    }

    private static bool Confirm(string prompt)
    {
        while (true)
        {
            Console.Write(prompt);
            string value = (Console.ReadLine() ?? "").Trim().ToLowerInvariant();
            if (value is "д" or "y" or "yes") return true;
            if (value is "н" or "n" or "no") return false;
            Console.WriteLine("Введите д/н или y/n.");
        }
    }

    private static bool ConfirmExit()
    {
        while (true)
        {
            Console.Write("Вы уверены, что хотите выйти? (y/n): ");
            string value = (Console.ReadLine() ?? "").Trim().ToLowerInvariant();
            if (value == "y") return true;
            if (value == "n") return false;
            Console.WriteLine("Введите только y или n.");
        }
    }

    private static string TrimTo(string value, int length) => value.Length <= length ? value : value[..(length - 1)] + "…";

    private static void Pause(string? message = null)
    {
        if (!string.IsNullOrEmpty(message)) Console.WriteLine(message);
        Console.WriteLine("Нажмите Enter, чтобы продолжить...");
        Console.ReadLine();
    }

    public sealed class MachineState
    {
        public bool IsWorking { get; set; }
        public int Revenue { get; set; }
        public List<Product> Products { get; set; } = new();
        public List<Ingredient> Ingredients { get; set; } = new();
        public Dictionary<int, int> ChangeCash { get; set; } = new();
        public Dictionary<int, int> RevenueCash { get; set; } = new();
    }

    public sealed class Product
    {
        public int Number { get; set; }
        public string Name { get; set; } = "";
        public string Category { get; set; } = "";
        public int Price { get; set; }
        public Dictionary<string, int> Recipe { get; set; } = new();
        public List<StockBatch> Batches { get; set; } = new();
    }

    public sealed class Ingredient
    {
        public string Name { get; set; } = "";
        public string Unit { get; set; } = "";
        public List<StockBatch> Batches { get; set; } = new();
    }

    public sealed class StockBatch
    {
        public int Quantity { get; set; }
        public DateTime Expiry { get; set; }
    }

    public sealed class SaleRecord
    {
        public DateTime Date { get; set; }
        public int ProductNumber { get; set; }
        public string ProductName { get; set; } = "";
        public int Price { get; set; }
        public int Paid { get; set; }
        public int Change { get; set; }
    }
}
