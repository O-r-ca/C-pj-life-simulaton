#pragma once
#include <cmath>
#include <string>

#include "Engine.h"

// 기록을 읽는 작은 도우미들. 화면, 테스트, 밸런스 리포트가 같이 쓴다.

inline double attr(const YearRecord& r, const char* name) {
    auto it = r.values.find(name);
    return it == r.values.end() ? 0.0 : it->second;
}

// 순자산 = 현금 + 보증금 + 집 - 대출
inline double netWorth(const YearRecord& r) {
    return attr(r, "assets") + attr(r, "deposit") + attr(r, "house_value") - attr(r, "debt");
}

// 반올림 + 천 단위 쉼표 (예: -12,345)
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
