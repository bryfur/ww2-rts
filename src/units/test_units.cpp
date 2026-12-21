// The picture of the battle against the battle itself: as many men, vehicles and guns as the simulation has, every loss
// lying somewhere, nobody jumping from one minute to the next, and the same picture every time. Needs the map data.
#include "scenario/mokra.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include "cast.cpp"
#include "field.cpp"

int main() {
    const char *d = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    std::string data = d ? d : std::string(home ? home : ".") + "/ww2-data", error;
    if (!std::filesystem::exists(data + "/europe.map") && std::filesystem::exists(data + "/out/europe.map")) data += "/out";
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) { printf("%s\n", error.c_str()); return 1; }
    sim::Battle b;
    scenario::Scene scene;
    if (!scenario::mokra(world, b, scene, {})) return 1;

    int bad = 0;
    auto fail = [&](const std::string& what) { if (++bad < 20) printf("%s\n", what.c_str()); };
    for (const auto& c : b.companies) {
        int men = 0;
        for (auto& it : units::castOf(c.type, c.side).items) men += units::man(it.model);
        if (sim::types[c.type].vehicles[0].vehicle < 0 && men != sim::types[c.type].men) fail(c.name + " has " + std::to_string(men) + " figures for " + std::to_string(sim::types[c.type].men) + " men");
    }

    units::Field one, two;
    one.sync(b, b, false), two.sync(b, b, false);
    double worst = 0;
    std::string who;
    size_t dead = 0;
    int lost = 0;
    std::vector<std::vector<units::Body>> last(b.companies.size());
    for (int minute = 0; minute < 14 * 60; ++minute) {
        sim::Battle before = b;
        b.step();
        one.minute(before, b), two.minute(before, b);
        for (size_t i = 0; i < b.companies.size(); ++i) {
            const sim::Company& c = b.companies[i];
            lost += before.companies[i].men - c.men;
            if (c.gone()) { last[i].clear(); continue; }
            const units::Track& t = one.tracks[i];
            int men = 0, vehicles = 0;
            for (size_t k = 0; k < t.out.size(); ++k) if (!t.out[k]) men += units::man(t.cast->items[k].model), vehicles += t.cast->items[k].role == units::Item::Fighting;
            const bool armour = t.cast->travel == units::Travel::Own || t.cast->travel == units::Travel::Rail;
            if (!armour && men != c.men) fail(c.name + ": " + std::to_string(men) + " figures, " + std::to_string(c.men) + " men, minute " + std::to_string(b.tick));
            if (armour && vehicles != c.vehiclesRunning()) fail(c.name + ": " + std::to_string(vehicles) + " vehicles drawn, " + std::to_string(c.vehiclesRunning()) + " run, minute " + std::to_string(b.tick));
            const auto &p = one.bodies(int(i)), &q = two.bodies(int(i));
            for (size_t k = 0; k < p.size(); ++k) {
                if (p[k].x1 != q[k].x1 || p[k].y1 != q[k].y1 || p[k].clip1 != q[k].clip1) fail(c.name + " stands differently the second time");
                if (!std::isfinite(p[k].x1 + p[k].y1 + p[k].h0 + p[k].hm + p[k].h1)) fail(c.name + " is nowhere");
                if (last[i].empty() || t.out[k]) continue;
                const units::Body& l = last[i][k];
                if (std::hypot(l.x1 + l.ox1 - p[k].x0 - p[k].ox0, l.y1 + l.oy1 - p[k].y0 - p[k].oy0) > 0.05) fail(c.name + " jumps, minute " + std::to_string(b.tick));
                if (t.s[1].form == units::Column && t.s[2].form == units::Column) if (double far = std::hypot(p[k].x1 - p[k].x0, p[k].y1 - p[k].y0) - t.s[2].step; far > worst) worst = far, who = c.name + ", minute " + std::to_string(b.tick);
            }
            last[i] = p;
        }
    }
    for (auto& f : one.fallen) dead += f.kind == units::Fallen::Man;
    if (int(dead) != lost) fail(std::to_string(lost) + " men lost, " + std::to_string(dead) + " lie on the field");
    printf("%d men lost, %zu on the field, %zu fallen in all, %zu holes; on the march nobody goes more than %.0f m further in a minute than his company (%s)\n", lost, dead, one.fallen.size(), one.holes.size(), worst, who.c_str());
    printf(bad ? "units FAILED, %d faults\n" : "units passed\n", bad);
    return bad != 0;
}
