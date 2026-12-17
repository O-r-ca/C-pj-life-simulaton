#pragma once
#include <imgui.h>

#include <memory>
#include <string>
#include <vector>

#include "Engine.h"
#include "Worlds.h"

enum class Screen { Start, Life, Compare };

const int kStartAge = 19;
const int kEndAge = 50;

inline const char* const kSlotName[2] = {"세계 A", "세계 B"};
extern const ImU32 kSlotColor[2];

struct World {
    int slot = 0;
    int index = 0;
    std::unique_ptr<Engine> engine;
};

struct App {
    std::vector<WorldDesc> worldList;
    Screen screen = Screen::Start;

    std::string name;
    unsigned seed = 0;
    World slots[2];
    int startChoice[2] = {0, 1};
    std::vector<int> picks;
    int version = 0;
    int metric = 0;

    App();

    void start(const std::string& name, unsigned seed);
    void choose(int index);
    void setWorld(int slot, int index);

    const WorldDesc& desc(const World& w) const { return worldList[w.index]; }
    std::string title(const World& w) const;
};

std::string storyPath();
std::string scenarioPath();

YearRecord latest(Engine& e);
std::string money(double v);
bool splitAge(const std::string& line, int& age, std::string& text);

bool worldCombo(const char* id, App& app, int* index, float width);
