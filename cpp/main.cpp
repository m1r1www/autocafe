#include "vending_machine.hpp"
#include "machine_operator.hpp"
#include <algorithm>
#include <charconv>
#include <clocale>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <streambuf>
#endif

using namespace cafe;

namespace {
void clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void pauseScreen() {
    std::cout << "\nНажмите Enter, чтобы продолжить...";
    std::string line;
    std::getline(std::cin, line);
}

int readInt(const std::string& prompt, int min = 0, int max = 1000000) {
    for (;;) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin >> std::ws, line)) return 0;

        int value{};
        const char* begin = line.data();
        const char* end = begin + line.size();
        const auto result = std::from_chars(begin, end, value);
        if (result.ec == std::errc{} && result.ptr == end && value >= min && value <= max) return value;

        std::cout << "Некорректный ввод. Введите целое число от " << min << " до " << max << ".\n";
    }
}

int readWholeRubles(const std::string& prompt, int min = 0, int max = 1000000) {
    for (;;) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin >> std::ws, line)) return 0;

        if (line.find('.') != std::string::npos || line.find(',') != std::string::npos) {
            std::cout << "Автомат не принимает копейки. Введите сумму целым числом рублей.\n";
            continue;
        }

        int value{};
        const char* begin = line.data();
        const char* end = begin + line.size();
        const auto result = std::from_chars(begin, end, value);
        if (result.ec == std::errc{} && result.ptr == end && value >= min && value <= max) return value;
        std::cout << "Некорректная сумма. Введите целое число от " << min << " до " << max << " рублей.\n";
    }
}

std::size_t utf8Length(const std::string& value) {
    std::size_t count = 0;
    for (unsigned char ch : value) if ((ch & 0xC0) != 0x80) ++count;
    return count;
}

std::string truncateUtf8(const std::string& value, std::size_t maxCharacters) {
    std::size_t characters = 0;
    std::size_t end = 0;
    for (; end < value.size(); ++end) {
        const unsigned char ch = static_cast<unsigned char>(value[end]);
        if ((ch & 0xC0) != 0x80) {
            if (characters == maxCharacters) break;
            ++characters;
        }
    }
    if (end == value.size()) return value;
    return value.substr(0, end) + "...";
}

void printCell(const std::string& value, std::size_t width, bool right = false) {
    const std::string displayed = utf8Length(value) > width ? truncateUtf8(value, width > 3 ? width - 3 : width) : value;
    const std::size_t length = utf8Length(displayed);
    if (right && length < width) std::cout << std::string(width - length, ' ');
    std::cout << displayed;
    if (!right && length < width) std::cout << std::string(width - length, ' ');
}

void printProductTable(const VendingMachine& machine, bool buyerMode = false) {
    std::cout << "\n";
    printCell("№", 5); printCell("Наименование", 30); printCell("Категория", 17);
    printCell("Цена", 13, true); printCell("Остаток", 10, true); std::cout << "   Характеристики\n";
    std::cout << std::string(100, '-') << '\n';
    int buyerNumber = 10;
    for (const auto& product : machine.products()) {
        printCell(std::to_string(buyerMode ? buyerNumber++ : product->id()), 5);
        printCell(product->name(), 30);
        printCell(categoryName(product->category()), 17);
        std::ostringstream priceText; priceText << product->price();
        printCell(priceText.str(), 13, true);
        printCell(std::to_string(product->stock()), 10, true);
        std::cout << "   " << product->details() << '\n';
    }
    std::cout << std::string(100, '-') << '\n';
}

void showHeader(const VendingMachine& machine, const std::string& title) {
    clearScreen();
    std::cout << "===============================================================\n";
    std::cout << "                 УНИВЕРСИТЕТСКОЕ КАФЕ-АВТОМАТ\n";
    std::cout << "===============================================================\n";
    std::cout << title << "\n";
    std::cout << "Состояние автомата: " << (machine.working() ? "РАБОТАЕТ" : "ОБСЛУЖИВАНИЕ") << "\n\n";
}

