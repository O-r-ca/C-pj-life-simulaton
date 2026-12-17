#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "Expr.h"
#include "Records.h"
#include "SimEngine.h"
#include "Worlds.h"

namespace {

int failures = 0;

const std::string kDataDir = LIFESIM_DATA_DIR;
const std::string kStory = kDataDir + "/story/life.json";
const std::string kScenario = kDataDir + "/scenarios/worlds.json";

// 집안 -> 서울 진학 -> 학업 -> 서울 구직 -> 남음 -> 결혼 -> 가정 -> 집 -> 이직 -> 연금
const std::vector<int> kFullLife = {0, 0, 1, 0, 0, 0, 0, 0, 0, 0};

void check(bool ok, const std::string& what) {
    std::printf("[%s] %s\n", ok ? "OK" : "FAIL", what.c_str());
    if (!ok) ++failures;
}

bool hasError(Engine& e) {
    return e.currentEvent().text.find("엔진 오류") != std::string::npos;
}

std::vector<std::string> play(const std::string& world, unsigned seed, const std::vector<int>& picks) {
    SimEngine e(kStory, kScenario, world, seed);
    for (int p : picks) e.choose(p);
    return e.chronicle();
}

void print(const char* title, const std::vector<std::string>& lines) {
    std::printf("  -- %s\n", title);
    for (const auto& l : lines) std::printf("     %s\n", l.c_str());
}

void testExpressions() {
    auto ev = [](const std::string& s) {
        return evalExpr(s, [](const std::string& n) -> double {
            if (n == "x") return 10;
            if (n == "y") return 4;
            throw std::runtime_error("모르는 이름: " + n);
        });
    };
    auto throws = [&](const std::string& s) {
        try {
            ev(s);
        } catch (const std::runtime_error&) {
            return true;
        }
        return false;
    };
    check(ev("1 + 2 * 3") == 7, "연산 우선순위");
    check(ev("(x - y) / 2") == 3, "괄호와 이름");
    check(ev("-x + 1") == -9, "단항 마이너스");
    check(ev("x > y && !(y > x)") == 1, "비교와 논리");
    check(ev("clamp(x / y, 0, 2) + max(1, 3) + min(1, 3)") == 6, "함수");
    check(ev("0.5 * 4") == 2, "소수");
    check(throws("x +"), "문법 오류는 예외");
    check(throws("z * 2"), "모르는 이름은 예외");
    check(throws("x / 0"), "0으로 나누기는 예외");
}

void testStory() {
    {
        SimEngine e(kStory, kScenario, "baseline", 2045);
        EventView first = e.currentEvent();
        check(first.choices.size() == 1 && !hasError(e), "첫 장면은 집안 장면 (JSON 로드 성공)");
        e.choose(0);
        EventView second = e.currentEvent();
        check(second.choices.size() == 3, "집안 다음은 진학 장면 (선택지 3개)");
        check(second.text.find("만원") != std::string::npos, "진학 장면에 {assets} 값이 들어감");
        check(e.chronicle().size() == 1 && e.chronicle()[0].find("집안") != std::string::npos, "집안이 연대기 첫 줄에 남음");
        check(!e.atRestart(), "같은 나이 장면으로 넘어가도 처음부터 다시가 아님");
    }

    SimEngine e(kStory, kScenario, "baseline", 2045);
    for (int p : kFullLife) e.choose(p);
    check(e.currentEvent().text.find("50세") != std::string::npos && e.atRestart(), "10번 선택하면 50세 마지막 장면");
    check(!hasError(e), "끝까지 수식 오류 없음");

    const auto recs = e.yearlyRecords();
    bool consecutive = !recs.empty() && recs.front().age == 19;
    for (size_t i = 1; i < recs.size(); ++i) consecutive = consecutive && recs[i].age == recs[i - 1].age + 1;
    check(recs.size() == 32 && consecutive && recs.back().age == 50, "해마다 기록 19~50세 32개");
    check(recs.back().values.count("pension") == 1 && recs.back().values.at("pension") > 0, "연금이 쌓임");

    e.choose(0);
    check(e.yearlyRecords().size() == 1, "처음부터 다시 하면 기록 초기화");
}

void testWorldComparison() {
    const auto a1 = play("baseline", 2045, kFullLife);
    const auto a2 = play("baseline", 2045, kFullLife);
    const auto b1 = play("housing_support", 2045, kFullLife);
    check(a1 == a2, "같은 시드·같은 선택이면 결과가 똑같음 (재현성)");
    check(a1.size() >= 9 && b1.size() >= 9, "연대기에 선택 줄과 사건 줄이 쌓임");
    check(a1 != b1, "같은 선택이라도 세계가 다르면 연대기가 다름");
    print("세계 A (시드 2045)", a1);
    print("세계 B (시드 2045)", b1);

    bool anyError = false;
    std::mt19937 pickRng(7);
    for (unsigned run = 0; run < 300 && !anyError; ++run) {
        for (const char* world : {"baseline", "housing_support", "pandemic_wave", "financial_crisis"}) {
            SimEngine s(kStory, kScenario, world, run);
            for (int step = 0; step < 30 && !s.atRestart(); ++step) {
                const int n = static_cast<int>(s.currentEvent().choices.size());
                s.choose(static_cast<int>(pickRng() % n));
            }
            if (hasError(s)) {
                anyError = true;
                std::printf("  -- 오류: %s\n", s.currentEvent().text.c_str());
            }
        }
    }
    check(!anyError, "무작위 선택 1200번 끝까지 오류 없음");

    auto marriedAt29 = [](const std::vector<std::string>& lines) {
        for (const auto& l : lines)
            if (l.rfind("29세, ", 0) == 0 && l.find("결혼했다") != std::string::npos) return true;
        return false;
    };
    int marriedA = 0, marriedB = 0;
    const int runs = 200;
    for (unsigned s = 1; s <= runs; ++s) {
        marriedA += marriedAt29(play("baseline", s, kFullLife));
        marriedB += marriedAt29(play("housing_support", s, kFullLife));
    }
    std::printf("  -- 29세 결혼 성공: 세계 A %d/%d, 세계 B %d/%d\n", marriedA, runs, marriedB, runs);
    check(marriedB > marriedA, "주거 지원 세계에서 결혼 성공이 더 많음");

    const auto worlds = listWorlds(kScenario);
    check(worlds.size() == 10 && worlds[0].key == "baseline" && worlds[1].key == "pandemic_wave" && !worlds[0].name.empty(),
          "세계 목록 10개, 순서 유지");
    bool allOk = !worlds.empty();
    for (const auto& w : worlds) {
        SimEngine s(kStory, kScenario, w.key, 2045);
        for (int p : kFullLife) s.choose(p);
        allOk = allOk && !hasError(s);
    }
    check(allOk, "모든 세계가 끝까지 오류 없음");

    SimEngine unknown(kStory, kScenario, "nope", 1);
    check(unknown.currentEvent().text.find("없는 세계 키") != std::string::npos, "없는 세계 키는 오류 화면");
    check(unknown.atRestart(), "오류 화면에서 다음 선택은 처음부터 다시");
    SimEngine broken(kDataDir + "/story/nope.json", kScenario, "baseline", 1);
    check(hasError(broken), "파일 없으면 오류 화면");
}

void testFamilyAndCrisis() {
    const int N = 1500;
    int family[3] = {0, 0, 0}, caring[3] = {0, 0, 0};
    int pandemicBase = 0, pandemicWave = 0, recessionBase = 0, recessionCrisis = 0;
    for (unsigned seed = 1; seed <= static_cast<unsigned>(N); ++seed) {
        for (const std::string world : {"baseline", "pandemic_wave", "financial_crisis"}) {
            SimEngine s(kStory, kScenario, world, seed);
            for (int p : kFullLife) s.choose(p);
            const auto r = s.yearlyRecords().back().values;
            if (world == "baseline") {
                const int f = static_cast<int>(r.at("family"));
                ++family[f];
                caring[f] += r.at("caring") > 0;
                pandemicBase += r.at("had_pandemic") > 0;
                recessionBase += r.at("had_recession") > 0;
            } else if (world == "pandemic_wave") {
                pandemicWave += r.at("had_pandemic") > 0;
            } else {
                recessionCrisis += r.at("had_recession") > 0;
            }
        }
    }
    auto rate = [](int c, int n) { return n ? 100.0 * c / n : 0.0; };
    std::printf("  -- 집안: 어려움 %.0f%% / 평범 %.0f%% / 넉넉 %.0f%%\n", rate(family[0], N), rate(family[1], N),
                rate(family[2], N));
    std::printf("  -- 부모 간병을 한 비율: 어려움 %.0f%% / 평범 %.0f%% / 넉넉 %.0f%%\n", rate(caring[0], family[0]),
                rate(caring[1], family[1]), rate(caring[2], family[2]));
    std::printf("  -- 감염병 경험: 기본 %.0f%% / 감염병 재유행 %.0f%%, 경제 위기 경험: 기본 %.0f%% / 금융위기 %.0f%%\n",
                rate(pandemicBase, N), rate(pandemicWave, N), rate(recessionBase, N), rate(recessionCrisis, N));
    check(rate(family[2], N) > 14 && rate(family[2], N) < 26 && rate(family[0], N) > 19 && rate(family[0], N) < 31,
          "집안 비율이 설정(넉넉 20%, 어려움 25%) 근처");
    check(rate(caring[2], family[2]) < rate(caring[1], family[1]) && rate(caring[1], family[1]) < rate(caring[0], family[0]),
          "넉넉한 집안일수록 부모 간병을 할 확률이 낮음");
    check(rate(pandemicWave, N) > rate(pandemicBase, N) + 40 && rate(recessionCrisis, N) > rate(recessionBase, N) + 40,
          "위기 세계에서는 해당 사건이 훨씬 자주 일어남");
}

void testEventMechanism() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "lifesim_event_test";
    fs::create_directories(dir);
    const std::string story = (dir / "story.json").string(), scenario = (dir / "worlds.json").string();
    auto write = [](const std::string& path, const char* text) { std::ofstream(path, std::ios::binary) << text; };

