namespace CampusVending;

/// <summary>Автомат с каталогом напитков, снеков и готовых блюд.</summary>
public sealed class VendingMachine
{
    // Коллекции не используются: данные лежат в массивах фиксированного размера,
    // а число занятых элементов хранится в отдельных счётчиках.
    private const int MaxProducts = 32;
    private const int MaxJournalEntries = 64;

    private readonly BaseProduct[] _products = new BaseProduct[MaxProducts];
    private int _productCount;
    private readonly Ingredient _coffee;
    private readonly string[] _journal = new string[MaxJournalEntries];
    private int _journalCount;

    public string Name { get; }
    public bool IsWorking { get; private set; }
    public int Revenue { get; private set; }
    public int ChangeBox { get; private set; }

    public VendingMachine(string name)
    {
        Name = name;
        IsWorking = false;
        _coffee = new Ingredient("Кофе", 60, 100);
        Console.WriteLine($"[VendingMachine] создан: {Name}");
    }

    public void AddProduct(BaseProduct product)
    {
        ArgumentNullException.ThrowIfNull(product);
        for (int i = 0; i < _productCount; i++)
        {
            if (_products[i].InventoryNumber == product.InventoryNumber)
            {
                Console.WriteLine($"[VendingMachine] товар уже добавлен: {product.Name}");
                return;
            }
        }
        if (_productCount == _products.Length)
        {
            Console.WriteLine($"[VendingMachine] ОТКАЗ: каталог заполнен, товар не добавлен: {product.Name}");
            return;
        }
        _products[_productCount] = product;
        _productCount++;
        Console.WriteLine($"[VendingMachine] в каталог добавлен: {product.Name}");
    }

    // Перегрузка: поиск товара по названию или по инвентарному номеру.
    // Используется точное сравнение, как и при продаже товара.
    public BaseProduct? FindProduct(string name) => FindByName(name);

    public BaseProduct? FindProduct(int inventoryNumber)
    {
        for (int i = 0; i < _productCount; i++)
        {
            if (_products[i].InventoryNumber == inventoryNumber) return _products[i];
        }
        return null;
    }

    public bool SellProduct(string name, int paid)
    {
        if (!IsWorking)
        {
            Console.WriteLine("[VendingMachine] ОТКАЗ: автомат выключен");
            return false;
        }

        BaseProduct? product = FindByName(name);
        if (product is null || product.Stock <= 0)
        {
            Console.WriteLine($"[VendingMachine] ОТКАЗ: товар отсутствует или закончился: {name}");
            return false;
        }
        if (paid < product.Price)
        {
            Console.WriteLine($"[VendingMachine] ОТКАЗ: недостаточно денег, цена {product.Price}, внесено {paid}");
            return false;
        }

        int change = paid - product.Price;
        if (change > ChangeBox)
        {
            Console.WriteLine($"[VendingMachine] ОТКАЗ: недостаточно размена, требуется {change}, в кассете {ChangeBox}");
            return false;
        }

        if (!product.SellOne()) return false;
        ChangeBox -= change;
        Revenue += product.Price;
        AddJournalEntry($"{product.Name} — {product.Price} руб., сдача {change} руб.");
        Console.WriteLine($"[VendingMachine] выдан товар: {product.Name}, сдача {change} руб.");
        return true;
    }

    internal bool AddChange(int amount)
    {
        if (IsWorking)
        {
            Console.WriteLine("[VendingMachine] ОТКАЗ: размен можно пополнять только при выключенном автомате");
            return false;
        }
        if (amount <= 0) return false;
        ChangeBox += amount;
        return true;
    }

    // Поиск по названию: точное сравнение, как и при продаже товара.
    private BaseProduct? FindByName(string name)
    {
        for (int i = 0; i < _productCount; i++)
        {
            if (StringComparer.Ordinal.Equals(_products[i].Name, name)) return _products[i];
        }
        return null;
    }

    // Журнал хранит последние MaxJournalEntries записей: при переполнении самая старая вытесняется.
    private void AddJournalEntry(string entry)
    {
        if (_journalCount == _journal.Length)
        {
            for (int i = 1; i < _journalCount; i++) _journal[i - 1] = _journal[i];
            _journalCount--;
        }
        _journal[_journalCount] = entry;
        _journalCount++;
    }

    public void PrintProducts()
    {
        Console.WriteLine($"Каталог автомата «{Name}»:");
        for (int i = 0; i < _productCount; i++)
            Console.WriteLine("  - " + _products[i].Describe());
    }

    public void PrintJournal()
    {
        Console.WriteLine("Журнал продаж:");
        for (int i = 0; i < _journalCount; i++) Console.WriteLine("  " + _journal[i]);
        Console.WriteLine($"Выручка: {Revenue} руб.");
    }

    public bool MakeCoffee()
    {
        if (!IsWorking)
        {
            Console.WriteLine("[VendingMachine] ОТКАЗ: автомат выключен");
            return false;
        }
        if (!_coffee.Consume(15))
        {
            Console.WriteLine("[VendingMachine] ОТКАЗ: недостаточно кофе");
            return false;
        }
        Console.WriteLine("[VendingMachine] кофе приготовлен");
        return true;
    }

    internal bool RestockCoffee(int amount)
    {
        if (IsWorking)
        {
            Console.WriteLine("[VendingMachine] ОТКАЗ: кофе можно пополнять только при выключенном автомате");
            return false;
        }
        return _coffee.Load(amount);
    }

    internal bool Start()
    {
        if (IsWorking)
        {
            Console.WriteLine("[VendingMachine] ОТКАЗ: автомат уже работает");
            return false;
        }
        IsWorking = true;
        return true;
    }

    internal bool Stop()
    {
        if (!IsWorking)
        {
            Console.WriteLine("[VendingMachine] ОТКАЗ: автомат уже выключен");
            return false;
        }
        IsWorking = false;
        return true;
    }

    public override string ToString() =>
        $"Автомат «{Name}»: {(IsWorking ? "работает" : "выключен")}, товаров: {_productCount}, {_coffee}, размен: {ChangeBox} руб., выручка: {Revenue} руб.";
}
