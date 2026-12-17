#pragma once
#include <map>
#include <string>

struct Agent {
    std::map<std::string, double> attrs;

    double get(const std::string& name) const { return attrs.at(name); }
    bool has(const std::string& name) const { return attrs.count(name) > 0; }
};
