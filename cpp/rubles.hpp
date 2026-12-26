#pragma once
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <ostream>

namespace cafe {
class Rubles {
    std::int64_t kopecks_{};
public:
    Rubles() = default;
    explicit Rubles(std::int64_t rubles) : kopecks_(rubles * 100) {}
    static Rubles fromKopecks(std::int64_t value) { Rubles result; result.kopecks_ = value; return result; }
    std::int64_t kopecks() const { return kopecks_; }
    std::int64_t whole() const { return kopecks_ / 100; }
    bool positive() const { return kopecks_ > 0; }
    friend Rubles operator+(Rubles a, Rubles b) { return fromKopecks(a.kopecks_ + b.kopecks_); }
    friend Rubles operator-(Rubles a, Rubles b) { return fromKopecks(a.kopecks_ - b.kopecks_); }
    friend bool operator<(Rubles a, Rubles b) { return a.kopecks_ < b.kopecks_; }
    friend bool operator>=(Rubles a, Rubles b) { return a.kopecks_ >= b.kopecks_; }
    friend std::ostream& operator<<(std::ostream& out, Rubles value) {
        return out << value.kopecks_ / 100 << ',' << std::setw(2)
                   << std::setfill('0') << std::llabs(value.kopecks_ % 100)
                   << std::setfill(' ') << " руб.";
    }
};
}
