#include <algorithm>
#include <string>

#include "App.h"
#include "Records.h"
#include "Screens.h"
#include "Theme.h"
#include "Widgets.h"

using namespace theme;

namespace {

// 막대 꽉 차는 기준
const double kCashFull = 50000;
const double kHouseFull = 150000;
const double kDepositFull = 80000;
const double kDebtFull = 80000;
const double kIncomeFull = 8000;
const double kPensionFull = 30000;

int feedVersion = -1;

void drawSidebar(App& app, World& w) {
    const YearRecord r = latest(*w.engine);

    ui::beginCard("person");
    ui::text(app.name, fonts.title, Text);
    std::string status = attr(r, "in_seoul") != 0 ? "서울" : "지방";
    status += attr(r, "married") != 0 ? ", 기혼" : ", 미혼";
    if (attr(r, "children") > 0) status += ", 아이 " + formatNumber(attr(r, "children")) + "명";
    ui::text(status, fonts.small, TextDim);
    ui::endCard();

    ui::beginCard("money");
    ui::label("순자산 " + money(netWorth(r)));
    ui::statBar("현금", money(attr(r, "assets")), float(attr(r, "assets") / kCashFull), Green);
    if (attr(r, "house_value") > 0)
        ui::statBar("집", money(attr(r, "house_value")), float(attr(r, "house_value") / kHouseFull), Accent);
    else
        ui::statBar("보증금", money(attr(r, "deposit")), float(attr(r, "deposit") / kDepositFull), Accent);
    ui::statBar("대출", money(attr(r, "debt")), float(attr(r, "debt") / kDebtFull), Pink);
    ui::statBar("연봉", money(attr(r, "income")), float(attr(r, "income") / kIncomeFull), Blue);
    ui::statBar("연금", money(attr(r, "pension")), float(attr(r, "pension") / kPensionFull), Teal);
    ui::endCard();

    ui::beginCard("life");
    ui::label("몸과 일");
    ui::statBar("건강", formatNumber(attr(r, "health")), float(attr(r, "health") / 100), Green);
    const char* job = attr(r, "income") <= 0 ? "없음" : attr(r, "job_stable") != 0 ? "정규직" : "계약직 (불안정)";
    ui::keyValue("일", job);
    if (attr(r, "caring") > 0) ui::keyValue("가족", "부모님 돌봄 중");
    ui::endCard();

    ui::beginCard("world");
    ui::text(app.title(w), fonts.bold, kSlotColor[w.slot]);
    ui::text(app.desc(w).desc, fonts.small, TextDim, true);
    ImGui::Dummy(ImVec2(0, 2));
    ui::keyValue("시드", std::to_string(app.seed));
    ui::endCard();
}

void drawFeed(App& app) {
    Engine& engine = *app.slots[0].engine;
    const float avail = ImGui::GetContentRegionAvail().x;
    const float colW = std::min(780.0f, avail - 80);
    const float childW = colW + ImGui::GetStyle().ScrollbarSize + 8;
    ImGui::SetCursorPosX((avail - childW) * 0.5f);
    ImGui::BeginChild("feed", ImVec2(childW, 0));
    ImGui::Dummy(ImVec2(0, 26));

    int lastAge = -1;
    for (const std::string& line : engine.chronicle()) {
        int age = lastAge;
        std::string text = line;
        splitAge(line, age, text);
        if (age != lastAge) {
            ui::ageLabel(std::to_string(age) + "세", false);
            lastAge = age;
        }
        ui::narrative(text, fonts.story, TextDim, Border, colW);
        ImGui::Dummy(ImVec2(0, 8));
    }

    ui::ageLabel(std::to_string(latest(engine).age) + "세", true);
    ImGui::Dummy(ImVec2(0, 4));
    const EventView ev = engine.currentEvent();
    ui::narrative(ev.text, fonts.story, Text, Accent, colW);
    ImGui::Dummy(ImVec2(0, 16));

    bool goCompare = false;
    if (engine.atRestart()) {
        if (ui::accentButton("두 세계 비교해 보기", ImVec2(colW, 52))) goCompare = true;
        ImGui::Dummy(ImVec2(0, 4));
    }

    int picked = -1;
    for (int i = 0; i < static_cast<int>(ev.choices.size()); ++i) {
        ImGui::PushID(i);
        if (ui::choiceButton("##choice", ev.choices.size() > 1 ? i + 1 : 0, ev.choices[i], colW)) picked = i;
        ImGui::PopID();
        ImGui::Dummy(ImVec2(0, 0));
    }
    ImGui::Dummy(ImVec2(0, 40));

    if (feedVersion != app.version) {
        ImGui::SetScrollHereY(1.0f);
        feedVersion = app.version;
    }
    ImGui::EndChild();

    if (goCompare) app.screen = Screen::Compare;
    if (picked >= 0) app.choose(picked);
}

}

void drawLifeScreen(App& app) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Panel);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 16));
    ImGui::BeginChild("side", ImVec2(320, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
    drawSidebar(app, app.slots[0]);
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImGui::GetWindowDrawList()->AddLine(ImVec2(b.x, a.y), ImVec2(b.x, b.y), Border);

    ImGui::SameLine(0, 0);
    ImGui::BeginChild("main", ImVec2(0, 0));
    drawFeed(app);
    ImGui::EndChild();
}
