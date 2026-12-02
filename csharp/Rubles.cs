using System.Globalization;

namespace CampusVending;

/// <summary>Денежная сумма в копейках: арифметика не использует double.</summary>
public readonly struct Rubles : IEquatable<Rubles>, IComparable<Rubles>
{
    private readonly long _kopecks;

    public long Kopecks => _kopecks;

    public Rubles(long rubles, int kopecks = 0)
    {
        _kopecks = checked(rubles * 100 + kopecks);
    }

    private Rubles(long kopecks, bool raw)
    {
        _kopecks = kopecks;
    }

    public static Rubles FromKopecks(long kopecks) => new(kopecks, true);

    public static Rubles operator +(Rubles left, Rubles right) =>
        FromKopecks(checked(left._kopecks + right._kopecks));

    public static Rubles operator *(Rubles price, int count) =>
        FromKopecks(checked(price._kopecks * count));

    public static bool operator ==(Rubles left, Rubles right) =>
        left._kopecks == right._kopecks;

    public static bool operator !=(Rubles left, Rubles right) => !(left == right);

    public static bool operator <(Rubles left, Rubles right) =>
        left._kopecks < right._kopecks;

    public static bool operator >(Rubles left, Rubles right) =>
        left._kopecks > right._kopecks;

    public bool Equals(Rubles other) => this == other;
    public override bool Equals(object? obj) => obj is Rubles other && Equals(other);
    public override int GetHashCode() => _kopecks.GetHashCode();
    public int CompareTo(Rubles other) => _kopecks.CompareTo(other._kopecks);

    // Ближайшая демонстрация аналога friend: internal доступен всей сборке.
    internal long RawKopecks => _kopecks;

    public override string ToString() =>
        string.Format(CultureInfo.InvariantCulture, "{0},{1:D2} руб.", _kopecks / 100, Math.Abs(_kopecks % 100));
}
