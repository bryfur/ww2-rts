#include "fire.hpp"
#include "physics/flight.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace sound {
namespace {
using namespace sim;
// Where the battle does not say (told, below): bursts or single rounds a minute from one weapon that has a target, averaged over a company in action. Ours: about a
// quarter of what a trained man can do, since most of a company is not shooting at any moment. The upper limits and the
// muzzle velocities they are set against are in data/sound/README.md.
struct Habit { float rate; int least, most; };                  // how long they fly: src/physics/flight.cpp
const Habit habits[] = {
    /* Rifle      */ {2.2f, 1, 1},
    /* Mg34       */ {6, 5, 13},
    /* Mg13       */ {5, 3, 8},
    /* Wz30       */ {6, 6, 18},
    /* Wz28       */ {6, 2, 6},
    /* Hotchkiss  */ {4, 4, 10},
    /* AtRifle    */ {3, 1, 1},
    /* Mortar     */ {5, 1, 1},
    /* Gun20      */ {5, 1, 4},
    /* Gun37      */ {5, 1, 1},
    /* Gun75Short */ {3, 1, 1},
    /* Gun75      */ {4, 1, 1},
    /* Gun105     */ {3, 1, 1},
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

// How many rounds these weapons fire in the beat that ends with `b`, by the rules of battle; -1 where they do not say yet.
template <class B> int told(const B& b, int company, int slot) {
    if constexpr (requires { b.rounds(company, slot); }) return b.rounds(company, slot);
    else return -1;
}
}  // namespace

float share(double times) { return times > 1 ? float(std::pow(times, -0.45)) : 1.0f; }
bool small(Arm a) { return a <= Arm::AtRifle; }

Arm armOf(const Weapon& w, Side side, const char* vehicle) { return armOf(w, side == Side::Germany ? "Germany" : "Poland", vehicle); }
Arm armOf(const Weapon& w, const std::string& country, const char* vehicle) {
    auto has = [&](const char* s) { return std::strstr(w.name, s) != nullptr; };
    // Whose machine gun it is: the MG 34 runs half as fast again as the others; those of France, Italy and Spain are the slowest.
    const bool german = country == "Germany", slow = country == "France" || country == "Italy" || country == "Spain";
    if (has("anti-tank rifle")) return Arm::AtRifle;
    if (has("rifle")) return Arm::Rifle;
    if (has("mortar")) return Arm::Mortar;
    if (has("machine gun")) {
        if (has("tankette")) return Arm::Hotchkiss;
        if (vehicle && std::strstr(vehicle, "TK")) return Arm::Hotchkiss;
        if (vehicle && (!std::strcmp(vehicle, "Panzer I") || std::strstr(vehicle, "command"))) return Arm::Mg13;
        if (german) return Arm::Mg34;
        return has("light") ? Arm::Wz28 : slow ? Arm::Hotchkiss : Arm::Wz30;
    }
    if (has("20 mm")) return Arm::Gun20;
    if (has("37 mm") || has("47 mm") || has("50 mm")) return Arm::Gun37;
    if (has("105 mm") || has("100 mm") || has("150 mm") || has("155 mm")) return Arm::Gun105;
    if (has("75 mm tank")) return Arm::Gun75Short;
    if (has("75 mm") || has("76 mm") || has("77 mm") || has("train")) return Arm::Gun75;
    // A weapon added later: go by what it does.
    return w.indirect ? w.range > 9000 ? Arm::Gun105 : Arm::Gun75 : w.pierce100 > 45 ? Arm::Gun75 : w.pierce100 > 15 ? Arm::Gun37 : w.soft > 0.02f ? german ? Arm::Mg34 : Arm::Wz30 : Arm::Rifle;
}

void fire(const Battle& before, const Battle& now, int index, std::vector<Shot>& out, const std::string& of) {
    if (index < 0 || size_t(index) >= now.companies.size() || size_t(index) >= before.companies.size()) return;
    const Company &c = now.companies[size_t(index)], &old = before.companies[size_t(index)];
    const int from = before.seconds(), to = now.seconds();
    if (!c.fired || to <= from) return;
    const CompanyType& ty = types[c.type];
    const std::string country = !of.empty() ? of : c.side == Side::Germany ? "Germany" : "Poland";
    const float fx = float(c.faceX) / 1000, fy = float(c.faceY) / 1000;

    // The target, or else somewhere ahead.
    float tx, ty_, reach = 1e9f;
    bool armour = false, blind = c.target < 0 || size_t(c.target) >= now.companies.size();
    if (!blind) {
        const Company& t = now.companies[size_t(c.target)];
        tx = float(t.x) / 10, ty_ = float(t.y) / 10, armour = t.vehiclesRunning() > 0;
        reach = std::hypot(tx - float(c.x) / 10, ty_ - float(c.y) / 10);
    } else tx = float(c.x) / 10 + fx * 3000, ty_ = float(c.y) / 10 + fy * 3000;

    if (c.aimed) tx = float(c.aimX), ty_ = float(c.aimY), reach = 1e9f, blind = true, armour = false;        // a battery firing where it was told

    // Every gun has a timetable for each minute of the clock that depends on nothing else; how hard pressed the company is only
    // decides which of its rounds are fired. So a minute asked for beat by beat has the shots of the minute asked for as a whole.
    // Where the battle says how many rounds are fired, that many are: the timetable says when, by whom and in what bursts.
    struct Due { float due; Shot s; };
    std::vector<Due> list;
    auto volley = [&](Arm a, int guns, int slot, float range, float spread, bool vehicle, int group, int said) {
        if (guns <= 0 || !said) return;
        const Habit& h = habits[size_t(a)];
        const float calm = (1 - 0.75f * float(c.suppression) / 1000) * (c.moving ? 0.6f : 1.0f);
        const bool battery = a == Arm::Gun105 || (a == Arm::Gun75 && ty.branch == Branch::Artillery) || a == Arm::Mortar;
        const float beats = float(to - from) / 10, mean = float(h.least) + float(h.most - h.least) / 3;
        const float each = said < 0 ? h.rate * calm : float(said) * 6 / (float(guns) * mean);      // times a minute that a gun fires
        // A battery keeps its salvos and leaves rounds out; the others have more places in the timetable than they need.
        const bool counted = said > 0 && !battery;
        const float need = each * float(guns) / 6;              // in ten seconds; and as many again as chance may ask for
        const int turns = counted ? std::clamp(int(each + (3 * std::sqrt(need) + 3) * 6 / float(guns)) + 1, 2, 15) : int(std::ceil(h.rate));
        list.clear();
        for (int minute = from / 60; minute * 60 < to; ++minute) {
            const uint64_t key = now.seed * 0x9e3779b97f4a7c15ull ^ (uint64_t(minute) << 32) ^ (uint64_t(index) << 8) ^ uint64_t(slot);
            Dice all{key};
            const float phase = all.u() * 6.283f;
            float salvo[16];
            for (int k = 0; k < turns; ++k) salvo[k] = 60 * (float(k) + 0.15f + 0.6f * all.u()) / float(turns);
            for (int gun = 0; gun < guns; ++gun) for (int k = 0; k < turns; ++k) {
                Dice d{key ^ (uint64_t(gun * 16 + k + 1) * 0xd1342543de82ef95ull)};
                const float u = d.u(), due = d.u();
                // A battery fires one after the other from the flank, then all load again. Other fire comes in waves: one starts, others join in.
                float t = battery ? salvo[k] + float(gun) * (a == Arm::Mortar ? 0.9f : 0.55f) + 0.25f * u : 60 * (u + 0.045f * std::sin(6.283f * 3 * u + phase));
                t = std::fmod(t + 60, 60.0f) + float(minute * 60 - from);
                if (t < 0 || t >= float(to - from) || (!counted && due * float(turns) >= each)) continue;
                Shot s;
                s.at = t;
                const int rounds = h.least + int(d.u() * d.u() * float(h.most - h.least + 1));
                // Every gun has its place in the line, the same from minute to minute.
                Dice place{uint64_t(index) * 7919 + uint64_t(slot) * 104729 + uint64_t(gun) * 1299709};
                float side = (place.u() - 0.5f) * spread, back = (place.u() - 0.5f) * 60, k1 = s.at / float(to - from);
                float cx = float(old.x + (c.x - old.x) * k1) / 10, cy = float(old.y + (c.y - old.y) * k1) / 10;
                s.x = cx - fy * side - fx * back, s.y = cy + fx * side - fy * back;
                float gx = tx, gy = ty_;
                if (reach > range && !blind) {                  // this weapon was shooting at something nearer
                    float q = 0.7f * range / reach;
                    gx = cx + (tx - cx) * q, gy = cy + (ty_ - cy) * q;
                }
                float scatter = battery ? 130.0f : small(a) ? 110.0f : 40.0f;
                s.tx = gx + (d.u() + d.u() - 1) * scatter, s.ty = gy + (d.u() + d.u() - 1) * scatter;
                float dist = std::hypot(s.tx - s.x, s.ty - s.y);
                s.flight = physics::flightOf(a, dist).seconds;
                s.chance = d.u(), s.arm = a, s.rounds = uint8_t(rounds), s.company = int16_t(index), s.armour = armour && !battery, s.smoke = c.aimSmoke && battery, s.vehicle = vehicle, s.group = int8_t(group), s.gun = uint8_t(gun);
                if (counted) list.push_back({due, s}); else out.push_back(s);
            }
        }
        if (!counted) return;
        std::sort(list.begin(), list.end(), [](const Due& p, const Due& q) { return p.due != q.due ? p.due < q.due : p.s.at < q.s.at; });
        // The last burst is longer than what is left: it falls to chance, so that over the minutes the sum is right.
        float left = float(said) * beats;
        for (const Due& o : list) {
            const float n = float(o.s.rounds);
            if (left <= 0 || (left < n && std::fmod(o.s.chance * 8, 1.0f) * n >= left)) break;
            out.push_back(o.s), left -= n;
        }
    };
    // Which weapons fire: those that have used ammunition, which is counted once a minute, or have something in the air.
    auto fires = [&](int weapon, int store) {
        if (old.ammo[store] > c.ammo[store]) return true;
        for (const Battle* b : {&before, &now}) for (const Volley& v : b->volleys) if (v.shooter == index && v.weapon == weapon) return true;
        return false;
    };

    int slot = 0;
    for (int g = 0; g < kGroups; ++g, ++slot) {
        int w = ty.group[g].weapon;
        const bool smoke = g == 0 && c.aimed && c.aimSmoke;     // is laid, not aimed
        const int said = smoke ? -1 : told(now, index, g);
        if (w < 0 || old.arms[g] <= 0 || (said < 0 && !smoke && !fires(w, g))) continue;
        volley(armOf(weapons[w], country, nullptr), old.arms[g], slot, float(weapons[w].range), 240, false, g, said);
    }
    for (int k = 0; k < kKinds; ++k, slot += 2) {
        int v = ty.vehicles[k].vehicle;
        if (v < 0 || old.running[k] <= 0) continue;
        const Vehicle& m = vehicles[v];
        const bool train = ty.branch == Branch::Train;
        for (int gun = 0; gun < 2; ++gun) {
            int w = gun ? m.gun : m.weapon;
            const int said = told(now, index, kGroups + 2 * k + gun);
            if (w < 0 || (said < 0 && !fires(w, gun))) continue;        // vehicles keep count too: machine guns, then guns
            volley(armOf(weapons[w], country, m.name), old.running[k] * (train && !gun ? 4 : 1), slot + gun, float(weapons[w].range), train ? 90 : 300, true, k, said);
        }
    }
}
}  // namespace sound
