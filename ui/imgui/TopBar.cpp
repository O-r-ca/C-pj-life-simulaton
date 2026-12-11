#include <algorithm>
#include <string>

#include "App.h"
#include "Screens.h"
#include "Theme.h"
#include "Widgets.h"

using namespace theme;

namespace {
const int kStartAge = 19;
const int kEndAge = 50;
}  // namespace

void drawTopBar(App& app) {
    const float barH = 76;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Panel);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(26, 8));
    ImGui::BeginChild("top", ImVec2(0, barH), ImGuiChildFlags_AlwaysUseWindowPadding);

    const int age = latest(*app.slots[0].engine).age;
    ImGui::PushFont(fonts.big);
    ImGui::TextUnformatted(std::to_string(age).c_str());
    ImGui::PopFont();
    ImGui::SameLine(0, 6);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + fonts.big->FontSize - fonts.bold->FontSize - 8);
    ui::text("세", fonts.bold, TextDim);

    const char* tabs[] = {"인생 진행", "평행 세계 비교"};
    const float rightW = ui::segmentedWidth(tabs, 2) + 12 + ImGui::CalcTextSize("새 인생").x + 40;

    ImGui::SameLine(0, 28);
    const float barW = std::max(60.0f, ImGui::GetContentRegionAvail().x - rightW - 36);
    ImGui::SetCursorPosY(barH * 0.5f - 2);
    ui::progressBar(float(age - kStartAge) / float(kEndAge - kStartAge), barW, 5, Gold);

    // SameLine은 줄의 처음 높이로 돌아가므로 오른쪽 버튼은 화면 좌표로 놓는다
    const float controlsY = ImGui::GetWindowPos().y + barH * 0.5f - 18;
    ImGui::SameLine();
    ImGui::SetCursorScreenPos(ImVec2(ImGui::GetItemRectMax().x + 36, controlsY));
    int tab = app.screen == Screen::Compare ? 1 : 0;
    if (ui::segmented("tabs", tabs, 2, &tab)) app.screen = tab == 0 ? Screen::Life : Screen::Compare;
    ImGui::SameLine();
    ImGui::SetCursorScreenPos(ImVec2(ImGui::GetItemRectMax().x + 12, controlsY));
    if (ui::ghostButton("새 인생")) app.screen = Screen::Start;

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImGui::GetWindowDrawList()->AddLine(ImVec2(a.x, b.y), ImVec2(b.x, b.y), Border);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y);  // 아래 화면과 붙인다
}
