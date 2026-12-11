#include "App.h"

#include <algorithm>
#include <cstdlib>

#include "Records.h"
#include "SimEngine.h"
#include "Theme.h"

const ImU32 kSlotColor[2] = {theme::Coral, theme::Teal};

std::string storyPath() { return std::string(LIFESIM_DATA_DIR) + "/story/life.json"; }
std::string scenarioPath() { return std::string(LIFESIM_DATA_DIR) + "/scenarios/worlds.json"; }

App::App() {
    worldList = listWorlds(scenarioPath());
    if (worldList.empty()) worldList.push_back({"baseline", "(시나리오를 읽지 못함)", scenarioPath()});
    startChoice[1] = std::min(1, static_cast<int>(worldList.size()) - 1);
}

void App::start(const std::string& newName, unsigned newSeed) {
    name = newName;
    seed = newSeed;
    picks.clear();
    for (int i = 0; i < 2; ++i) setWorld(i, startChoice[i]);
    screen = Screen::Life;
}

void App::choose(int index) {
    const bool restarting = slots[0].engine->atRestart();
    for (World& w : slots) w.engine->choose(index);
    if (restarting)
        picks.clear();
    else
        picks.push_back(index);
    ++version;
}

// 같은 스토리, 같은 시드, 같은 선택. 세계 키만 바꿔서 처음부터 다시 돌린다.
void App::setWorld(int slot, int index) {
    World& w = slots[slot];
    w.slot = slot;
    w.index = index;
    w.engine = std::make_unique<SimEngine>(storyPath(), scenarioPath(), worldList[index].key, seed);
    for (int p : picks) w.engine->choose(p);
    ++version;
}

std::string App::title(const World& w) const {
    return std::string(kSlotName[w.slot]) + " · " + desc(w).name;
}

YearRecord latest(Engine& e) {
    auto records = e.yearlyRecords();
    return records.empty() ? YearRecord{0, {}} : records.back();
}

std::string money(double v) {
    return formatNumber(v) + "만원";
}

bool splitAge(const std::string& line, int& age, std::string& text) {
    const std::string sep = "세, ";
    const size_t p = line.find(sep);
    if (p == std::string::npos || p == 0 || p > 4) return false;
    age = std::atoi(line.substr(0, p).c_str());
    text = line.substr(p + sep.size());
    return true;
}

bool worldCombo(const char* id, App& app, int* index, float width) {
    bool changed = false;
    ImGui::SetNextItemWidth(width);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 8));
    if (ImGui::BeginCombo(id, app.worldList[*index].name.c_str())) {
        for (int i = 0; i < static_cast<int>(app.worldList.size()); ++i) {
            const bool selected = i == *index;
            if (ImGui::Selectable(app.worldList[i].name.c_str(), selected) && !selected) {
                *index = i;
                changed = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", app.worldList[i].desc.c_str());
        }
        ImGui::EndCombo();
    }
    ImGui::PopStyleVar();
    return changed;
}
