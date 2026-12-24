// Laboratories and doctrine in a real war (lab.cpp): whoever is played has something to begin on the first morning, what he decides is saved with the war, and the war goes on from the file like the
// one it was made of. Three countries, some weeks each: under a minute. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()), fflush(stdout), failures += !ok; }
}  // namespace

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    struct Try { const char *start, *country; int days; };
    for (const Try& t : {Try{"1936-01-01", "Germany", 70}, {"1939-09-01", "United Kingdom", 12}, {"1939-09-01", "Soviet Union", 12}, {"1936-01-01", "France", 40}}) {
        Campaign c;
        std::vector<std::string> notes;
        auto g = std::make_shared<Ground>(*ground);
        if (!ground || !readStart(findFiles(argv[0]), world, g, c, error, notes, t.start, t.country)) return printf("FAIL  %s\n", error.c_str()), 1;
        c.setWaits(true);
        const std::string who = std::string(t.country) + ", " + t.start + ": ";
        const Campaign first = c;
        check(bool(c.lab) && c.science[c.player] && c.lab.led == c.science[c.player] - 1, who + "it has laboratories, and he leads them");
        const auto p = c.lab.proposals();
        check(p.size() >= 2 && c.lab.busy(c.lab.led) == 0, who + "two proposals or three, and every team free");
        c.develop([&](research::Research& r) {
            for (auto& q : p) if (!r.start(q.programme)) r.team(q.programme, 1);
            if (!p.empty()) r.pace(p[0].programme, research::Pace::Hurried);
            r.take(r.data->way(r.learning(r.led, research::Defence).way == r.data->way("line") ? "depth" : "line")), r.drill(research::Defence, 2);
        });
        check(c.lab.busy(c.lab.led) == int(p.size()), who + "they are at work");
        while (c.hour < c.start + t.days * 24 + 14) c.step();
        check(c.lab.learnt(c.lab.led, research::Defence) > 0, who + "the army learns");
        check(c.crafts(c.player, research::Stand) != 1000 && c.crafts(c.player, research::Spare) != 1000, who + "and the rules of battle feel it: its defence is " + std::to_string(c.crafts(c.player, research::Stand)) + ", what it saves of its men there " + std::to_string(c.crafts(c.player, research::Spare)) + " of a thousand of history's");
        for (int n = 1; n < kNations; ++n) if (n != c.player && c.science[size_t(n)]) for (int m = research::Together; m < research::kMeasures; ++m) if (c.crafts(uint8_t(n), research::Measure(m)) != 1000 && c.lab.data->countries[size_t(c.science[size_t(n)] - 1)].war > c.hour / 24) check(false, who + "and nobody else fights otherwise than in history: " + c.nations[size_t(n)].name + ", " + research::kMeasureId[m]);
        Campaign read = first;
        const auto bytes = c.save();
        check(read.load(bytes) && read.save() == bytes, who + "the file holds it all");
        int apart = 0;
        for (int h = 0; h < 60 && !apart; ++h) if (c.step(), read.step(), c.hash() != read.hash()) apart = h + 1;
        check(!apart, who + "the war goes on from the file as it was" + (apart ? ", apart after " + std::to_string(apart) + " hours" : ""));
        // A war saved before there were laboratories.
        Campaign bare = first;
        bare.lab = {}, bare.science = {};
        while (bare.hour < bare.start + t.days * 24 + 14) bare.step();
        const auto before = bare.save();
        Campaign now = first;
        const bool opens = before.size() < bytes.size() && now.load(before);
        int there = 0, late = 0;
        const int me = now.lab.led, day = now.hour / 24;
        if (opens) for (auto& r : now.lab.data->rows) if (r.country == me) there += r.ready <= day, late += (r.ready <= day) != (now.lab.has(me, r.programme) != nullptr) || (r.begun <= day && r.ready > day) != (now.lab.run(me, r.programme) != nullptr);
        check(opens && now.lab.today() == day && there > 0 && !late && now.lab.busy(me) == 0 && !now.lab.touched(), who + "an older file opens, and its laboratories are where history had them on " + dateOf(day) + ": " + std::to_string(there) + " programmes finished, " + std::to_string(now.lab.runs(me).size()) + " going on");
        for (int h = 0; h < 30; ++h) now.step();
        check(now.lab.today() == now.hour / 24 || now.hour % 24 < 3, who + "and it goes on");
        Campaign none = first;
        auto cut = bytes;
        cut[cut.size() / 2] ^= 1;
        check(!none.load(cut) && none.hash() == first.hash(), who + "a damaged file changes nothing");
    }
    printf("%d failed\n", failures);
    return failures != 0;
}
