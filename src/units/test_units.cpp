// The picture of the battle against the battle itself: as many men, vehicles and guns as the simulation has, every loss
// lying somewhere, nobody jumping from one minute to the next, and the same picture every time. Then the same with trees,
// houses and water known, and a few made-up cases. Needs the map data.
#include "scenario/mokra.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include "cast.cpp"
#include "field.cpp"
#include "land.cpp"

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
        int machines[sim::kKinds] = {};
        for (auto& it : units::castOf(c.type, c.side).items) {
            men += units::man(it.model);
            if (it.role == units::Item::Fighting && (it.group < 0 || it.group >= sim::kKinds)) fail(c.name + " has a vehicle of no kind");
            else if (it.role == units::Item::Fighting) {
                ++machines[it.group];
                const sim::Vehicle& v = sim::vehicles[sim::types[c.type].vehicles[it.group].vehicle];
                const units::Mouths m = units::mouthsOf(c.type, it);
                if (m.cannon != (v.gun >= 0 || sim::weapons[v.weapon].shots > 0) || m.mg != (sim::weapons[v.weapon].shots <= 0)) fail(std::string(v.name) + " fires what it does not have");
            }
        }
        for (int k = 0; k < sim::kKinds; ++k) if (auto& v = sim::types[c.type].vehicles[k]; v.vehicle >= 0 && v.count != machines[k]) fail(c.name + " has the wrong number of vehicles of kind " + std::to_string(k));
        if (sim::types[c.type].vehicles[0].vehicle < 0 && men != sim::types[c.type].men) fail(c.name + " has " + std::to_string(men) + " figures for " + std::to_string(sim::types[c.type].men) + " men");
    }

    units::Field one, two;
    one.sync(b, b, false), two.sync(b, b, false);
    double worst = 0;
    std::string who;
    size_t dead = 0;
    int lost = 0;
    std::vector<std::vector<units::Body>> last(b.companies.size());
    std::vector<units::Burst> smoking;                          // shells whose smoke must still be there
    std::vector<uint32_t> shown;                                // the dead the other side has seen: they stay seen
    // A planned bombardment falls where the battle had it fall: of the places attacks are about to go for, with none
    // of our own men near, the last whose number divides the battery's.
    size_t planned = 0, choices = 0;
    auto plannedFire = [&](const units::Field& f, const sim::Battle& before, const sim::Battle& b) {
        std::map<int, std::array<float, 3>> aims;
        for (auto& s : f.bursts) if (s.born > float(b.tick - 1) && b.companies[size_t(s.from)].target < 0) { auto& a = aims[s.from]; a[0] += s.x, a[1] += s.y, a[2] += 1; }
        for (auto& [i, a] : aims) {
            const sim::Side side = b.companies[size_t(i)].side;
            std::vector<std::pair<float, float>> goals;
            for (auto& n : b.battalions) if (n.side == side && n.task >= 0) {
                auto& t = n.plan[size_t(n.task)];
                bool ours = false;
                for (auto& q : before.companies) ours |= q.side == side && !q.gone() && std::abs(q.x / 10 - t.x) < 550 && std::abs(q.y / 10 - t.y) < 550;
                if (t.mission == sim::Mission::Attack && n.phase <= 1 && !ours && (n.phase == 1 || before.tick >= t.start - 12)) goals.push_back({float(t.x), float(t.y)});
            }
            size_t k = goals.size();
            while (k && size_t(i) % k) --k;
            ++planned, choices += goals.size() > 1;
            if (!k || std::hypot(a[0] / a[2] - goals[k - 1].first, a[1] / a[2] - goals[k - 1].second) > 260) fail(b.companies[size_t(i)].name + " shells the wrong place, minute " + std::to_string(b.tick));
        }
    };
    for (int minute = 0; minute < 14 * 60; ++minute) {
        sim::Battle before = b;
        b.step();
        one.minute(before, b), two.minute(before, b);
        std::erase_if(smoking, [&](auto& s) { return s.born <= float(b.tick - 1) - units::kSmokeLife * units::kStretch / 60; });
        for (auto& s : smoking) if (std::none_of(one.bursts.begin(), one.bursts.end(), [&](auto& t) { return t.x == s.x && t.y == s.y && t.born == s.born; })) { fail("shell smoke is cut off, minute " + std::to_string(b.tick)); break; }
        for (auto& s : one.bursts) if (s.born > float(b.tick - 1)) {
            smoking.push_back(s);
            const auto &c = b.companies[size_t(s.from)], &p = before.companies[size_t(s.from)];
            const auto& ty = sim::types[c.type];
            bool spent = ty.vehicles[0].vehicle >= 0;           // vehicles do not count their shells yet
            for (int g = 0; g < sim::kGroups; ++g) if (ty.group[g].weapon >= 0 && (sim::weapons[ty.group[g].weapon].indirect || sim::weapons[ty.group[g].weapon].shots > 0)) spent |= c.ammo[g] < p.ammo[g];
            if (!spent) fail(c.name + " drops shells it has not fired, minute " + std::to_string(b.tick));
        }
        plannedFire(one, before, b);
        for (auto& f : one.fallen) {
            const sim::Side other = f.side == sim::Side::Germany ? sim::Side::Poland : sim::Side::Germany;
            const bool was = std::binary_search(shown.begin(), shown.end(), f.hash), is = one.shows(f, other);
            if (was && !is) fail("the dead of " + b.companies[size_t(f.company)].name + " vanish again");
            if (!is || was) continue;
            shown.insert(std::upper_bound(shown.begin(), shown.end(), f.hash), f.hash);
            const auto& c = b.companies[size_t(f.company)];
            bool near = c.seen >= 600 && (f.born > float(b.tick - 1) || std::hypot(float(c.x) / 10 - f.x, float(c.y) / 10 - f.y) < 500);
            for (auto& q : b.companies) near |= q.side == other && !q.gone() && std::hypot(float(q.x) / 10 - f.x, float(q.y) / 10 - f.y) < 760;
            if (!near) fail("the dead of " + c.name + " give it away, minute " + std::to_string(b.tick));
        }
        for (size_t i = 0; i < b.companies.size(); ++i) {
            const sim::Company& c = b.companies[i];
            // What goes in this minute is seen until then, and lies where it was, at any size.
            const units::Track& u = one.tracks[i];
            if (!u.leaving.empty()) one.bodies(int(i));
            for (auto& [k, f] : u.leaving) {
                if (u.left(size_t(k), f - 0.01f) || !u.left(size_t(k), f)) fail(c.name + " loses something at the wrong moment");
                auto o = std::find_if(one.fallen.rbegin(), one.fallen.rend(), [&](auto& q) { return q.company == int(i) && q.item == k && q.model == u.cast->items[size_t(k)].model; });
                if (o == one.fallen.rend()) { fail(c.name + " loses something that does not fall"); continue; }
                for (float size : {1.0f, 1.4f, 3.0f}) {
                    float x, y, h, p, q;
                    bool go;
                    one.at(int(i), size_t(k), f, size, x, y, h, go), one.lies(*o, size, p, q);
                    if (std::hypot(x - p, y - q) > 0.1f) fail(c.name + ": a loss jumps " + std::to_string(std::hypot(x - p, y - q)) + " m when it falls");
                }
            }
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
            // The company is said to be where its men or vehicles are.
            double mx = 0, my = 0, n = 0;
            for (size_t k = 0; k < p.size(); ++k) if (units::man(t.cast->items[k].model) || t.cast->items[k].role == units::Item::Fighting) mx += p[k].x1 + p[k].ox1, my += p[k].y1 + p[k].oy1, ++n;
            const units::Spot m = one.middle(int(i), 1);
            if (std::hypot(mx / n - m.x, my / n - m.y) > 110) fail(c.name + " is drawn " + std::to_string(int(std::hypot(mx / n - m.x, my / n - m.y))) + " m from where it is said to be, minute " + std::to_string(b.tick));
            last[i] = p;
        }
    }
    for (auto& f : one.fallen) dead += f.kind == units::Fallen::Man;
    if (int(dead) != lost) fail(std::to_string(lost) + " men lost, " + std::to_string(dead) + " lie on the field");
    {
        scenario::Options all;                                  // every attack at once and no enemy in sight, so that batteries have a choice
        all.together = true;
        sim::Battle c;
        scenario::mokra(world, c, scene, all);
        for (auto& q : c.companies) if (q.side == sim::Side::Poland) q.x = q.goalX = 245000, q.y = q.goalY = 245000, q.path.clear();
        for (auto& n : c.battalions) if (n.side == sim::Side::Poland) n.plan.clear(), n.triggers.clear();
        units::Field f;
        f.sync(c, c, false);
        for (int minute = 0; minute < 600; ++minute) {
            sim::Battle before = c;
            c.step(), f.minute(before, c), plannedFire(f, before, c);
        }
    }
    if (!planned || !choices) fail("no planned bombardment with a choice of targets was seen");

    // A company out of the battle comes back when a vehicle is repaired.
    for (size_t i = 0; i < b.companies.size(); ++i) {
        if (sim::types[b.companies[i].type].vehicles[0].vehicle < 0) continue;
        // Two run, the rest stand broken; then both break and it is gone; then one is mended.
        sim::Battle first = b;
        const sim::CompanyType& ty = sim::types[b.companies[i].type];
        sim::Company& c = first.companies[i];
        for (int k = 0; k < sim::kKinds; ++k) c.running[k] = c.wrecked[k] = 0, c.broken[k] = int16_t(ty.vehicles[k].vehicle >= 0 ? ty.vehicles[k].count : 0);
        c.state = sim::State::Ready, c.running[0] = 2, c.broken[0] = int16_t(c.broken[0] - 2), c.men = c.start;
        sim::Battle second = first, third;
        second.companies[i].state = sim::State::Gone, second.companies[i].running[0] = 0, second.companies[i].broken[0] = int16_t(c.broken[0] + 2), ++second.tick;
        third = second;
        third.companies[i].state = sim::State::Withdrawing, third.companies[i].running[0] = 1, --third.companies[i].broken[0], ++third.tick;
        units::Field f;
        auto lying = [&] { return std::count_if(f.fallen.begin(), f.fallen.end(), [&](auto& q) { return q.company == int(i) && q.kind == units::Fallen::Broken; }); };
        f.sync(first, first, false), f.minute(first, second);
        const auto before = lying();
        f.minute(second, third);
        int run = 0;
        for (size_t k = 0; k < f.tracks[i].out.size(); ++k) run += !f.tracks[i].out[k] && f.tracks[i].cast->items[k].role == units::Item::Fighting;
        if (run != 1 || lying() != before - 1) fail(c.name + " comes back with " + std::to_string(run) + " vehicles, " + std::to_string(before - lying()) + " fewer on the field");
        if (std::hypot(f.tracks[i].s[1].x, f.tracks[i].s[1].y) < 100) fail(c.name + " comes back from the corner of the map");
        break;
    }
    if (std::vector<int> two_{3, 7}; units::speaker(two_, [](int i) { return i == 3; }) != 7 || units::speaker(two_, [](int) { return true; }) != 3) fail("the wrong battalion gives its name");

    // The morning again among trees, houses and water: nobody stands in any of them, and few brush past one.
    sim::Battle w;
    scenario::mokra(world, w, scene, {});
    units::Field f;
    f.land.ox = scene.x, f.land.oy = scene.y;
    f.sync(w, w, false);
    size_t places = 0, stuck = 0, wet = 0, passes = 0, brushed = 0, jumps = 0, moved = 0, edges = 0;
    std::vector<std::vector<std::pair<float, float>>> ends(w.companies.size());
    for (int minute = 0; minute < 360; ++minute) {
        sim::Battle before = w;
        w.step();
        if (minute < 100) { f.minute(before, w); continue; }
        const int known = f.land.tiles();
        for (size_t i = 0; i < w.companies.size(); ++i) if (!w.companies[i].gone()) for (int q = 0; q < 9; ++q) f.land.load(world, scene.x + w.companies[i].x / 10 + (q % 3 - 1) * 450, scene.y + w.companies[i].y / 10 + (q / 3 - 1) * 450);
        f.minute(before, w);
        for (size_t i = 0; i < w.companies.size(); ++i) {
            if (w.companies[i].gone() || f.tracks[i].cast->travel == units::Travel::Rail) { ends[i].clear(); continue; }
            const units::Track& t = f.tracks[i];
            const auto& bodies = f.bodies(int(i));
            std::vector<std::pair<float, float>> now(bodies.size());
            for (size_t k = 0; k < bodies.size(); ++k) {
                const auto& it = t.cast->items[k];
                const float room = units::man(it.model) ? 0.4f : it.model == units::Horse ? 0.6f : 1.4f;
                float x, y, h;
                bool go;
                f.at(int(i), k, 0, 1, x, y, h, go);
                if (known == f.land.tiles() && !ends[i].empty() && std::hypot(ends[i][k].first - x, ends[i][k].second - y) > 0.06f) ++jumps;
                f.at(int(i), k, 1, 1, x, y, h, go), now[k] = {x, y};
                const bool led = it.hosted >> t.s[2].form & 1 && it.role != units::Item::Crew;                 // behind a truck or a team
                if (!led && t.s[2].form != units::Column) ++places, stuck += f.land.clearance(x, y, room) < room, wet += f.land.water(x, y);
                if (units::man(it.model) && t.s[2].form == units::Line && !t.s[2].moving && f.land.wood(x, y)) edges += !f.land.wood(x + 8 * std::cos(t.s[2].dir), y + 8 * std::sin(t.s[2].dir));
                if (bodies[k].host >= 0 || std::hypot(bodies[k].x1 - bodies[k].x0, bodies[k].y1 - bodies[k].y0) < 2) continue;
                ++moved;
                for (int q = 1; q < 40; ++q) f.at(int(i), k, float(q) / 40, 1, x, y, h, go), ++passes, brushed += f.land.clearance(x, y, room) < room;
            }
            ends[i] = std::move(now);
        }
    }
    printf("%zu places among %d tiles: %zu in a trunk or a wall, %zu in water; %zu moves, %.2f %% of the way too close; %zu men at a wood's edge\n", places, f.land.tiles(), stuck, wet, moved, 100.0 * double(brushed) / double(passes), edges);
    if (jumps) fail(std::to_string(jumps) + " figures jump among the trees");
    if (stuck * 1000 > places) fail("too many stand in trees or houses");
    if (wet * 1000 > places) fail("too many stand in water");
    if (brushed * 200 > passes) fail("too many go through trees or houses");
    if (edges < 60000) fail("nobody uses the edge of a wood");
    printf("%d men lost, %zu on the field, %zu fallen in all, %zu holes; on the march nobody goes more than %.0f m further in a minute than his company (%s)\n", lost, dead, one.fallen.size(), one.holes.size(), worst, who.c_str());
    printf(bad ? "units FAILED, %d faults\n" : "units passed\n", bad);
    return bad != 0;
}
