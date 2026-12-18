#pragma once
#include <algorithm>
#include <functional>

namespace cafe {
class FineCalculator {
public:
    using Policy = std::function<int(int)>;
    explicit FineCalculator(Policy policy = {}) : policy_(std::move(policy)) {}
    int Calculate(int days) const { return policy_ ? policy_(std::max(0, days)) : 0; }
private:
    Policy policy_;
};
}
