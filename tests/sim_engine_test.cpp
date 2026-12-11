// SimEngine 테스트: 수식 계산기, 시드 재현성, 같은 선택·다른 세계, 해마다 확률 사건.
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "Expr.h"
#include "SimEngine.h"
#include "Worlds.h"

static int failures = 0;

static void check(bool ok, const std::string& what) {
    std::printf("[%s] %s\n", ok ? "OK" : "FAIL", what.c_str());
    if (!ok) ++failures;
}

static double ev(const std::string& s) {
    return evalExpr(s, [](const std::string& n) -> double {
        if (n == "x") return 10;
        if (n == "y") return 4;
        throw std::runtime_error("모르는 이름: " + n);
    });
}

static bool throws(const std::string& s) {
    try { ev(s); } catch (const std::runtime_error&) { return true; }
    return false;
}

static std::vector<std::string> play(const std::string& world, unsigned seed, const std::vector<int>& picks) {
    const std::string dir = LIFESIM_DATA_DIR;
    SimEngine e(dir + "/story/life.json", dir + "/scenarios/worlds.json", world, seed);
    for (int p : picks) e.choose(p);
    return e.chronicle();
}

// 인생이 끝났는지: 마지막 장면은 "처음부터 다시" 하나뿐이다
static bool isEnd(SimEngine& e) {
    EventView v = e.currentEvent();
    return v.choices.size() == 1 && v.choices[0] == "처음부터 다시";
}

static void writeFile(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    out << text;
}

// "{나이}세, {글}" 줄 중 글에 word가 들어간 줄의 나이들
static std::set<int> agesWith(const std::vector<std::string>& lines, const std::string& word) {
    std::set<int> ages;
    for (const auto& l : lines)
        if (l.find(word) != std::string::npos) ages.insert(std::atoi(l.c_str()));
    return ages;
}

// 사건 장치 단위 테스트용 작은 이야기 (임시 폴더에 만든다)
static void eventMechanismTests() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "lifesim_event_test";
    fs::create_directories(dir);
    const std::string storyPath = (dir / "story.json").string(), scenarioPath = (dir / "worlds.json").string();

    writeFile(scenarioPath, R"({
      "defaults": { "p": 0.5 },
      "yearly": {},
      "worlds": [
        { "key": "low",  "params": { "p": 0.2 } },
        { "key": "high", "params": { "p": 0.8 } }
      ]})");
    writeFile(storyPath, R"({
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
        SimEngine e(storyPath, scenarioPath, world, seed);
        e.choose(0);
        return e.chronicle();
    };

    int onceOk = 0, neverOk = 0, subsetOk = 0, moreOk = 0;
    const int runs = 60;
    for (unsigned seed = 1; seed <= runs; ++seed) {
        auto low = run("low", seed), high = run("high", seed);
        auto lowAges = agesWith(low, "REP"), highAges = agesWith(high, "REP");
        onceOk += agesWith(low, "ONCE").size() == 1 && agesWith(high, "ONCE").size() == 1;
        neverOk += agesWith(low, "NEVER").empty() && agesWith(high, "NEVER").empty();
        bool subset = true;
        for (int a : lowAges) subset = subset && highAges.count(a) > 0;
        subsetOk += subset;
        moreOk += lowAges.size() <= highAges.size();
    }
    check(onceOk == runs, "repeat가 없는 사건은 한 인생에 정확히 한 번");
    check(neverOk == runs, "확률 0인 사건은 절대 안 일어남");
    // 같은 시드면 확률이 낮은 세계에서 일어난 해는 높은 세계에서도 일어난다 (조건 사건이 사이에 껴 있어도)
    check(subsetOk == runs, "같은 운: 낮은 확률 세계의 사건은 높은 확률 세계의 부분집합");
    check(moreOk == runs, "확률이 높은 세계에서 사건이 더 자주 일어남");

    SimEngine e1(storyPath, scenarioPath, "low", 7), e2(storyPath, scenarioPath, "low", 7);
    e1.choose(0); e2.choose(0);
    check(e1.chronicle() == e2.chronicle() && !e1.chronicle().empty(), "사건도 같은 시드면 똑같이 재현됨");
    auto recs = e1.yearlyRecords();
    check(recs.size() == 41 && recs.back().age == 60, "사건이 있어도 해마다 기록이 빠짐없음");
    check(recs.back().values.at("count") == 1, "사건의 set이 속성에 반영됨");

    // 중복 id는 조용히 덮어쓰지 않고 오류
    writeFile(storyPath, R"({
      "agent": { "age": 20 }, "start": "a",
      "scenes": [
        { "id": "a", "age": 20, "text": "x", "choices": [ { "text": "go", "next": "a" } ] },
        { "id": "a", "age": 30, "text": "y", "choices": [ { "text": "go", "next": "a" } ] }
      ]})");
    SimEngine dup(storyPath, scenarioPath, "low", 1);
    check(dup.currentEvent().text.find("중복된 장면 id") != std::string::npos, "장면 id가 중복되면 오류");
    std::error_code ec;
    fs::remove_all(dir, ec);
}

