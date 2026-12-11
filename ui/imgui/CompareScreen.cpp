#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

#include <implot.h>

#include "App.h"
#include "Records.h"
#include "Screens.h"
#include "Theme.h"
#include "Widgets.h"

using namespace theme;

namespace {

struct Metric {
    const char* label;
    const char* unit;
    double (*value)(const YearRecord&);
};

const Metric kMetrics[] = {
    {"순자산", "만원", netWorth},
    {"모아둔 돈", "만원", [](const YearRecord& r) { return attr(r, "assets"); }},
    {"대출", "만원", [](const YearRecord& r) { return attr(r, "debt"); }},
    {"연봉", "만원", [](const YearRecord& r) { return attr(r, "income"); }},
    {"연금", "만원", [](const YearRecord& r) { return attr(r, "pension"); }},
    {"건강", "점", [](const YearRecord& r) { return attr(r, "health"); }},
};
const int kMetricCount = static_cast<int>(std::size(kMetrics));

int panelVersion[2] = {-1, -1};

void drawPlot(App& app) {
    const Metric& m = kMetrics[app.metric];
    if (!ImPlot::BeginPlot("##compare", ImVec2(-1, 210), ImPlotFlags_NoMenus | ImPlotFlags_NoBoxSelect)) return;
    ImPlot::SetupAxes("나이", m.unit, ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
    ImPlot::SetupLegend(ImPlotLocation_NorthWest, ImPlotLegendFlags_Outside | ImPlotLegendFlags_Horizontal);
    for (World& w : app.slots) {
        std::vector<double> xs, ys;
        for (const YearRecord& r : w.engine->yearlyRecords()) {
            xs.push_back(r.age);
            ys.push_back(m.value(r));
        }
        const ImVec4 color = ImGui::ColorConvertU32ToFloat4(kSlotColor[w.slot]);
        ImPlot::SetNextLineStyle(color, 2.5f);
        ImPlot::SetNextMarkerStyle(ImPlotMarker_Circle, 3.5f, color, 0, color);
        // 두 칸이 같은 세계여도 범례가 합쳐지지 않게 칸 번호를 id로 붙인다
        const std::string label = app.title(w) + "##" + std::to_string(w.slot);
        ImPlot::PlotLine(label.c_str(), xs.data(), ys.data(), static_cast<int>(xs.size()));
    }
    ImPlot::EndPlot();
}

// 같은 자리의 줄이 다른 세계와 다르면 진하게, 같으면 흐리게
void drawTimeline(World& w, const std::vector<std::string>& other) {
    const std::vector<std::string> lines = w.engine->chronicle();
    const float width = ImGui::GetContentRegionAvail().x;
    if (lines.empty()) ui::label("아직 기록이 없다.");

    int lastAge = -1;
    for (size_t i = 0; i < lines.size(); ++i) {
        int age = lastAge;
        std::string text = lines[i];
        splitAge(lines[i], age, text);
        if (age != lastAge) {
            ui::agePill(std::to_string(age) + "세", false);
            lastAge = age;
        }
        const bool differs = i >= other.size() || other[i] != lines[i];
        ui::narrative(text, fonts.body, differs ? Text : TextFaint, differs ? kSlotColor[w.slot] : Border, width);
        ImGui::Dummy(ImVec2(0, 4));
    }
}

void drawWorldPanel(App& app, int slot, const std::vector<std::string>& otherChronicle, ImVec2 size) {
    World& w = app.slots[slot];
    ui::beginPanel(slot == 0 ? "worldA" : "worldB", size, Card);

    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + 6, p.y + 19), 5, kSlotColor[slot]);
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + 20, ImGui::GetCursorPosY() + 8));
    ui::text(kSlotName[slot], fonts.bold, Text);
    ImGui::SameLine(0, 12);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 8);
    int index = w.index;
    if (worldCombo(slot == 0 ? "##cmpA" : "##cmpB", app, &index, std::min(240.0f, ImGui::GetContentRegionAvail().x)))
        app.setWorld(slot, index);
    ui::text(app.desc(w).desc, fonts.small, TextFaint, true);

    const YearRecord r = latest(*w.engine);
    ui::label("순자산 " + money(netWorth(r)) + " · 대출 " + money(attr(r, "debt")) + " · 아이 " +
              formatNumber(attr(r, "children")) + "명 · 건강 " + formatNumber(attr(r, "health")));
    ImGui::Separator();

    ImGui::BeginChild("timeline", ImVec2(0, 0));
    drawTimeline(w, otherChronicle);
    if (panelVersion[slot] != app.version) {
        ImGui::SetScrollHereY(1.0f);
        panelVersion[slot] = app.version;
    }
    ImGui::EndChild();
    ui::endPanel();
}

}  // namespace

void drawCompareScreen(App& app) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28, 22));
    ImGui::BeginChild("compare", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);

    ui::text("같은 선택, 다른 세계", fonts.title, Text);
    ui::text(app.name + "의 선택을 두 세계에 똑같이 넣었다. 시드 " + std::to_string(app.seed) +
                 ", 운도 같다. 달라진 것은 세계의 조건뿐이다. 색이 진한 줄이 두 세계에서 갈라진 부분이다.",
             fonts.body, TextDim, true);
    ImGui::Dummy(ImVec2(0, 4));

    const char* labels[kMetricCount];
    for (int i = 0; i < kMetricCount; ++i) labels[i] = kMetrics[i].label;
    ui::segmented("metric", labels, kMetricCount, &app.metric);

    ui::beginCard("plot");
    drawPlot(app);
    ui::endCard();

    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float gap = 16;
    const ImVec2 panelSize((avail.x - gap) * 0.5f, std::max(240.0f, avail.y));
    const std::vector<std::string> chronicles[2] = {app.slots[0].engine->chronicle(),
                                                    app.slots[1].engine->chronicle()};
    drawWorldPanel(app, 0, chronicles[1], panelSize);
    ImGui::SameLine(0, gap);
    drawWorldPanel(app, 1, chronicles[0], panelSize);

    ImGui::EndChild();
    ImGui::PopStyleVar();
}
