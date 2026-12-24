// Aircraft: what another engine, other guns, more petrol, armour or bombs make of one that is known. As with tanks: an unchanged drawing is that aircraft, and only the difference is reckoned, by rules of thumb that are
// ours and were held against changes that were really made (test_arsenal): the Bf 109 from E to F, the Spitfire from I to V, the Hurricane with four cannon, the M.C. 200 made into the 202.
#include "arsenal.hpp"
#include <algorithm>
#include <cmath>

namespace arsenal {
namespace {
double fuelOf(const Frame& f) { return 9.5e-4 * f.reach * f.hp * f.engines; }        // kg
constexpr double kFuel[4] = {0.72, 1.0, 1.40, 1.75};            // small tanks, as it is, large ones, and one to drop
}  // namespace
PlaneDraft usual(const Frame& f) {
    PlaneDraft p;
    p.frame = f.id, p.engine = f.engine, p.arms = f.gun, p.bombs = int16_t(f.bombs), p.duty = uint8_t(f.duty);
    return p;
}
std::vector<const AeroEngine*> engines(const Data& d, const Frame& f) {
    std::vector<const AeroEngine*> all;
    for (auto& e : d.aero) if (e.nation == f.nation && e.hp <= f.bay && e.hp * 100 >= f.hp * 95) all.push_back(&e);
    std::stable_sort(all.begin(), all.end(), [](auto* a, auto* b) { return a->hp < b->hp; });
    const auto own = std::find_if(all.begin(), all.end(), [&](auto* e) { return e->id == f.engine; });
    if (own != all.end()) std::rotate(all.begin(), own, own + 1);
    if (all.size() > 4) all.erase(all.begin() + 1, all.end() - 3);          // its own, and the three strongest
    return all;
}
std::vector<const PlaneArms*> arms(const Data& d, const Frame& f) {
    std::vector<const PlaneArms*> all;
    for (auto& a : d.arms) if (a.nation == f.nation && (a.id == f.gun || (f.duty == Bombs) == (a.name.find("turret") != std::string::npos || a.name.find("hand") != std::string::npos)) && (f.duty == Bombs ? a.kg <= f.carries / 4 : a.name.find("turret") == std::string::npos && a.name.find("hand") == std::string::npos)) all.push_back(&a);
    return all;
}
Plane plane(const Data& d, std::string_view nation, const PlaneDraft& p) {
    Plane m;
    const Frame* F = d.frame(nation, p.frame);
    if (!F) return m;
    const Frame& f = *F;
    const AeroEngine *e0 = d.aeroOf(nation, f.engine), *e = d.aeroOf(nation, p.engine) ? d.aeroOf(nation, p.engine) : e0;
    const PlaneArms *a0 = d.armsOf(nation, f.gun), *a = d.armsOf(nation, p.arms) ? d.armsOf(nation, p.arms) : a0;
    if (!e0 || !a0) return m;
    const double tank = kFuel[std::min<int>(p.tanks, 3)], armour = p.armour == 0 ? 0 : p.armour == 1 ? 40.0 * f.crew + 20 : 40.0 * f.crew + 0.055 * f.kg;
    m.engines = f.engines, m.hp = f.hp + e->hp - e0->hp, m.crew = f.crew, m.punch = a->punch, m.bombs = p.bombs;
    m.kg = int(std::lround(f.kg + (e->kg - e0->kg) * 1.12 * f.engines + (a->kg - a0->kg) + fuelOf(f) * (std::min(tank, 1.4) - 1) * 1.1 + armour));
    const double power = double(m.hp) / f.hp, weight = double(m.kg) / f.kg, drag = 1 - 0.04 * std::max(0, a->kg - a0->kg) / 300.0 * (f.kg < 6000 ? 1 : 0.4) - (p.armour == 2 ? 0.006 : 0);
    m.speed = int(std::lround(f.speed * std::pow(power, 0.36) * std::pow(weight, -0.12) * drag));
    m.climb = std::max(10, int(std::lround(f.climb + 0.46 * (double(m.hp) * f.engines / m.kg - double(f.hp) * f.engines / f.kg) * 1000 * 1.0)));        // tenths
    const double heavy = f.bombs ? 1 - 0.22 * (p.bombs - f.bombs) / std::max(500.0, double(f.bombs)) : 1 - 0.0004 * p.bombs;
    m.reach = int(std::lround(f.reach * tank * std::pow(weight, -0.4) * std::pow(power, -0.35) * std::clamp(heavy, 0.5, 1.4) / 10)) * 10;
    m.load = int(std::lround((m.kg + p.bombs + (p.tanks == 3 ? fuelOf(f) * 0.35 : 0)) * 1000.0 / (f.kg + f.carries))), m.turns = int(std::lround(m.kg * 10.0 / f.wing));
    m.armour = p.armour == 0 ? 0 : p.armour == 1 ? 120 : 260;
    m.losses = int(std::lround(std::clamp(7 * std::pow(m.load / 850.0, 4) * (1 + 0.15 * (f.engines - 1)), 3.0, 60.0)));
    const double more = (m.hp - f.hp) * f.engines * 24.0 + a->price - a0->price + (p.tanks == 0 ? -400 : p.tanks == 2 ? 1800 : p.tanks == 3 ? 2600 : 0) + (p.armour == 1 ? 900 : p.armour == 2 ? 3500 + 0.4 * f.kg : 0);
    m.price = f.price + int(std::lround(more / 100)) * 100, m.steel = f.steel + int(std::lround((m.kg - f.kg) * 1.4 / 10)) * 10, m.aluminium = f.aluminium + int(std::lround((m.kg - f.kg - armour) * 0.7 / 10)) * 10;
    m.hours = int(std::lround(m.price / (290.0 / 208) / 100)) * 100;
    const PlaneDraft was = usual(f);
    const bool engine = e != e0, guns = a != a0, load = p.bombs != was.bombs;
    m.days = int(std::lround((50 + (engine ? 100 : 0) + (guns ? 40 : 0) + (p.tanks != 1 ? 30 : 0) + (p.armour ? 15 : 0) + (load ? 35 : 0) + (p.duty != was.duty ? 25 : 0)) * std::pow(f.kg / 3000.0, 0.2)));
    m.risk = std::clamp(int(50 + (engine ? 70 : 0) + (guns ? 25 : 0) + (load ? 20 : 0) + (p.tanks == 3 ? 25 : 0) + std::max(0, m.load - 950) * 1.5), 50, 700);
    m.from = std::max({f.from, engine ? e->from : -kNever, guns ? a->from : -kNever});
    return m;
}
std::vector<std::string> needs(const Data& d, std::string_view nation, const PlaneDraft& p) {
    std::vector<std::string> v;
    const Frame* f = d.frame(nation, p.frame);
    auto add = [&](const std::string& s) { if (!s.empty() && std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s); };
    if (f) add(f->needs);
    if (auto* e = d.aeroOf(nation, p.engine); e && f && e->id != f->engine) add(e->needs);
    if (auto* a = d.armsOf(nation, p.arms); a && f && a->id != f->gun) add(a->needs);
    return v;
}
std::string wrong(const Data& d, std::string_view nation, const PlaneDraft& p, const Plane& m) {
    const Frame* f = d.frame(nation, p.frame);
    if (!f) return "It has no airframe.";
    if (m.load > 1040) return "It would not leave the ground: " + std::to_string((m.load - 1000) / 10) + " % more than its wings bear.";
    if (p == usual(*f)) return "This is the " + f->name + " as it is. Change something.";
    return "";
}
int worth(const Plane& p, const Plane& o, int duty) {
    auto r = [](double a, double b) { return std::clamp(a / std::max(1.0, b), 0.25, 4.0); };
    const double speed = r(p.speed, o.speed), climb = r(p.climb, o.climb), punch = r(p.punch, o.punch), turns = r(o.turns, p.turns), home = r(1000 + p.armour, 1000 + o.armour), reach = r(p.reach, o.reach), bombs = r(p.bombs + 100, o.bombs + 100), fit = (100.0 - p.losses) / (100.0 - o.losses);
    const double v = duty == Fights ? std::pow(speed, 2.6) * std::pow(climb, 0.45) * std::pow(punch, 0.25) * std::pow(turns, 0.35) * std::pow(home, 0.4) : duty == Escorts ? std::pow(speed, 2.2) * std::pow(climb, 0.25) * std::pow(punch, 0.25) * std::pow(reach, 0.5) * std::pow(home, 0.5)
        : duty == Strikes ? std::pow(speed, 0.9) * std::pow(bombs, 0.35) * std::pow(punch, 0.2) * std::pow(home, 0.9) : std::pow(speed, 1.2) * std::pow(bombs, 0.45) * std::pow(reach, 0.25) * std::pow(punch, 0.1) * std::pow(home, 0.5);
    return std::clamp(int(std::lround((v * fit - 1) * 300)), -150, 200);
}
}  // namespace arsenal
