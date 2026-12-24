// More than 64 countries: the sets of them, how they are saved, and governments behind those of data/states. Seconds.
//   out/test_powers [FILE.war]        FILE: a war saved by a program that had 64 countries; it must open, and save to the same bytes
#include "campaign.hpp"
#include "chancellery.hpp"
#include "calendar.hpp"
#include "design.hpp"
#include "map/world.hpp"
#include "nation/build.hpp"
#include "savefile.hpp"
#include "war.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <sstream>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const char* what, double got = 0) { printf("%s  %-96s %.0f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
struct Out { std::vector<uint8_t> all; static constexpr bool reading = false; bool ok = true; template <class T> void number(T& v) { auto* p = reinterpret_cast<const uint8_t*>(&v); all.insert(all.end(), p, p + sizeof v); } };
struct In { const std::vector<uint8_t>& all; size_t at = 0; static constexpr bool reading = true; bool ok = true; template <class T> void number(T& v) { if (at + sizeof v > all.size()) { ok = false, v = T{}; return; } std::memcpy(&v, &all[at], sizeof v), at += sizeof v; } };
bool returns(Nations s, size_t bytes) {
    Out o;
    visitSet(o, s);
    In i{o.all};
    Nations t{5};
    visitSet(i, t);
    std::istringstream in(s.text() + " 7");
    Nations u{9};
    int after = 0;
    in >> u >> after;
    return i.ok && i.at == o.all.size() && t == s && u == s && after == 7 && (!bytes || o.all.size() == bytes);
}
}  // namespace

// out/test_powers words: what a government says about its war beyond the chart (Campaign::farTold) does what the answer said, is saved, and a war in which nobody said anything has the bytes it had. Some seconds.
static int words(char** argv) {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign first;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, first, error, notes, "1936-01-01") || !first.farLand) return printf("FAIL  %s\n", error.c_str()), 1;
    uint8_t jp = 0;
    for (size_t i = 1; i < first.nations.size(); ++i) if (first.nations[i].name == "Japan") jp = uint8_t(i);
    first.farAhead(0), first.hour = calendar::dayOf(1937, 7, 9) * 24;
    struct Got { int64_t people = 0; int men = 0, attacks = 0; std::vector<uint8_t> bytes; };
    auto run = [&](const char* what, int much, int days) {
        Campaign c = first;
        for (int w = 0; w < 52; ++w) {
            if (w == 4 && *what) c.farTold(jp, what, much, c.hour / 24 + days);
            if (w == 8) { Campaign b = c; check(b.load(c.save()) && b.save() == c.save() && b.farWords.size() == c.farWords.size(), (std::string("saved and read again: ") + (*what ? what : "nothing said")).c_str()); c = b; }
            c.hour += 7 * 24, c.farWar();
        }
        Got g;
        for (size_t k = 0; k < c.farHolds.size(); ++k) if (c.farHolds[k] == jp && c.farLand->pieces[k].first != jp) g.people += c.farLand->pieces[k].people;
        for (auto& e : c.events) g.attacks += e.nation == jp && e.text.find(" attacks towards ") != e.text.npos;
        g.men = c.farHost(jp)->men, g.bytes = c.save();
        printf("      %-8s %4d: %3d million people taken in a year, %4d thousand men, %d attacks\n", *what ? what : "nothing", much, int(g.people / 1000), g.men / 1000, g.attacks);
        return g;
    };
    const Got none = run("", 0, 0), half = run("strikes", 40, 400), more = run("called", 150, 400), less = run("called", 30, 400), halt = run("halt", 100, 400), brief = run("halt", 100, 60);
    check(half.people < none.people && half.attacks < none.attacks, "with 40 % of its attacks it takes less");
    check(more.men > none.men && less.men < none.men, "more men called, and fewer");
    check(halt.attacks < brief.attacks && halt.people < none.people && brief.people > halt.people, "a halt holds as long as it was said, and no longer");
    Campaign c = first;
    c.farTold(jp, "oil", 60, -1), c.farTold(jp, "oil", -20, -1);
    check(c.farWord(jp).oil == 40, "oil adds up", c.farWord(jp).oil);
    return failures;
}

