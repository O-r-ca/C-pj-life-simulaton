#pragma once
#include <string>
#include <vector>

// 개발용
struct DevArgs {
    bool any = false;
    std::string name = "Test";
    unsigned seed = 2045;
    std::string worldA, worldB;
    std::vector<int> picks;
    std::string screen;  
    std::string shot;
};

DevArgs parseDevArgs(int argc, char** argv);
bool saveFramebufferBmp(const std::string& path, int width, int height);
