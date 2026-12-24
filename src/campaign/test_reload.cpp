// A war read from a file goes the way of the one it was saved from, at whatever hour that was: everything that is worked out and not saved has to come out the same (Campaign::rebuild(), believe(), load()).
// One day of a war, saved and read at each of its 24 hours, and both run on for two days; in peace, in a quiet October with patrols and raids, and with the armies on the move in May. And two weeks of nights
// with raids. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-110s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    auto begin = [&](const char* start, const char* country, uint64_t seed) {
        Campaign c;
        std::vector<std::string> notes;
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, start, country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        c.seed = seed;
        c.setCalm(true), c.setWaits(true);
        return c;
    };
    const int longer = argc > 1 ? atoi(argv[1]) : 48;           // hours both run on
    const std::string part = argc > 2 ? argv[2] : "";           // peace, France, "United Kingdom" or west: only that one; all of them take some minutes
    auto on = [&](const std::string& p) { return part.empty() || part == p; };
    // Wars that went another way, of those saved at the next `hours` hours; only: at this hour of the day alone, -1 at all.
    auto day = [&](Campaign& c, int hours, int only, int further) {
        int bad = 0;
        const Campaign empty = c;                               // read into another state of the same war: nothing of that may stay
        for (int h = 0; h < hours; ++h, c.step()) {
            if (only >= 0 && c.hour % 24 != only) continue;
            Campaign on = c, read = empty;
            if (!read.load(c.save())) { ++bad, printf("      %s %02d:00: not read\n", dateOf(c.hour / 24).c_str(), c.hour % 24); continue; }
            if (read.save() != c.save()) { ++bad, printf("      %s %02d:00: another war at once\n", dateOf(c.hour / 24).c_str(), c.hour % 24); continue; }
            for (int k = 0; k < further; ++k) if (on.step(), read.step(); on.hash() != read.hash()) { ++bad, printf("      saved on %s at %02d:00, another war after %d hours\n", dateOf(c.hour / 24).c_str(), c.hour % 24, k + 1); break; }
        }
        return bad;
    };
    if (on("peace")) {
        Campaign c = begin("1936-01-01", "Germany", 1);
        for (int h = 0; h < 80 * 24; ++h) c.step();
        const int bad = day(c, 24, -1, longer);
        check(!bad, "in peace, Germany in March 1936: hours of the day at which a file is another war", bad);
    }
    for (const char* who : {"France", "United Kingdom"}) if (on(who)) {
        Campaign c = begin("1939-09-01", who, 101);
        for (int h = 0; h < 32 * 24; ++h) c.step();
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level == 2) c.tell(int(h), Duty::Patrol);
        const int nights = day(c, 21 * 24, 5, 3);
        check(!nights, std::string(who) + ", three weeks of October 1939, saved before five each morning, after the raids of the night: files", nights);
        const int bad = day(c, 24, -1, longer);
        check(!bad, std::string(who) + ", a quiet front in October 1939: hours of the day", bad);
    }
    if (on("west")) {
        Campaign c = begin("1939-09-01", "France", 201);
        if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
        int came = -1;
        for (int h = 0; h < 330 * 24 && (came < 0 || c.hour < came + 6 * 24); ++h) { c.step(); if (came < 0) for (auto& r : c.resolves) if (r.begun >= 0 && r.foe == c.player) came = c.hour; }
        printf("      the attack in the west began on %s\n", came < 0 ? "no day of these" : dateOf(came / 24).c_str());
        const int bad = day(c, 24, -1, longer);
        check(came > 0 && !bad, "in the west on the sixth day of the attack: hours of the day", bad);
    }
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
