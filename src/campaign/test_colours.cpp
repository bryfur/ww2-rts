// Spain on 10 September 1939, on the real map: its government asks what becomes of its army, and the answer is seen in the divisions. Needs the map: WW2_DATA. Seconds.
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;

int main(int, char** argv) {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign first;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, first, error, notes, "1939-09-01", "Spain")) return fprintf(stderr, "%s\n", error.c_str()), 1;
    first.seed = 7, first.cabinets.states.begin(first.cabinets.data, first.start / 24, first.seed);
    int failures = 0;
    Campaign::playerDecides = true;
    auto men = [](const Campaign& c) { int64_t have = 0, full = 0; for (auto& u : c.units) if (u.nation == c.player && !u.gone_() && c.types[size_t(u.type)].men >= 9000) have += u.men, full += c.types[size_t(u.type)].men; return double(have) * 100 / double(std::max<int64_t>(1, full)); };
    for (int answer = 0; answer < 3; ++answer) {
        Campaign c = first;
        std::string id;
        for (int h = 0; h < 24 * 20 && id.empty(); ++h) {
            c.step();
            if (c.hour % 24 == 7) for (auto& m : memos(c)) if (m.id.starts_with("act:esdemob")) id = m.id;
        }
        const double before = men(c);
        const bool signed_ = !id.empty() && sign(c, id, answer);
        for (int h = 0; h < 24 * 20; ++h) c.step();
        const double after = men(c), want[] = {50, 70, 95};
        const bool ok = signed_ && std::abs(after - want[answer]) < 6;
        failures += !ok;
        printf("%s  %s, answer %d: per cent of their men with the divisions, before %.0f, three weeks later %.0f; full divisions in a month %.1f\n", ok ? "ok  " : "FAIL", id.c_str(), answer + 1, before, after, c.view().side[c.cabinets.power[c.player]].day30 / 10.0);
    }
    return failures != 0;
}