// out/test_powers afield [START] [WEEKS] [SEED]: a war beyond the chart alone, week by week, without anything on the chart: seconds.
static int alone(int argc, char** argv) {
    const std::string start = argc > 2 ? argv[2] : "1939-09-01", data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    const int weeks = argc > 3 ? std::atoi(argv[3]) : 104;
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, start)) return printf("FAIL  %s\n", error.c_str()), 1;
    for (auto& l : notes) if (l.find("afield") != l.npos || l.find("world") != l.npos) printf("      %s\n", l.c_str());
    if (argc > 4) c.seed = std::strtoull(argv[4], nullptr, 10);
    if (!c.farLand) return printf("FAIL  nothing afield\n"), 1;
    auto id = [&](const char* name) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    const uint8_t jp = id("Japan"), cn = id("China");
    printf("%zu pieces\n", c.farLand->pieces.size());
    if (argc > 5) for (auto& p : c.farLand->pieces) printf("  %-28s %-34s %6d th  %3d %s %s  of %s held by %s, beside %zu  %.1f %.1f\n", p.name.c_str(), p.key.c_str(), p.people, p.rough, p.hub ? "hub" : "   ", p.coast ? "coast" : "     ", c.nations[p.owner].name.c_str(), c.nations[p.first].name.c_str(), p.beside.size(), double(p.lon), double(p.lat));
    c.farAhead(0);
    if (start < "1937") c.start = c.hour = 0, c.hour = calendar::dayOf(1937, 7, 9) * 24;
    size_t told = c.events.size();
    for (int w = 0; w < weeks; ++w) {
        c.hour += 7 * 24, c.farWar();
        for (; told < c.events.size(); ++told) printf("%-20s %s\n", dateOf(c.events[told].hour / 24).c_str(), c.events[told].text.c_str());
        if (w % 13 == 12) {
            printf("  -- %s:", dateOf(c.hour / 24).c_str());
            for (auto& h : c.farHosts) printf(" %s %d th men, lost %d;", c.nations[h.nation].name.c_str(), h.men / 1000, h.lost / 1000);
            printf(" of China's people held by Japan %d million;", int(c.farPeople(cn, jp) / 1000));
            for (auto& p : c.farPushes) printf(" %s->%s %d", c.nations[p.by].name.c_str(), c.farLand->pieces[size_t(p.piece)].name.c_str(), p.done);
            printf("\n");
        }
    }
    return 0;
}

// out/test_powers diary [START] [DAYS] [SEED, or FROM-TO] [WORD, or -] [ACT@DAY,war:A-B@DAY,fallen:A@DAY]: what is laid down to happen beside; only the governments, day by day, and the wars beyond the chart; the chart's armies stand where they stood. What of it is theirs, or has WORD in it. Seconds.
static int diary(int argc, char** argv) {
    const std::string start = argc > 2 ? argv[2] : "1936-01-01", data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", word = argc > 5 && std::strcmp(argv[5], "-") ? argv[5] : "", given = argc > 6 ? argv[6] : "";
    const int days = argc > 3 ? std::atoi(argv[3]) : 1000;
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    if (!ground) return printf("FAIL  %s\n", error.c_str()), 1;
    const std::string seeds = argc > 4 ? argv[4] : "1";
    for (uint64_t seed = std::strtoull(seeds.c_str(), nullptr, 10), last = seeds.find('-') == seeds.npos ? seed : std::strtoull(seeds.c_str() + seeds.find('-') + 1, nullptr, 10); seed <= last; ++seed) {
        Campaign c;
        std::vector<std::string> notes;
        if (!readStart(findFiles(argv[0]), world, ground, c, error, notes, start, "Switzerland")) return printf("FAIL  %s\n", error.c_str()), 1;
        c.seed = seed, c.cabinets.states.begin(c.cabinets.data, c.hour / 24, seed);
        const auto& d = *c.cabinets.data;
        printf("==== seed %llu\n", static_cast<unsigned long long>(seed));
        size_t told = c.events.size();
        for (int i = 0; i < days; ++i) {
            for (size_t at = 0; at < given.size();) {
                const size_t e = std::min(given.find(',', at), given.size()), m = given.find('@', at);
                const std::string what = given.substr(at, m - at);
                at = e + 1;
                if (m == given.npos || std::atoi(given.c_str() + m + 1) != i) continue;
                auto who = [&](const std::string& id) { const int p = d.power(id); return p >= 0 ? c.cabinets.nation[size_t(p)] : uint8_t(0); };
                if (what.starts_with("war:")) { const size_t dash = what.find('-'); const uint8_t a = who(what.substr(4, dash - 4)), b = who(what.substr(dash + 1)); c.nations[a].foes.add(b), c.nations[b].foes.add(a); }
                else if (what.starts_with("fallen:")) c.nations[who(what.substr(7))].fallen = true;
                else if (const int r = d.row(what); r >= 0) c.cabinets.states.begun(r);
                else printf("FAIL  no act %s\n", what.c_str());
                printf("%-18s   given: %s\n", dateOf(c.hour / 24).c_str(), what.c_str());
            }
            c.acts.clear(), c.governed();
            if (word.starts_with("@") && i % 30 == 29) if (const int r = d.row(word.substr(1)); r >= 0) { const auto u = c.cabinets.states.urge(r); printf("%-18s %s: %d = aim %d want %d chance %d fear %d unready %d burden %d leaning %d ground %d time %d; possible %d\n", dateOf(c.hour / 24).c_str(), word.c_str() + 1, u.all(), u.aim, u.want, u.chance, -u.fear, -u.unready, -u.burden, u.leaning, u.ground, u.time, c.cabinets.states.holds(d.acts[size_t(r)].needs)); }
            for (auto& a : c.acts) if (a.by >= 0 && !a.text.empty() && (word.empty() || word[0] == '@' ? d.far(a.by) || (a.about >= 0 && d.far(a.about)) : a.text.find(word) != a.text.npos)) printf("%-18s %s\n", dateOf(c.hour / 24).c_str(), a.text.c_str());
            if (i + 1 == days) for (auto& h : c.farHosts) { printf("  %s: %d men, lost %d; at war with", c.nations[h.nation].name.c_str(), h.men, h.lost); for (int o : c.nations[h.nation].foes) printf(" %s,", c.nations[size_t(o)].name.c_str()); printf("\n"); }
            for (; told < c.events.size(); ++told) if ((word.empty() || word == "all") && c.events[told].nation >= kFar && c.events[told].weight > (word.empty() ? 0 : -1)) printf("%-18s   %s\n", dateOf(c.hour / 24).c_str(), c.events[told].text.c_str());
        }
    }
    return 0;
}

