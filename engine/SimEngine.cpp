#include "SimEngine.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

#include <nlohmann/json.hpp>

#include "Expr.h"
#include "Records.h"

using nlohmann::json;

namespace {

json readJson(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("파일을 열 수 없다: " + path);
    try {
        return json::parse(in);
    } catch (const std::exception& e) {
        throw std::runtime_error(path + "\n" + e.what());
    }
}

// JSON의 수식 자리에는 숫자도 문자열도 올 수 있다
std::string exprOf(const json& v) {
    return v.is_string() ? v.get<std::string>() : v.dump();
}

// [0, 1). 표준 분포 클래스는 구현마다 결과가 달라서 상위 24비트로 직접 만든다
double unit(std::mt19937& rng) {
    return static_cast<double>(rng() >> 8) / 16777216.0;
}

}  // namespace

SimEngine::SimEngine(std::string storyPath, std::string scenarioPath, std::string worldKey, unsigned seed)
    : storyPath_(std::move(storyPath)),
      scenarioPath_(std::move(scenarioPath)),
      worldKey_(std::move(worldKey)),
      seed_(seed) {
    reload();
}

void SimEngine::reload() {
    error_.clear();
    chronicle_.clear();
    records_.clear();
    try {
        load();
    } catch (const std::exception& e) {
        error_ = e.what();
    }
}

void SimEngine::load() {
    loadScenario();
    loadStory();
    fired_.clear();
    choiceRng_.seed(seed_);
    eventRng_.seed(seed_ ^ 0x9E3779B9u);
    record();
    advanceTo(scenes_[current_].age);
}

void SimEngine::loadScenario() {
    const json sc = readJson(scenarioPath_);

    // value()는 임시 객체를 돌려주므로, items()를 돌기 전에 지역 변수에 담아 둔다
    const json defaults = sc.value("defaults", json::object());
    const json yearly = sc.value("yearly", json::object());
    json worldParams;
    for (const json& w : sc.at("worlds"))
        if (w.at("key").get<std::string>() == worldKey_) worldParams = w.value("params", json::object());
    if (worldParams.is_null()) throw std::runtime_error("없는 세계 키: " + worldKey_);

    params_.clear();
    for (const auto& p : defaults.items()) params_[p.key()] = p.value().get<double>();
    for (const auto& p : worldParams.items()) params_[p.key()] = p.value().get<double>();

    yearly_.clear();
    for (const auto& r : yearly.items()) yearly_.push_back({r.key(), exprOf(r.value())});
}

void SimEngine::loadStory() {
    const json st = readJson(storyPath_);

    agent_ = Agent{};
    for (const auto& a : st.at("agent").items()) agent_.attrs[a.key()] = a.value().get<double>();
    if (!agent_.has("age")) throw std::runtime_error("agent에 age가 없다.");

    const json& sceneList = st.at("scenes");
    if (sceneList.empty()) throw std::runtime_error("scenes가 비어 있다.");

    std::unordered_map<std::string, int> sceneIndex;
    for (size_t i = 0; i < sceneList.size(); ++i) {
        const std::string id = sceneList[i].at("id").get<std::string>();
        if (!sceneIndex.emplace(id, static_cast<int>(i)).second) throw std::runtime_error("중복된 장면 id: " + id);
    }
    auto indexOf = [&](const std::string& id) {
        auto it = sceneIndex.find(id);
        if (it == sceneIndex.end()) throw std::runtime_error("없는 장면 id: " + id);
        return it->second;
    };

    auto parseSet = [](const json& obj) {
        Assignments set;
        for (const auto& s : obj.items()) set.push_back({s.key(), exprOf(s.value())});
        return set;
    };
    // outcomes가 없으면 그 자리의 set/log 하나가 확정 결과다
    auto parseOutcomes = [&](const json& node) {
        std::vector<Outcome> outs;
        if (node.contains("outcomes")) {
            for (const json& o : node.at("outcomes"))
                outs.push_back({exprOf(o.value("weight", json(1))), parseSet(o.value("set", json::object())),
                                o.value("log", "")});
        } else {
            outs.push_back({"1", parseSet(node.value("set", json::object())), node.value("log", "")});
        }
        return outs;
    };

    std::vector<Scene> scenes;
    for (const json& s : sceneList) {
        Scene scene;
        scene.age = s.at("age").get<int>();

        const json& text = s.at("text");
        if (text.is_string()) {
            scene.texts.push_back({"", text.get<std::string>()});
        } else {
            for (const json& t : text) scene.texts.push_back({t.value("if", ""), t.at("text").get<std::string>()});
        }

        for (const json& c : s.at("choices")) {
            Choice choice;
            choice.text = c.at("text").get<std::string>();
            choice.restart = c.value("restart", false);
            if (!choice.restart) choice.next = indexOf(c.at("next").get<std::string>());
            choice.outcomes = parseOutcomes(c);
            scene.choices.push_back(std::move(choice));
        }
        scenes.push_back(std::move(scene));
    }

    std::vector<Event> events;
    std::set<std::string> eventIds;
    for (const json& ev : st.value("events", json::array())) {
        Event e;
        e.id = ev.at("id").get<std::string>();
        if (!eventIds.insert(e.id).second) throw std::runtime_error("중복된 사건 id: " + e.id);
        e.cond = ev.value("if", "");
        e.chance = exprOf(ev.value("chance", json(1)));
        e.repeat = ev.value("repeat", false);
        e.outcomes = parseOutcomes(ev);
        events.push_back(std::move(e));
    }

    scenes_ = std::move(scenes);
    events_ = std::move(events);
    current_ = indexOf(st.value("start", sceneList[0].at("id").get<std::string>()));
}

