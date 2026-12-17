#include <algorithm>
#include <cmath>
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

const int kMetricCount = 6;
const char* kMetricLabel[kMetricCount] = {"순자산", "모아둔 돈", "대출", "연봉", "연금", "건강"};
const char* kMetricUnit[kMetricCount] = {"만원", "만원", "만원", "만원", "만원", "점"};

double metricValue(int metric, const YearRecord& r) {
    switch (metric) {
    case 0: return netWorth(r);
    case 1: return attr(r, "assets");
    case 2: return attr(r, "debt");
    case 3: return attr(r, "income");
    case 4: return attr(r, "pension");
    default: return attr(r, "health");
    }
}

int panelVersion[2] = {-1, -1};

void drawPlot(App& app) {

    // AutoFit 쓰면 점 하나일 때 18.95세 같은 눈금이 나와서 직접 정함
    std::vector<double> xs[2], ys[2];
    double lo = 0, hi = 0;
    bool first = true;
    for (World& w : app.slots) {
        for (const YearRecord& r : w.engine->yearlyRecords()) {
            const double v = metricValue(app.metric, r);
            xs[w.slot].push_back(r.age);
            ys[w.slot].push_back(v);
            lo = first ? v : std::min(lo, v);
            hi = first ? v : std::max(hi, v);
            first = false;
        }
    }
    const double margin = std::max((hi - lo) * 0.1, std::max(1.0, std::abs(hi) * 0.1));
    lo -= margin;
    hi += margin;

    // 금액이 크면 세로축을 억원 단위로
    const char* unit = kMetricUnit[app.metric];
    const bool useEok = std::string(unit) == "만원" && hi >= 20000;
    if (useEok) {
        unit = "억원";
        lo /= 10000;
        hi /= 10000;
        for (int s = 0; s < 2; ++s)
            for (size_t i = 0; i < ys[s].size(); ++i) ys[s][i] /= 10000;
    }

    if (!ImPlot::BeginPlot("##compare", ImVec2(-1, 210), ImPlotFlags_NoMenus | ImPlotFlags_NoBoxSelect)) return;
    ImPlot::SetupAxes("나이", unit);
    ImPlot::SetupAxisLimits(ImAxis_X1, kStartAge - 0.5, kEndAge + 0.5, ImPlotCond_Always);  
    const double ageTicks[] = {20, 25, 30, 35, 40, 45, 50};
    ImPlot::SetupAxisTicks(ImAxis_X1, ageTicks, static_cast<int>(std::size(ageTicks)));
    ImPlot::SetupAxisLimits(ImAxis_Y1, lo, hi, ImPlotCond_Always);
    ImPlot::SetupAxisFormat(ImAxis_Y1, useEok ? "%g" : "%.0f");
    ImPlot::SetupLegend(ImPlotLocation_NorthWest, ImPlotLegendFlags_Outside | ImPlotLegendFlags_Horizontal);
    for (World& w : app.slots) {
        const ImVec4 color = ImGui::ColorConvertU32ToFloat4(kSlotColor[w.slot]);
        ImPlot::SetNextLineStyle(color, 2.5f);
        ImPlot::SetNextMarkerStyle(ImPlotMarker_Circle, 3.5f, color, 0, color);
        
        const std::string label = app.title(w) + "##" + std::to_string(w.slot);
        ImPlot::PlotLine(label.c_str(), xs[w.slot].data(), ys[w.slot].data(), static_cast<int>(xs[w.slot].size()));
    }
    ImPlot::EndPlot();
}

void drawTimeline(World& w, const std::vector<std::string>& other) {
    const std::vector<std::string> lines = w.engine->chronicle();
    const float width = ImGui::GetContentRegionAvail().x;
    if (lines.empty()) ui::label("아직 기록 없음.");

    int lastAge = -1;
    for (size_t i = 0; i < lines.size(); ++i) {
        int age = lastAge;
        std::string text = lines[i];
        splitAge(lines[i], age, text);
        if (age != lastAge) {
            ui::ageLabel(std::to_string(age) + "세", false);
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
    ui::label("순자산 " + money(netWorth(r)) + ", 대출 " + money(attr(r, "debt")) + ", 아이 " +
              formatNumber(attr(r, "children")) + "명, 건강 " + formatNumber(attr(r, "health")));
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

}

void drawCompareScreen(App& app) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28, 22));
    ImGui::BeginChild("compare", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);

    ui::text("같은 선택, 다른 세계", fonts.title, Text);
    ui::text(app.name + "의 선택을 두 세계에 똑같이 넣고 같은 시드(" + std::to_string(app.seed) +
                 ")로 돌림. 진하게 보이는 줄이 두 세계에서 달라진 부분.",
             fonts.body, TextDim, true);
    ImGui::Dummy(ImVec2(0, 4));

    ui::segmented("metric", kMetricLabel, kMetricCount, &app.metric);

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
