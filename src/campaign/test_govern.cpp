// Governments in the war on the real map: who declares war and when, a war called off that brings no other, an attack of the player's own, and
// all of it out of a file. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const char* what, double got) { printf("%s  %-84s %.0f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
}

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, start, error, notes)) return printf("FAIL  %s\n", error.c_str()), 1;
    for (auto& n : notes) if (n.find("no governments") != std::string::npos) return printf("FAIL  %s\n", n.c_str()), 1;
    auto id = [&](const char* name) { for (size_t i = 0; i < start.nations.size(); ++i) if (start.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    const uint8_t de = id("Germany"), fr = id("France"), gb = id("United Kingdom"), pl = id("Poland"), su = id("Soviet Union"), no = id("Norway"), be = id("Belgium"), it = id("Italy");
    {   // Before the first shot his diplomats say who would fight. Asking changes nothing.
        const uint64_t before = start.hash();
        const auto would = start.wouldFight(de, pl), sweden = start.wouldFight(de, id("Sweden"));
        check(would.size() == 2 && std::count(would.begin(), would.end(), fr) && std::count(would.begin(), would.end(), gb) && start.hash() == before, "for Poland France and Britain would fight, as the diplomats see it", double(would.size()));
        check(sweden.empty(), "for Sweden nobody", double(sweden.size()));
    }
    Campaign a = start;
    std::vector<uint8_t> middle;
    uint64_t later = 0;
    while (a.since() < 45 * 24) {
        a.step();
        if (a.since() == 3 * 24) check(a.enemies(fr, de) && a.enemies(gb, de) && !a.enemies(it, fr) && !a.enemies(su, pl) && !a.enemies(fr, id("Slovakia")), "by the evening of 3 September France and Britain are at war with Germany, and with nobody else", 1);
        if (a.since() == 20 * 24) middle = a.save();
        if (a.since() == 24 * 24) later = a.hash();
    }
    check(a.enemies(su, pl) || a.nations[pl].fallen, "the Soviet Union has marched, or Poland was gone before", a.pactHour < 0 ? -1 : (a.pactHour - a.midnight()) / 24 + 1);
    check(!a.enemies(su, de) && !a.enemies(su, fr), "and is at war neither with Germany nor with France", 1);
    {   // Opened from a file, with everything the governments have in mind.
        Campaign b = start;
        const bool there = b.load(middle);
        while (there && b.since() < 24 * 24) b.step();
        check(there && b.hash() == later, "opened after twenty days, the same war four days on", there);
    }
    {   // Called off: no war, and nobody declares one over it. Three weeks later he attacks Norway instead.
        Campaign b = start;
        for (auto& d : b.decisions()) if (d.hour <= b.midnight() + 24) b.decide(d.turn, false);
        while (b.since() < 21 * 24) b.step();
        int wars = 0;
        for (auto& n : b.nations) wars += n.foes != 0;
        check(!wars, "the invasion called off: nations at war three weeks later", wars);
        check(b.declare(de, no) == Answer::Yes, "he declares war on Norway", 1);
        while (b.since() < 27 * 24) b.step();
        check(b.enemies(de, no) && b.enemies(de, gb) && !b.enemies(de, be), "and has Britain against him, not Belgium", 1);
    }
    {   // The leaning towards history is one number, and the game runs without it.
        Campaign b = start;
        b.cabinets.states.leaning = 0;
        while (b.since() < 40 * 24) b.step();
        check(b.enemies(fr, de) && (b.enemies(su, pl) || b.nations[pl].fallen) && b.hash() != a.hash(), "with the leaning at 0 the same powers come in: day of the Soviet entry", b.pactHour < 0 ? -1 : (b.pactHour - b.midnight()) / 24 + 1);
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