// out/test_powers papers START COUNTRY DAYS: what lies on that country's desk and stands in its diary in the first days, to be read by somebody.
static int papers(int argc, char** argv) {
    if (argc < 5) return printf("papers START COUNTRY DAYS\n"), 2;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, argv[2], argv[3])) return printf("FAIL  %s\n", error.c_str()), 1;
    std::set<std::string> seen;
    size_t told = 0;
    for (int d = 0; d <= std::atoi(argv[4]); ++d) {
        for (auto& m : memos(c)) if (seen.insert(m.id).second) {
            printf("\n==== %s, from %s: %s\n%s\n", dateOf(c.hour / 24).c_str(), m.from.empty() ? "our own" : m.from.c_str(), m.title.c_str(), m.text.c_str());
            for (auto& a : m.answers) { printf("  [ ] %s   (%s)", a.word.c_str(), a.price.c_str()); for (auto& s : a.signs) printf("  <%s %s: %s>", s.country.c_str(), s.text.c_str(), s.hint.c_str()); printf("\n"); }
        }
        for (; told < c.events.size(); ++told) if (const Event& e = c.events[told]; c.hears(c.player, e) && e.cell < 0 && e.weight > 0) printf("%-18s %d %s: %s\n", dateOf(e.hour / 24).c_str(), e.weight, c.nations[e.nation].name.c_str(), e.text.c_str());
        for (int h = 0; h < 24; ++h) c.step();
    }
    return 0;
}

