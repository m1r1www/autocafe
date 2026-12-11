# Университетский вендинг — лабораторные работы 3–7

Проект развивает лабораторную работу 3. Теперь автомат продаёт не только кофе, но и разные товары для студентов: кофейные напитки, батончики и блюда быстрого приготовления. Это по-прежнему вендинговый автомат, а не кафе или ресторан.

## Структура проекта

- `cpp/` — C++20: исходные классы автомата из предыдущей работы, умные указатели и новая иерархия товаров.
- `csharp/` — C# (.NET 8): та же иерархия товаров на языке с управляемой памятью; классы `Ingredient`, `Money` и `SalesLog` сохранены как элементы предыдущей версии.
- `report_lab05.*`, `report_lab06.*` и `report_lab07.*` — отчёты по лабораторным работам 5, 6 и 7.

## Иерархия товаров

```text
                 BaseProduct (abstract)
                 /        |           \
                /         |            \
       CoffeeProduct  SnackProduct  InstantMealProduct (final / sealed)
```

`BaseProduct` хранит общее состояние товара. `CoffeeProduct` описывает напиток, `SnackProduct` — упакованный перекус, `InstantMealProduct` — блюдо быстрого приготовления.

## C++: сборка и запуск

Требуется компилятор с поддержкой C++20. Команды выполняются из папки `cpp`.

Linux / macOS / MinGW Bash:

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic cpp/*.cpp -o vending_demo
./vending_demo
```

Windows PowerShell (MinGW):

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic cpp/*.cpp -o vending_demo.exe
.\vending_demo.exe
```

Пример фактического вывода после сборки находится в `cpp/program_output.txt`.

В C++-проекте нет `new`, `delete` и `friend class`. Для владения используются умные указатели. В `main` сохранены демонстрации ЛР3: передача `unique_ptr` через `std::move`, массивы умных указателей, `shared_ptr::use_count()` и `weak_ptr::lock()`. `MachineOperator` хранит `std::weak_ptr<VendingMachine>`, а автомат хранит товары через `std::shared_ptr<BaseProduct>`.

## C#: сборка и запуск

Требуется .NET SDK 8 или новее. Команды выполняются из корня проекта:

```bash
dotnet build csharp/CampusVending.csproj
dotnet run --project csharp/CampusVending.csproj
```

В C# поверхностная копия демонстрируется через `MemberwiseClone()`, глубокая — через копирующий конструктор и `Clone()`. `MemberwiseClone()` оставляет ссылку `_details` общей, поэтому изменение описания через поверхностную копию видно и в оригинале. `InstantMealProduct` объявлен `sealed`. В `Program.cs` показаны псевдоним типа `using VendingCatalog = CampusVending.VendingMachine;` и `using static System.Console;`. Продажа вызывается как `SellProduct("Капучино", 150)`: второй аргумент — внесённая сумма; оператор заранее пополняет кассету размена через `AddChange()`. При недостаточной оплате или нехватке сдачи продажа отменяется без изменения остатка. Пополнять кофе и размен разрешено только при выключенном автомате; повторный запуск или остановка также отклоняются.

## Что демонстрируется

1. Абстрактный класс и три наследника, виртуальные методы и полиморфизм.
2. `protected`-метод `Header()` для общего форматирования описания.
3. Конструкторы по умолчанию, с параметрами, копирования и перемещения в C++.
4. Виртуальный деструктор и уничтожение объектов через `std::unique_ptr<BaseProduct>`.
5. Поверхностное копирование общей карточки `ProductDetails` через `std::shared_ptr` и глубокое копирование через копирующий конструктор / `Clone()`.
6. Переопределение `Describe()` с вызовом базовой реализации и без неё.
7. Работа со строками: конкатенация, `find`, `substr`, сравнение.
8. `this`: самоприсваивание, возврат `*this`, передача текущего объекта автомату.
9. Статический счётчик созданных товаров.
10. Продажа кофе, батончиков и лапши через каталог автомата с проверкой оплаты и сдачи.
11. Сравнение товаров C# с учётом специальных характеристик каждого типа.




## Лабораторная работа 6 — статический полиморфизм

В ЛР6 проект дополнен перегрузкой функций и операторов, дружественной функцией,
шаблонной функцией и шаблонным классом.

### C++20

- `VendingMachine::FindProduct(std::string_view)` и `FindProduct(int)` — поиск по имени и инвентарному номеру.
- `Rubles` хранит деньги в копейках. Перегружены `+`, `+=`, `*`, `*=`, `==` и `<=>`.
- `operator<<` для `Rubles` объявлен `friend`, так как должен читать закрытое поле копеек. Для `BaseProduct` свободный `operator<<` вызывает виртуальный `Describe()`.
- `Percent<T>` — шаблонная функция с концептом `Numeric`, который допускает целые и вещественные типы.
- `LendingCatalog<T>` — шаблонный класс с ограничением `std::derived_from<T, ILendable>`. Он используется с `ILendable`, `LendableCoffee` и `LendableSnack`; метод `TakeAll<U>` имеет собственный параметр типа.

Сборка и запуск из каталога `cpp`:

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic cpp/*.cpp -o vending_demo
./vending_demo
```

### C# (.NET 8)

- `VendingMachine.FindProduct(string)` и `FindProduct(int)` демонстрируют перегрузку методов.
- `Rubles` перегружает `+`, `*`, `==`, `!=`, `<`, `>` и согласует сравнение с `Equals`, `GetHashCode` и `CompareTo`.
- Вместо `friend` показан `internal`: он разрешает доступ всей сборке, а не одной выбранной функции.
- `StaticPolymorphism.Percent<T>` использует ограничение `where T : INumber<T>`.
- `LendingCatalog<T>` ограничен интерфейсом `ILendable`; `TakeAll<U>` — обобщённый метод внутри класса.

C#-проект успешно собран пользователем с использованием .NET 8. Сборка и запуск из корня проекта:

```bash
dotnet build csharp/CampusVending.csproj
dotnet run --project csharp/CampusVending.csproj
```

## Лабораторная работа 7 — коллекции, LINQ и лямбда-выражения (часть 2, C#)

Часть 1 (C++) описана в ветке `lab-07-cpp`. Здесь та же работа перенесена на коллекции .NET и LINQ. В ЛР 5–6 коллекции не использовались: данные лежали в массивах фиксированного размера со счётчиком элементов.

Что изменено в `csharp/`:

- `Lab07Support.cs` (новый) — демонстрация ЛР 7: `Rubles[]` и `ReadOnlySpan`, `List<BaseProduct>`, `LinkedList<string>`, `SortedDictionary<string, Rubles>`; `MinBy`, `MaxBy`, `Find`, `FirstOrDefault`, `Any`, `ToList`, `Where`, `Remove`, `RemoveAll`, `Sort`, `OrderBy`, `Select`; `abstract record Payment` и `switch`; `Func<int, Rubles>` в поле; захват переменной; обобщённый метод вместо обобщённой лямбды.
- `VendingMachine.cs` — каталог и журнал хранятся в `List<>`; метод `CountAffordable` с лямбдой, неявно захватывающей `this`.
- `Lab06Support.cs` — `LendingCatalog<T>` хранит элементы в `List<T>`.
- `Program.cs` — вызов демонстрации ЛР 7 (разделы 6–15 вывода).

Сборка и запуск из корня проекта:

```bash
dotnet build csharp/CampusVending.csproj
dotnet run --project csharp/CampusVending.csproj
```
