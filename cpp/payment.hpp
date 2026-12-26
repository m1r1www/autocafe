#pragma once
#include "rubles.hpp"
#include <string>
namespace cafe {
struct Sale {
    std::string date;
    std::string product;
    Rubles price;
    Rubles paid;
    Rubles change;
};
}