// out/test_powers apart [HOURS]: a war without the powers beyond the chart and one in which they sleep, hour by hour; the first hour in which they are not the same, and what is not.
static int apart(int argc, char** argv) {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    Campaign c[2];
    std::vector<std::string> notes;
    for (int k : {0, 1}) {
        if (!k) setenv("WW2_NO_WORLD", "1", 1); else unsetenv("WW2_NO_WORLD");
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c[k], error, notes)) return printf("FAIL  %s\n", error.c_str()), 1;
        c[k].asleep = k, c[k].seed = 1;
    }
    for (int h = 0; h < (argc > 2 ? std::atoi(argv[2]) : 100); ++h) {
        c[0].step(), c[1].step();
        const auto a = c[0].save(), b = c[1].save();
        const size_t n = std::max(c[0].events.size(), c[1].events.size());
        bool same = c[0].events.size() == c[1].events.size() && c[0].units.size() == c[1].units.size();
        for (size_t i = 0; i < n; ++i) if (const std::string x = i < c[0].events.size() ? c[0].events[i].text : "-", y = i < c[1].events.size() ? c[1].events[i].text : "-"; x != y || (i < c[0].events.size() && i < c[1].events.size() && c[0].events[i].weight != c[1].events[i].weight)) { printf("hour %d event %zu: %s | %s\n", c[0].hour, i, x.c_str(), y.c_str()), same = false; break; }
        for (size_t i = 0; same && i < c[0].units.size(); ++i) if (c[0].units[i].men != c[1].units[i].men || c[0].units[i].cell != c[1].units[i].cell || c[0].units[i].cohesion != c[1].units[i].cohesion) printf("hour %d unit %zu\n", c[0].hour, i), same = false;
        for (size_t i = 0; i < 64; ++i) for (int o = 1; o < 64; ++o) if (c[0].nations[i].foes.has(o) != c[1].nations[i].foes.has(o) || c[0].nations[i].friends.has(o) != c[1].nations[i].friends.has(o)) printf("hour %d %s and %s: foes or friends\n", c[0].hour, c[0].nations[i].name.c_str(), c[0].nations[size_t(o)].name.c_str()), same = false;
        if (c[0].cabinets && c[1].cabinets) for (int p = 0, all = int(c[0].cabinets.data->powers.size()); p < all; ++p) for (int q = 0; q < all; ++q) if (c[0].cabinets.states.alarm(p, q) != c[1].cabinets.states.alarm(p, q)) { printf("hour %d alarm %s %s\n", c[0].hour, c[0].cabinets.data->powers[size_t(p)].id.c_str(), c[0].cabinets.data->powers[size_t(q)].id.c_str()), same = false; break; }
        for (size_t i = 0; i < 64 && i < c[0].known.size() && i < c[1].known.size(); ++i) for (size_t u = 0; u < std::min(c[0].known[i].size(), c[1].known[i].size()); ++u) if (c[0].known[i][u].cell != c[1].known[i][u].cell || c[0].known[i][u].hour != c[1].known[i][u].hour || c[0].known[i][u].men != c[1].known[i][u].men) { printf("hour %d %s knows of %s\n", c[0].hour, c[0].nations[i].name.c_str(), c[0].units[u].name.c_str()), same = false; break; }
        for (size_t i = 0; i < std::min(c[0].timeline.size(), c[1].timeline.size()); ++i) if (c[0].timeline[i].text != c[1].timeline[i].text || c[0].timeline[i].done != c[1].timeline[i].done || c[0].timeline[i].hour != c[1].timeline[i].hour) { printf("hour %d plan %s | %s\n", c[0].hour, c[0].timeline[i].text.c_str(), c[1].timeline[i].text.c_str()), same = false; break; }
        for (size_t i = 0; i < c[0].hqs.size() && i < c[1].hqs.size(); ++i) if (c[0].hqs[i].stance != c[1].hqs[i].stance || c[0].hqs[i].objective != c[1].hqs[i].objective || c[0].hqs[i].plan != c[1].hqs[i].plan) { printf("hour %d staff %s\n", c[0].hour, c[0].hqs[i].name.c_str()), same = false; break; }
        if (!same) return printf("FAIL  apart after %d hours\n", h + 1), 1;
    }
    return printf("ok    the same\n"), 0;
}

// out/test_powers opens FILE.war ...: wars of earlier programs, each opened as the game does it, and played on for a day.
static int opens(int argc, char** argv) {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    if (!ground) return printf("FAIL  %s\n", error.c_str()), 1;
    for (int i = 2; i < argc; ++i) {
        savefile::File f;
        std::string why;
        std::unique_ptr<battlefield::War> w;
        if (savefile::read(argv[i], f, why)) w = battlefield::open(world, findFiles(argv[0]), *ground, f, nullptr, why);
        if (!w && f.find("theatre")) {                          // from before the map had the south, as layer/theatre.cpp does it
            const std::string first = why;
            if (auto north = readGround(world, why, false, true)) w = battlefield::open(world, findFiles(argv[0]), *north, f, nullptr, why);
            if (!w) why = first + "; without the south: " + why;
        }
        if (!w) { check(false, (std::string(argv[i]) + ": " + why).c_str()); continue; }
        Campaign& c = *w->campaign;
        const int from = c.hour, player = c.player;
        while (c.hour < from + 24) c.step();
        Campaign again = c;
        check(again.load(c.save()) && again.save() == c.save(), (std::string(argv[i]) + ", " + c.nations[size_t(player)].name + ", " + dateOf(from / 24) + ": opens, goes on for a day and is saved whole").c_str(), double(c.types.size()));
    }
    return failures;
}