void operatorMenu(VendingMachine& machine, std::string& operatorPassword) {
    for (;;) {
        showHeader(machine, "                         ПАНЕЛЬ ОПЕРАТОРА");
        std::cout << "1. Просмотреть товары и ингредиенты\n"
                  << "2. Пополнить товар\n3. Пополнить ингредиент\n4. Изменить цену товара\n"
                  << "5. Пополнить кассету размена\n6. Журнал продаж\n7. Статистика\n"
                  << "8. Перевести автомат на обслуживание\n9. Возобновить работу\n"
                  << "10. Изъять выручку\n11. Просмотреть партии и сроки годности\n"
                  << "12. Списать просроченные партии\n13. Финансовый отчёт за сегодня\n"
                  << "14. Отчёт за период\n15. Рейтинг продаж товаров\n16. Сменить пароль оператора\n0. Выйти из панели оператора\n\n";
        const int choice = readInt("Ваш выбор: ", 0, 16);
        if (choice == 0) return;
        showHeader(machine, "                         РАБОТА ОПЕРАТОРА");
        try {
            switch (choice) {
            case 1:
                printProductTable(machine);
                machine.printIngredients(std::cout);
                break;
            case 2: {
                printProductTable(machine);
                const int id = readInt("Номер товара: ", 1);
                const int amount = readInt("Количество новой партии: ", 1);
                std::string expiry;
                std::cout << "Дата окончания срока годности (ГГГГ-ММ-ДД): ";
                std::getline(std::cin >> std::ws, expiry);
                machine.restockProduct(id, amount, expiry);
                std::cout << "\nНовая партия товара успешно добавлена.\n";
                break;
            }
            case 3: {
                machine.printIngredients(std::cout);
                const int index = readInt("Номер ингредиента: ", 1) - 1;
                const int amount = readInt("Количество новой партии: ", 1);
                std::string expiry;
                std::cout << "Дата окончания срока годности (ГГГГ-ММ-ДД): ";
                std::getline(std::cin >> std::ws, expiry);
                machine.restockIngredient(static_cast<std::size_t>(index), amount, expiry);
                std::cout << "\nНовая партия ингредиента успешно добавлена.\n";
                break;
            }
            case 4: {
                printProductTable(machine);
                const int id = readInt("Номер товара: ", 1);
                const int price = readWholeRubles("Новая цена (руб.): ", 1);
                machine.setPrice(id, Rubles(price));
                std::cout << "\nЦена успешно изменена.\n";
                break;
            }
            case 5: {
                const int amount = readWholeRubles("Сумма пополнения кассеты (руб.): ", 1);
                static constexpr int values[] = {5000, 2000, 1000, 500, 200, 100, 50, 10, 5, 2, 1};
                const auto before = machine.denominations();
                machine.addChange(Rubles(amount));
                std::cout << "\nКассета размена пополнена. Распределение внесённой суммы:\n";
                bool hasAddedDenominations = false;
                for (std::size_t i = 0; i < machine.denominations().size(); ++i) {
                    const int added = machine.denominations()[i] - before[i];
                    if (added > 0) {
                        std::cout << values[i] << " руб. — " << added << " шт.\n";
                        hasAddedDenominations = true;
                    }
                }
                if (!hasAddedDenominations) std::cout << "Номиналы не изменились.\n";
                break;
            }
            case 6:
                machine.printSales(std::cout);
                break;
            case 7: {
                static const int values[] = {5000, 2000, 1000, 500, 200, 100, 50, 10, 5, 2, 1};
                std::cout << "Выручка: " << Rubles::fromKopecks(machine.revenue())
                          << "\nСредства в кассете: " << Rubles::fromKopecks(machine.cash())
                          << "\n\nНаличные по номиналам:\n";
                for (std::size_t i = 0; i < machine.denominations().size(); ++i)
                    std::cout << values[i] << " руб. — " << machine.denominations()[i] << " шт.\n";
                break;
            }
            case 8:
                machine.setWorking(false);
                std::cout << "Автомат переведён на обслуживание.\n";
                break;
            case 9:
                machine.setWorking(true);
                std::cout << "Автомат снова работает.\n";
                break;
            case 10: {
                const long long amount = machine.withdrawRevenue();
                std::cout << "Изъято выручки: " << Rubles::fromKopecks(amount) << "\n";
                std::cout << "Текущая выручка после изъятия: " << Rubles::fromKopecks(machine.revenue()) << "\n";
                break;
            }
            case 11:
                machine.printBatches(std::cout);
                break;
            case 12: {
                const int expired = machine.expiredBatchCount();
                if (expired == 0) {
                    std::cout << "Просроченных партий нет.\n";
                } else {
                    std::cout << "Найдено просроченных партий: " << expired << "\n";
                    machine.printBatches(std::cout);
                    std::cout << "Списать все просроченные партии? (1 — да, 0 — нет): ";
                    const int confirm = readInt("", 0, 1);
                    if (confirm == 1) {
                        const int removed = machine.removeExpired();
                        std::cout << "Списано единиц товара и ингредиентов: " << removed << ".\n";
                    } else {
                        std::cout << "Списание отменено.\n";
                    }
                }
                break;
            }
            case 13:
                machine.printFinancialReport(std::cout, currentDate(), currentDate());
                break;
            case 14: {
                std::string from, to;
                std::cout << "Начальная дата (ГГГГ-ММ-ДД): "; std::getline(std::cin >> std::ws, from);
                std::cout << "Конечная дата (ГГГГ-ММ-ДД): "; std::getline(std::cin >> std::ws, to);
                if (!isValidDate(from) || !isValidDate(to) || from > to)
                    std::cout << "Некорректный период. Проверьте даты и их порядок.\n";
                else machine.printFinancialReport(std::cout, from, to);
                break;
            }
            case 15:
                machine.printSalesRanking(std::cout);
                break;
            case 16:
                MachineOperator::ChangePassword(operatorPassword);
                break;
            }
        } catch (const std::exception& error) {
            std::cout << "\nОшибка: " << error.what() << '\n';
        }
        pauseScreen();
    }
}

