// Dealings between governments (src/states/dealings.cpp, diplomacy.cpp) in any order: offers, answers, warnings, broken words, wars, peace, a country that falls, saving and loading, and days that
// pass. After every step: no treaty with a country that is gone or at war with the other; nobody allied by treaty with both sides of a war; nobody on one side with an enemy; every offer
// answered or lapsed; the list, the map and the page say the same of every pair; and what was called certain came so. Needs the map: WW2_DATA.
//   test_dealings [SEED [STEPS [COUNTRY:START...]]]
//   test_dealings --log COUNTRY START DAYS [SEED]        nobody at the table: what governments propose to one another, and what comes of it
//   test_dealings --story COUNTRY START DAYS RUNS THREADS     the same worlds led in four ways: silent, warning whoever threatens, staying out of everything, seeking allies; what became of each
//   test_dealings --pages COUNTRY START DAYS             every page as he would read it, with what he can do
//   test_dealings --table COUNTRY START DAYS [KIND [word]]      word: and what an alliance would be thought of once he had given his. How everybody would answer that country so many days after the start
#include "calendar.hpp"
#include "campaign.hpp"
#include "chancellery.hpp"
#include "diplomacy.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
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
// One rule after the other, in the war of 1939 as the United Kingdom.
int rules(const Campaign& begun) {
    int bad = 0;
    auto check = [&](bool ok, const char* what, double got) { printf("%s  %-96s %.0f\n", ok ? "ok  " : "FAIL", what, got), bad += !ok; };
    Campaign c = begun;
    auto id = [&](const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    auto power = [&](uint8_t n) { return int(c.cabinets.power[n]); };
    auto days = [&](int n) { for (int h = 0; h < n * 24; ++h) c.step(); };
    auto deed = [&](uint8_t n, states::Deal::Kind kind) { for (auto& d : deeds(c, n)) if (d.id.starts_with("deal:" + std::to_string(int(kind)) + ":")) return d; return Deed{}; };
    const uint8_t me = c.player, fr = id("France"), de = id("Germany"), fi = id("Finland"), se = id("Sweden"), su = id("Soviet Union"), gr = id("Greece");
    auto& s = c.cabinets.states;
    while (c.since() < 5 * 24 + 7) c.step();
    // A word is given at once, and everybody knows it.
    std::string why;
    check(undertake(c, fi, deed(fi, states::Deal::Vouch).id, &why) && s.pledged(power(me), power(fi), -1) + s.pledged(power(me), power(fi), power(de)) >= 12 && ties(c, me)[fi].bond == Bond::Guaranteed && ties(c, fi)[me].bond == Bond::Guaranteed, "a word given: the list says guaranteed from both ends", s.pledged(power(me), power(fi), power(de)));
    // Taken back: whoever was promised something trusts us less, and nobody relies on us.
    const int before = s.alarm(power(gr), power(me));
    check(undertake(c, fi, deed(fi, states::Deal::Renounce).id, &why) && s.alarm(power(gr), power(me)) == before + 50 && ties(c, me)[fi].bond != Bond::Guaranteed && s.trusts(power(gr), power(me)) <= -150, "taken back: the alarm of Greece, which has our word too, rises by", s.alarm(power(gr), power(me)) - before);
    // The same question twice gains nothing.
    const Deed pact = deed(se, states::Deal::Pact);
    check(!pact.id.empty() && pact.closed.empty() && undertake(c, se, pact.id, &why), "Sweden is asked for a pact", 1);
    check(!undertake(c, se, pact.id, &why) && !why.empty(), "asked again the same day: refused, and he hears why", 0);
    days(4);
    int said = 0;
    for (auto& t : s.talks()) if (t.deal.by == power(me) && t.deal.to == power(se)) said = t.said;
    check(said == 1 || said == 2, "answered within four days: 1 yes, 2 no", said);
    if (said == 2) check(!undertake(c, se, pact.id, &why), "after a no it is not asked again while nothing changes", 0);
    // Peace between two of three, while the third fights on: nobody stands on both sides, and nobody's troops stay where they may not be.
    {
        Campaign b = c;
        b.cabinets.states.show(b.view()), b.cabinets.states.sign({states::Deal::Peace, int8_t(power(fr)), int8_t(power(de))});
        for (int h = 0; h < 48; ++h) b.step();
        c = b;                                                  // the war goes on from here
        const auto bytes = b.save();
        Campaign d = begun;
        const bool there = d.load(bytes) && d.save() == bytes;
        size_t heard_ = b.events.size();
        for (int h = 0; h < 45 * 24; ++h) b.step();
        if (std::getenv("WW2_TRACE")) for (; heard_ < b.events.size(); ++heard_) if (const auto& e = b.events[heard_]; e.nation == fr || e.other == fr) if (e.what == Event::War || e.what == Event::Note) printf("      %s %s\n", dateOf(e.hour / 24).c_str(), e.text.c_str());
        if (std::getenv("WW2_TRACE")) printf("      war %d, friends %d %d\n", b.enemies(fr, de), b.friends(fr, me), b.friends(me, fr));
        int left = 0;
        for (auto& u : b.units) if (!u.gone_() && u.inField()) for (auto [who, land] : {std::pair{me, fr}, std::pair{fr, de}, std::pair{de, fr}}) if (u.nation == who && b.law[size_t(u.cell)] == land) if (++left < 6) printf("      %s at %s, target %s, mission %d, state %d, detached %d, post %d\n", u.name.c_str(), b.place(u.cell).c_str(), u.target >= 0 ? b.place(u.target).c_str() : "-", int(u.mission), int(u.state), int(u.detached - b.hour), u.post);
        check(there && !b.enemies(fr, de) && !b.friends(fr, me) && b.enemies(me, de) && !left, "France makes peace alone: on no side any more, and after 45 days divisions on another's land", left);
    }
    // A warning that is not followed is hollow.
    while (c.since() < 200 * 24 && s.crisis(c.cabinets.data->question("karelia")).stage < states::States::Talks) days(1);
    const Deed warn = deed(su, states::Deal::Warn);
    if (!warn.id.empty() && undertake(c, su, warn.id)) {
        while (c.since() < 260 * 24 && !c.enemies(su, fi) && s.crisis(c.cabinets.data->question("karelia")).stage < states::States::Settled) days(1);
        const bool war = c.enemies(su, fi);
        days(14);
        check(!war || c.enemies(me, su) || s.hollow(power(me)) == 1, "Moscow warned over Finland, and nothing done when it attacks: hollow warnings", s.hollow(power(me)));
    } else check(false, "Moscow can be warned while it presses Finland", 0);
    return bad;
}
void story(const Campaign& begun, int runs, int days, int threads) {
    static const char* const ways[] = {"silent", "warns, in words", "warns, and calls up reservists", "stays out of everything"};
    std::vector<std::string> out(size_t(runs) * 4);
    std::atomic<int> next{0};
    std::vector<std::thread> crew;
    for (int t = 0; t < threads; ++t) crew.emplace_back([&] {
        for (int k; (k = next++) < runs * 4;) {
            const int way = k % 4;
            Campaign c = begun;
            c.seed = uint64_t(5001 + k / 4), c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
            const uint8_t me = c.player;
            const auto& d = *c.cabinets.data;
            std::map<std::string, std::string> told;
            int signed_ = 0, asked = 0;
            for (int day = 0; day < days && !c.nations[me].fallen; ++day) {
                while (c.hour % 24 != 8) c.step();
                if (way && day % 7 == 0) for (size_t n = 1; n < c.nations.size(); ++n) if (n != me && !c.nations[n].name.empty()) for (auto& x : deeds(c, uint8_t(n))) {
                    const int kind = x.id.starts_with("deal:") && !x.paper ? std::atoi(x.id.c_str() + 5) : -1;
                    if (!x.closed.empty()) continue;
                    if (((way == 1 || way == 2) && kind == states::Deal::Warn) || (way == 3 && kind == states::Deal::Leave)) { undertake(c, uint8_t(n), x.id); ++asked; break; }
                }
                if (way == 2) for (auto [q, rung] : c.cabinets.states.steps()) if (rung == 3 && d.questions[size_t(q)].target >= 0 && c.cabinets.states.warned(c.cabinets.power[me], c.cabinets.states.crisis(q).claimant, d.questions[size_t(q)].target)) { c.cabinets.states.step(q, rung), ++signed_; break; }
                if ((way == 1 || way == 2) && !c.war(me)) for (size_t q = 0; q < d.questions.size(); ++q) if (const auto& k = c.cabinets.states.crisis(int(q)); k.stage == states::States::Fighting && d.questions[q].target >= 0 && c.cabinets.states.warned(c.cabinets.power[me], k.claimant, d.questions[q].target)) c.declare(me, c.cabinets.nation[size_t(k.claimant)]);
                for (int h = 0; h < 20; ++h) c.step();
                for (const char* q : {"austria", "sudetenland", "prague", "danzig"}) if (const int i = d.question(q); i >= 0) {
                    static const char* const stage[] = {"", "", "", "", "", "", "war", "given", "taken", "dropped"};
                    if (const auto& k = c.cabinets.states.crisis(i); k.stage >= states::States::Fighting && !told.count(q)) told[q] = std::string(stage[k.stage]) + " " + std::to_string(calendar::dateOf(k.moved).month) + "/" + std::to_string(calendar::dateOf(k.moved).year % 100);
                }
                if (c.war(me) && !told.count("war")) { const auto n = calendar::dateOf(c.hour / 24); told["war"] = std::to_string(n.month) + "/" + std::to_string(n.year % 100); }
            }
            std::string l;
            for (const char* q : {"austria", "sudetenland", "prague", "danzig", "war"}) l += std::string(" | ") + (told.count(q) ? told[q] : "-");
            char b[300];
            std::snprintf(b, sizeof b, "%d | %-36s%s | %s | said %d, called up %d", 5001 + k / 4, ways[way], l.c_str(), c.nations[me].fallen ? "beaten" : "stands", asked, signed_);
            out[size_t(k)] = b;
        }
    });
    for (auto& t : crew) t.join();
    printf("world | led so | Austria | Sudetenland | Prague | Danzig | at war from | at the end | \n");
    for (auto& l : out) puts(l.c_str());
}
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
        for (size_t p = 0; p < c.cabinets.nation.size(); ++p) if (c.cabinets.nation[p] && int(p) != s.player) { if (argc > 6) { const states::States was = s; for (auto& d : s.deals(s.player, int(p))) if (d.kind == states::Deal::Vouch) s.sign(d); auto l = s.deals(s.player, int(p)); for (auto& d : l) if (d.kind == states::Deal::Alliance) printf("%-16s after our word to it, an alliance: %d\n", s.the(int(p)).c_str(), s.weigh(d, true).sum); s = was; } for (auto& d : s.deals(s.player, int(p))) {
            if (argc > 5 && s.titleOf(d).find(argv[5]) == std::string::npos) continue;
            printf("%-16s %-52s", s.the(int(p)).c_str(), s.titleOf(d).c_str());
            if (d.kind != states::Deal::Vouch && d.kind < states::Deal::Leave) { const auto a = s.weigh(d, true); printf(" %5d ", a.sum); for (auto& t : a.terms) printf(" %d %s;", t.weight, t.text.c_str()); }
            printf("\n");
        } }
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
    if (argc > 6 && !std::strcmp(argv[1], "--story")) {
        Campaign c;
        if (!read(c, argv[2], argv[3])) return printf("FAIL  %s\n", error.c_str()), 1;
        return story(c, std::atoi(argv[5]), std::atoi(argv[4]), std::atoi(argv[6])), 0;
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
    for (size_t k = 0; k < starts.size(); ++k) if (whose[k] == "United Kingdom:1939-09-01") bad += rules(starts[k]);
    for (size_t k = 0; k < walks.size(); ++k) crew[k].join(), printf("%s", walks[k].out.c_str()), bad += walks[k].bad;
    printf(bad ? "%d failed\n" : "all good\n", bad);
    return bad != 0;
}