int main(int argc, char** argv) {
    if (argc > 2 && !std::strcmp(argv[1], "opens")) return opens(argc, argv);
    if (argc > 1 && !std::strcmp(argv[1], "apart")) return apart(argc, argv);
    if (argc > 1 && !std::strcmp(argv[1], "papers")) return papers(argc, argv);
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc > 1 && !std::strcmp(argv[1], "afield")) return alone(argc, argv);
    if (argc > 1 && !std::strcmp(argv[1], "words")) return words(argv);
    if (argc > 1 && !std::strcmp(argv[1], "diary")) return diary(argc, argv);
    Nations a{3, 70, 191}, b{70, 5};
    std::vector<int> order;
    for (int n : a | b) order.push_back(n);
    check(order == std::vector<int>{3, 5, 70, 191}, "a set is gone through in order of number", double(order.size()));
    check((a & b) == Nations{70} && !(a & Nations{4}) && (a & ~b) == Nations{3, 191} && (~a).count() == kNations - 3 && !Nations{-1} && !a.has(-1) && !a.has(400), "and, or, not, nobody", (~a).count());
    a.drop(70), a.add(64);
    check(a == Nations{3, 64, 191} && a.next(65) == 191 && b.next(71) == kNations, "one more, one less, the next one", a.next(65));
    check(Nations{1, 40}.folded() == (1ull << 1 | 1ull << 40) && Nations{70}.folded() != Nations{6}.folded(), "as long as nobody stands beyond 63 it is the number it was");
    check(returns(Nations{1, 62}, 8) && returns(Nations{}, 8) && returns(Nations{63}, 8) && returns(Nations{0}, 8), "eight bytes in a saved war, as before");
    check(returns(Nations{0, 63}, 0) && returns(Nations{1, 64}, 0) && returns(Nations{0, 63, 100, 191}, 0) && returns(~Nations{}, 0), "and more where there is more");

    // Governments behind the others: their questions stand where nothing of before moves.
    std::string error;
    auto d = std::make_shared<states::Data>();
    if (!states::read("data/states", "1939-09-01", *d, error)) return printf("FAIL  %s\n", error.c_str()), 1;
    states::States s;
    s.begin(d, calendar::dayOf(1939, 9, 1), 7);
    s.anger(0, 1, 77);
    const auto small = s.save();
    check(small[7] == 'C', "with 32 powers at most a war is saved as before", small[7]);
    auto more = std::make_shared<states::Data>(*d);
    const int had = int(d->powers.size()), on = d->on(had - 1);
    while (more->powers.size() < 90) { states::Power p; p.id = "X" + std::to_string(more->powers.size()), p.name = "Land " + p.id, p.will = 40; more->add(p); }
    states::Question q;
    q.id = "far", q.title = "Something far away", q.claimant = 80, q.target = 81, q.stake[81] = 30;
    check(more->add(q) && more->question("far") == states::Data::kLater && more->on(had - 1) == on && more->on(80) == states::Data::kOn + 80 && more->questions[size_t(more->on(80))].target == 80 && more->question("") == -1, "a new power and a new question move nobody else's", more->question("far"));
    states::States t;
    check(t.load(small, more) && t.alarm(0, 1) == s.alarm(0, 1) && t.save()[7] == 'E', "a war of before opens where there are more powers now", t.alarm(0, 1));
    t.anger(80, 81, 55), t.attacked(80, 81);
    states::States u;
    check(u.load(t.save(), more) && u.save() == t.save() && u.alarm(80, 81) == t.alarm(80, 81) && u.crisis(more->question("on:X81")).claimant == 80, "and comes back whole", u.alarm(80, 81));
    auto fewer = std::make_shared<states::Data>(*d);
    check(!u.load(t.save(), fewer), "but not in a program that does not know them");

    // The world's own governments, out of data/world/states: behind Europe's, which stay where they were.
    for (const char* start : {"1936-01-01", "1939-09-01"}) {
        states::Data plain, whole;
        whole.world = true;
        if (!states::read("data/states", start, plain, error) || !states::read("data/states", start, whole, error)) return printf("FAIL  %s\n", error.c_str()), 1;
        bool same = whole.acts.size() >= plain.acts.size() && whole.first == plain.first;
        for (size_t i = 0; same && i < plain.powers.size(); ++i) same = whole.powers[i].id == plain.powers[i].id && !whole.far(int(i));
        for (size_t i = 0; same && i < plain.acts.size(); ++i) same = whole.acts[i].id == plain.acts[i].id && whole.acts[i].dice == plain.acts[i].dice;
        for (size_t i = 0; same && i < plain.questions.size(); ++i) same = whole.questions[i].id == plain.questions[i].id && whole.on(int(i % plain.powers.size())) == plain.on(int(i % plain.powers.size()));
        check(same && whole.beyond > whole.first + 40, "Europe's governments, acts and questions stand where they stood; so many beyond", double(whole.beyond - whole.first));
    }

    if (argc < 2) return failures;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    setenv("WW2_NO_WORLD", "1", 1);                             // first as if there were no others
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes)) return printf("FAIL  %s\n", error.c_str()), 1;
    savefile::File f;
    std::string why;
    const bool there = savefile::read(argv[1], f, why) && f.find("theatre");
    check(there && c.load(f.find("theatre")->bytes), "a war saved with 64 countries opens");
    if (there) {
        const auto &was = f.find("theatre")->bytes, now = c.save();
        size_t at = 0;
        while (at < std::min(was.size(), now.size()) && was[at] == now[at]) ++at;
        // The same bytes only if the program that wrote it had the same tables: rows that have come since, letters above all, are in the file by name. That is said and not judged.
        Campaign again = c;
        check(again.load(now) && again.save() == now, "and what is written of it opens again, to the same bytes", double(now.size()));
        printf("      %s\n", now == was ? "it has the bytes it had: the same tables" : ("other tables: " + std::to_string(was.size()) + " bytes were, " + std::to_string(now.size()) + " are, the first that differs " + std::to_string(at)).c_str());
    }
    // One from beyond the chart joins it.
    Campaign w = c;
    w.nations[70].name = "Canada";
    w.nations[70].friends.add(1), w.nations[1].friends.add(70), w.nations[2].foes.add(70), w.nations[70].foes.add(2);
    Campaign v = c;
    check(v.load(w.save()) && v.save() == w.save() && v.enemies(2, 70) && v.nations[70].name == "Canada", "with one from beyond the chart it is saved whole as well", double(w.save().size() - c.save().size()));
    // What the powers beyond the chart are in a war that begins on 1 September 1939.
    unsetenv("WW2_NO_WORLD");
    {
        Campaign n;
        auto fresh = readGround(world, error);
        if (!fresh || !readStart(findFiles(argv[0]), world, fresh, n, error, notes, "1939-09-01", "United Kingdom")) return printf("FAIL  %s\n", error.c_str()), 1;
        for (auto& l : notes) if (l.find("world") != l.npos || l.find("govern") != l.npos) printf("      %s\n", l.c_str());
        auto id = [&](const char* name) { for (size_t i = 1; i < n.nations.size(); ++i) if (n.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
        const uint8_t gb = id("United Kingdom"), de = id("Germany"), us = id("United States"), jp = id("Japan"), cn = id("China"), kw = id("Kwangsi"), au = id("Australia"), br = id("Brazil"), ca = id("Canada");
        check(gb && de && us >= kFar && jp && cn && kw && au && br && ca, "they have names and numbers", us);
        check(n.enemies(jp, cn) && n.enemies(jp, kw) && n.friends(cn, kw) && !n.war(us), "Japan is at war with China and its allies, America is not");
        check(n.leader(au) == gb && !n.leader(us) && n.voyage(us, gb) > 10 && n.voyage(us, gb) < 30, "a dominion looks to Britain; a freighter needs from Washington to London, days", n.voyage(us, gb));
        auto sum = [&](uint8_t from, uint8_t to, Help::Price p) { int v = 0; for (auto& c_ : n.wouldGive(from, to, Help::Guns, p)) v += c_.weight; return v; };
        const int before = sum(us, gb, Help::Sold);
        check(n.armsLaw(us, gb) == Campaign::Trade::Free && before >= 0, "in peace America sells Britain guns: tenths of points", before);
        n.nations[gb].foes.add(de), n.nations[de].foes.add(gb), n.nations[au].foes.add(de), n.nations[de].foes.add(au);
        check(n.armsLaw(us, gb) == Campaign::Trade::Never && sum(us, gb, Help::Sold) < 0, "to a nation at war its law forbids it", sum(us, gb, Help::Sold));
        n.cabinets.states.begun(n.cabinets.data->row("cashcarry"));
        check(n.armsLaw(us, gb) == Campaign::Trade::Cash && sum(us, gb, Help::Sold) >= 0 && sum(us, gb, Help::Given) < 0, "until cash and carry: sold, not given", sum(us, gb, Help::Sold));
        n.cabinets.states.begun(n.cabinets.data->row("lendlease"));
        check(n.armsLaw(us, gb) == Campaign::Trade::Credit && sum(us, gb, Help::Given) >= 0 && sum(us, de, Help::Sold) < 0, "and with Lend-Lease given, to Britain and not to Germany", sum(us, gb, Help::Given));
        if (there) {                                            // the old war once more: the world lives in it from that day on
            Campaign o = n;
            check(o.load(f.find("theatre")->bytes) && o.enemies(jp, cn) && o.enemies(de, gb) && !o.enemies(de, au), "the same old war opens where they are awake, and they are in it");
            Campaign q = n;
            for (int h = 0; h < 48; ++h) o.step();
            check(q.load(o.save()) && q.save() == o.save(), "two days later it is saved whole", double(o.save().size()));
        }
        // Tables grow: a war of today opens where there is one power, one question and one act more, and goes on; one of there is refused here, with a sentence.
        {
            Campaign was = n, wide = n;
            was.load(n.save());
            for (int h = 0; h < 30; ++h) was.step();
            auto more = std::make_shared<states::Data>(*n.cabinets.data);
            const uint8_t new_ = uint8_t(kFar + n.afar->size());
            states::Power p;
            p.id = "NEW", p.name = "Newland", p.will = 60;
            const int seat = more->add(p);
            states::Question q;
            q.id = "newquarrel", q.title = "The Newland quarrel", q.claimant = seat, q.target = more->power("AU"), q.stake[size_t(q.target)] = 30;
            more->add(q);
            const int quarrel = more->question("newquarrel");
            states::Row a = more->acts[size_t(more->row("cashcarry"))];
            a.id = "newlandstays", a.power = seat, a.dice = int(more->acts.size()) + 5000;
            more->acts.push_back(a);
            check(!wide.nations[new_].foes && wide.nations[new_].name.empty() && quarrel >= 0, "the next number is free", new_);
            wide.nations[new_].name = p.name, wide.cabinets.nation.resize(more->powers.size(), 0), wide.cabinets.nation[size_t(seat)] = new_, wide.cabinets.power[new_] = int8_t(seat);
            wide.cabinets.data = wide.cabinets.plain = more, wide.cabinets.gives.resize(more->questions.size()), wide.cabinets.states.begin(more, wide.hour / 24, wide.seed);
            const auto bytes = was.save();
            const bool opens = wide.load(bytes);
            check(opens && wide.cabinets.data->power("NEW") == seat, "a war saved today opens where there is a power, a question and an act more", seat);
            check(opens && more->question("newquarrel") == quarrel && wide.cabinets.states.crisis(quarrel).stage == states::States::Quiet, "and nobody has raised the new question yet", quarrel);
            if (opens) {
                auto apart = [&] {
                    int v = was.owner != wide.owner;
                    for (int x = 0; x < seat; ++x) for (int y = 0; y < seat; ++y) v += was.cabinets.states.alarm(x, y) != wide.cabinets.states.alarm(x, y);
                    for (size_t i = 0; i < n.cabinets.data->questions.size(); ++i) v += was.cabinets.states.crisis(int(i)).stage != wide.cabinets.states.crisis(int(i)).stage;
                    for (size_t i = 1; i < was.nations.size(); ++i) v += was.nations[i].foes != wide.nations[i].foes;
                    return v;
                };
                check(!apart(), "and everything in it is as it was", apart());
                for (int h = 0; h < 48; ++h) was.step(), wide.step();
                check(wide.cabinets.states.view().day == was.cabinets.states.view().day, "and it goes on, the new government with it", wide.hour);
                const auto later = wide.save();
                Campaign third = wide;
                check(third.load(later) && third.save() == later, "what that program writes it opens again");
                const uint64_t h = was.hash();
                check(!was.load(later) && was.unfit.find("later edition") != was.unfit.npos && was.hash() == h, "and today's says that it cannot, and why, and stays as it was");
                printf("      \"It cannot be loaded: %s\"\n", was.unfit.c_str());
            }
        }
        // Tables of divisions grow as well. A war of a program whose tables were 18 kinds shorter, in which the player has drawn up a division himself and leads one of it: it opens, every division
        // is still what it was, his own too, whose number stands behind the tables' and has gone up; and it goes the way it would have gone.
        {
            constexpr size_t kLess = 18;
            Campaign was = n;
            check(was.load(n.save()), "the war itself opens");
            const size_t all = was.types.size();
            const bool free = std::none_of(was.units.begin(), was.units.end(), [&](auto& u) { return size_t(u.type) + kLess >= all; });
            check(free, "nobody on the chart is of the last kinds");
            was.types.resize(all - kLess);
            for (Country* k : {&was.home}) if (*k) k->kinds.resize(all - kLess);
            for (auto& k : was.lands) k.kinds.resize(all - kLess);
            design::Yard y;
            std::string no;
            int own = -1;
            if (const Country* k = was.books(was.player); k && design::open(findFiles(argv[0]).oob, was, was.player, y, no))
                for (auto& w_ : nation::wants(k->economy)) for (auto& o : w_.of) if (o.kind == nation::Work::Raise && own < 0) if (const int t = design::typeOf(was, *k, o.what, was.hour / 24); t >= 0) own = was.draw(design::draw(y, was, t, design::count(y, was, t), "Division of my own"));
            check(own == 0 && was.types.size() == all - kLess + 1 && was.types.back().own == 0, "he has drawn up one of his own", double(was.types.size()));
            int32_t mine = -1;
            for (size_t i = 0; i < was.units.size() && mine < 0; ++i) if (was.units[i].nation == was.player && was.types[size_t(was.units[i].type)].kind == Type::Infantry) mine = int32_t(i), was.units[i].type = int16_t(was.types.size() - 1);
            Campaign now = n;
            const bool opens = mine >= 0 && now.load(was.save());
            check(opens && now.types.size() == all + 1, "with 18 kinds more in the tables it opens", double(now.types.size()));
            int apart = 0;
            for (size_t i = 0; opens && i < was.units.size(); ++i) apart += was.types[size_t(was.units[i].type)].id != now.types[size_t(now.units[i].type)].id;
            check(opens && !apart && now.types[size_t(now.units[size_t(mine)].type)].name == "Division of my own", "and every division is what it was, his own too", apart);
            for (int h = 0; opens && h < 24; ++h) was.step(), now.step();
            for (size_t i = 0; opens && i < was.units.size(); ++i) apart += was.units[i].men != now.units[i].men || was.units[i].cell != now.units[i].cell || was.units[i].cohesion != now.units[i].cohesion;
            check(opens && !apart && was.owner == now.owner, "and a day later all stand where they would have stood", apart);
            Campaign old = n;
            old.load(n.save()), old.types.resize(all - kLess);
            check(!old.load(now.save()), "a program with the shorter tables does not take it back");
        }
        // The war in China goes on by itself; land that has changed hands is saved by name. And a war of ours with Japan: Hong Kong is within its reach, the dominions follow.
        {
            Campaign w = n;
            check(w.load(n.save()) && w.farTaken().empty(), "on the first day the globe has it as it was");
            w.farAhead(40);
            const size_t taken = w.farTaken().size();
            Campaign v = w;
            check(taken && v.load(w.save()) && v.save() == w.save() && v.farTaken() == w.farTaken(), "forty weeks later land has changed hands, and is saved: areas", double(taken));
            const auto l = w.farWithin(jp, gb);
            check(std::any_of(l.begin(), l.end(), [&](int k) { return w.farLand->pieces[size_t(k)].key == "HKG" || w.farLand->pieces[size_t(k)].key == "BUR"; }), "Burma or Hong Kong is within Japan's reach; lands of Britain's that are", double(l.size()));
            check(w.declare(gb, jp) == Answer::Yes, "Britain declares war on Japan");
            for (int h = 0; h < 72; ++h) w.step();
            check(w.enemies(gb, jp) && w.enemies(au, jp) && w.enemies(gb, de) && w.farHost(gb), "and three days later it is at war with it, Australia beside it");
            Campaign u = w;
            check(u.load(w.save()) && u.save() == w.save(), "and saved whole");
            for (int h = 0; h < 60; ++h) u.step(), w.step();
            check(u.save() == w.save(), "and out of the file it goes the way it would have gone");
        }
        n.peace(gb, de);
        check(!n.enemies(au, de), "when Britain has peace, Australia has");
    }
    return failures;
}
