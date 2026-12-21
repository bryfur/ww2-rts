#include "fire.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace sound {
namespace {
using namespace sim;
// Bursts or single rounds a minute from one weapon that has a target, averaged over a company in action. Ours: about a
// quarter of what a trained man can do, since most of a company is not shooting at any moment. The upper limits and the
// muzzle velocities they are set against are in data/sound/README.md.
struct Habit { float rate; int least, most; float speed; };     // speed: metres a second on the way, average
const Habit habits[] = {
    /* Rifle      */ {2.2f, 1, 1, 600},
    /* Mg34       */ {6, 5, 13, 600},
    /* Mg13       */ {5, 3, 8, 600},
    /* Wz30       */ {6, 6, 18, 600},
    /* Wz28       */ {6, 2, 6, 600},
    /* Hotchkiss  */ {4, 4, 10, 600},
    /* AtRifle    */ {3, 1, 1, 900},
    /* Mortar     */ {5, 1, 1, 0},                              // 81 mm: some twenty seconds in the air at any range
    /* Gun20      */ {5, 1, 4, 650},
    /* Gun37      */ {5, 1, 1, 650},
    /* Gun75Short */ {3, 1, 1, 340},
    /* Gun75      */ {4, 1, 1, 400},
    /* Gun105     */ {3, 1, 1, 360},
};
static_assert(sizeof habits / sizeof *habits == size_t(Arm::Count));

struct Dice {
    uint64_t s;
    float u() {
        s += 0x9e3779b97f4a7c15ull;
        uint64_t v = s;
        v ^= v >> 30, v *= 0xbf58476d1ce4e5b9ull, v ^= v >> 27, v *= 0x94d049bb133111ebull, v ^= v >> 31;
        return float(v >> 40) / 16777216.0f;
    }
};

// Where shells fall that were fired by the plan, at nobody seen: the objective of an attack of ours that has begun.
bool planned(const Battle& b, Side side, int battery, float& x, float& y) {
    int n = 0;
    bool any = false;
    for (const Battalion& u : b.battalions) {
        if (u.side != side || u.task < 0 || size_t(u.task) >= u.plan.size()) continue;
        const Task& t = u.plan[size_t(u.task)];
        if (t.mission != Mission::Attack || u.phase > 1) continue;
        if (++n && battery % n == 0) x = float(t.x), y = float(t.y), any = true;
    }
    return any;
}
}  // namespace

bool small(Arm a) { return a <= Arm::AtRifle; }

Arm armOf(const Weapon& w, Side side, const char* vehicle) {
    auto has = [&](const char* s) { return std::strstr(w.name, s) != nullptr; };
    bool german = side == Side::Germany;
    if (has("anti-tank rifle")) return Arm::AtRifle;
    if (has("rifle")) return Arm::Rifle;
    if (has("mortar")) return Arm::Mortar;
    if (has("machine gun")) {
        if (vehicle && std::strstr(vehicle, "TK")) return Arm::Hotchkiss;
        if (vehicle && (!std::strcmp(vehicle, "Panzer I") || std::strstr(vehicle, "command"))) return Arm::Mg13;
        if (german) return Arm::Mg34;
        return has("light") ? Arm::Wz28 : Arm::Wz30;
    }
    if (has("20 mm")) return Arm::Gun20;
    if (has("37 mm") || has("47 mm") || has("50 mm")) return Arm::Gun37;
    if (has("105 mm") || has("100 mm") || has("150 mm") || has("155 mm")) return Arm::Gun105;
    if (has("75 mm tank")) return Arm::Gun75Short;
    if (has("75 mm") || has("76 mm") || has("77 mm") || has("train")) return Arm::Gun75;
    // A weapon added later: go by what it does.
    return w.indirect ? w.range > 9000 ? Arm::Gun105 : Arm::Gun75 : w.pierce100 > 45 ? Arm::Gun75 : w.pierce100 > 15 ? Arm::Gun37 : w.soft > 0.02f ? german ? Arm::Mg34 : Arm::Wz30 : Arm::Rifle;
}

