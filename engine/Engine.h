#pragma once
#include <map>
#include <string>
#include <vector>

// 화면은 이 헤더만 안다. 엔진은 화면을 모른다 (입출력 코드 금지).

struct EventView {
    std::string text;
    std::vector<std::string> choices;
};

// 그 나이일 때의 인물 속성 전부 (예: "assets" -> 1200)
struct YearRecord {
    int age;
    std::map<std::string, double> values;
};

class Engine {
public:
    virtual ~Engine() = default;
    virtual EventView currentEvent() = 0;
    virtual void choose(int index) = 0;
    virtual std::vector<std::string> chronicle() = 0;  // "19세, ..." 문장들, 오래된 순
    virtual std::vector<YearRecord> yearlyRecords() = 0;
    // 다음 choose()가 인생을 처음부터 다시 시작하는가 (마지막 장면이거나 오류 화면)
    virtual bool atRestart() = 0;
};
