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

}  // namespace

void drawStartScreen(App& app) {
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float cardW = 560;
    ImGui::SetCursorPos(ImVec2((avail.x - cardW) * 0.5f, std::max(40.0f, avail.y * 0.5f - 280)));
    ui::beginCard("start", cardW);

    ui::text("N년 후 한국", fonts.title, Text);
    ui::text("인생 시뮬레이션", fonts.bold, Gold);
    ImGui::Dummy(ImVec2(0, 4));
    ui::text("같은 사람이 같은 선택을 해도, 사는 세계의 조건이 다르면 인생이 달라진다. "
             "이 프로그램은 미래를 예측하지 않는다. 조건이 바뀌면 어떻게 달라지는지 보여주는 실험 도구다.",
             fonts.body, TextDim, true);
    ImGui::Dummy(ImVec2(0, 8));

    ui::label("이름");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##name", "비워 두면 무작위", nameInput, sizeof(nameInput));
    ImGui::Dummy(ImVec2(0, 2));

    ImGui::PushFont(fonts.small);
    ImGui::PushStyleColor(ImGuiCol_Text, TextDim);
    if (ImGui::Selectable(showSeed ? "- 시드 지정 (선택)" : "+ 시드 지정 (선택)")) showSeed = !showSeed;
    ImGui::PopStyleColor();
    ImGui::PopFont();
    if (showSeed) {
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##seed", "비워 두면 무작위 · 같은 시드면 같은 운", seedInput, sizeof(seedInput),
                                 ImGuiInputTextFlags_CharsDecimal);
    }
    ImGui::Dummy(ImVec2(0, 2));

    // 두 칸을 SameLine으로 놓으면 둘째 칸 라벨이 콤보 높이만큼 내려가서, 위치를 직접 정한다
    const float half = (ImGui::GetContentRegionAvail().x - 12) * 0.5f;
    const ImVec2 row = ImGui::GetCursorScreenPos();
    ImGui::BeginGroup();
    ui::label("살아갈 세계 (A)");
    worldCombo("##startA", app, &app.startChoice[0], half);
    ImGui::EndGroup();
    ImGui::SetCursorScreenPos(ImVec2(row.x + half + 12, row.y));
    ImGui::BeginGroup();
    ui::label("비교할 세계 (B)");
    worldCombo("##startB", app, &app.startChoice[1], half);
    ImGui::EndGroup();
    ui::text(app.worldList[app.startChoice[1]].desc, fonts.small, TextFaint, true);
    ImGui::Dummy(ImVec2(0, 6));

    if (ui::goldButton("태어나기", ImVec2(150, 52))) {
        std::random_device rd;
        const std::string name = nameInput[0] ? nameInput : kRandomNames[rd() % std::size(kRandomNames)];
        const unsigned seed = seedInput[0] ? static_cast<unsigned>(std::strtoul(seedInput, nullptr, 10)) : rd();
        app.start(name, seed);
    }
    ui::endCard();
}
