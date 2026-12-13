#pragma once
#include <map>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "Agent.h"
#include "Engine.h"

// 세계 비교 때문에 난수 뽑는 횟수는 항상 같아야 함
// (선택 1번에 1개, 사건 하나당 매년 2개)
class SimEngine : public Engine {
public:
    SimEngine(std::string storyPath, std::string scenarioPath, std::string worldKey, unsigned seed);

    EventView currentEvent() override;
    void choose(int index) override;
    std::vector<std::string> chronicle() override { return chronicle_; }
    std::vector<YearRecord> yearlyRecords() override { return records_; }
    bool atRestart() override;

private:
    typedef std::vector<std::pair<std::string, std::string>> Assignments;  // (속성, 수식)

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
        std::string cond;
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
    void apply(const Assignments& set);  // 옛 값으로 다 계산하고 한번에 대입
    void addLog(int age, const std::string& tmpl);
    const Outcome* pickOutcome(const std::vector<Outcome>& outs, double roll) const;

    void advanceTo(int age);
    void runEvents();
    void record();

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
    std::string error_;
};
