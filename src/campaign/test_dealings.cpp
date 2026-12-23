// Dealings between governments (src/states/dealings.cpp, diplomacy.cpp) in any order: offers, answers, warnings, broken words, wars, peace, a country that falls, saving and loading, and days that
// pass. After every step: no treaty with a country that is gone or at war with the other; nobody allied by treaty with both sides of a war; nobody on one side with an enemy; every offer
// answered or lapsed; the list, the map and the page say the same of every pair; and what was called certain came so. Needs the map: WW2_DATA.
//   test_dealings [SEED [STEPS [COUNTRY:START...]]]
//   test_dealings --log COUNTRY START DAYS [SEED]        nobody at the table: what governments propose to one another, and what comes of it
//   test_dealings --pages COUNTRY START DAYS             every page as he would read it, with what he can do
//   test_dealings --table COUNTRY START DAYS [KIND]      how everybody would answer that country so many days after the start
#include "campaign.hpp"
#include "chancellery.hpp"
#include "diplomacy.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <thread>
using namespace campaign;
using states::Bond;

namespace {
struct Walk {
    std::string out;
    int bad = 0;
    uint64_t r = 1;
    int roll(int n) { r ^= r << 13, r ^= r >> 7, r ^= r << 17; return int(r % uint64_t(std::max(1, n))); }
    template <class... T> void tell(const char* f, T... v) { char b[4000]; std::snprintf(b, sizeof b, f, v...), out += b; }
    void wrong(const Campaign& c, int step, const std::string& what, const std::string& last) { if (++bad < 12) tell("FAIL  step %d, %s: %s   (%s)\n", step, dateOf(c.hour / 24).c_str(), what.c_str(), last.c_str()); }

    void questions(const Campaign& c, int step, const std::string& last) {
        const auto& s = c.cabinets.states;
        const auto& nation = c.cabinets.nation;
        const auto v = c.view();
        const uint8_t me = c.player;
        for (auto& t : s.treaties()) if (t.kind != 2) {
            const uint8_t a = nation[size_t(t.a)], b = nation[size_t(t.b)];
            if (!a || !b || c.nations[a].fallen || c.nations[b].fallen) wrong(c, step, "a treaty with a country that is gone: " + s.the(t.a) + " and " + s.the(t.b), last);
            else if (c.enemies(a, b)) wrong(c, step, "a treaty between enemies: " + s.the(t.a) + " and " + s.the(t.b), last);
            if (t.kind == 3) for (auto [p, o] : {std::pair{a, b}, {b, a}}) for (auto& q : s.treaties()) if (q.kind == 3 && (nation[size_t(q.a)] == p || nation[size_t(q.b)] == p)) if (const uint8_t x = nation[size_t(q.a)] == p ? nation[size_t(q.b)] : nation[size_t(q.a)]; x != o && c.enemies(o, x)) wrong(c, step, c.nations[p].name + " is allied with " + c.nations[o].name + " and " + c.nations[x].name + ", who fight each other", last);
        }
        for (size_t a = 1; a < c.nations.size(); ++a) if (c.nations[a].friends & c.nations[a].foes) wrong(c, step, c.nations[a].name + " is at war with somebody on its own side", last);
        for (auto& t : s.talks()) if (!t.said && t.due < c.hour / 24 - 1) wrong(c, step, "an offer nobody has answered: " + s.the(t.deal.by) + " to " + s.the(t.deal.to) + ", " + s.titleOf(t.deal), last);
        // One pair, one bond: from either end, in the list, on the map and on the page.
        const uint8_t one = uint8_t(1 + roll(int(c.nations.size()) - 1));
        if (c.nations[one].name.empty() || c.nations[one].start <= 0) return;
        const auto mine = ties(c, one);
        for (int k = 0; k < 4; ++k) {
            const uint8_t two = uint8_t(1 + roll(int(c.nations.size()) - 1));
            if (two == one || c.nations[two].name.empty()) continue;
            const auto back = ties(c, two);
            if (back[one].bond != mine[two].bond) wrong(c, step, c.nations[one].name + " and " + c.nations[two].name + ": " + words(mine[two].bond) + " from the one side, " + words(back[one].bond) + " from the other", last);
        }
        const auto page = country(c, one);
        const auto ours = ties(c, me);
        if (one != me && (page.tie.bond != ours[one].bond || page.tie.why != ours[one].why)) wrong(c, step, c.nations[one].name + ": the page says " + words(page.tie.bond) + ", the list " + words(ours[one].bond), last);
        for (auto& part : page.parts) for (auto& l : part.lines) if (l.text.empty() || l.text.find("  ") != std::string::npos || l.text.find("..") != std::string::npos || l.text.find('{') != std::string::npos) wrong(c, step, "a sentence that is none: " + l.text, last);
        (void)v;
    }

