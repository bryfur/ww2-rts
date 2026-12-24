// The sentence for a line of the plan. It is made of the numbers of that line and of nothing else, so it cannot say what the sum did not find: the two heaviest reasons, and what would turn it.
#include "command.hpp"
#include <algorithm>

namespace command {
namespace {
std::string of(const std::string& n) { return n + (n.ends_with("s") ? "'" : "'s"); }
}  // namespace

const char* words(Task t) {
    static const char* const w[] = {"at home", "holds", "prepares an attack", "attacks", "helps an ally"};
    return t < Task::kTasks ? w[int(t)] : "";
}

std::string times(int r) {                                      // per cent of something
    static const std::pair<int, const char*> all[] = {{30, "a quarter of"}, {42, "a third of"}, {60, "half"}, {72, "two thirds of"}, {88, "three quarters of"}, {113, "about as much as"}, {138, "a quarter more than"}, {175, "one and a half times"}, {240, "twice"}, {340, "three times"}, {480, "four times"}};
    for (auto& [upTo, w] : all) if (r < upTo) return w;
    return "many times";
}

std::string because(const Line& l, const Names& n) {
    const std::string it = n.own ? "we" : "it", its = n.own ? "our" : "its", has = n.own ? "we have" : "it has";
    std::vector<std::pair<int, std::string>> all;
    auto add = [&](int w, std::string t) { if (w > 0) all.push_back({w, std::move(t)}); };
    if (n.claim && l.task == Task::Prepare) return (n.own ? "our" : "its") + std::string(" government has a claim there, and ") + n.foe + " may refuse it";
    if (l.task == Task::Prepare || l.task == Task::Attack) return n.own ? "the attack there has been resolved" : "its government has resolved the attack there";
    if (l.kind == Kind::Home && n.safe && l.here <= l.needs + l.needs / 4) return "nobody can come there, and those who are not trained yet are enough for it";
    if (l.kind == Kind::Home) return l.here > l.needs + l.needs / 4 ? it + (n.own ? " need" : " needs") + " no more at the fronts, and the rest is the reserve" : "so much stays in the country whatever happens";
    const std::string there = l.kind == Kind::Abroad ? "what the front there has" : l.here > 0 ? "what holds there" : "what stands there";
    if (n.foe.empty()) {}
    else if (l.kind == Kind::Shore) add(200 + std::max(0, int(l.threat)), n.foe + " stands across the water");
    else if (l.ratio >= 88) {
        const std::string how = l.ratio >= 999 ? "and hardly anybody holds there" : "";
        add(150 + std::max(0, int(l.threat)), n.foe + (l.kind == Kind::Watch ? " could one day bring " : " could bring ") + (how.empty() ? times(l.ratio) + " " + there : "more than " + there) + (n.through.empty() ? "" : " through " + n.through));
    } else add(100 - int(l.threat), "what stands there is enough: " + n.foe + " could bring " + (l.ratio < 20 ? "little against it" : "only " + times(l.ratio) + " it") + (n.through.empty() ? "" : " through " + n.through));
    if (l.duty > 0 && !n.ally.empty()) add(l.duty + 100, has + " given " + n.ally + " " + its + " word");
    else if (l.kind == Kind::Abroad && !n.ally.empty()) add(l.aim, n.ally + " is worth much to " + (n.own ? "us" : "it"));
    if (l.kind == Kind::Front || l.kind == Kind::Gate) { if (n.capital) add(180, "the capital lies close behind it"); else if (!n.conquered && l.ratio >= 88) add(120, "it is " + its + " own land"); }
    if (all.empty()) return "somebody has to be there";
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first > b.first; });
    return all[0].second + (all.size() > 1 ? ", and " + all[1].second : "");
}

std::string turn(const Line& l, const Names& n) {
    const std::string It = n.own ? "We" : "It";
    if (l.kind == Kind::Home || !l.turns || n.foe.empty() || l.wants != l.here) return "";
    return It + " would send more if " + (l.turns <= 110 ? n.foe + " had a tenth more there" : l.turns <= 125 ? n.foe + " had a quarter more there" : l.turns <= 150 ? n.foe + " had half as many again there" : l.turns <= 200 ? n.foe + " had twice as many there" : l.turns <= 300 ? n.foe + " had three times as many there" : of(n.foe) + " army there were four times as strong") + ".";
}
}  // namespace command