bool confirmExit() {
    for (;;) {
        std::cout << "Вы уверены, что хотите выйти? (д/н или y/n): " << std::flush;
#ifdef _WIN32
        const HANDLE inputHandle = GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode = 0;
        if (inputHandle != INVALID_HANDLE_VALUE && GetConsoleMode(inputHandle, &mode)) {
            wchar_t buffer[128]{};
            DWORD charactersRead = 0;
            if (!ReadConsoleW(inputHandle, buffer, static_cast<DWORD>(std::size(buffer) - 1),
                              &charactersRead, nullptr)) return true;

            std::wstring answer(buffer, charactersRead);
            while (!answer.empty() && (answer.back() == L'\r' || answer.back() == L'\n'))
                answer.pop_back();
            if (answer == L"д" || answer == L"Д" || answer == L"y" || answer == L"Y") return true;
            if (answer == L"н" || answer == L"Н" || answer == L"n" || answer == L"N") return false;
        } else
#endif
        {
            std::string answer;
            if (!std::getline(std::cin >> std::ws, answer)) return true;
            if (answer == "\xD0\xB4" || answer == "\xD0\x94" || answer == "y" || answer == "Y") return true;
            if (answer == "\xD0\xBD" || answer == "\xD0\x9D" || answer == "n" || answer == "N") return false;
        }
        std::cout << "Введите «д» (да), «н» (нет), y или n.\n";
    }
}
}

