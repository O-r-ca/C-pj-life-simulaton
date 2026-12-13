#pragma once
#include <map>
#include <string>
#include <vector>

// 인터페이스

struct EventView {
    std::string text;
    std::vector<std::string> choices;
};

struct YearRecord {
    int age;
    std::map<std::string, double> values;
};

class Engine {
public:
    virtual ~Engine() = default;
    virtual EventView currentEvent() = 0;
    virtual void choose(int index) = 0;
    virtual std::vector<std::string> chronicle() = 0;  // 오래된 순
    virtual std::vector<YearRecord> yearlyRecords() = 0;
    virtual bool atRestart() = 0;
};