void fire(const Battle& before, const Battle& now, int index, std::vector<Shot>& out) {
    if (index < 0 || size_t(index) >= now.companies.size() || size_t(index) >= before.companies.size()) return;
    const Company &c = now.companies[size_t(index)], &old = before.companies[size_t(index)];
    if (!c.fired || now.tick == before.tick) return;
    const CompanyType& ty = types[c.type];
    const float fx = float(c.faceX) / 1000, fy = float(c.faceY) / 1000;

    // The target, or else somewhere ahead.
    float tx, ty_, reach = 1e9f;
    bool armour = false, blind = c.target < 0 || size_t(c.target) >= now.companies.size();
    if (!blind) {
        const Company& t = now.companies[size_t(c.target)];
        tx = float(t.x) / 10, ty_ = float(t.y) / 10, armour = t.vehiclesRunning() > 0;
        reach = std::hypot(tx - float(c.x) / 10, ty_ - float(c.y) / 10);
    } else if (!planned(now, c.side, index, tx, ty_)) tx = float(c.x) / 10 + fx * 3000, ty_ = float(c.y) / 10 + fy * 3000;

    auto volley = [&](Arm a, int guns, int slot, float range, float spread) {
        if (guns <= 0) return;
        const Habit& h = habits[size_t(a)];
        Dice d{now.seed * 0x9e3779b97f4a7c15ull ^ (uint64_t(now.tick) << 32) ^ (uint64_t(index) << 8) ^ uint64_t(slot)};
        const float calm = 1 - 0.75f * float(c.suppression) / 1000, phase = d.u() * 6.283f;
        const bool battery = a == Arm::Gun105 || (a == Arm::Gun75 && ty.branch == Branch::Artillery) || a == Arm::Mortar;
        float each = h.rate * calm * (c.moving ? 0.6f : 1.0f);
        int rounds = 0;
        float total = float(guns) * each;
        int n = int(total) + (d.u() < total - std::floor(total));
        float salvo = 0;
        for (int k = 0; k < n; ++k) {
            int gun = battery ? k % guns : int(d.u() * float(guns)) % guns;
            Shot s;
            if (battery) {                                      // one after the other from the flank, then all load again
                if (gun == 0) salvo = 60.0f * (float(k / guns) + 0.15f + 0.6f * d.u()) / std::max(1.0f, std::ceil(float(n) / float(guns)));
                s.at = salvo + float(gun) * (a == Arm::Mortar ? 0.9f : 0.55f) + 0.25f * d.u();
            } else {                                            // fire comes in waves: one starts, others join in
                float u = d.u();
                s.at = 60 * (u + 0.045f * std::sin(6.283f * 3 * u + phase));
            }
            s.at = std::fmod(s.at + 60, 60.0f);
            rounds = h.least + int(d.u() * d.u() * float(h.most - h.least + 1));
            // Every gun has its place in the line, the same from minute to minute.
            Dice place{uint64_t(index) * 7919 + uint64_t(slot) * 104729 + uint64_t(gun) * 1299709};
            float side = (place.u() - 0.5f) * spread, back = (place.u() - 0.5f) * 60, k1 = s.at / 60;
            float cx = float(old.x + (c.x - old.x) * k1) / 10, cy = float(old.y + (c.y - old.y) * k1) / 10;
            s.x = cx - fy * side - fx * back, s.y = cy + fx * side - fy * back;
            float gx = tx, gy = ty_;
            if (reach > range && !blind) {                      // this weapon was shooting at something nearer
                float q = 0.7f * range / reach;
                gx = cx + (tx - cx) * q, gy = cy + (ty_ - cy) * q;
            }
            float scatter = battery ? 130.0f : small(a) ? 110.0f : 40.0f;
            s.tx = gx + (d.u() + d.u() - 1) * scatter, s.ty = gy + (d.u() + d.u() - 1) * scatter;
            float dist = std::hypot(s.tx - s.x, s.ty - s.y);
            s.flight = a == Arm::Mortar ? 21.0f + 3 * d.u() : dist / h.speed * (battery && dist > 3000 ? 1.25f : 1.0f);
            s.chance = d.u(), s.arm = a, s.rounds = uint8_t(rounds), s.company = int16_t(index), s.armour = armour && !battery;
            out.push_back(s);
        }
    };

    int slot = 0;
    for (int g = 0; g < kGroups; ++g, ++slot) {
        int w = ty.group[g].weapon;
        if (w < 0 || old.arms[g] <= 0 || old.ammo[g] <= c.ammo[g]) continue;        // ammunition used tells which weapons fired
        volley(armOf(weapons[w], c.side, nullptr), old.arms[g], slot, float(weapons[w].range), 240);
    }
    for (int k = 0; k < kKinds; ++k, slot += 2) {
        int v = ty.vehicles[k].vehicle;
        if (v < 0 || old.running[k] <= 0) continue;
        const Vehicle& m = vehicles[v];
        const bool train = ty.branch == Branch::Train;
        for (int gun = 0; gun < 2; ++gun) {
            int w = gun ? m.gun : m.weapon;
            if (w < 0 || reach > float(weapons[w].range) * 1.1f) continue;
            if (!gun && armour) continue;                       // machine guns do not trouble armour
            volley(armOf(weapons[w], c.side, m.name), old.running[k] * (train && !gun ? 4 : 1), slot + gun, float(weapons[w].range), train ? 90 : 300);
        }
    }
}
}  // namespace sound
