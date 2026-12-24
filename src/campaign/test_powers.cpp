// More than 64 countries: the sets of them, how they are saved, and governments behind those of data/states. Seconds.
//   out/test_powers [FILE.war]        FILE: a war saved by a program that had 64 countries; it must open, and save to the same bytes
#include "campaign.hpp"
#include "map/world.hpp"
#include "savefile.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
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

    if (argc < 2) return failures;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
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
        check(now == was, "and is saved to the same bytes; the first that differs", now == was ? 0 : double(at));
        if (now != was) printf("      %zu bytes were, %zu are\n", was.size(), now.size());
    }
    // One from beyond the chart joins it.
    Campaign w = c;
    w.nations[70].name = "Canada";
    w.nations[70].friends.add(1), w.nations[1].friends.add(70), w.nations[2].foes.add(70), w.nations[70].foes.add(2);
    Campaign v = c;
    check(v.load(w.save()) && v.save() == w.save() && v.enemies(2, 70) && v.nations[70].name == "Canada", "with one from beyond the chart it is saved whole as well", double(w.save().size() - c.save().size()));
    return failures;
}
