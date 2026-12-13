#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <random>

#include "App.h"
#include "Screens.h"
#include "Theme.h"
#include "Widgets.h"

using namespace theme;

namespace {

char nameInput[64] = "";
char seedInput[16] = "";
bool showSeed = false;

const char* const kRandomNames[] = {"서연", "민준", "지우", "하준", "서윤", "도윤", "하은", "시우", "지아", "유준"};

}

void drawStartScreen(App& app) {
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float cardW = std::clamp(avail.x * 0.5f, 560.0f, 760.0f);
    const float cardH = 600;
    ImGui::SetCursorPos(ImVec2((avail.x - cardW) * 0.5f, std::max(40.0f, (avail.y - cardH) * 0.5f)));
    ui::beginCard("start", cardW, ImVec2(40, 36));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(12, 10));

    ui::text("인생 시뮬레이션", fonts.bold, Accent);
    ui::text("N년 후 한국", fonts.hero, Text);
    ImGui::Dummy(ImVec2(0, 6));
    ui::text("같은 사람, 같은 선택을 해도 정책과 시대가 다를 때 얼마나 달라지는지 비교.",
             fonts.body, TextDim, true);
    ui::text("미래를 맞히는 게임이 아니라, 조건에 따라 달라지는 모습을 보는 시뮬레이션.", fonts.small,
             TextFaint, true);
    ImGui::Dummy(ImVec2(0, 14));

    ui::label("이름");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##name", "주인공 이름 (미입력 시 랜덤)", nameInput, sizeof(nameInput));

    ImGui::PushFont(fonts.small);
    ImGui::PushStyleColor(ImGuiCol_Text, TextDim);
    if (ImGui::Selectable(showSeed ? "- 시드 정하기" : "+ 시드 정하기")) showSeed = !showSeed;
    ImGui::PopStyleColor();
    ImGui::PopFont();
    if (showSeed) {
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##seed", "시드가 같으면 같은 선택에 같은 일이 일어남", seedInput, sizeof(seedInput),
                                 ImGuiInputTextFlags_CharsDecimal);
    }
    ImGui::Dummy(ImVec2(0, 6));

    const float half = (ImGui::GetContentRegionAvail().x - 12) * 0.5f;
    const ImVec2 row = ImGui::GetCursorScreenPos();
    ImGui::BeginGroup();
    ui::label("내가 살 세계 (A)");
    worldCombo("##startA", app, &app.startChoice[0], half);
    ImGui::EndGroup();
    ImGui::SetCursorScreenPos(ImVec2(row.x + half + 12, row.y));
    ImGui::BeginGroup();
    ui::label("비교할 세계 (B)");
    worldCombo("##startB", app, &app.startChoice[1], half);
    ImGui::EndGroup();
    ui::text(app.worldList[app.startChoice[1]].desc, fonts.small, TextFaint, true);
    ImGui::Dummy(ImVec2(0, 14));

    if (ui::accentButton("태어나기", ImVec2(ImGui::GetContentRegionAvail().x, 56))) {
        std::random_device rd;
        const std::string name = nameInput[0] ? nameInput : kRandomNames[rd() % std::size(kRandomNames)];
        const unsigned seed = seedInput[0] ? static_cast<unsigned>(std::strtoul(seedInput, nullptr, 10)) : rd();
        app.start(name, seed);
    }
    ImGui::PopStyleVar();
    ui::endCard();
}
