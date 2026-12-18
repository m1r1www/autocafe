#pragma once

#include "file_storage.hpp"
#include <string>

namespace cafe {
class MachineOperator {
public:
    static std::string EnsurePassword(FileStorage& storage);
    static bool Authenticate(const std::string& expectedHash);
    static bool ChangePassword(FileStorage& storage, std::string& currentHash);
};
}
