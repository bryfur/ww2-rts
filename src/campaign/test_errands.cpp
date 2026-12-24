// What a government does on the map in peace beside manoeuvres (errands.cpp): ships go on a visit, are there, and come home; works are dug near a border and stay. A minute, France 1936.
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
using namespace campaign;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()), failures += !ok; }
}
int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error, why;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto land = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!land || !readStart(findFiles(argv[0]), world, land, c, error, notes, "1936-01-01", "France")) return printf("FAIL  %s\n", error.c_str()), 1;
    Campaign::playerDecides = true;
    while (c.since() < 3 * 24) c.step();
    auto place = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return std::pair{x, y}; };
    const auto [x, y] = place(12.6, 55.7);
    const auto v = c.visitTo(x, y);
    check(v.squadron >= 0 && v.place == "København", "a ship can go to Copenhagen: " + v.ship + v.no);
    if (v.squadron < 0) return 1;
    const int base = c.sea.squadrons[size_t(v.squadron)].home, dk = c.cabinets.power[v.host], me = c.cabinets.power[c.player], was = c.cabinets.states.alarm(dk, me);
    const auto [px, py] = place(2.35, 48.85);
    check(!c.visitTo(px, py).no.empty(), "nobody visits Paris by sea: " + c.visitTo(px, py).no);
    check(c.sendVisit(x, y, &why) && !c.mayVisit(), "she sails, and no second one with her " + why);
    int came = -1, left = -1, back = -1;
    for (int h = 0; h < 40 * 24 && back < 0; ++h) {
        c.step();
        const auto& q = c.sea.squadrons[size_t(v.squadron)];
        if (came < 0 && q.port == v.port) came = c.hour, check(c.cabinets.states.alarm(dk, me) < was, "Denmark trusts us more when she lies there: " + std::to_string(was) + " to " + std::to_string(c.cabinets.states.alarm(dk, me)));
        if (came >= 0 && left < 0 && q.port != v.port) left = c.hour;
        if (left >= 0 && q.port == base) back = c.hour;
    }
    check(came > 0 && left - came >= 5 * 24 - 1 && left - came <= 6 * 24, "she stays for five days, the hour of casting off counted: hours " + std::to_string(left - came));
    check(back > 0 && c.sea.squadrons[size_t(v.squadron)].home == base, "and is at home again, in the harbour she had: hours after sailing home " + std::to_string(back - left));
    check(c.mayVisit(), "then another may go");
    const auto [sx, sy] = place(4.95, 49.70);
    const auto [bx, by] = place(2.40, 47.08);
    const int sedan = c.ground->cellAt(sx, sy), bourges = c.ground->cellAt(bx, by);
    check(!c.digsAt(bourges).no.empty(), "nobody digs at Bourges: " + c.digsAt(bourges).no);
    const int before = c.made(sedan, c.player);
    check(c.fortify(sedan, &why) && !c.mayFortify(), "work begins at Sedan, and nowhere else meanwhile " + why);
    const auto saved = c.save();
    check(c.load(saved) && !c.mayFortify(), "a saved war remembers it");
    while (c.war(c.player) == false && !c.mayFortify() && c.since() < 200 * 24) c.step();
    check(c.made(sedan, c.player) >= 480 && c.made(sedan, c.player) > before, "after a hundred days there are works: " + std::to_string(before) + " to " + std::to_string(c.made(sedan, c.player)));
    check(!c.digsAt(sedan).no.empty(), "and nobody digs there twice: " + c.digsAt(sedan).no);
    printf("%d failed\n", failures);
    return failures != 0;
}
