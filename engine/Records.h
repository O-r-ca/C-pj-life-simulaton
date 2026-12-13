#pragma once
#include <cmath>
#include <string>

#include "Engine.h"

inline double attr(const YearRecord& r, const char* name) {
    auto it = r.values.find(name);
    return it == r.values.end() ? 0.0 : it->second;
}

// 현금 + 보증금 + 집 - 대출
inline double netWorth(const YearRecord& r) {
    return attr(r, "assets") + attr(r, "deposit") + attr(r, "house_value") - attr(r, "debt");
}

inline std::string formatNumber(double v) {
    const long long n = std::llround(v);
    const std::string digits = std::to_string(n < 0 ? -n : n);
    std::string out = n < 0 ? "-" : "";
    for (size_t i = 0; i < digits.size(); ++i) {
        if (i > 0 && (digits.size() - i) % 3 == 0) out += ',';
        out += digits[i];
    }
    return out;
}
