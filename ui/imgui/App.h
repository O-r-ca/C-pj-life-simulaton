#pragma once
#include <imgui.h>

#include <memory>
#include <string>
#include <vector>

#include "Engine.h"
#include "Worlds.h"

enum class Screen { Start, Life, Compare };

// 칸 0은 플레이어가 사는 세계 A, 칸 1은 같은 선택을 넣어 보는 세계 B
inline const char* const kSlotName[2] = {"세계 A", "세계 B"};
extern const ImU32 kSlotColor[2];

struct World {
    int slot = 0;
    int index = 0;  // App::worldList 안의 번호
    std::unique_ptr<Engine> engine;
};

struct App {
    std::vector<WorldDesc> worldList;
    Screen screen = Screen::Start;

    std::string name;
    unsigned seed = 0;
    World slots[2];
    int startChoice[2] = {0, 1};  // 시작 화면에서 고른 세계
    std::vector<int> picks;       // 지금까지 고른 선택지. 세계를 바꾸면 이 목록을 다시 재생한다
    int version = 0;              // 선택이나 세계가 바뀔 때마다 오른다 (자동 스크롤 신호)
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
bool splitAge(const std::string& line, int& age, std::string& text);  // "29세, 결혼했다." → 29, "결혼했다."

bool worldCombo(const char* id, App& app, int* index, float width);