static void print(const char* title, const std::vector<std::string>& lines) {
    std::printf("  -- %s\n", title);
    for (const auto& l : lines) std::printf("     %s\n", l.c_str());
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // 중간에 죽어도 출력이 보이게
    // --- 수식 ---
    check(ev("1 + 2 * 3") == 7, "연산 우선순위");
    check(ev("(x - y) / 2") == 3, "괄호와 이름");
    check(ev("-x + 1") == -9, "단항 마이너스");
    check(ev("x > y && !(y > x)") == 1, "비교와 논리");
    check(ev("clamp(x / y, 0, 2) + max(1, 3) + min(1, 3)") == 6, "함수");
    check(ev("0.5 * 4") == 2, "소수");
    check(throws("x +"), "문법 오류는 예외");
    check(throws("z * 2"), "모르는 이름은 예외");
    check(throws("x / 0"), "0으로 나누기는 예외");

    // --- 엔진 ---
    const std::string dir = LIFESIM_DATA_DIR;
    SimEngine e(dir + "/story/life.json", dir + "/scenarios/worlds.json", "baseline", 2045);
    EventView first = e.currentEvent();
    check(first.choices.size() == 1 && first.text.find("엔진 오류") == std::string::npos, "첫 장면은 집안 장면 (JSON 로드 성공)");
    {
        SimEngine t(dir + "/story/life.json", dir + "/scenarios/worlds.json", "baseline", 2045);
        t.choose(0);
        EventView second = t.currentEvent();
        check(second.choices.size() == 3, "집안 다음은 진학 장면 (선택지 3개)");
        check(second.text.find("만원") != std::string::npos, "진학 장면에 {assets} 값이 들어감");
        check(t.chronicle().size() == 1 && t.chronicle()[0].find("집안") != std::string::npos, "집안이 연대기 첫 줄에 남음");
    }

    // 끝까지: 집안 -> 서울 진학 -> 학업 집중 -> 서울 구직 -> 남는다 -> 결혼 -> 가정 -> 집 산다
    //         -> 승진·이직 -> 연금 저축  (10번 선택하면 50세 마지막 장면)
    const std::vector<int> picks = {0, 0, 1, 0, 0, 0, 0, 0, 0, 0};

    // 해마다 기록: 19세~50세 빠짐없이 한 줄씩
    for (int p : picks) e.choose(p);
    check(e.currentEvent().text.find("50세") != std::string::npos && isEnd(e), "10번 선택하면 50세 마지막 장면");
    check(e.currentEvent().text.find("엔진 오류") == std::string::npos, "끝까지 수식 오류 없음");
    auto recs = e.yearlyRecords();
    bool consecutive = !recs.empty() && recs.front().age == 19;
    for (size_t i = 1; i < recs.size(); ++i) consecutive = consecutive && recs[i].age == recs[i - 1].age + 1;
    check(recs.size() == 32 && consecutive && recs.back().age == 50, "해마다 기록 19~50세 32개");
    check(recs.back().values.count("pension") == 1 && recs.back().values.at("pension") > 0, "연금이 쌓임");
    e.choose(0);  // 처음부터 다시
    check(e.yearlyRecords().size() == 1, "처음부터 다시 하면 기록 초기화");

    auto a1 = play("baseline", 2045, picks);
    auto a2 = play("baseline", 2045, picks);
    auto b1 = play("housing_support", 2045, picks);
    check(a1 == a2, "같은 시드·같은 선택이면 결과가 똑같음 (재현성)");
    check(a1.size() >= 9 && b1.size() >= 9, "연대기에 선택 줄과 사건 줄이 쌓임");
    check(a1 != b1, "같은 선택이라도 세계가 다르면 연대기가 다름");
    print("세계 A (시드 2045)", a1);
    print("세계 B (시드 2045)", b1);

    // 모든 갈래(선택지 번호 무작위)를 여러 시드로 돌려도 수식 오류가 없는지
    bool anyError = false;
    std::mt19937 pickRng(7);
    for (unsigned run = 0; run < 300 && !anyError; ++run) {
        for (const char* world : {"baseline", "housing_support", "pandemic_wave", "financial_crisis"}) {
            SimEngine s(dir + "/story/life.json", dir + "/scenarios/worlds.json", world, run);
            for (int step = 0; step < 30 && !isEnd(s); ++step) {
                int n = static_cast<int>(s.currentEvent().choices.size());
                s.choose(static_cast<int>(pickRng() % n));
            }
            if (s.currentEvent().text.find("엔진 오류") != std::string::npos) {
                anyError = true;
                std::printf("  -- 오류: %s\n", s.currentEvent().text.c_str());
            }
        }
    }
    check(!anyError, "무작위 선택 1200번 끝까지 오류 없음");

    // 여러 시드로 돌려서, 주거 지원 세계에서 29세 결혼 성공이 더 잦은지 확인
    auto marriedAt29 = [](const std::vector<std::string>& lines) {
        for (const auto& l : lines)
            if (l.rfind("29세, ", 0) == 0 && l.find("결혼했다") != std::string::npos) return true;
        return false;
    };
    int marriedA = 0, marriedB = 0;
    const int runs = 200;
    for (unsigned s = 1; s <= runs; ++s) {
        if (marriedAt29(play("baseline", s, picks))) ++marriedA;
        if (marriedAt29(play("housing_support", s, picks))) ++marriedB;
    }
    std::printf("  -- 29세 결혼 성공: 세계 A %d/%d, 세계 B %d/%d\n", marriedA, runs, marriedB, runs);
    check(marriedB > marriedA, "주거 지원 세계에서 결혼 성공이 더 많음");

    // 세계 목록: 시나리오에 정의된 순서대로, 모든 세계가 끝까지 오류 없이 돈다
    const auto worlds = listWorlds(dir + "/scenarios/worlds.json");
    check(worlds.size() == 10 && worlds[0].key == "baseline" && worlds[1].key == "pandemic_wave" && !worlds[0].name.empty(),
          "세계 목록 10개, 순서 유지");
    bool allOk = !worlds.empty();
    for (const auto& w : worlds) {
        SimEngine s(dir + "/story/life.json", dir + "/scenarios/worlds.json", w.key, 2045);
        for (int p : picks) s.choose(p);
        allOk = allOk && s.currentEvent().text.find("엔진 오류") == std::string::npos;
    }
    check(allOk, "모든 세계가 끝까지 오류 없음");
    SimEngine unknown(dir + "/story/life.json", dir + "/scenarios/worlds.json", "nope", 1);
    check(unknown.currentEvent().text.find("없는 세계 키") != std::string::npos, "없는 세계 키는 오류 화면");

    SimEngine broken(dir + "/story/nope.json", dir + "/scenarios/worlds.json", "baseline", 1);
    check(broken.currentEvent().text.find("엔진 오류") != std::string::npos, "파일 없으면 오류 화면");

    // --- 가문 상황과 사건 ---
    // 집안 비율, 가문이 부모 간병 확률에 주는 영향, 위기 세계의 사건 빈도
    {
        const int N = 1500;
        int fam[3] = {0, 0, 0}, care[3] = {0, 0, 0};
        int pandemicBase = 0, pandemicWave = 0, recessionBase = 0, recessionCrisis = 0;
        std::vector<int> walk = {0, 0, 1, 0, 0, 0, 0, 0, 0, 0};
        for (unsigned seed = 1; seed <= static_cast<unsigned>(N); ++seed) {
            for (const char* world : {"baseline", "pandemic_wave", "financial_crisis"}) {
                SimEngine s(dir + "/story/life.json", dir + "/scenarios/worlds.json", world, seed);
                for (int p : walk) s.choose(p);
                auto r = s.yearlyRecords().back().values;
                if (std::string(world) == "baseline") {
                    int f = static_cast<int>(r.at("family"));
                    ++fam[f];
                    care[f] += r.at("caring") > 0;
                    pandemicBase += r.at("had_pandemic") > 0;
                    recessionBase += r.at("had_recession") > 0;
                } else if (std::string(world) == "pandemic_wave") {
                    pandemicWave += r.at("had_pandemic") > 0;
                } else {
                    recessionCrisis += r.at("had_recession") > 0;
                }
            }
        }
        auto rate = [&](int c, int n) { return n ? 100.0 * c / n : 0.0; };
        std::printf("  -- 집안: 어려움 %.0f%% / 평범 %.0f%% / 넉넉 %.0f%%\n", rate(fam[0], N), rate(fam[1], N), rate(fam[2], N));
        std::printf("  -- 부모 간병을 한 비율: 어려움 %.0f%% / 평범 %.0f%% / 넉넉 %.0f%%\n", rate(care[0], fam[0]),
                    rate(care[1], fam[1]), rate(care[2], fam[2]));
        std::printf("  -- 감염병 경험: 기본 %.0f%% / 감염병 재유행 %.0f%%, 경제 위기 경험: 기본 %.0f%% / 금융위기 %.0f%%\n",
                    rate(pandemicBase, N), rate(pandemicWave, N), rate(recessionBase, N), rate(recessionCrisis, N));
        check(rate(fam[2], N) > 14 && rate(fam[2], N) < 26 && rate(fam[0], N) > 19 && rate(fam[0], N) < 31, "집안 비율이 설정(넉넉 20%, 어려움 25%) 근처");
        check(rate(care[2], fam[2]) < rate(care[1], fam[1]) && rate(care[1], fam[1]) < rate(care[0], fam[0]),
              "넉넉한 집안일수록 부모 간병을 할 확률이 낮음");
        check(rate(pandemicWave, N) > rate(pandemicBase, N) + 40 && rate(recessionCrisis, N) > rate(recessionBase, N) + 40,
              "위기 세계에서는 해당 사건이 훨씬 자주 일어남");
    }

    eventMechanismTests();

    std::printf(failures ? "\n%d개 실패\n" : "\n전부 통과\n", failures);
    return failures ? 1 : 0;
}
