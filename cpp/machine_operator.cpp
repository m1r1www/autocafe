#include "machine_operator.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

namespace cafe {
namespace {
std::string ReadPassword(const std::string& prompt) {
    std::cout << prompt;
    std::string password;
    if (!std::getline(std::cin >> std::ws, password)) return {};
    return password;
}
}

std::string MachineOperator::EnsurePassword(FileStorage& storage) {
    std::string hash;
    if (storage.loadPasswordHash(hash)) return hash;

    std::cout << "Первый запуск: необходимо задать пароль оператора.\n";
    std::string password;
    do {
        password = ReadPassword("Новый пароль (не менее 4 символов): ");
        if (std::cin.eof()) throw std::runtime_error("Ввод завершён до создания пароля оператора.");
        if (password.size() < 4) std::cout << "Пароль слишком короткий.\n";
    } while (password.size() < 4);

    hash = hashPassword(password);
    storage.savePasswordHash(hash);
    std::cout << "Пароль оператора сохранён.\n";
    return hash;
}

bool MachineOperator::Authenticate(const std::string& expectedHash) {
    for (int attempt = 0; attempt < 3; ++attempt) {
        const std::string password = ReadPassword("Пароль оператора: ");
        if (hashPassword(password) == expectedHash) return true;
        std::cout << "Неверный пароль. Осталось попыток: " << 2 - attempt << '\n';
    }
    return false;
}

bool MachineOperator::ChangePassword(FileStorage& storage, std::string& currentHash) {
    const std::string oldPassword = ReadPassword("Введите текущий пароль: ");
    if (hashPassword(oldPassword) != currentHash) { std::cout << "Текущий пароль введён неверно.\n"; return false; }
    const std::string newPassword = ReadPassword("Введите новый пароль (не менее 4 символов): ");
    if (newPassword.size() < 4) { std::cout << "Новый пароль слишком короткий.\n"; return false; }
    const std::string confirmation = ReadPassword("Повторите новый пароль: ");
    if (newPassword != confirmation) { std::cout << "Пароли не совпадают. Изменение отменено.\n"; return false; }
    currentHash = hashPassword(newPassword); storage.savePasswordHash(currentHash);
    std::cout << "Пароль оператора успешно изменён.\n"; return true;
}
}
