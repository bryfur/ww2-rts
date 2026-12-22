// What docs/physics.md claims, as far as it needs neither map nor graphics card.
#include "flight.hpp"
#include "ride.hpp"
#include <chrono>
#include <cstdio>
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
    // From memory of handbooks, with room: leFH 18 10,675 m; 75 mm wz. 1897 8,500 to 11,000; 8 cm GrW 34 2,400; s.S. ball about 4,700; KwK 37 6,200.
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
}  // namespace

int main() {
    flights(), riding();
    printf(failures ? "%d FAILED\n" : "all well\n", failures);
    return failures != 0;
}
