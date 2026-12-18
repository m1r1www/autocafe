#pragma once
#include <string>
namespace cafe {
struct Ingredient {
    std::string name;
    int amount{};
    std::string unit;
    int expiryDay{};
};
}
