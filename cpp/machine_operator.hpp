#pragma once

#include <string>

namespace cafe {
class MachineOperator {
public:
    static std::string EnsurePassword();
    static bool Authenticate(const std::string& expectedPassword);
    static bool ChangePassword(std::string& currentPassword);
};
}
