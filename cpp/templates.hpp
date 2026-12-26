#pragma once
#include "base_product.hpp"
#include <algorithm>
#include <vector>

namespace cafe {
template <typename Range, typename Predicate>
auto FilterProducts(const Range& range, Predicate predicate) {
    using Value = typename Range::value_type;
    std::vector<Value> result;
    std::copy_if(range.begin(), range.end(), std::back_inserter(result), predicate);
    return result;
}
}
