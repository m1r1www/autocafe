#pragma once
#include <string>
namespace cafe {
struct StockBatch {
    int ownerId{};
    int quantity{};
    std::string expiryDate;
};
}
