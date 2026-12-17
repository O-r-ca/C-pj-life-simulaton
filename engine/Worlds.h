#pragma once
#include <string>
#include <vector>

struct WorldDesc {
    std::string key;
    std::string name;
    std::string desc;
};

std::vector<WorldDesc> listWorlds(const std::string& scenarioPath);
