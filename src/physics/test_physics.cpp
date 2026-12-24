// What docs/physics.md claims, as far as it needs neither map nor graphics card.
#include "drive.hpp"
#include "earth.hpp"
#include "flight.hpp"
#include "going.hpp"
#include "harm.hpp"
#include "mark.hpp"
#include "ride.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <thread>
#include <tuple>
#include <vector>

namespace {
int failures = 0;
void check(bool ok, const char* what, double got = 0) { printf("%s  %-90s %.3f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
bool within(double v, double lo, double hi) { return v >= lo && v <= hi; }

void flights() {
    using namespace physics;
    using sound::Arm;
    const auto t0 = std::chrono::steady_clock::now();
    flightOf(Arm::Rifle, 100);
    check(true, "the tables are worked out in, ms", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    // As the articles named in flight.cpp have them, with room: leFH 18 10,675 m; 75 mm wz. 1897 8,500 to 11,000; 8 cm GrW 34 2,400; s.S. ball about 4,700; KwK 37 6,200.
    check(within(farthest(Arm::Gun105), 10100, 11200), "105 mm howitzer carries, m", farthest(Arm::Gun105));
    check(within(farthest(Arm::Gun75), 8500, 11000), "75 mm field gun, m", farthest(Arm::Gun75));
    check(within(farthest(Arm::Mortar), 2200, 2900), "81 mm mortar, m", farthest(Arm::Mortar));
    check(within(farthest(Arm::Mg34), 4000, 5200), "7.92 mm ball, m", farthest(Arm::Mg34));
    check(within(flightOf(Arm::Mg34, 500).seconds, 0.75, 0.95), "7.92 mm ball over 500 m, s", flightOf(Arm::Mg34, 500).seconds);
    check(within(flightOf(Arm::Mg34, 1000).seconds, 1.9, 2.5), "    over 1,000 m", flightOf(Arm::Mg34, 1000).seconds);
    check(within(flightOf(Arm::Gun37, 1000).seconds, 1.4, 2.0), "37 mm over 1,000 m", flightOf(Arm::Gun37, 1000).seconds);
    check(within(flightOf(Arm::Mortar, 1500).seconds, 15, 32), "81 mm bomb over 1,500 m", flightOf(Arm::Mortar, 1500).seconds);
    check(within(flightOf(Arm::Gun105, 6000).seconds, 18, 40), "105 mm shell over 6,000 m", flightOf(Arm::Gun105, 6000).seconds);
    check(flightOf(Arm::Mortar, 1000).top > 300 && flightOf(Arm::Gun37, 500).top < 2, "a mortar throws high, an anti-tank gun flat", flightOf(Arm::Gun37, 500).top);
    double jump = 0, back = 0, down = 0, ends = 0, late = 0;
    float least = 1e9f;
    for (int a = 0; a < int(Arm::Count); ++a) {
        float was = 0;
        for (float d = 1; d < farthest(Arm(a)) * 1.3f; d *= 1.01f) {
            const Flight f = flightOf(Arm(a), d);
            if (!gunOf(Arm(a)).steep && a < int(Arm::Gun105)) back = std::max(back, double(was - f.seconds)), was = f.seconds;
            Point p = pointOf(Arm(a), d, 0);
            ends = std::max({ends, double(std::fabs(p.along)), double(std::fabs(p.up))});
            for (int k = 1; k <= 200; ++k) {
                const Point q = pointOf(Arm(a), d, float(k) / 200);
                back = std::max(back, double(p.along - q.along)), down = std::min(down, double(q.up)), jump = std::max(jump, std::hypot(double(q.along - p.along) * d, double(q.up - p.up)) / (gunOf(Arm(a)).speed * f.seconds / 200));
                least = std::min(least, f.seconds), p = q;
            }
            ends = std::max({ends, double(std::fabs(p.along - 1)), double(std::fabs(p.up))}), late = std::max(late, double(f.seconds));
        }
    }
    check(ends < 1e-4, "every path begins at the muzzle and ends at the target, m off", ends);
    check(down > -1e-3, "    and never dips below the line between them", down);
    check(back < 1e-3, "    and never goes back, nor is a longer shot there sooner", back);
    check(jump < 1.35, "    nor faster than it left the muzzle, times", jump);
    check(late < 60, "nothing flies longer than a minute, s", late);
    check(least > 0, "    or no time at all", least);
    int glance = 0;
    double high = 0, far = 0, first = 0;
    for (uint32_t h = 0; h < 4000; ++h) {
        glance += glances(Arm::Mg34, 400, h);
        Bounce b;
        if (bounceOf(h, 0.001f, b)) first = std::max(first, double(std::hypot(b.ahead, b.side)));
        for (float t = 0; bounceOf(h, t, b); t += 0.05f) high = std::max(high, double(b.up)), far = std::max(far, double(std::hypot(b.ahead, b.side)));
    }
    check(within(glance, 700, 1050), "a fifth of the flat bullets that miss glance off, of 4,000", glance);
    check(first < 0.5 && high < 150 && far < 300, "    from where they struck, and not out of the world, m", far);
}

void riding() {
    using namespace physics;
    Chassis tank{.front = 1.9f, .rear = -1.9f, .half = 1.2f, .tall = 2.4f, .tracks = true, .tonnes = 18};
    auto flat = [](float, float) { return 100.0f; };
    Stand s = standOf(tank, {5, 7, 0.4f}, 1, flat);
    check(std::fabs(s.z - 100) < 1e-4f && std::fabs(s.nx) < 1e-5f && std::fabs(s.ny) < 1e-5f, "on level ground it stands level", s.z);
    auto hill = [](float x, float y) { return 0.2f * x - 0.1f * y; };
    s = standOf(tank, {5, 7, 0.4f}, 1, hill);
    const float l = std::sqrt(1 + 0.04f + 0.01f);
    check(std::fabs(s.nx + 0.2f / l) < 1e-4f && std::fabs(s.ny - 0.1f / l) < 1e-4f && std::fabs(s.z - 0.3f) < 1e-3f, "on a slope it leans with it", s.nx);
    // Over broken ground nothing it stands on is buried by more than a hand, nor hangs in the air all round.
    double deep = 0, hang = 0;
    auto rough = [](float x, float y) { return 0.35f * std::sin(x * 1.1f) + 0.3f * std::cos(y * 0.9f + x * 0.4f); };
    for (int k = 0; k < 4000; ++k) {
        const Pose p{float(k) * 0.37f, float(k) * 0.11f, float(k) * 0.021f};
        s = standOf(tank, p, 1, rough);
        double most = -1e9, least = 1e9;
        for (float x : {tank.front, 0.0f, tank.rear}) for (float y : {tank.half, -tank.half}) {
            const float u = p.x + std::cos(p.yaw) * x - std::sin(p.yaw) * y, v = p.y + std::sin(p.yaw) * x + std::cos(p.yaw) * y, nz = std::sqrt(1 - s.nx * s.nx - s.ny * s.ny);
            const double under = rough(u, v) - (s.z - (s.nx * (u - p.x) + s.ny * (v - p.y)) / nz);
            most = std::max(most, under), least = std::min(least, under);
        }
        deep = std::max(deep, most), hang = std::min(hang, most);
    }
    check(deep < 0.08, "on broken ground no track is buried deeper than, m", deep);
    check(hang > -0.01, "    and it always touches somewhere", hang);
    // Springs.
    const Push stop{0.4f, 0.8f, -3, 0};
    const Lean dip = swing(tank, {&stop, 1}, {});
    check(dip.up < -0.005f && dip.up > -0.11f, "braking, the nose goes down, degrees", dip.up * 57.3);
    const Push old{12, 0.8f, -3, 0};
    check(std::fabs(swing(tank, {&old, 1}, {}).up) < 1e-4f, "    and ten seconds later it stands still");
    const Kick shot{0.12f, -kickOf(0.075f, 385, 6.8f, 18), 0};
    check(swing(tank, {}, {&shot, 1}).up < -0.001f || swing(tank, {}, {&shot, 1}).up > 0.001f, "firing rocks it, degrees", swing(tank, {}, {&shot, 1}).up * 57.3);
    const Lean level[kLooks] = {{0.1f}, {0.1f}, {0.1f}, {0.1f}, {0.1f}}, crest[kLooks] = {{0.1f}, {0}, {0}, {0}, {0}};
    check(std::fabs(follow(tank, level).up) < 1e-5f, "on an even slope the body lies as the tracks do", follow(tank, level).up);
    check(follow(tank, crest).up < -0.05f, "where the slope begins it comes after them", follow(tank, crest).up);
    // Speeding up.
    double worst = 0, was = 0;
    for (int k = 0; k <= 1000; ++k) { const double u = eased(float(k) / 1000, 0.2f, 0.3f); worst = std::max(worst, was - u), was = u; }
    check(worst <= 0 && std::fabs(was - 1) < 1e-6 && eased(0, 0.2f, 0.3f) == 0 && std::fabs(eased(0.5f, 0, 0) - 0.5f) < 1e-6f, "it sets off and stops gently, and gets there in time", was);
    // A gun behind a lorry round a bend of 12 m: its pole points at the hook, and it cuts the corner.
    Chassis lorry{.front = 2.2f, .rear = -1.6f, .hitch = -2.6f, .steers = true}, gun{.front = 0.1f, .rear = -0.1f, .hitch = 2.7f};
    const Pose at{12, 0, 1.5708f}, hook = hookOf(lorry, at, 1);
    const Pose behind = drawn(gun, {12 * std::cos(-0.44f), 12 * std::sin(-0.44f), 1.13f}, hook.x, hook.y, 1);
    const float back = std::hypot(behind.x + std::cos(behind.yaw) * gun.hitch - hook.x, behind.y + std::sin(behind.yaw) * gun.hitch - hook.y);
    check(back < 1e-3f && behind.yaw < 1.5f && behind.yaw > 0.9f, "a gun hangs on its hook and points at it, degrees behind the lorry", (1.5708 - behind.yaw) * 57.3);
    check(std::fabs(steerOf(lorry, 1 / 12.0f, 1) - std::atan(3.8f / 12)) < 1e-4f && steerOf(tank, 1, 1) == 0, "the lorry's front wheels, degrees", steerOf(lorry, 1 / 12.0f, 1) * 57.3);
}

void driving() {
    using namespace physics;
    // A farmyard: houses with gaps between them. The guide is a coarse way round, as Land::route gives it.
    struct House { float x, y, l, w; } houses[] = {{30, 0, 6, 4}, {30, 16, 6, 4}, {55, 6, 5, 5}};
    const Room room = [&](float x, float y, float cap) {
        float c = cap;
        for (auto& h : houses) { const float a = std::fabs(x - h.x) - h.l, b = std::fabs(y - h.y) - h.w; c = std::min(c, std::hypot(std::max(a, 0.0f), std::max(b, 0.0f)) + std::min(std::max(a, b), 0.0f)); }
        return c;
    };
    const Driver lorry{.bend = 7.5f, .half = 1.25f}, tank{.bend = 3, .spins = true, .half = 1.3f};
    int hit = 0, off = 0, jerk = 0, sharp = 0, skid = 0, wrong = 0;
    double longest = 0;
    Drive way;
    for (int k = 0; k < 720; ++k) for (const Driver* d : {&lorry, &tank}) {
        const Pose from{0, 8, float(k % 72) * 0.0873f};
        const float facing = float(k / 72) * 0.628f;
        const std::vector<Point2> guide{{0, 8}, {20, 8}, {40, 8}, {46, 14}, {58, 16}, {80, 8}};
        plan(*d, from, guide, true, facing, room, way);
        const Pose a = way.pose(0), z = way.pose(way.length);
        off += std::hypot(a.x - from.x, a.y - from.y) > 1e-3f || std::fabs(std::remainder(a.yaw - from.yaw, 6.28318f)) > 1e-3f || std::hypot(z.x - 80, z.y - 8) > 1e-2f;
        wrong += d->spins && std::fabs(std::remainder(z.yaw - facing, 6.28318f)) > 0.02f;
        bool in = false;
        Pose was = a;
        for (float s = 0.1f; s <= way.length; s += 0.1f) {
            const Pose p = way.pose(s);
            const float gone = std::hypot(p.x - was.x, p.y - was.y), turn = std::fabs(std::remainder(p.yaw - was.yaw, 6.28318f));
            in |= room(p.x, p.y, 1) < 0;
            jerk += gone > 0.12f, sharp += !d->spins && turn > 0.1f / 7.5f * 2.2f;
            if (gone > 0.05f) skid += std::fabs(std::remainder(std::atan2(p.y - was.y, p.x - was.x) - p.yaw, 6.28318f)) > 0.35f;
            was = p;
        }
        hit += in, longest = std::max(longest, double(way.length));
    }
    check(off == 0, "every way begins as it stands and ends in its place, of 1,440 wrong", off);
    check(wrong == 0, "    tracks face where they should", wrong);
    check(hit == 0, "    none leads through a house", hit);
    check(jerk == 0 && longest < 200, "    none jumps, or is a detour, m", longest);
    check(sharp == 0, "    no lorry bends more sharply than it can, places", sharp);
    check(skid == 0, "    and nobody slides sideways, places", skid);
}

void ground() {
    using namespace physics;
    const char* const names[] = {"Panzer I", "Panzer II", "Panzer III", "Panzer IV", "Panzer 35(t)", "Panzer 38(t)", "command tank", "TKS tankette", "armoured car", "wz. 34 car", "T-26", "BT-7", "T-34", "KV-1", "Matilda II", "Renault R35", "Renault FT", "BA-10"};
    const int cross[] = {18, 19, 20, 18, 18, 15, 18, 20, 20, 14, 16, 30, 30, 15, 14, 11, 5, 20};
    bool plain = true, falls = true;
    int i = 0;
    for (const char* n : names) {
        const int m = machineOf(n);
        plain &= m >= 0 && going(m, true, cross[i], 40, {}) == 1000 && going(m, true, cross[i], 40, {.road = true}) == 1000;
        int was = 1000;
        for (int s = 0; s <= 900; s += 10) { const int v = going(m, true, cross[i], 40, {.slope = s}); falls &= v <= was && v >= 25, was = v; }
        was = 1000;
        for (int k = 0; k <= 1000; k += 10) { const int v = going(m, true, cross[i], 40, {.mud = k}); falls &= v <= was, was = v; }
        ++i;
    }
    for (Goer g : {Goer::Foot, Goer::Rider, Goer::Team, Goer::Lorry, Goer::Halftrack}) plain &= going(g, {}) == 1000 && going(g, {.road = true}) == 1000;
    plain &= going(-1, true, 18, 40, {}) == 1000 && going(-1, false, 18, 40, {}) == 1000;
    check(plain, "on dry, level, open ground and roads everybody goes at his full pace");
    check(falls, "steeper or muddier is never faster");
    const Under hill{.slope = 100}, mud{.mud = 700}, deep{.snow = 400}, frozen{.mud = 700, .frost = 200}, wall{.slope = 700};
    printf("      thousandths:            1 in 10    mud   snow  frozen  7 in 10\n");
    auto row = [&](const char* n, auto f) { printf("      %-22s %8d %6d %6d %7d %8d\n", n, f(hill), f(mud), f(deep), f(frozen), f(wall)); };
    i = 0;
    for (const char* n : names) row(n, [&, c = cross[i++]](const Under& u) { return going(machineOf(n), true, c, 40, u); });
    row("men", [](const Under& u) { return going(Goer::Foot, u); }), row("riders", [](const Under& u) { return going(Goer::Rider, u); }), row("teams", [](const Under& u) { return going(Goer::Team, u); });
    row("lorries", [](const Under& u) { return going(Goer::Lorry, u); }), row("half-tracks", [](const Under& u) { return going(Goer::Halftrack, u); });
    check(going(Goer::Lorry, mud) < 150 && going(Goer::Foot, mud) > 600, "in deep mud lorries stick and men get through", going(Goer::Lorry, mud));
    check(30 * going(machineOf("T-34"), true, 30, 53, mud) > 27 * going(machineOf("Panzer III"), true, 20, 40, mud), "in it a T-34 is a third faster than a Panzer III, km/h", 0.03 * going(machineOf("T-34"), true, 30, 53, mud));
    check(going(machineOf("Panzer IV"), true, 18, 40, frozen) > 900, "frost makes mud a road", going(machineOf("Panzer IV"), true, 18, 40, frozen));
}

void breaking() {
    using namespace physics;
    // A village and a wood on one tile, made up here.
    const uint32_t tx = 4200, ty = 4100;
    const double side = map::tileSize(map::kThings), ox = map::kX0 + tx * side, oy = map::kY0 + ty * side;
    auto put = [&](std::vector<map::Thing>& v, map::ThingKind k, double x, double y, uint8_t turn = 0) { map::Thing t{}; t.x = uint16_t(x / side * 65535), t.y = uint16_t(y / side * 65535), t.scale = 128, t.turn = turn, t.kind = k; v.push_back(t); };
    const Harm::Load load = [&](uint32_t x, uint32_t y) {
        std::vector<map::Thing> v;
        if (x != tx || y != ty) return v;
        for (int i = 0; i < 10; ++i) put(v, map::Cottage, 200 + i * 25, 300), put(v, map::Fence, 200 + i * 25, 290);
        for (int i = 0; i < 40; ++i) for (int k = 0; k < 40; ++k) put(v, map::Pine, 500 + i * 5, 500 + k * 5);
        put(v, map::Church, 300, 400), put(v, map::Bunker, 700, 200);
        return v;
    };
    auto run = [&](Harm& h, bool wait) {
        h.burst({100, ox + 200, oy + 300, 1.4f}), h.burst({110, ox + 201, oy + 301, 1.4f}), h.burst({120, ox + 199, oy + 299, 1.4f}), h.burst({130, ox + 200, oy + 300, 1.4f});
        h.burst({105, ox + 225, oy + 300, 1.4f});
        for (int k = 0; k < 60; ++k) h.burst({200.0 + k, ox + 520 + (k * 37) % 160, oy + 520 + (k * 53) % 160, 1.4f});
        h.burst({300, ox + 700, oy + 200, 125}), h.burst({301, ox + 300, oy + 400, 0.5f});
        h.press({310, ox + 262, oy + 280, ox + 262, oy + 320, 1.2f, 9});
        for (int t = 90; t < 400; ++t) { h.step(t, load, wait); if (!wait) for (int k = 0; k < 1000000 && k < 3; ++k) h.step(t, load); }
        for (int k = 0; k < 50; ++k) h.step(400, load, true);
    };
    auto at = [&](const Harm& h, double x, double y) { for (auto& b : h.all()) if (std::hypot(b.x - ox - x, b.y - oy - y) < 0.2) return int(b.state); return 0; };
    Harm a, b;
    run(a, true), run(b, false);
    check(at(a, 200, 300) == (Ruin | Holed), "four shells into a cottage leave a ruin", at(a, 200, 300));
    check(at(a, 225, 300) == Holed, "    one makes a hole in the next", at(a, 225, 300));
    check(at(a, 425, 300) == 0 && at(a, 700, 200) == 0 && !(at(a, 300, 400) & Ruin), "    others stand, and so does a bunker under a heavy bomb");
    check(at(a, 262, 290) == 0 && at(a, 250, 290) == 0, "a tank that passes a fence leaves it alone", at(a, 250, 290));
    Harm c;
    c.press({10, ox + 251, oy + 280, ox + 251, oy + 299, 1.2f, 9}), c.step(20, load, true);
    check(at(c, 250, 290) == Flat, "    and one that drives over it flattens it", at(c, 250, 290));
    int down = 0, torn = 0;
    for (auto& o : a.all()) down += (o.state & Flat) != 0, torn += (o.state & Torn) != 0;
    check(within(down + torn, 15, 200) && torn && down, "sixty shells in a pine wood fell or tear so many trees", down + torn);
    bool same = a.all().size() == b.all().size();
    for (auto& o : a.all()) same &= at(b, o.x - ox, o.y - oy) == o.state;
    check(same, "the same, whenever the houses came to be known", double(b.all().size()));
    std::vector<map::Thing> things = load(tx, ty).things;
    a.wear(tx, ty, things);
    int gone = 0, holed = 0;
    for (auto& t : things) gone += t.scale == 0, holed += t.state == Holed;
    int want = 0;
    for (auto& o : a.all()) want += o.state != 0;
    check(gone == want && holed >= 1, "the map gives up what is drawn as broken", gone);
    {   // The same shells backwards, in silence, by somebody who comes a day later.
        std::vector<Burst> fell;
        for (int k = 0; k < 400; ++k) fell.push_back({double(k), ox + 180 + (k * 71) % 640, oy + 180 + (k * 97) % 560, k % 5 ? 0.65f : 1.4f, uint32_t(k + 1)});
        Harm seen, late;
        for (auto& p : fell) seen.burst(p);
        for (int t = 0; t < 400; ++t) seen.step(t, load, true);
        for (size_t k = fell.size(); k-- > 0;) late.past(fell[k]);
        late.step(90000, load, true);
        auto of = [](const Harm& h) { std::vector<std::tuple<double, double, int, float, int32_t>> v; for (auto& o : h.all()) v.push_back({o.x, o.y, o.state, o.state & (Torn | Flat) ? o.turn : 0, o.sum}); std::sort(v.begin(), v.end()); return v; };
        const auto x = of(seen), y = of(late);
        check(x == y && x.size() > 30 && late.idle(), "who comes later finds the same ruins as he who watched: things broken", double(x.size()));
        check(late.falls().empty() && !seen.falls().empty(), "    and hears nothing of it");
        Harm slow;                                              // a little at a time
        for (auto& p : fell) slow.past(p);
        int steps = 0;
        while (!slow.idle() && ++steps < 200000) { slow.step(90000, load, false, 0.01); if (steps % 100 == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
        check(of(slow) == x, "    also if it is worked out bit by bit, steps", steps);
    }
    a.clear();
    for (int i = 0; i < 9; ++i) a.press({10, ox + 201 + i * 25, oy + 280, ox + 201 + i * 25, oy + 299, 1.2f, 9});
    a.step(20, load, true);
    Harm back;
    const std::vector<uint8_t> file = a.save();
    check(back.load(file) && back.all().size() == a.all().size() && a.all().size() == 9, "a saved war has its flattened fences again", double(back.all().size()));
    for (int k = 0; k < 9; ++k) back.step(500, load, true);
    bool alike = back.save() == file;
    for (auto& o : back.all()) alike &= o.sure;
    check(alike, "    and to the last bit");
    std::vector<uint8_t> cut(file.begin(), file.end() - 1);
    check(!back.load(cut) && back.all().size() == a.all().size(), "    but not from a damaged file");
    Harm moved;
    moved.load(file);
    for (int k = 0; k < 9; ++k) moved.step(500, [&](uint32_t x, uint32_t y) { std::vector<map::Thing> v = load(x, y).things; for (auto& t : v) t.x = uint16_t(t.x + 200); return v; }, true);
    int still = 0;
    for (auto& o : moved.all()) still += o.state != 0;
    check(still == 0, "    and what the map has no more is forgotten", still);
    Harm f;
    f.burn({50, ox + 325, oy + 300, 120}), f.step(60, load, true);
    int lit = 0, ash = 0;
    for (auto& o : f.all()) lit += o.lit > 0;
    f.step(60000, load, true);
    for (auto& o : f.all()) ash += (o.state & Burnt) != 0;
    for (int k = 0; k < 40; ++k) f.step(60000 + 9000 * k, load, true);
    lit = ash = 0;
    for (auto& o : f.all()) lit += o.lit > 0, ash += (o.state & Burnt) != 0;
    check(lit > 2 && ash == lit, "a village that burns is burnt when it is out, houses", ash);
    {   // A street of thatch, and a yard with three barns: how far it goes, and that nobody need watch.
        auto village = [&](uint32_t x, uint32_t y) {
            std::vector<map::Thing> v;
            if (x == tx && y == ty) for (int i = 0; i < 40; ++i) put(v, map::Cottage, 60 + i * 16, 300, 64), put(v, map::Barn, 60 + i * 16, 330), put(v, map::Tenement, 60 + i * 16, 700);
            return v;
        };
        auto burnt = [&](float wind, float rain, int steps, double row) {
            Harm h;
            h.air = [=](double, double, double) { return Harm::Air{wind, 0, rain, 0}; };
            h.burn({100, ox + 100, oy + row, 20});
            for (int k = 1; k <= steps; ++k) for (int q = 0; q < 2; ++q) h.step(100 + 86400.0 * k / steps, village, true);
            std::vector<std::pair<double, double>> at;
            for (auto& o : h.all()) if (o.lit > 0) at.push_back({o.x, o.lit});
            std::sort(at.begin(), at.end());
            return at;
        };
        const auto still = burnt(0, 0, 1, 315), storm = burnt(14, 0, 1, 315), wet = burnt(14, 3, 1, 315), town = burnt(6, 0, 1, 700);
        printf("      houses burnt: calm %zu, storm %zu, storm with rain %zu; in a town of brick %zu\n", still.size(), storm.size(), wet.size(), town.size());
        check(storm.size() > still.size() && wet.size() < storm.size() && still.size() < 30 && storm.size() >= 8, "fire goes with the wind and hates the rain", double(storm.size()));
        check(storm == burnt(14, 0, 700, 315), "    the same whether anybody watched or not");
    }
}
void record() {
    using namespace physics;
    bool inside = true, alike = true;
    int one[8] = {}, pits[4] = {};
    for (int k = 0; k < 4; ++k) for (int n = 0; n < 4000; ++n) {
        Mark m;
        m.cx = 64123, m.cy = 57001 + n % 7, m.kind = uint8_t(k), m.n = uint16_t(n);
        Strike a[5], b[5];
        const int c = strikesOf(m, a);
        strikesOf(m, b);
        const double x = a[0].x - cornerOf(m.cx, false), y = a[0].y - cornerOf(m.cy, true);
        inside &= x >= 0 && y >= 0 && x < 64 && y < 64 && cellOf(a[0].x, false) == m.cx && cellOf(a[0].y, true) == m.cy && c == (k == 3 ? 5 : 1);
        for (int q = 0; q < c; ++q) alike &= a[q].x == b[q].x && a[q].kilos == b[q].kilos;
        ++one[int(x / 8)], pits[k] += craterOf(m, 0, a[0].kilos) > 0;
    }
    check(inside && alike, "a shell of the record falls in its cell, and always at the same place");
    check(*std::min_element(one, one + 8) > 1800 && *std::max_element(one, one + 8) < 2200, "    all over it alike", *std::min_element(one, one + 8));
    check(pits[0] > 1200 && pits[0] < 2000 && pits[1] == 4000 && pits[3] == 4000, "    light ones often only scratch the turf", pits[0]);
}
void earth() {
    using namespace physics;
    const double x = 12345.6, y = -23456.7;
    Earth e;
    e.init(512);
    e.look(x, y);
    std::vector<Dig> pits;
    for (int k = 0; k < 400; ++k) pits.push_back({.x = x + (k * 37 % 113) - 56, .y = y + (k * 53 % 109) - 54, .r = 0.7f + float(k % 5) * 0.4f, .depth = 0.4f + float(k % 5) * 0.2f, .id = uint32_t(k)});
    e.set(1, pits), e.set(2, {{.x = x + 5, .y = y, .ax = 8, .r = 0.6f, .depth = 1.5f, .rim = 0.3f, .wall = 1}});
    const auto t0 = std::chrono::steady_clock::now();
    check(e.work(1e9), "sheets of 512 are filled at once, ms", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    float deepest = 0, highest = 0;
    for (double a = -20; a < 20; a += 0.1) for (double b = -20; b < 20; b += 0.1) { const float h = e.at(x + a, y + b); deepest = std::min(deepest, h), highest = std::max(highest, h); }
    check(deepest < -1.3f && deepest > -1.7f && highest > 0.05f && highest < 0.4f, "a trench of a metre and a half is as deep", double(deepest));
    check(e.at(x + 5, y) < -1.2f && e.at(x + 12, y) < -1.2f && e.at(x + 300, y) == 0, "    all along it", double(e.at(x + 12, y)));
    check(e.dug(x + 5, y, 0.5f) && !e.dug(x + 500, y, 3), "    and can be asked after");
    // Given in another order, a piece at a time, and with the sheets having wandered there from elsewhere: the same to the last value.
    Earth f;
    f.init(512);
    f.look(x - 700, y + 300), f.work(1e9);
    f.set(2, {{.x = x + 5, .y = y, .ax = 8, .r = 0.6f, .depth = 1.5f, .rim = 0.3f, .wall = 1}});
    for (size_t k = pits.size(); k-- > 0;) f.add(1, pits[k]);
    for (int k = 0; k <= 70; ++k) f.look(x - 700 + k * 10, y + 300 - k * 300.0 / 70), f.work(0.05);
    int waits = 0;
    while (!f.work(0.05)) ++waits;
    bool same = true;
    for (int l = 0; l < Earth::kLevels; ++l) same &= e.heights(l) == f.heights(l) && e.skin(l) == f.skin(l);
    check(same && f.good(0) > 50, "whichever way they came there, the sheets are the same; bits of work", waits);
    const auto tile = [](double v, double from) { return uint32_t(std::floor((v - from) / 500)); };
    const auto* q = e.quads(tile(x + 5, map::kX0), tile(y, map::kY0));
    check(q && std::any_of(q->begin(), q->end(), [](uint16_t n) { return n > 0; }), "squares with holes are known");
    {   // The sheets go wherever one looks, over America and the southern seas too: a place there once had a number below 0, wrote beside the sheets and ended the game.
        Earth far;
        far.init(512);
        bool inside = true;
        for (auto [ax, ay] : {std::pair{-6.7e6, 3.1e6}, {-7.9e6, -8.8e6}, {12.7e6, -12.7e6}, {-12.7e6, -12.7e6}, {45.4e6, 12.7e6}}) {
            far.look(ax, ay), far.work(1e9);
            for (auto& p : far.fresh()) inside &= p.x >= 0 && p.y >= 0 && p.x < 512 && p.y < 512;
        }
        check(inside && far.at(45.4e6, 12.7e6) == 0, "the sheets over America and Asia are filled within their bounds");
    }
    {   // Twenty companies that have dug in, 170 holes each, within half a kilometre.
        Earth t;
        t.init(1024), t.look(x, y), t.work(1e9);
        auto company = [&](int c, int more) { std::vector<Dig> v; for (int k = 0; k < 170 + more; ++k) v.push_back({.x = x + (c % 5) * 180 - 400 + (k * 37) % 170, .y = y + (c / 5) * 200 - 400 + (k * 61) % 120, .ax = k % 3 ? 0.0f : 2.0f, .r = 0.45f, .depth = 1.1f, .rim = 0.45f, .wall = 1, .id = uint32_t(k)}); return v; };
        using C = std::chrono::steady_clock;
        auto ms = [](C::time_point from) { return std::chrono::duration<double, std::milli>(C::now() - from).count(); };
        auto from = C::now();
        for (int c = 0; c < 20; ++c) t.set(uint64_t(c) + 9, company(c, 0));
        const double given = ms(from);
        from = C::now(), t.work(1e9);
        const double filled = ms(from);
        from = C::now(), t.set(9 + 7, company(7, 1)), t.work(1e9);
        const double one = ms(from);
        printf("      20 companies dug in: %.2f ms to take, %.1f ms to work into the sheets; one hole more %.3f ms\n", given, filled, one);
        check(one < 5, "a company that digs one hole more costs little, ms", one);
    }
    e.set(1, {}), e.set(2, {}), e.work(1e9);
    bool flat = true;
    for (int l = 0; l < Earth::kLevels; ++l) for (uint16_t h : e.heights(l)) flat &= h == 32768;
    q = e.quads(tile(x + 5, map::kX0), tile(y, map::kY0));
    check(flat && q && std::none_of(q->begin(), q->end(), [](uint16_t n) { return n > 0; }), "taken away again, the land is as it was");
}
}  // namespace

int main() {
    flights(), riding(), driving(), ground(), record(), earth(), breaking();
    printf(failures ? "%d FAILED\n" : "all well\n", failures);
    return failures != 0;
}
