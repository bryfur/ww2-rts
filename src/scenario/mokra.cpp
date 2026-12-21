// Mokra, 1 September 1939: the 4th Panzer Division against the Volhynian Cavalry Brigade.
//
// Known from published accounts: the units, the railway and its viaduct, the times and directions of the attacks.
// Estimated: where each company stood, the make-up of each company, and which battalion made which attack. Those need
// a proper history (Wilczkowski, "Anatomia boju") before this can be called accurate.
#include "mokra.hpp"
#include <algorithm>
#include <cmath>
#include <memory>

namespace scenario {
using namespace sim;
namespace {
constexpr int at(int h, int m = 0) { return h * 60 + m; }
}

int32_t railAt(const Battle& b, int32_t y) {
    for (size_t k = 0; k + 3 < b.rail.size(); k += 2) {
        int32_t y0 = b.rail[k + 1], y1 = b.rail[k + 3];
        if (y0 <= y && y <= y1 && y0 != y1) return b.rail[k] + int32_t(int64_t(b.rail[k + 2] - b.rail[k]) * (y - y0) / (y1 - y0));
    }
    return b.rail.empty() ? 1 << 30 : y < b.rail[1] ? b.rail[0] : b.rail[b.rail.size() - 2];
}

bool mokra(map::World& world, Battle& b, Scene& scene, const Options& opt) {
    // The ground: 24.6 by 20.5 km at 32 m, whole map tiles.
    double cx, cy;
    map::project(18.905, 50.965, cx, cy);
    const double tile = map::tileSize(10);
    auto tx = uint32_t((cx - map::kX0) / tile) - 1, ty = uint32_t((cy - map::kY0) / tile) - 1;
    scene.x = map::kX0 + tx * tile, scene.y = map::kY0 + ty * tile;
    Ground& g = b.ground;
    g.w = g.h = 3 * map::kCells, g.cell = 32;
    g.height.assign(size_t(g.w) * size_t(g.h), 0), g.cover.assign(g.height.size(), Open), g.edge.assign(g.height.size(), None);
    auto t = std::make_unique<map::Tile>();
    for (uint32_t j = 0; j < 3; ++j) for (uint32_t i = 0; i < 3; ++i) {
        world.bare(10, tx + i, ty + j, *t);
        for (int y = 0; y < map::kCells; ++y) for (int x = 0; x < map::kCells; ++x) {
            size_t c = g.at(int(i) * map::kCells + x, int(j) * map::kCells + y);
            g.height[c] = int16_t(t->height[(y + 1) * map::kHeightN + x + 1] - 5000);
            int k = t->cover[((y + 1) * map::kCoverN + x + 1) * 2] & 15;
            g.cover[c] = k == map::Tree ? Wood : k == map::Built ? Buildings : k == map::Water ? Water : Open;
        }
    }
    auto place = [&](double lat, double lon, int32_t& x, int32_t& y) {
        double u, v;
        map::project(lon, lat, u, v);
        x = int32_t(u - scene.x), y = int32_t(v - scene.y);
    };

    // The Coal Trunk Line runs north to south behind Mokra. Its banks and cuttings stop vehicles.
    auto seg = world.rail(scene.x, scene.y, scene.x + g.w * 32, scene.y + g.h * 32);
    int32_t west, east, u, v;
    place(50.965, 18.915, west, u), place(50.965, 18.960, east, u);
    std::vector<std::pair<int32_t, int32_t>> line;
    for (size_t k = 0; k + 3 < seg.size(); k += 4) {
        double x0 = seg[k] - scene.x, y0 = seg[k + 1] - scene.y, x1 = seg[k + 2] - scene.x, y1 = seg[k + 3] - scene.y;
        if (std::min(x0, x1) < west || std::max(x0, x1) > east) continue;
        int n = int(std::hypot(x1 - x0, y1 - y0) / 6) + 1;
        int px = -1, py = -1;
        for (int q = 0; q <= n; ++q) {
            int x = int((x0 + (x1 - x0) * q / n) / 32), y = int((y0 + (y1 - y0) * q / n) / 32);
            if (!g.inside(x, y)) continue;
            g.edge[g.at(x, y)] = Bank;
            if (px >= 0 && px != x && py != y) g.edge[g.at(px, y)] = Bank;          // no gaps at the corners
            px = x, py = y;
        }
        line.push_back({int32_t(y0), int32_t(x0)}), line.push_back({int32_t(y1), int32_t(x1)});
    }
    if (line.size() < 2) return false;
    std::sort(line.begin(), line.end());
    b.rail.clear();
    for (auto& [y, x] : line) if (b.rail.empty() || y - b.rail.back() > 60) b.rail.push_back(x), b.rail.push_back(y);
    for (auto [lat, lon] : {std::pair{50.963, 18.932}, {50.986, 18.938}, {51.022, 18.945}, {51.040, 18.941}, {50.919, 18.923}, {50.905, 18.924}}) {
        place(lat, lon, u, v);
        for (int j = -2; j <= 2; ++j) for (int i = -3; i <= 3; ++i)
            if (g.inside(u / 32 + i, v / 32 + j) && g.edge[g.at(u / 32 + i, v / 32 + j)] == Bank) g.edge[g.at(u / 32 + i, v / 32 + j)] = Crossing;
    }

    // ---- Orders of battle ----
    auto unit = [&](const char* name, Side side, double rallyLat, double rallyLon, int delay) {
        Battalion n;
        n.name = name, n.side = side, n.delay = delay, n.faceX = side == Side::Germany ? 1000 : -1000;
        place(rallyLat, rallyLon, n.rallyX, n.rallyY);
        b.battalions.push_back(n);
        return int(b.battalions.size()) - 1;
    };
    auto stand = [&](int n, const char* type, const char* name, double lat, double lon, int exp, int dug) {
        int32_t x, y;
        place(lat, lon, x, y);
        return b.add(type, name, n, x, y, exp, dug);
    };
    auto task = [&](int start, Mission m, double lat, double lon, double fromLat, double fromLon, int width, int end) {
        Task k{start, m, 0, 0, 0, 0, width, end};
        place(lat, lon, k.x, k.y), place(fromLat, fromLon, k.fromX, k.fromY);
        return k;
    };
    auto plan = [&](int n, std::initializer_list<Task> l) { b.battalions[size_t(n)].plan = l; };
    const double viaLat = 50.9630, viaLon = 18.9320;
    const Side D = Side::Germany, P = Side::Poland;
    b.tick = kStart;

    int recce = unit("Reconnaissance Battalion 7", D, 50.955, 18.850, 10);
    stand(recce, "armoured car company", "1./AA 7", 50.957, 18.822, 600, 0), stand(recce, "armoured car company", "2./AA 7", 50.960, 18.826, 600, 0);
    stand(recce, "motorcycle company", "3./AA 7", 50.954, 18.820, 600, 0);
    plan(recce, {task(at(6), Mission::Attack, 50.966, 18.900, 50.957, 18.858, 2200, at(7, 45)), task(at(8), Mission::Reserve, 50.955, 18.850, 0, 0, 1500, 0)});

    int p35[2], p36[2];
    const char* names[4][4] = {{"1./Pz 35", "2./Pz 35", "3./Pz 35", "4./Pz 35"}, {"5./Pz 35", "6./Pz 35", "7./Pz 35", "8./Pz 35"},
                               {"1./Pz 36", "2./Pz 36", "3./Pz 36", "4./Pz 36"}, {"5./Pz 36", "6./Pz 36", "7./Pz 36", "8./Pz 36"}};
    for (int k = 0; k < 4; ++k) {
        int n = unit(k == 0 ? "I./Panzer 35" : k == 1 ? "II./Panzer 35" : k == 2 ? "I./Panzer 36" : "II./Panzer 36", D, 50.953 + 0.004 * (k % 2), 18.858 - 0.006 * (k / 2), 15);
        (k < 2 ? p35 : p36)[k % 2] = n;
        for (int c = 0; c < 4; ++c)
            stand(n, c == 3 ? "mixed tank company" : "light tank company", names[k][c], 50.950 + 0.003 * c, 18.800 - 0.012 * k, 500, 0);
    }
    const double startLon = opt.scouting ? 18.880 : 18.872;
    // First the 36th, then the 35th, then both, then the 35th once more.
    if (!opt.together) {
        plan(p36[1], {task(at(8), Mission::Attack, 50.982, 18.905, 50.976, 18.868, 1300, at(9, 30)), task(at(10), Mission::Attack, 50.969, 18.916, 50.962, startLon, 1200, at(11, 40)),
                      task(at(15), Mission::Attack, 50.970, 18.928, 50.962, startLon, 1200, at(16, 45)), task(at(17), Mission::Reserve, 50.957, 18.860, 0, 0, 1000, 0)});
        plan(p36[0], {task(at(10), Mission::Attack, 50.963, 18.914, 50.956, startLon, 1200, at(11, 40)), task(at(15), Mission::Attack, viaLat, viaLon, 50.956, startLon, 1200, at(16, 45)),
                      task(at(17), Mission::Reserve, 50.953, 18.860, 0, 0, 1000, 0)});
        plan(p35[0], {task(at(12), Mission::Attack, viaLat, viaLon, 50.957, startLon, 1200, at(14)), task(at(15, 10), Mission::Attack, 50.966, 18.928, 50.959, startLon, 1200, at(16, 45)),
                      task(at(17, 5), Mission::Attack, viaLat, viaLon, 50.957, startLon + 0.012, 1000, at(18, 30))});
        plan(p35[1], {task(at(12), Mission::Attack, 50.967, 18.922, 50.963, startLon, 1200, at(14)), task(at(15, 10), Mission::Attack, viaLat, viaLon, 50.955, startLon, 1200, at(16, 45)),
                      task(at(17, 5), Mission::Attack, 50.966, 18.928, 50.963, startLon + 0.012, 1000, at(18, 30))});
    } else {
        // What Reinhardt could have done: everything at once, with the riflemen beside the tanks.
        plan(p36[1], {task(at(10), Mission::Attack, 50.974, 18.914, 50.968, startLon, 1200, at(13)), task(at(14), Mission::Attack, 50.970, 18.928, 50.962, startLon, 1200, at(18, 30))});
        plan(p36[0], {task(at(10), Mission::Attack, 50.967, 18.914, 50.962, startLon, 1200, at(13)), task(at(14), Mission::Attack, viaLat, viaLon, 50.956, startLon, 1200, at(18, 30))});
        plan(p35[0], {task(at(10), Mission::Attack, 50.962, 18.914, 50.956, startLon, 1200, at(13)), task(at(14), Mission::Attack, viaLat, viaLon, 50.957, startLon, 1200, at(18, 30))});
        plan(p35[1], {task(at(10), Mission::Attack, 50.957, 18.914, 50.951, startLon, 1200, at(13)), task(at(14), Mission::Attack, 50.966, 18.928, 50.955, startLon, 1200, at(18, 30))});
    }

    for (int k = 0; k < 2; ++k) {
        int n = unit(k ? "II./Rifle 12" : "I./Rifle 12", D, k ? 50.944 : 50.984, 18.862, 20);
        const char* c[2][5] = {{"1./Rifle 12", "2./Rifle 12", "3./Rifle 12", "4./Rifle 12", "5./Rifle 12"}, {"6./Rifle 12", "7./Rifle 12", "8./Rifle 12", "9./Rifle 12", "10./Rifle 12"}};
        for (int i = 0; i < 5; ++i)
            stand(n, i < 4 ? "motorised rifle company" : "German machine-gun company", c[k][i], (k ? 50.940 : 50.976) + 0.002 * i, 18.812, 500, 0);
        if (opt.together) plan(n, {k ? task(at(9, 40), Mission::Attack, 50.956, 18.912, 50.950, startLon + 0.004, 1300, at(13, 30)) : task(at(9, 40), Mission::Attack, 50.972, 18.912, 50.968, startLon + 0.004, 1300, at(13, 30)),
                                   k ? task(at(14), Mission::Attack, 50.957, 18.931, 50.955, 18.905, 1200, at(18, 30)) : task(at(14), Mission::Attack, 50.969, 18.932, 50.970, 18.905, 1200, at(18, 30))});
        else if (k) plan(n, {task(at(10), Mission::Attack, 50.946, 18.906, 50.943, 18.874, 1500, at(12)), task(at(15), Mission::Attack, 50.947, 18.922, 50.944, 18.876, 1500, at(17))});
        else plan(n, {task(at(8), Mission::Attack, 50.985, 18.902, 50.984, 18.868, 1500, at(9, 40)), task(at(12, 30), Mission::Attack, 50.987, 18.934, 50.988, 18.872, 1500, at(15)),
                      task(at(15, 30), Mission::Attack, 50.985, 18.920, 50.986, 18.876, 1500, at(17, 30))});
    }
    for (int k = 0; k < 2; ++k) {
        int n = unit(k ? "II./Artillery 103" : "I./Artillery 103", D, 50.955, 18.820, 20);
        const char* c[2][3] = {{"1./Art 103", "2./Art 103", "3./Art 103"}, {"4./Art 103", "5./Art 103", "6./Art 103"}};
        for (int i = 0; i < 3; ++i) stand(n, "105 mm battery", c[k][i], (k ? 50.946 : 50.962) + 0.004 * i, 18.840, 550, 100);
        plan(n, {task(at(5), Mission::Support, 50.955, 18.840, 0, 0, 1500, 0)});
    }
    int pak = unit("Anti-tank Battalion 49", D, 50.953, 18.840, 20), pio = unit("Engineer Battalion 79", D, 50.950, 18.830, 20);
    for (int i = 0; i < 3; ++i) stand(pak, "German anti-tank company", i == 0 ? "1./Pak 49" : i == 1 ? "2./Pak 49" : "3./Pak 49", 50.945 + 0.010 * i, 18.855, 500, 200);
    for (int i = 0; i < 2; ++i) stand(pio, "German engineer company", i ? "2./Eng 79" : "1./Eng 79", 50.950 + 0.004 * i, 18.832, 500, 0);
    plan(pak, {task(at(5), Mission::Hold, 50.955, 18.855, 0, 0, 2500, 0)}), plan(pio, {task(at(5), Mission::Reserve, 50.950, 18.832, 0, 0, 1000, 0)});

    // The brigade: dug in overnight, front to the west.
    struct Regiment { const char* name; const char* c[6]; double lat, lon, rallyLat, rallyLon; int width; int dug; };
    const Regiment regs[] = {
        {"19th Uhlans", {"1/19 Uhlans", "2/19 Uhlans", "3/19 Uhlans", "4/19 Uhlans", "MG/19 Uhlans", "AT/19 Uhlans"}, 50.984, 18.902, 50.984, 18.944, 2200, 650},
        {"21st Uhlans", {"1/21 Uhlans", "2/21 Uhlans", "3/21 Uhlans", "4/21 Uhlans", "MG/21 Uhlans", "AT/21 Uhlans"}, 50.9645, 18.907, 50.965, 18.938, 1800, 800},
        {"12th Uhlans", {"1/12 Uhlans", "2/12 Uhlans", "3/12 Uhlans", "4/12 Uhlans", "MG/12 Uhlans", "AT/12 Uhlans"}, 50.9635, 18.9355, 50.962, 18.952, 1700, 650},
        {"2nd Mounted Rifles", {"1/2 Mtd Rifles", "2/2 Mtd Rifles", "3/2 Mtd Rifles", "4/2 Mtd Rifles", "MG/2 Mtd Rifles", "AT/2 Mtd Rifles"}, 50.958, 18.958, 50.958, 18.968, 1400, 300},
    };
    for (auto& r : regs) {
        int n = unit(r.name, P, r.rallyLat, r.rallyLon, 12);
        for (int i = 0; i < 6; ++i) {
            double off = i < 4 ? (i - 1.5) / 3.0 : i == 4 ? 0.12 : -0.05;
            stand(n, i < 4 ? "uhlan squadron" : i == 4 ? "cavalry machine-gun squadron" : "cavalry anti-tank platoon", r.c[i],
                  r.lat + off * r.width / 111200, r.lon + (i >= 4 ? 0.0012 : 0), 680, r.dug);
        }
        bool front = &r == &regs[0] || &r == &regs[1];
        plan(n, {task(at(5), front ? Mission::Hold : Mission::Reserve, r.lat, r.lon, 0, 0, r.width, 0)});
        if (&r == &regs[3]) {
            Trigger g1{0, 0, 700, task(0, Mission::Hold, viaLat, viaLon + 0.0045, 0, 0, 1500, 0)};
            place(viaLat, viaLon - 0.006, g1.x, g1.y);
            b.battalions[size_t(n)].triggers.push_back(g1);
        }
    }
    int inf = unit("IV/84th Infantry", P, 50.947, 18.938, 15), rif = unit("11th Rifle Battalion", P, 50.945, 18.965, 15);
    const char* ic[2][4] = {{"10/84", "11/84", "12/84", "MG/84"}, {"1/11 Rifles", "2/11 Rifles", "3/11 Rifles", "MG/11 Rifles"}};
    for (int k = 0; k < 2; ++k) for (int i = 0; i < 4; ++i)
        stand(k ? rif : inf, i < 3 ? "Polish rifle company" : "Polish machine-gun company", ic[k][i], (k ? 50.945 : 50.946) + (i < 3 ? (i - 1) * 0.0065 : 0.001), k ? 18.960 : 18.905, 600, k ? 300 : 700);
    plan(inf, {task(at(5), Mission::Hold, 50.946, 18.905, 0, 0, 1800, 0)}), plan(rif, {task(at(5), Mission::Reserve, 50.945, 18.960, 0, 0, 1500, 0)});
    Trigger south{0, 0, 900, task(0, Mission::Hold, 50.948, 18.936, 0, 0, 1600, 0)};
    place(50.948, 18.922, south.x, south.y);
    b.battalions[size_t(rif)].triggers.push_back(south);

    int art = unit("2nd Horse Artillery", P, 50.962, 18.965, 15);
    stand(art, "horse artillery battery", "1st battery", 50.9665, 18.9285, 750, 750), stand(art, "horse artillery battery", "2nd battery", 50.9570, 18.9275, 750, 700);
    stand(art, "horse artillery battery", "3rd battery", 50.9735, 18.9285, 750, 700), stand(art, "horse artillery battery", "4th battery", 50.9520, 18.9440, 750, 600);
    plan(art, {task(at(5), Mission::Support, 50.962, 18.944, 0, 0, 2000, 0)});
    int arm = unit("21st Armoured Group", P, 50.966, 18.952, 8);
    stand(arm, "tankette squadron", "Tankettes/21", 50.967, 18.950, 650, 0), stand(arm, "Polish armoured car squadron", "Cars/21", 50.965, 18.952, 650, 0);
    plan(arm, {task(at(5), Mission::Reserve, 50.966, 18.951, 0, 0, 800, 0)});
    Trigger charge{0, 0, 450, task(0, Mission::Attack, 50.964, 18.922, viaLat, viaLon + 0.003, 600, 24 * 60)};
    place(viaLat, viaLon - 0.003, charge.x, charge.y);
    b.battalions[size_t(arm)].triggers.push_back(charge);
    if (opt.train) {
        int tr = unit("Armoured train", P, 50.990, 18.938, 5);
        int32_t x, y;
        place(50.990, 18.938, x, y);
        b.add("armoured train", "Smialy", tr, railAt(b, y), y, 750, 0);
        plan(tr, {task(at(5), Mission::Support, 50.99, 18.938, 0, 0, 0, 0)});
    }
    if (opt.scouting) for (auto& c : b.companies) if (c.side == P) c.seen = 650;       // positions found and marked before the attack
    return true;
}

void watch(const Battle& b, Result& r) {
    for (const Company& c : b.companies)
        if (c.side == Side::Germany && !c.gone() && c.state != State::Routed && c.x / 10 > railAt(b, c.y / 10) + 120) r.crossed = true;
}
void finish(const Battle& b, Result& r) {
    r.held = true;
    for (const Company& c : b.companies) {
        int lost = c.start - c.men;
        if (c.side == Side::Germany) {
            r.germanLost += lost;
            if (types[c.type].branch == Branch::Tank) for (int k = 0; k < kKinds; ++k) r.tanksOut += c.broken[k] + c.wrecked[k], r.tanksWrecked += c.wrecked[k];
            if (!c.gone() && (c.state == State::Ready || c.state == State::Stalled) && c.x / 10 > railAt(b, c.y / 10) + 120) r.held = false;
        } else {
            r.polishLost += lost;
            const CompanyType& t = types[c.type];
            if (t.branch == Branch::Artillery) r.polishGuns += t.group[0].count - c.arms[0];
        }
    }
}
}  // namespace scenario