EventView SimEngine::currentEvent() {
    EventView view;
    if (error_.empty()) {
        try {
            const Scene& s = scenes_[current_];
            for (const CondText& t : s.texts) {
                if (t.cond.empty() || eval(t.cond) != 0) {
                    view.text = interpolate(t.text);
                    break;
                }
            }
            for (const Choice& c : s.choices) view.choices.push_back(c.text);
            return view;
        } catch (const std::exception& e) {
            error_ = e.what();
        }
    }
    view.text = "엔진 오류\n\n" + error_;
    view.choices = {"다시 불러오기"};
    return view;
}

void SimEngine::choose(int index) {
    if (!error_.empty()) {
        reload();
        return;
    }
    try {
        const Scene& s = scenes_[current_];
        if (index < 0 || index >= static_cast<int>(s.choices.size())) return;
        const Choice& c = s.choices[index];

        if (c.restart) {
            reload();  // JSON을 다시 읽고 같은 시드로 처음부터
            return;
        }

        const double roll = unit(choiceRng_);  // 결과가 몇 개든 하나만
        if (const Outcome* o = pickOutcome(c.outcomes, roll)) {
            const int age = static_cast<int>(agent_.get("age"));
            apply(o->set);
            record();
            addLog(age, o->log);
        }

        current_ = c.next;
        advanceTo(scenes_[current_].age);
    } catch (const std::exception& e) {
        error_ = e.what();
    }
}

bool SimEngine::atRestart() {
    if (!error_.empty()) return true;  // "다시 불러오기"도 처음부터 시작한다
    const auto& choices = scenes_[current_].choices;
    return std::any_of(choices.begin(), choices.end(), [](const Choice& c) { return c.restart; });
}

double SimEngine::eval(const std::string& expr) const {
    return evalExpr(expr, [this](const std::string& name) {
        auto a = agent_.attrs.find(name);
        if (a != agent_.attrs.end()) return a->second;
        auto p = params_.find(name);
        if (p != params_.end()) return p->second;
        throw std::runtime_error("모르는 이름: " + name);
    });
}

std::string SimEngine::interpolate(const std::string& tmpl) const {
    std::string out;
    size_t pos = 0;
    while (pos < tmpl.size()) {
        const size_t open = tmpl.find('{', pos);
        if (open == std::string::npos) break;
        const size_t close = tmpl.find('}', open);
        if (close == std::string::npos) break;
        out += tmpl.substr(pos, open - pos);
        out += formatNumber(eval(tmpl.substr(open + 1, close - open - 1)));
        pos = close + 1;
    }
    out += tmpl.substr(pos);
    return out;
}

void SimEngine::apply(const Assignments& set) {
    std::vector<double> values;
    for (const auto& [name, expr] : set) values.push_back(eval(expr));
    for (size_t i = 0; i < set.size(); ++i) agent_.attrs[set[i].first] = values[i];
}

void SimEngine::addLog(int age, const std::string& tmpl) {
    const std::string text = interpolate(tmpl);
    if (!text.empty()) chronicle_.push_back(std::to_string(age) + "세, " + text);
}

auto SimEngine::pickOutcome(const std::vector<Outcome>& outs, double roll) const -> const Outcome* {
    std::vector<double> weights;
    double total = 0;
    for (const Outcome& o : outs) {
        weights.push_back(std::max(0.0, eval(o.weight)));
        total += weights.back();
    }
    if (total <= 0) return nullptr;

    double target = roll * total;
    for (size_t i = 0; i < weights.size(); ++i) {
        if (target < weights[i]) return &outs[i];
        target -= weights[i];
    }
    return &outs.back();  // 부동소수 오차로 끝까지 온 경우
}

void SimEngine::advanceTo(int age) {
    while (agent_.get("age") < age) {
        apply(yearly_);
        agent_.attrs["age"] += 1;
        runEvents();
        record();
    }
}

void SimEngine::runEvents() {
    for (const Event& e : events_) {
        const double fireRoll = unit(eventRng_);
        const double pickRoll = unit(eventRng_);
        if (!e.repeat && fired_.count(e.id)) continue;
        if (!e.cond.empty() && eval(e.cond) == 0) continue;
        if (fireRoll >= std::clamp(eval(e.chance), 0.0, 1.0)) continue;

        fired_.insert(e.id);
        if (const Outcome* o = pickOutcome(e.outcomes, pickRoll)) {
            const int age = static_cast<int>(agent_.get("age"));
            apply(o->set);
            addLog(age, o->log);
        }
    }
}

void SimEngine::record() {
    YearRecord r{static_cast<int>(agent_.get("age")), agent_.attrs};
    if (!records_.empty() && records_.back().age == r.age)
        records_.back() = std::move(r);
    else
        records_.push_back(std::move(r));
}
