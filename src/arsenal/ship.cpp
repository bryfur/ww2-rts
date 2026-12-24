// Ships: what a few choices weigh, cost and take. The parts are weighed one by one (hull, engines, plates, turrets, what is on deck) and the ship is made so long that she carries them; then once more, because a longer
// ship needs more of each. The sizes are ours, chosen so that ships that were built come out as they were (test_arsenal: Bismarck, King George V, Scharnhorst, Admiral Hipper, Southampton, Type 1936, Tribal, a Flower, VII C, IX, T, Ark Royal).
#include "arsenal.hpp"
#include <algorithm>
#include <cmath>

namespace arsenal {
namespace {
struct Of {                                                     // a kind of ship
    double hull, slim, coefficient, engine, plates, price;      // the hull's part of her tons; length to beam; of the Admiralty's formula; kilograms a horsepower; how much of the armour is not in belt and deck; Reichsmark for a kilogram of hull
    int cruise, range, days, tons;                              // knots; sea miles; days for so many tons, in Britain
    double grows;                                               // with the tons
};
const Of kOf[kShipKinds] = {
    {0.335, 7.1, 250, 20, 1.34, 2.4, 16, 8000, 1440, 36000, 0.35}, {0.44, 8.2, 262, 20, 1.15, 2.2, 16, 8500, 1140, 22000, 0.35}, {0.49, 9.6, 175, 19, 1.25, 3.0, 15, 8000, 1200, 10500, 0.40}, {0.45, 9.8, 205, 19, 1.25, 3.0, 14, 7000, 900, 8000, 0.30},
    {0.44, 10.4, 176, 11.5, 1.0, 3.6, 15, 5300, 660, 1800, 0.35}, {0.60, 10.5, 158, 39, 1.0, 5.2, 10, 8500, 540, 1000, 0.45}, {0.56, 6.6, 166, 100, 1.0, 1.0, 12, 3500, 250, 950, 0.45}};
int flakOf(int kind, int much) { static const int n[kShipKinds][3] = {{24, 54, 92}, {40, 72, 110}, {26, 52, 80}, {18, 30, 55}, {5, 11, 19}, {1, 1, 3}, {2, 4, 8}}; return n[kind][std::clamp(much, 0, 2)]; }
int hears(int kind, int much) { static const int n[kShipKinds][3] = {{0, 0, 1}, {0, 0, 1}, {0, 1, 2}, {0, 1, 2}, {1, 3, 4}, {0, 0, 0}, {2, 4, 5}}; return n[kind][std::clamp(much, 0, 2)]; }
}  // namespace

int slipOf(int kind, int tons) { return ((kind == Battleship || kind == Carrier) && tons > 15000) || tons > 14500 ? 0 : kind == HeavyCruiser || kind == LightCruiser || tons > 3800 ? 1 : 2; }
Bounds bounds(int kind) {
    static const Bounds b[kShipKinds] = {{{2, 4}, {200, 400}, {21, 34}, {0, 0}, {0, 0}}, {{4, 10}, {0, 140}, {17, 34}, {0, 0}, {2, 9}}, {{3, 5}, {25, 200}, {28, 36}, {0, 12}, {0, 0}}, {{3, 5}, {0, 140}, {28, 38}, {0, 12}, {0, 0}},
        {{2, 5}, {0, 0}, {27, 39}, {0, 10}, {0, 0}}, {{0, 1}, {0, 0}, {13, 22}, {2, 10}, {0, 0}}, {{1, 3}, {0, 0}, {14, 24}, {0, 0}, {0, 0}}};
    return b[std::clamp(kind, 0, kShipKinds - 1)];
}
std::vector<const ShipGun*> guns(const Data& d, std::string_view nation, int kind) {
    static const int from[kShipKinds][2] = {{270, 500}, {99, 160}, {175, 210}, {125, 160}, {99, 155}, {75, 110}, {75, 131}};
    std::vector<const ShipGun*> all;
    for (auto& g : d.turrets) if (g.nation == nation && g.calibre >= from[kind][0] && g.calibre <= from[kind][1] && !(kind == Destroyer && g.barrels > 2) && !(kind == LightCruiser && g.barrels < 2) && !(kind >= Submarine && g.barrels > 1) && !(kind == Carrier && g.barrels > 2)) all.push_back(&g);
    return all;
}
ShipDraft usual(const Data& d, std::string_view nation, int kind) {
    ShipDraft s;
    s.kind = uint8_t(kind);
    static const struct { int turrets, belt, knots, tubes, planes; } u[kShipKinds] = {{3, 330, 29, 0, 0}, {8, 90, 31, 0, 5}, {4, 80, 32, 6, 0}, {4, 100, 32, 6, 0}, {4, 0, 36, 8, 0}, {1, 0, 17, 5, 0}, {1, 0, 16, 0, 0}};
    s.turrets = uint8_t(u[kind].turrets), s.belt = int16_t(u[kind].belt), s.knots = int16_t(u[kind].knots), s.tubes = uint8_t(u[kind].tubes), s.planes = uint8_t(u[kind].planes);
    const auto all = guns(d, nation, kind);
    // The guns her navy gives such ships: of destroyers near 12.5 cm, one by one; of battleships the second heaviest it has, and as many turrets as make eight or nine of them.
    const ShipGun* g = nullptr;
    for (auto* o : all) if (kind == Destroyer ? !g || std::abs(o->calibre - 125) + o->barrels * 4 < std::abs(g->calibre - 125) + g->barrels * 4 : !g) g = o;
    if (kind == Battleship && all.size() > 1) g = all[1];
    if (g) { s.gun = g->name; if (kind == Battleship) s.turrets = uint8_t(std::clamp((9 + g->barrels / 2) / g->barrels, 2, 4)); else if (kind == Destroyer && g->barrels > 1) s.turrets = 2; }
    return s;
}

Vessel vessel(const Data& d, std::string_view nation, const ShipDraft& s) {
    Vessel v;
    const int kind = std::clamp<int>(s.kind, 0, kShipKinds - 1);
    const Of& o = kOf[kind];
    const ShipGun* g = d.turret(nation, s.gun);
    const NavyFacts& n = d.navy(nation);
    v.kind = kind, v.knots = s.knots, v.belt = s.belt, v.cruise = o.cruise;
    v.deck = kind == Battleship ? s.belt * 27 / 100 : kind == Carrier ? s.belt * 7 / 10 : kind <= LightCruiser ? s.belt * 4 / 10 : 0;
    v.flak = flakOf(kind, s.flak), v.asw = hears(kind, s.asw), v.tubes = s.tubes, v.planes = s.planes * 10;
    v.guns = g ? g->barrels * s.turrets : 0, v.calibre = v.guns ? g->calibre : 0, v.reach = v.guns ? g->range : 0;
    if (kind == Battleship) v.second = 12, v.secondCalibre = 150;
    v.torpedoes = kind == Submarine ? s.tubes * 29 / 10 : s.tubes;
    static const double reach[] = {0.55, 1.0, 1.6};
    const double far = reach[std::min<int>(s.reach, 2)];
    v.range = int(std::lround((kind == Destroyer ? n.reach : o.range) * far / 50)) * 50;
    // What does not depend on her size: turrets, guns against aircraft, tubes, aircraft with their hangar and petrol, gear against submarines.
    const double fixed = (g ? g->tonnes * s.turrets : 0) + v.flak * (kind <= LightCruiser ? 9.0 : 5.5) + s.tubes * (kind == Submarine ? 34.0 : 9.5) + v.planes * 70.0 + v.asw * (kind == Destroyer ? 16.0 : 11.0) + (v.second ? 950.0 : 0);
    double tons = std::max(400.0, fixed * 3), length = 0, beam = 0, deep = 0, steel = 0, shaft = 0, plates = 0;
    for (int i = 0; i < 40; ++i) {
        const double full = tons * (kind == Submarine ? 1.13 : kind == Destroyer ? 1.35 : kind == Escort ? 1.25 : 1.17) + (kind == Submarine ? 0 : tons * 0.05 * (far - 1)), third = std::cbrt(full);
        length = third * (kind == Submarine ? 7.3 : (kind == HeavyCruiser || kind == LightCruiser ? 5.6 : kind == Carrier ? 5.7 : kind == Battleship ? 4.95 : 5.15) + 0.09 * s.knots - 0.02 * third), beam = length / o.slim, deep = full / (length * beam * (kind == Submarine ? 0.62 : 0.55) * 1.025);
        shaft = third * third * std::pow(double(s.knots), 3) / o.coefficient * 1.0;
        const double engine = shaft * o.engine / 1000;
        plates = kind <= LightCruiser ? (0.60 * length * (kind == Battleship ? 6.6 : kind == Carrier ? 4.2 : 3.9) * 2 * s.belt / 1000 + (kind == Carrier ? 0.75 : 0.66) * length * beam * 0.82 * v.deck / 1000) * 7.85 * o.plates : 0;
        const double hull = tons * o.hull * (1 + 0.05 * (far - 1)), rest = hull + engine + plates + fixed + (kind == Submarine ? 40.0 * (far - 1) : 0) + tons * (kind == Destroyer ? 0.10 : kind == Submarine ? 0.02 : 0.055);
        steel = hull + engine * 0.7 + plates;
        if (std::abs(rest - tons) < 0.5) break;
        tons += (rest - tons) * 0.6;
        tons = std::clamp(tons, 250.0, 120000.0);
    }
    const int step = tons > 10000 ? 100 : 10;
    v.tons = int(std::lround(tons / step)) * step, v.length = int(std::lround(length)), v.beam = std::max(4, int(std::lround(beam))), v.draught = int(std::lround(deep * 10)), v.shaft = int(std::lround(shaft / 100)) * 100;
    v.steel = int(std::lround(steel * 1.25 / 10)) * 10;         // what is cut away
    v.price = int(std::lround(tons * o.hull * o.price + shaft * o.engine / 1000 * 8.2 * (kind == Escort ? 0.25 : 1) + plates * 4.2 + fixed * 9.0 * (kind == Escort ? 0.4 : 1) + tons * 0.055 * 9));
    v.hours = int(std::lround(v.price / (290.0 / 208)));
    static const double crew[] = {4.9, 4.6, 6.2, 4.7, 3.8, 1.12, 2.0};     // men for tons to the power of 0.55
    v.men = int(std::lround(crew[kind] * std::pow(tons, 0.55) * n.crew / 1000 * (0.94 + 0.06 * s.flak) + v.planes * 7.5));
    const double pace = (kind == Submarine ? n.boats : n.pace) / 1000.0;
    v.days = int(std::lround(o.days * std::pow(tons / o.tons, o.grows) * pace)), v.slip = v.days * (kind == Submarine ? 60 : 50) / 100;
    if (kind == Destroyer) v.mines = 60;
    return v;
}
int usualDays(const Data& d, std::string_view nation, int kind, int tons) {
    const Of& o = kOf[std::clamp(kind, 0, kShipKinds - 1)];
    const NavyFacts& n = d.navy(nation);
    return std::max(60, int(std::lround(o.days * std::pow(double(std::max(300, tons)) / o.tons, o.grows) * (kind == Submarine ? n.boats : n.pace) / 1000)));
}
int price(int kind, int tons) {
    static const double each[] = {4.6, 4.2, 5.7, 5.9, 6.6, 6.0, 1.6};
    return int(std::lround(each[std::clamp(kind, 0, kShipKinds - 1)] * tons));
}
std::vector<const Treaty*> breaks(const Data& d, std::string_view nation, const Vessel& v, int day) {
    std::vector<const Treaty*> out;
    for (auto& t : d.treaties) if (t.nation == nation && !t.share && (t.kind < 0 || t.kind == v.kind) && day >= t.from && day < t.until && ((t.tons && v.tons > t.tons) || (t.calibre && v.calibre > t.calibre))) out.push_back(&t);
    return out;
}
}  // namespace arsenal
