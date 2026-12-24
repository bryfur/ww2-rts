// "Attack him": what each of several companies does when they are sent at one enemy. Riflemen go in, machine guns and anti-tank guns go where they can hit him and stay there, tanks go in at whoever cannot hurt
// them, and at a few guns that can if they are many or he lies pinned close by; before more they stop.  It says as well what they cannot do. Only from what the player's side knows; no picture and no clock: test_orders.cpp.
#pragma once
#include "formation.hpp"
#include <climits>
#include <string>

namespace ui {
struct Blow {
    enum How : uint8_t { Storm, Close, From, Stay, Shell } how = Storm;        // goes in; tanks that go in; goes to a place and fires from there; fires from where it is; a battery
    int company = -1;
    double x = 0, y = 0;                                        // metres
    int metres = 0;                                             // from there to him
};
struct Assault {
    std::vector<Blow> blows;
    bool known = false, hard = false, bites = false, hidden = false, rush = false;       // he is known for what he is; has armour; can knock out the tanks that are sent; lies where tanks do not see him; they go in at him all the same
    std::vector<int> useless;                                   // of those sent: they have nothing that hurts him
    int infantry = 0, tanks = 0;
};

inline int typeKnown(const sim::Company& e) { return e.seen >= 600 ? e.type : e.knownAs; }
// Of all it carries: how far it is of use against him, metres, and whether it goes through his plate from there. 0: of no use.
inline int hurts(const sim::Company& c, int foe) {
    const sim::CompanyType& t = sim::types[c.type];
    const bool hard = foe >= 0 && sim::types[foe].vehicles[0].vehicle >= 0;
    float plate = 0;
    if (hard) plate = float(sim::vehicles[sim::types[foe].vehicles[0].vehicle].side);
    int best = 0;
    auto arm = [&](int w, int n) {
        if (w < 0 || n <= 0) return;
        const sim::Weapon& p = sim::weapons[w];
        if (!hard) { best = std::max(best, p.indirect ? 0 : p.range / 2); return; }
        if (p.pierce500 >= plate) best = std::max(best, std::min(500, p.range * 2 / 3));
        else if (p.pierce100 >= plate) best = std::max(best, 150);
    };
    for (int k = 0; k < sim::kGroups; ++k) arm(t.group[k].weapon, c.arms[k]);
    for (int k = 0; k < sim::kKinds; ++k) if (t.vehicles[k].vehicle >= 0) arm(sim::vehicles[t.vehicles[k].vehicle].weapon, c.running[k]), arm(sim::vehicles[t.vehicles[k].vehicle].gun, c.running[k]);
    return best;
}
inline bool bites(int foe, const sim::Company& tank) {           // can he knock out these?
    if (foe < 0 || sim::types[tank.type].vehicles[0].vehicle < 0) return false;
    const float plate = float(sim::vehicles[sim::types[tank.type].vehicles[0].vehicle].front);
    const sim::CompanyType& t = sim::types[foe];
    for (auto& g : t.group) if (g.weapon >= 0 && g.count > 1 && sim::weapons[g.weapon].pierce500 >= plate) return true;
    for (auto& v : t.vehicles) if (v.vehicle >= 0 && sim::vehicles[v.vehicle].gun >= 0 && sim::weapons[sim::vehicles[v.vehicle].gun].pierce500 >= plate) return true;
    return false;
}

inline Assault attackOn(const sim::Battle& b, const std::vector<int>& who, int enemy) {
    using namespace sim;
    Assault out;
    const Company& e = b.companies[size_t(enemy)];
    const int foe = typeKnown(e);
    const int32_t ex = e.x / 10, ey = e.y / 10;
    out.known = foe >= 0, out.hard = foe >= 0 && types[foe].vehicles[0].vehicle >= 0, out.hidden = b.ground.coverAt(ex, ey) == Wood || b.ground.coverAt(ex, ey) == Buildings;
    std::vector<int> in;                                        // who goes in, by the side he comes from
    auto far = [&](const Company& c) { return std::hypot(float(c.x / 10 - ex), float(c.y / 10 - ey)); };
    for (int i : who) if (const Company& c = b.companies[size_t(i)]; types[c.type].branch != Branch::Artillery) out.tanks += armoured(c), out.infantry += !armoured(c) && !crewed(c), out.bites |= armoured(c) && bites(foe, c);
    // Before guns that go through their plate standing off is the worst of it: at Mokra II (24 December 2026, one fight each way, by the save of 08:46) two companies that fired from 250 to 650 m lost 5 to 12 tanks, one or both
    // broke, the same two that went straight in lost one, under their own smoke none, and the four guns ran after eight minutes. A single company 180 m before him won going in and lost standing; one from half a kilometre off was beaten back.
    if (out.bites && !out.hard) {
        int his = 0, ours = 0;
        float near = 1e9f;
        for (int i : who) if (const Company& c = b.companies[size_t(i)]; armoured(c)) ours += c.vehiclesRunning(), near = std::min(near, far(c));
        for (auto& g : types[foe].group) if (g.weapon >= 0 && weapons[g.weapon].pierce500 >= 13) his += g.count;
        out.rush = ours >= 10 * his || (e.suppression >= 400 && near < 300);
    }
    // A place at such a distance from which he can be seen: near to where they are, in cover, from the side he does not look to, not under the eyes of his neighbours, and not on one another.
    std::vector<std::pair<int32_t, int32_t>> taken;
    auto post = [&](const Company& c, int from, int to, bool flank) {
        const int32_t cx = c.x / 10, cy = c.y / 10;
        float best = 1e9f;
        std::pair<int32_t, int32_t> at{cx, cy};
        auto cost = [&](int32_t x, int32_t y) {
            const float d = std::hypot(float(x - ex), float(y - ey));
            if (d < float(from) || d > float(to) || !b.ground.inside(x / b.ground.cell, y / b.ground.cell) || b.ground.coverAt(x, y) == Water) return 1e9f;
            float k = std::hypot(float(x - cx), float(y - cy)) + 3000 * (1 - std::min(1.0f, b.ground.view(x, y, ex, ey) / 0.35f));
            if (b.ground.coverAt(x, y) != Open) k -= armoured(c) ? 40 : 180;
            if (flank) k += 260 * std::max(0.0f, (float(x - ex) * float(e.faceX) + float(y - ey) * float(e.faceY)) / 1000 / std::max(1.0f, d));
            for (auto [tx, ty] : taken) if (std::hypot(float(tx - x), float(ty - y)) < 130) k += 500;
            if (k >= best) return k;                            // no better already: the neighbours need no look
            for (size_t j = 0; j < b.companies.size(); ++j) if (const Company& o = b.companies[j]; int(j) != enemy && o.side == e.side && !o.gone() && o.seen >= 300 && std::hypot(float(o.x / 10 - x), float(o.y / 10 - y)) < 700 && b.ground.view(o.x / 10, o.y / 10, x, y) > 0.2f) k += 250;
            return k;
        };
        if (const float k = cost(cx, cy); k < 1e9f) best = k - 60;           // where they are, unless it is clearly worse
        for (int v = -to / 64 - 1; v <= to / 64 + 1; ++v) for (int u = -to / 64 - 1; u <= to / 64 + 1; ++u) if (const float k = cost(ex + u * 64, ey + v * 64); k < best) best = k, at = {ex + u * 64, ey + v * 64};
        taken.push_back(at);
        return std::pair{at, best < 1500};
    };
    for (int i : who) {
        const Company& c = b.companies[size_t(i)];
        const Branch k = types[c.type].branch;
        if (k == Branch::Artillery) { out.blows.push_back({Blow::Shell, i, double(ex), double(ey), int(far(c))}); continue; }
        const int reach = hurts(c, foe);
        if (!reach) out.useless.push_back(i);
        const bool guns = crewed(c) || k == Branch::MachineGun || k == Branch::Train || k == Branch::AntiAir;
        // Tanks before anti-tank guns, and before armour: they fire standing, from as far as they are of use. Infantry before armour lets it come. Everybody else goes in.
        const bool stop = guns || (armoured(c) && ((bites(foe, c) && !out.rush) || out.hard)) || (!armoured(c) && out.hard);
        if (!stop) { in.push_back(i); continue; }
        const int to = guns || out.hard ? std::max(200, reach) : 300;
        const auto [at, sees] = post(c, std::min(to / 2, 200), to + 32, armoured(c));
        if (!sees && armoured(c)) { in.push_back(i), taken.pop_back(); continue; }         // nowhere to fire from: into the wood after him
        const double metres = std::hypot(at.first - c.x / 10.0, at.second - c.y / 10.0);
        out.blows.push_back({metres < 70 ? Blow::Stay : Blow::From, i, double(at.first), double(at.second), int(std::hypot(at.first - ex, at.second - ey))});
    }
    // Those that go in: side by side as they come, close together, so that all of them meet him; more than three in a second row.
    double dx = 0, dy = 0;
    for (int i : in) dx += ex - b.companies[size_t(i)].x / 10.0, dy += ey - b.companies[size_t(i)].y / 10.0;
    const double l = std::hypot(dx, dy) + 1e-9;
    dx /= l, dy /= l;
    std::stable_sort(in.begin(), in.end(), [&](int p, int q) { const float a = far(b.companies[size_t(p)]), o = far(b.companies[size_t(q)]); return a < o; });
    for (size_t r = 0; r * 3 < in.size(); ++r) {
        const size_t n = std::min<size_t>(3, in.size() - r * 3);
        auto first = in.begin() + long(r * 3);
        auto right = [&](int i) { const Company& c = b.companies[size_t(i)]; return c.x / 10.0 * dy - c.y / 10.0 * dx; };
        std::stable_sort(first, first + long(n), [&](int p, int q) { return right(p) < right(q); });
        for (size_t c = 0; c < n; ++c) {
            const double side = (double(c) - double(n - 1) / 2) * 100, back = double(r) * 150;
            out.blows.push_back({armoured(b.companies[size_t(first[long(c)])]) ? Blow::Close : Blow::Storm, first[long(c)], ex + dy * side - dx * back, ey - dx * side - dy * back, 0});
        }
    }
    return out;
}

// Men who are sent somewhere take the wood or the houses beside it, if there are any within a hundred metres or so. False: open ground.
inline bool toCover(const sim::Battle& b, double& x, double& y, double within = 130) {
    auto in = [&](double u, double v) { const auto c = b.ground.coverAt(int32_t(u), int32_t(v)); return c == sim::Wood || c == sim::Buildings; };
    if (in(x, y)) return true;
    double best = within + 1, bx = x, by = y;
    for (int v = -5; v <= 5; ++v) for (int u = -5; u <= 5; ++u) if (const double d = std::hypot(u, v) * 32; d < best && b.ground.inside(int(x + u * 32) / b.ground.cell, int(y + v * 32) / b.ground.cell) && in(x + u * 32, y + v * 32)) best = d, bx = x + u * 32, by = y + v * 32;
    if (best > within) return false;
    x = bx, y = by;
    return true;
}
}  // namespace ui
