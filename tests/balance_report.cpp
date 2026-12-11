// 수치 균형 리포트: 무작위 선택 경로 N개를 모든 세계에 똑같이 넣고, 세계별 평균을 표로 보여준다.
// 같은 경로 번호는 모든 세계에서 같은 선택·같은 시드를 쓴다 (차이는 세계 조건 때문).
//
// 사용법: balance_report [경로수=400] [가문표에 쓸 세계 키=baseline]
// 표가 두 개 나온다.
//   1) 세계별 요약 (사건 발생률 포함)
//   2) 한 세계 안에서 집안(어려움/평범/넉넉)별 요약
//      전체 평균·중앙값은 일부 집단에만 닿는 효과를 가리므로, 집단으로 나눠서 봐야 할 때 쓴다.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include "SimEngine.h"
#include "Worlds.h"

namespace {

double at(const std::vector<YearRecord>& recs, int age, const char* key) {
    for (const auto& r : recs)
        if (r.age == age) {
            auto it = r.values.find(key);
            return it == r.values.end() ? 0 : it->second;
        }
    return 0;
}

double net(const std::vector<YearRecord>& recs, int age) {
    return at(recs, age, "assets") + at(recs, age, "deposit") + at(recs, age, "house_value") - at(recs, age, "debt");
}

double median(std::vector<double> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

// 마지막 장면("처음부터 다시"만 있음)에 닿았는지
bool isEnd(SimEngine& e) {
    EventView v = e.currentEvent();
    return v.choices.size() == 1 && v.choices[0] == "처음부터 다시";
}

struct Stat {
    std::vector<double> n35, n50;
    int count = 0, married = 0, kids = 0, home = 0, negCash = 0, errors = 0;
    int dating = 0, pandemic = 0, recession = 0, care = 0;
    double pension = 0, health = 0;

    void add(SimEngine& e) {
        ++count;
        if (e.currentEvent().text.find("엔진 오류") != std::string::npos) ++errors;
        const auto recs = e.yearlyRecords();
        n35.push_back(net(recs, 35));
        n50.push_back(net(recs, 50));
        married += at(recs, 35, "married") != 0;
        kids += at(recs, 50, "children") > 0;
        home += at(recs, 50, "house_value") > 0;
        negCash += at(recs, 50, "assets") < 0;
        dating += at(recs, 50, "dating") != 0;
        pandemic += at(recs, 50, "had_pandemic") != 0;
        recession += at(recs, 50, "had_recession") != 0;
        care += at(recs, 50, "caring") > 0;
        pension += at(recs, 50, "pension");
        health += at(recs, 50, "health");
    }
    double pct(int c) const { return count ? 100.0 * c / count : 0; }
    double avg(const std::vector<double>& v) const {
        double s = 0;
        for (double x : v) s += x;
        return v.empty() ? 0 : s / v.size();
    }
};

void printHeader(const char* first) {
    std::printf("%-16s %9s %9s %9s %6s %6s %6s %6s %6s %6s %6s %6s %6s %8s %5s\n", first, "순자산35", "순자산50", "중앙50",
                "연애", "결혼35", "아이50", "집50", "간병", "감염병", "위기", "현금-", "오류", "연금50", "건강");
}

void printRow(const std::string& name, const Stat& s) {
    std::printf("%-16s %9.0f %9.0f %9.0f %5.0f%% %5.0f%% %5.0f%% %5.0f%% %5.0f%% %5.0f%% %5.0f%% %5.0f%% %6d %8.0f %5.0f\n",
                name.c_str(), s.avg(s.n35), s.avg(s.n50), median(s.n50), s.pct(s.dating), s.pct(s.married), s.pct(s.kids),
                s.pct(s.home), s.pct(s.care), s.pct(s.pandemic), s.pct(s.recession), s.pct(s.negCash), s.errors,
                s.count ? s.pension / s.count : 0, s.count ? s.health / s.count : 0);
}

}  // namespace

int main(int argc, char** argv) {
    const int runs = argc > 1 ? std::atoi(argv[1]) : 400;
    const std::string familyWorld = argc > 2 ? argv[2] : "baseline";
    const std::string dir = LIFESIM_DATA_DIR;
    const std::string story = dir + "/story/life.json", scenario = dir + "/scenarios/worlds.json";

    // 경로(선택 번호 목록)를 미리 만든다. 선택지 수보다 큰 번호는 % 로 맞춘다. 인생이 끝나면 멈춘다.
    std::vector<std::vector<int>> paths(runs);
    std::mt19937 rng(12345);
    for (auto& p : paths)
        for (int i = 0; i < 40; ++i) p.push_back(static_cast<int>(rng() % 6));

    auto play = [&](const std::string& world, int r) {
        SimEngine e(story, scenario, world, static_cast<unsigned>(r));
        for (int pick : paths[r]) {
            if (isEnd(e)) break;
            int n = static_cast<int>(e.currentEvent().choices.size());
            e.choose(pick % n);
        }
        return e;
    };

    std::printf("경로 %d개 (무작위 선택), 단위: 만원\n\n", runs);
    printHeader("세계");
    for (const WorldDesc& w : listWorlds(scenario)) {
        Stat all;
        for (int r = 0; r < runs; ++r) {
            SimEngine e = play(w.key, r);
            all.add(e);
        }
        printRow(w.name, all);
    }

    // 집안별: family 속성 (0 어려움, 1 평범, 2 넉넉)
    std::printf("\n집안별 (세계: %s)\n", familyWorld.c_str());
    printHeader("집안");
    Stat byFamily[3];
    for (int r = 0; r < runs; ++r) {
        SimEngine e = play(familyWorld, r);
        const auto recs = e.yearlyRecords();
        int f = static_cast<int>(at(recs, 50, "family"));
        if (f < 0 || f > 2) f = 1;
        byFamily[f].add(e);
    }
    const char* names[3] = {"어려움", "평범", "넉넉"};
    for (int f = 0; f < 3; ++f) {
        std::string label = std::string(names[f]) + " (" + std::to_string(byFamily[f].count) + "명)";
        printRow(label, byFamily[f]);
    }
    return 0;
}
