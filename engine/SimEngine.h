#pragma once
#include <map>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "Agent.h"
#include "Engine.h"

// 시나리오 JSON(세계 수치, 매년 규칙)과 스토리 JSON(장면, 확률 사건)으로 인생을 진행한다.
//
// 세계 비교가 공정하려면 같은 시드에서 "운"이 같아야 한다. 그래서
//   - 선택 한 번에 선택용 난수를 정확히 하나 뽑고,
//   - 해마다 사건 하나당 사건용 난수를 두 개씩, 조건과 상관없이 항상 뽑는다.
// 세계마다 뽑는 횟수가 달라지는 변경은 넣지 않는다.
class SimEngine : public Engine {
public:
    SimEngine(std::string storyPath, std::string scenarioPath, std::string worldKey, unsigned seed);

    EventView currentEvent() override;
    void choose(int index) override;
    std::vector<std::string> chronicle() override { return chronicle_; }
    std::vector<YearRecord> yearlyRecords() override { return records_; }
    bool atRestart() override;

private:
    using Assignments = std::vector<std::pair<std::string, std::string>>;  // 속성 이름, 수식

    struct Outcome {
        std::string weight;
        Assignments set;
        std::string log;
    };
    struct Choice {
        std::string text;
        int next = 0;
        bool restart = false;
        std::vector<Outcome> outcomes;
    };
    struct CondText {
        std::string cond;  // 비면 항상 참
        std::string text;
    };
    struct Scene {
        int age = 0;
        std::vector<CondText> texts;
        std::vector<Choice> choices;
    };
    struct Event {
        std::string id;
        std::string cond;
        std::string chance;
        bool repeat = false;
        std::vector<Outcome> outcomes;
    };

    void reload();
    void load();
    void loadScenario();
    void loadStory();

    double eval(const std::string& expr) const;
    std::string interpolate(const std::string& tmpl) const;
    void apply(const Assignments& set);  // 모든 수식을 옛 값으로 계산한 뒤 한꺼번에 대입
    void addLog(int age, const std::string& tmpl);
    const Outcome* pickOutcome(const std::vector<Outcome>& outs, double roll) const;

    void advanceTo(int age);
    void runEvents();
    void record();  // 같은 나이면 덮어쓴다

    std::string storyPath_, scenarioPath_, worldKey_;
    unsigned seed_;
    std::mt19937 choiceRng_;
    std::mt19937 eventRng_;

    std::map<std::string, double> params_;
    Assignments yearly_;
    Agent agent_;
    std::vector<Scene> scenes_;
    std::vector<Event> events_;
    std::set<std::string> fired_;
    int current_ = 0;
    std::vector<std::string> chronicle_;
    std::vector<YearRecord> records_;
    std::string error_;  // 비어 있지 않으면 오류 화면을 보여준다
};