    write(scenario, R"({
      "defaults": { "p": 0.5 },
      "yearly": {},
      "worlds": [
        { "key": "low",  "params": { "p": 0.2 } },
        { "key": "high", "params": { "p": 0.8 } }
      ]})");
    write(story, R"({
      "agent": { "age": 20, "count": 0, "hits": 0, "c": 0 },
      "start": "a",
      "scenes": [
        { "id": "a", "age": 20, "text": "x", "choices": [ { "text": "go", "next": "b", "log": "출발" } ] },
        { "id": "b", "age": 60, "text": "y", "choices": [ { "text": "처음부터 다시", "restart": true } ] }
      ],
      "events": [
        { "id": "ev_once", "chance": 1, "set": { "count": "count + 1" }, "log": "ONCE" },
        { "id": "ev_never", "chance": 0, "set": { "count": "count + 100" }, "log": "NEVER" },
        { "id": "ev_cond", "if": "p > 0.5", "chance": 0.5, "repeat": true, "set": { "c": "c + 1" }, "log": "COND" },
        { "id": "ev_rep", "chance": "p", "repeat": true, "set": { "hits": "hits + 1" }, "log": "REP" }
      ]})");

    auto run = [&](const char* world, unsigned seed) {
        SimEngine e(story, scenario, world, seed);
        e.choose(0);
        return e.chronicle();
    };
    auto agesWith = [](const std::vector<std::string>& lines, const std::string& word) {
        std::set<int> ages;
        for (const auto& l : lines)
            if (l.find(word) != std::string::npos) ages.insert(std::atoi(l.c_str()));
        return ages;
    };

    int onceOk = 0, neverOk = 0, subsetOk = 0, moreOk = 0;
    const int runs = 60;
    for (unsigned seed = 1; seed <= runs; ++seed) {
        const auto low = run("low", seed), high = run("high", seed);
        const auto lowAges = agesWith(low, "REP"), highAges = agesWith(high, "REP");
        onceOk += agesWith(low, "ONCE").size() == 1 && agesWith(high, "ONCE").size() == 1;
        neverOk += agesWith(low, "NEVER").empty() && agesWith(high, "NEVER").empty();
        bool subset = true;
        for (int a : lowAges) subset = subset && highAges.count(a) > 0;
        subsetOk += subset;
        moreOk += lowAges.size() <= highAges.size();
    }
    check(onceOk == runs, "repeat가 없는 사건은 한 인생에 정확히 한 번");
    check(neverOk == runs, "확률 0인 사건은 절대 안 일어남");
    check(subsetOk == runs, "같은 운: 낮은 확률 세계의 사건은 높은 확률 세계의 부분집합");
    check(moreOk == runs, "확률이 높은 세계에서 사건이 더 자주 일어남");

    SimEngine e1(story, scenario, "low", 7), e2(story, scenario, "low", 7);
    e1.choose(0);
    e2.choose(0);
    check(e1.chronicle() == e2.chronicle() && !e1.chronicle().empty(), "사건도 같은 시드면 똑같이 재현됨");
    const auto recs = e1.yearlyRecords();
    check(recs.size() == 41 && recs.back().age == 60, "사건이 있어도 해마다 기록이 빠짐없음");
    check(recs.back().values.at("count") == 1, "사건의 set이 속성에 반영됨");

    write(story, R"({
      "agent": { "age": 20 }, "start": "a",
      "scenes": [
        { "id": "a", "age": 20, "text": "x", "choices": [ { "text": "go", "next": "a" } ] },
        { "id": "a", "age": 30, "text": "y", "choices": [ { "text": "go", "next": "a" } ] }
      ]})");
    SimEngine dup(story, scenario, "low", 1);
    check(dup.currentEvent().text.find("중복된 장면 id") != std::string::npos, "장면 id가 중복되면 오류");

    std::error_code ec;
    fs::remove_all(dir, ec);
}

}

void testMoney() {
    check(formatMoney(9500) == "9,500만원", "1억 미만 금액");
    check(formatMoney(9999.6) == "1억원", "반올림해서 1억이 되는 금액");
    check(formatMoney(70558) == "7억 558만원", "1억 넘는 금액");
    check(formatMoney(-14249) == "-1억 4,249만원", "음수 금액");
    check(formatMoney(0) == "0만원", "0원");
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testExpressions();
    testMoney();
    testStory();
    testWorldComparison();
    testFamilyAndCrisis();
    testEventMechanism();
    std::printf(failures ? "\n%d개 실패\n" : "\n전부 통과\n", failures);
    return failures ? 1 : 0;
}
