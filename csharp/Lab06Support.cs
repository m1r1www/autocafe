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

/// <summary>Каталог товаров с возвратной упаковкой. Товары лежат в массиве фиксированного размера.</summary>
public sealed class LendingCatalog<T> where T : ILendable
{
    private const int Capacity = 16;

    private readonly T[] _items = new T[Capacity];
    private int _count;

    public void Add(T item)
    {
        if (_count == Capacity) throw new InvalidOperationException("Каталог заполнен.");

        _items[_count] = item;
        _count++;
    }

    public T this[int index]
    {
        get
        {
            if (index < 0 || index >= _count) throw new ArgumentOutOfRangeException(nameof(index));
            return _items[index];
        }
    }

    public int Count => _count;

    public int CountAvailable
    {
        get
        {
            int available = 0;
            for (int i = 0; i < _count; i++)
            {
                if (_items[i].IsAvailable) available++;
            }
            return available;
        }
    }

    // Передаёт товары вызывающему и оставляет каталог пустым.
    public T[] ReleaseAll()
    {
        T[] released = new T[_count];
        for (int i = 0; i < _count; i++)
        {
            released[i] = _items[i];
            _items[i] = default!;
        }
        _count = 0;
        return released;
    }

    // Обобщённый метод имеет собственный параметр U и ограничение U : T.
    public void TakeAll<U>(LendingCatalog<U> other) where U : T
    {
        if (_count + other.Count > Capacity) throw new InvalidOperationException("В каталоге не хватает места.");

        foreach (U item in other.ReleaseAll()) Add(item);
    }
}
