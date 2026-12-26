using System.Numerics;

namespace CampusVending;

/// <summary>Обобщённые вычисления с ограничением на числовой тип.</summary>
public static class StaticPolymorphism
{
    public static double Percent<T>(T part, T whole) where T : INumber<T>
    {
        if (whole == T.Zero)
            throw new ArgumentException("Знаменатель не может быть равен нулю.", nameof(whole));

        return 100.0 * double.CreateChecked(part) / double.CreateChecked(whole);
    }
}

/// <summary>Каталог товаров с возвратной упаковкой.</summary>
public sealed class LendingCatalog<T> where T : ILendable
{
    private readonly List<T> _items = new();

    public void Add(T item) => _items.Add(item);
    public T this[int index] => _items[index];
    public int Count => _items.Count;
    public int CountAvailable => _items.Count(item => item.IsAvailable);

    public List<T> ReleaseAll()
    {
        var released = new List<T>(_items);
        _items.Clear();
        return released;
    }

    // Обобщённый метод имеет собственный параметр U и ограничение U : T.
    public void TakeAll<U>(LendingCatalog<U> other) where U : T
    {
        _items.AddRange(other.ReleaseAll().Cast<T>());
    }
}
