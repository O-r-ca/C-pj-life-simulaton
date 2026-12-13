#pragma once
#include <map>
#include <string>

// 속성은 이름 -> 숫자. JSON에서 바로 추가 가능
struct Agent {
    std::map<std::string, double> attrs;

    double get(const std::string& name) const { return attrs.at(name); }
    bool has(const std::string& name) const { return attrs.count(name) > 0; }
};
