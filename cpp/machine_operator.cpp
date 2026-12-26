#include "machine_operator.hpp"
#include <iostream>

namespace cafe {
namespace {
std::string ReadPassword(const std::string& prompt) {
    std::cout << prompt;
    std::string password;
    if (!std::getline(std::cin >> std::ws, password)) return {};
    return password;
}
}

std::string MachineOperator::EnsurePassword() {
    // Для учебного проекта пароль хранится в обычной переменной.
    return "1234";
}

bool MachineOperator::Authenticate(const std::string& expectedPassword) {
    for (int attempt = 0; attempt < 3; ++attempt) {
        const std::string password = ReadPassword("Пароль оператора: ");
        if (password == expectedPassword) return true;
        std::cout << "Неверный пароль. Осталось попыток: " << 2 - attempt << '\n';
    }
    return false;
}

bool MachineOperator::ChangePassword(std::string& currentPassword) {
    const std::string oldPassword = ReadPassword("Введите текущий пароль: ");
    if (oldPassword != currentPassword) {
        std::cout << "Текущий пароль введён неверно.\n";
        return false;
    }

    const std::string newPassword = ReadPassword("Введите новый пароль (не менее 4 символов): ");
    if (newPassword.size() < 4) {
        std::cout << "Новый пароль слишком короткий.\n";
        return false;
    }

    const std::string confirmation = ReadPassword("Повторите новый пароль: ");
    if (newPassword != confirmation) {
        std::cout << "Пароли не совпадают. Изменение отменено.\n";
        return false;
    }

    currentPassword = newPassword;
    std::cout << "Пароль оператора успешно изменён.\n";
    return true;
}
}
