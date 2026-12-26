# AutoCafe - университетский вендинговый автомат

Учебный проект консольного автомата самообслуживания для университета. Автомат продаёт кофе, чай, снеки, сэндвичи и блюда быстрого приготовления. В репозитории представлены две самостоятельные реализации одной предметной области: C++20 и C# (.NET 8).

## Возможности
- Покупательский режим с полным каталогом товаров, проверкой остатков, партий, сроков годности и сдачи.
- Операторский режим с управлением запасами, партиями, кассой, ценами, журналом продаж и отчётами.
- FIFO по сроку годности, исключение просроченных партий из продажи.
- Сохранение состояния между запусками: текстовые файлы в C++ и JSON в C#.

## Сборка и запуск C++
Требуется компилятор с поддержкой C++20. Из корня репозитория:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 cpp/main.cpp cpp/base_product.cpp cpp/coffee_product.cpp cpp/snack_product.cpp cpp/sandwich_product.cpp cpp/instant_meal_product.cpp cpp/ingredient.cpp cpp/vending_machine.cpp cpp/machine_operator.cpp cpp/payment.cpp cpp/file_storage.cpp -o cpp/autocafe.exe
```

## Сборка и запуск C#
Требуется .NET SDK 8:

```bash
dotnet build csharp/CampusVending.csproj
dotnet run --project csharp/CampusVending.csproj
```

## Данные
- C++: текстовые файлы в `cpp/data/`.
- C#: `csharp/data/machine.json` и `csharp/data/sales.json`.

## UML-диаграммы
Актуальные диаграммы описывают рабочую предметную область AutoCafe:
- `src/architecture.drawio` и `export/architecture.svg` - архитектура двух реализаций.
- `src/class-model.drawio` и `export/class-model.svg` - классы C++20.
- `src/class-model-csharp.drawio` и `export/class-model-csharp.svg` - классы рабочей реализации C# / .NET 8.
- `src/use-case.drawio` и `export/use-case.svg` - варианты использования покупателя и оператора.
- `src/state-machine.drawio` и `export/state-machine.svg` - состояния автомата и процесс покупки.

Исходники диаграмм открываются и редактируются в diagrams.net (Draw.io). SVG-экспорты масштабируются без потери качества.

## Структура репозитория
- `cpp/` - реализация C++20.
- `csharp/` - реализация C# / .NET 8.
- `src/` - исходники UML-диаграмм Draw.io.
- `export/` - векторные SVG-экспорты диаграмм.