#ifdef _WIN32
class Utf8ConsoleBuffer final : public std::streambuf {
public:
    Utf8ConsoleBuffer(HANDLE handle, std::streambuf* fallback) : handle_(handle), fallback_(fallback) {
        DWORD mode = 0;
        isConsole_ = handle_ != INVALID_HANDLE_VALUE && GetConsoleMode(handle_, &mode);
    }
protected:
    int_type overflow(int_type ch) override {
        if (!traits_type::eq_int_type(ch, traits_type::eof())) pending_.push_back(static_cast<char>(traits_type::to_char_type(ch)));
        return traits_type::not_eof(ch);
    }
    std::streamsize xsputn(const char* data, std::streamsize count) override {
        pending_.append(data, static_cast<std::size_t>(count)); return count;
    }
    int sync() override {
        if (pending_.empty()) return isConsole_ ? 0 : fallback_->pubsync();
        if (!isConsole_) {
            const auto written = fallback_->sputn(pending_.data(), static_cast<std::streamsize>(pending_.size()));
            pending_.clear(); return written < 0 ? -1 : fallback_->pubsync();
        }
        const int wideSize = MultiByteToWideChar(CP_UTF8, 0, pending_.data(), static_cast<int>(pending_.size()), nullptr, 0);
        if (wideSize <= 0) { pending_.clear(); return -1; }
        std::wstring wide(static_cast<std::size_t>(wideSize), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, pending_.data(), static_cast<int>(pending_.size()), wide.data(), wideSize);
        std::size_t offset = 0;
        while (offset < wide.size()) {
            DWORD written = 0;
            const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(wide.size() - offset, 32767));
            if (!WriteConsoleW(handle_, wide.data() + offset, chunk, &written, nullptr) || written == 0) { pending_.clear(); return -1; }
            offset += written;
        }
        pending_.clear(); return 0;
    }
private:
    HANDLE handle_; std::streambuf* fallback_; bool isConsole_{}; std::string pending_;
};
#endif

void configureConsole() {
    std::setlocale(LC_ALL, "");
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    static Utf8ConsoleBuffer outputBuffer(GetStdHandle(STD_OUTPUT_HANDLE), std::cout.rdbuf());
    static Utf8ConsoleBuffer errorBuffer(GetStdHandle(STD_ERROR_HANDLE), std::cerr.rdbuf());
    std::cout.rdbuf(&outputBuffer); std::cerr.rdbuf(&errorBuffer);
#endif
}

int main(int argc, char* argv[]) {
    configureConsole();
    try {
        if (argc > 0 && argv[0] != nullptr) {
            const auto executablePath = std::filesystem::absolute(argv[0]);
            if (executablePath.has_parent_path()) std::filesystem::current_path(executablePath.parent_path());
        }
        FileStorage storage;
        VendingMachine machine(storage);
        std::string operatorPassword = MachineOperator::EnsurePassword();
        for (;;) {
            showHeader(machine, "                 МЕНЮ ПОКУПАТЕЛЯ — ВЫБОР ТОВАРА");
            printProductTable(machine, true);
            std::cout << "Введите номер товара для покупки.\n"
                      << "1. Режим обслуживания оператора\n"
                      << "0. Выход из программы\n"
                      << "Нумерация товаров в этом меню начинается с 10.\n\n";
            const int choice = readInt("Номер товара или пункт меню: ", 0,
                                       static_cast<int>(machine.products().size()) + 9);
            if (choice == 0) {
                clearScreen();
                if (confirmExit()) { std::cout << "До свидания!\n"; break; }
                continue;
            }
            if (choice == 1) {
                showHeader(machine, "                         ВХОД ОПЕРАТОРА");
                if (MachineOperator::Authenticate(operatorPassword)) operatorMenu(machine, operatorPassword);
                else { std::cout << "Доступ запрещён.\n"; pauseScreen(); }
                continue;
            }

            const std::size_t productIndex = static_cast<std::size_t>(choice - 10);
            if (productIndex >= machine.products().size()) continue;
            const int productId = machine.products()[productIndex]->id();
            const int paid = readWholeRubles("Внесите сумму в рублях: ", 0);
            std::string message;
            if (machine.buy(productId, Rubles(paid), message)) std::cout << "\n" << message << '\n';
            else std::cout << "\nПокупка не выполнена: " << message << '\n';
            pauseScreen();
        }
    } catch (const std::exception& error) {
        std::cerr << "Критическая ошибка: " << error.what() << '\n';
        return 1;
    }
    std::cout.flush(); std::cerr.flush();
    return 0;
}