    void go(const Campaign& begun, uint64_t seed, int steps) {
        Campaign c = begun;
        c.seed = seed, r = seed * 0x9e3779b97f4a7c15ull | 1;
        c.cabinets.states.begin(c.cabinets.data, c.start / 24, seed);
        const uint8_t me = c.player;
        std::map<std::string, int> count;
        struct Expect { int id, day; bool yes; };
        std::vector<Expect> sure;
        int kept = 0, broken = 0;
        std::string last;
        for (int step = 1; step <= steps && bad < 12 && !c.nations[me].fallen; ++step) {
            const int what = roll(100);
            const uint8_t n = uint8_t(1 + roll(int(c.nations.size()) - 1));
            last = "nothing";
            if (what < 62 && n != me && !c.nations[n].name.empty()) {
                const auto l = deeds(c, n);
                if (!l.empty()) if (const Deed& d = l[size_t(roll(int(l.size())))]; !d.could && !d.paper) {
                    const auto& s = c.cabinets.states;
                    const size_t before = s.talks().size();
                    const bool ok = undertake(c, n, d.id);
                    if (ok != d.closed.empty()) wrong(c, step, d.title + ": the page said it could" + (ok ? " not" : "") + " be done", last);
                    last = c.nations[n].name + ": " + d.title + (ok ? "" : " (not today)");
                    if (ok) ++count[d.title.substr(0, d.title.find(' ', 8))];
                    if (ok && d.asks && s.talks().size() >= before && !s.talks().empty() && d.answer.starts_with("It will")) sure.push_back({s.talks().back().id, c.hour / 24, d.answer.ends_with("yes")});
                }
            } else if (what < 66 && n != me && !c.nations[n].name.empty() && !c.nations[n].fallen && !c.friends(me, n)) {
                if (c.declare(me, n) == Answer::Yes) last = "war on " + c.nations[n].name, ++count["wars"];
            } else if (what < 67 && c.war(n) && n != me && !c.nations[n].fallen) {
                c.stops(n, roll(2), roll(2), c.nations[n].name + " falls"), last = c.nations[n].name + " falls", ++count["falls"];
            }
            for (auto& m : memos(c)) if (!m.answers.empty() && roll(3) == 0) { sign(c, m.id, roll(int(m.answers.size()))); if (m.id.starts_with("deal:")) ++count["proposed to us"]; }
            if (roll(12) == 0) {
                const auto bytes = c.save();
                Campaign b = begun;
                if (!b.load(bytes)) wrong(c, step, "a save that does not load", last);
                else if (b.save() != bytes) wrong(c, step, "another war out of the file", last);
                else c = std::move(b), ++count["saved"];
            }
            for (int h = (1 + roll(4)) * 24; h > 0; --h) c.step();
            for (int h = 0; h < 24 && c.hour % 24 != 7; ++h) c.step();
            for (size_t i = 0; i < sure.size();) {
                const auto& talks = c.cabinets.states.talks();
                auto t = std::find_if(talks.begin(), talks.end(), [&](auto& x) { return x.id == sure[i].id; });
                if (t == talks.end() || t->said == 3) { sure.erase(sure.begin() + long(i)); continue; }
                if (!t->said) { ++i; continue; }
                ((t->said == 1) == sure[i].yes ? kept : broken)++, sure.erase(sure.begin() + long(i));
            }
            questions(c, step, last);
        }
        if (broken * 10 > kept + broken) ++bad, tell("FAIL  of what was called certain %d came so and %d did not\n", kept, broken);
        std::string all;
        for (auto& [k, v] : count) all += (all.empty() ? "" : ", ") + k + " " + std::to_string(v);
        tell("%s  %s from %s, seed %llu, to %s: %s; certain answers right %d, wrong %d\n", bad ? "FAIL" : "ok  ", c.nations[me].name.c_str(), dateOf(c.start / 24).c_str(), (unsigned long long)seed, dateOf(c.hour / 24).c_str(), all.c_str(), kept, broken);
    }
};
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto read = [&](Campaign& c, const std::string& who, const std::string& start) {
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        return ground && readStart(findFiles(argv[0]), world, ground, c, error, notes, start, who) && c.cabinets;
    };
    if (argc > 4 && !std::strcmp(argv[1], "--pages")) {
        Campaign c;
        if (!read(c, argv[2], argv[3])) return printf("FAIL  %s\n", error.c_str()), 1;
        while (c.since() < std::atoi(argv[4]) * 24 + 7) c.step();
        for (size_t n = 1; n < c.nations.size(); ++n) if (!c.nations[n].name.empty() && c.nations[n].start > 0) {
            const auto page = country(c, uint8_t(n));
            printf("== %s, %s. %s.\n   %s.\n", page.name.c_str(), words(page.tie.bond), page.leader.c_str(), page.tie.why.c_str());
            for (auto& q : page.parts) for (auto& l : q.lines) printf("   %-14s %s %s\n", &l == &q.lines[0] ? q.head.c_str() : "", l.tone > 0 ? "+" : l.tone < 0 ? "-" : " ", l.text.c_str());
            for (auto& d : deeds(c, uint8_t(n))) { printf("   > %s: %s%s\n", d.title.c_str(), d.answer.c_str(), d.closed.empty() ? "" : (" [" + d.closed + "]").c_str()); for (auto& w : d.why) printf("        %s %s\n", w.tone > 0 ? "+" : "-", w.text.c_str()); printf("        price: %s\n", d.price.c_str()); }
        }
        return 0;
    }
    if (argc > 4 && !std::strcmp(argv[1], "--table")) {
        Campaign c;
        if (!read(c, argv[2], argv[3])) return printf("FAIL  %s\n", error.c_str()), 1;
        while (c.since() < std::atoi(argv[4]) * 24 + 7) c.step();
        printf("%s as seen on %s\n", argv[2], dateOf(c.hour / 24).c_str());
        states::States s = c.cabinets.states;
        s.player = c.cabinets.power[c.player], s.show(c.view());
        for (size_t p = 0; p < c.cabinets.nation.size(); ++p) if (c.cabinets.nation[p] && int(p) != s.player) for (auto& d : s.deals(s.player, int(p))) {
            if (argc > 5 && s.titleOf(d).find(argv[5]) == std::string::npos) continue;
            printf("%-16s %-52s", s.the(int(p)).c_str(), s.titleOf(d).c_str());
            if (d.kind != states::Deal::Vouch && d.kind < states::Deal::Leave) { const auto a = s.weigh(d, true); printf(" %5d ", a.sum); for (auto& t : a.terms) printf(" %d %s;", t.weight, t.text.c_str()); }
            printf("\n");
        }
        return 0;
    }
    if (argc > 4 && !std::strcmp(argv[1], "--log")) {
        Campaign c;
        if (!read(c, argv[2], argv[3])) return printf("FAIL  %s\n", error.c_str()), 1;
        if (argc > 5) c.seed = std::strtoull(argv[5], nullptr, 10), c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
        while (c.since() < std::atoi(argv[4]) * 24) {
            c.step();
            if (c.hour % 24 == 7) for (auto& a : c.acts) if (a.day == c.hour / 24 && (a.what >= states::What::Word || a.what == states::What::War || a.what == states::What::Vouch || a.what == states::What::Demand || a.what == states::What::Settle || a.what == states::What::Truce)) printf("%s  %s\n", dateOf(a.day).c_str(), a.text.c_str());
        }
        return 0;
    }
    const uint64_t seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
    const int steps = argc > 2 ? std::atoi(argv[2]) : 160;
    std::vector<std::string> whose{"France:1936-01-01", "Germany:1936-01-01", "United Kingdom:1939-09-01", "Italy:1939-09-01"};
    if (argc > 3) whose.assign(argv + 3, argv + argc);
    std::vector<Campaign> starts(whose.size());
    for (size_t k = 0; k < whose.size(); ++k) if (!read(starts[k], whose[k].substr(0, whose[k].find(':')), whose[k].substr(whose[k].find(':') + 1))) return printf("FAIL  %s: %s\n", whose[k].c_str(), error.c_str()), 1;
    std::vector<Walk> walks(starts.size());
    std::vector<std::thread> crew;
    for (size_t k = 0; k < walks.size(); ++k) crew.emplace_back([&, k] { walks[k].go(starts[k], seed + k, steps); });
    int bad = 0;
    for (size_t k = 0; k < walks.size(); ++k) crew[k].join(), printf("%s", walks[k].out.c_str()), bad += walks[k].bad;
    printf(bad ? "%d failed\n" : "all good\n", bad);
    return bad != 0;
}
