namespace CampusVending;

// Дополнительный контракт возвратной упаковки: состояние реализации остаётся в классах.
public interface ILendable
{
    void Lend(string customer);
    void Return();
    bool IsAvailable { get; }
}

// В C# класс может иметь одного базового класса и реализовывать несколько интерфейсов.
public sealed class LendableCoffee : CoffeeProduct, ILendable
{
    private bool _available = true;

    public LendableCoffee(string name, int price, int stock, int volumeMl, bool hasMilk)
        : base(name, price, stock, volumeMl, hasMilk) { }

    public bool IsAvailable => _available;

    // new скрывает невиртуальное свойство BaseProduct.Name.
    public new string Name => "Кофе в возвратном стакане";

    public void Lend(string customer)
    {
        if (!_available) throw new ProductUnavailableException("Возвратный стакан уже выдан");
        _available = false;
        Console.WriteLine($"Выдан возвратный стакан посетителю: {customer}");
    }

    public void Return()
    {
        if (_available) throw new InvalidOperationException("Стакан уже находится в автомате");
        _available = true;
        Console.WriteLine("Возвратный стакан принят");
    }
}

public sealed class LendableSnack : SnackProduct, ILendable
{
    private bool _available = true;

    public LendableSnack(string name, int price, int stock, int weightGrams)
        : base(name, price, stock, weightGrams) { }

    public bool IsAvailable => _available;
    public new string Name => "Перекус в возвратном контейнере";

    public void Lend(string customer)
    {
        if (!_available) throw new ProductUnavailableException("Возвратный контейнер уже выдан");
        _available = false;
        Console.WriteLine($"Выдан возвратный контейнер посетителю: {customer}");
    }

    public void Return()
    {
        if (_available) throw new InvalidOperationException("Контейнер уже находится в автомате");
        _available = true;
        Console.WriteLine("Возвратный контейнер принят");
    }
}

public static class LendingService
{
    public static void IssueToCustomer(ILendable item, string customer)
    {
        ArgumentNullException.ThrowIfNull(item);
        if (!item.IsAvailable) throw new ProductUnavailableException("Возвратная упаковка недоступна");
        item.Lend(customer);
    }
}

public interface IPricePolicy
{
    int Calculate(int basePrice);
}

public sealed class RegularPricePolicy : IPricePolicy
{
    public int Calculate(int basePrice)
    {
        if (basePrice < 0) throw new ArgumentOutOfRangeException(nameof(basePrice));
        return basePrice;
    }
}

public sealed class StudentPricePolicy : IPricePolicy
{
    public int Calculate(int basePrice)
    {
        if (basePrice < 0) throw new ArgumentOutOfRangeException(nameof(basePrice));
        return basePrice - basePrice / 10;
    }
}

public sealed class PriceCalculator
{
    private IPricePolicy _policy;

    public PriceCalculator(IPricePolicy policy) =>
        _policy = policy ?? throw new ArgumentNullException(nameof(policy));

    public void SetPolicy(IPricePolicy policy) =>
        _policy = policy ?? throw new ArgumentNullException(nameof(policy));

    public int Calculate(int basePrice) => _policy.Calculate(basePrice);
}

public sealed class ProductUnavailableException : Exception
{
    public ProductUnavailableException(string message) : base(message) { }
}

public sealed class PaymentRequiredException : Exception
{
    public PaymentRequiredException(int required, int paid)
        : base($"Недостаточная оплата: требуется {required} руб., внесено {paid} руб.") { }
}

public static class ProductSaleService
{
    public static int SellWithPolicy(BaseProduct product, int paid, PriceCalculator calculator)
    {
        ArgumentNullException.ThrowIfNull(product);
        ArgumentNullException.ThrowIfNull(calculator);
        if (product.Stock <= 0) throw new ProductUnavailableException(product.Name);

        int finalPrice = calculator.Calculate(product.Price);
        if (paid < finalPrice) throw new PaymentRequiredException(finalPrice, paid);
        if (!product.SellOne()) throw new ProductUnavailableException(product.Name);
        return finalPrice;
    }
}
