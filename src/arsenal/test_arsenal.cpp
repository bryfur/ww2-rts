// What a drawing comes to, held against the vehicles that were really made so: seconds, no map.   out/test_arsenal
#include "arsenal.hpp"
#include "sim/sim.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
using namespace arsenal;

static int bad = 0;
static void check(bool ok, const std::string& what) { if (!ok) ++bad, printf("NOT SO: %s\n", what.c_str()); }
static std::string home() { for (std::string up = ""; up.size() < 16; up += "../") if (std::filesystem::exists(up + "data/arsenal/hulls.tsv")) return up + "data/arsenal"; return "data/arsenal"; }

int main() {
    Data d;
    std::string error;
    if (!load(home(), d, error)) return printf("%s\n", error.c_str()), 1;
    // An unchanged drawing is the vehicle of the battle's table.
    for (auto& h : d.hulls) {
        const Tank t = tank(d, h.nation, usual(d, h));
        check(t.kg == h.kg && t.front == h.front && t.side == h.side && t.road == h.road && std::abs(t.cross - h.cross) <= 1 && t.price == h.price && t.steel == h.steel && t.crew == h.crew, h.name + " unchanged is itself");
        check(!wrong(d, h.nation, usual(d, h), t).empty() && fits(h, *d.gun(h.nation, h.gun), h.ring > 0), h.name + ": nothing to sign, and its own gun fits");
        bool there = false;
        for (int i = 0; i < 400 && !there; ++i) if (const char* n = sim::vehicles[i].name; n && h.vehicle == n) there = true; else if (!std::strcmp(n ? n : "", "Morris car")) break;
        check(there, h.vehicle + " is in vehicles.tsv");
        printf("%s %-24s %4.1f t  %3d hp  %2d/%2d km/h  load %4d  stands %2d\n", h.nation.c_str(), h.name.c_str(), t.kg / 1000.0, t.hp, t.road, t.cross, t.load, t.stands);
    }
    for (auto& g : d.guns) for (int i = 0; i < sim::weaponCount(); ++i) if (const auto& w = sim::weapons[i]; g.name == "3.7 cm KwK 36" && !std::strcmp(w.name, "37 mm tank guns")) check(int(w.pierce500) == g.pierce[1] && w.hit500 == g.hit && w.soft == g.soft, "the 3.7 cm gun is that of weapons.tsv");
    struct Real { const char *nation, *name; TankDraft t; double tonnes, off; int road, days; };
    const Real real[] = {                                       // what became of it, and how far the drawing may be from that
        {"DE", "Panzer IV G: 80 mm and the long gun", {"pz4", "kwk75l", "hl120", 80, Infantry, 0, 3, 1}, 23.6, 1.5, 38, 210},
        {"DE", "Panzer III J: 50 mm and the 5 cm gun", {"pz3", "kwk50", "hl120", 50, Breakthrough, 0, 3, 0}, 21.5, 1.2, 40, 300},
        {"DE", "Sturmgeschütz 40: 80 mm, no turret", {"pz3", "kwk75l", "hl120", 80, AntiTank, 0, 3, 0}, 23.2, 2.0, 40, 250},
        {"DE", "Marder on the 38(t)", {"pz38t", "kwk75l", "epa", 14, AntiTank, 0, 2, 0}, 10.7, 1.2, 40, 120},
        {"GB", "Matilda with the 6 pounder", {"matilda", "pdr6", "leyland", 78, Infantry, 0, 2, 0}, 26.0, 1.0, 24, 0},
        {"SU", "T-34 with 57 mm", {"t34", "zis4", "v2", 70, Breakthrough, 0, 2, 0}, 26.8, 0.8, 53, 0},
    };
    for (auto& r : real) {
        const Tank t = tank(d, r.nation, r.t);
        const std::string no = wrong(d, r.nation, r.t, t);
        printf("%-42s %4.1f t (%4.1f)  %2d km/h (%2d)  %6d RM  %5d kg  load %4d  stands %2d  %3d days  risk %3d  %s\n", r.name, t.kg / 1000.0, r.tonnes, t.road, r.road, t.price, t.steel, t.load, t.stands, t.days, t.risk, no.c_str());
        check(std::abs(t.kg / 1000.0 - r.tonnes) <= r.off && std::abs(t.road - r.road) <= 4 && no.empty(), std::string(r.name) + " comes out as it was");
    }
    // What was not possible is not.
    auto refuses = [&](const char* n, TankDraft t, const char* what) { const std::string no = wrong(d, n, t, tank(d, n, t)); check(!no.empty(), what); printf("  %s\n", no.c_str()); };
    refuses("DE", {"pz3", "kwk75l", "hl120", 50, Breakthrough, 0, 3, 0}, "the long 7.5 cm gun does not go into the Panzer III's turret");
    refuses("DE", {"pz4", "kwk75p", "hl120", 50, Breakthrough, 0, 3, 0}, "nor the Panther's into the Panzer IV's");
    refuses("SU", {"t34", "d85", "v2", 70, Breakthrough, 0, 2, 0}, "nor 85 mm into the T-34 of 1940");
    refuses("SU", {"t34", "f34", "v2", 70, Breakthrough, 0, 3, 0}, "nor a third man");
    refuses("DE", {"pz3", "kwk37", "hl120", 150, Breakthrough, 0, 3, 0}, "nor 150 mm on its springs");
    refuses("DE", {"pz1", "kwk88", "nl38", 14, AntiTank, 0, 2, 0}, "nor 8.8 cm on a Panzer I");
    // Against a T-34, and what it is worth beside what it replaces.
    const Foe t34{"T-34", {66, 55, 47}, 70, 45};
    const Tank pz3 = tank(d, "DE", usual(d, *d.hull("DE", "pz3"))), pz4 = tank(d, "DE", usual(d, *d.hull("DE", "pz4"))), tiger = tank(d, "DE", usual(d, *d.hull("DE", "tiger")));
    const Duel a = duel(pz3, t34, 500), b = duel(tank(d, "DE", real[0].t), t34, 500), c = duel(tiger, t34, 800);
    printf("ten Panzer III: %d left, %d of theirs, %d min; long Panzer IV: %d, %d, %d; Tiger at 800 m: %d, %d, %d\n", a.ours, a.theirs, a.minutes, b.ours, b.theirs, b.minutes, c.ours, c.theirs, c.minutes);
    check(a.ours < 4 && a.theirs > 7, "ten Panzer III lose against ten T-34"), check(b.ours > a.ours && b.theirs < 7, "the long gun changes that"), check(c.ours > 7 && c.theirs < 4, "ten Tigers win");
    const int v = worth(tank(d, "DE", real[0].t), pz4, t34), w = worth(tank(d, "DE", real[1].t), pz3, t34), same = worth(pz3, pz3, t34);
    printf("worth: long gun and 80 mm %d, 5 cm %d\n", v, w);
    check(same == 0 && w > 10 && v > w && v <= 180, "worth: nothing for nothing, more for more");
    // No choice is better in everything: each one costs weight, money, time or breakdowns.
    for (auto& h : d.hulls) {
        const TankDraft u = usual(d, h);
        const Tank t = tank(d, h.nation, u);
        for (int k = 0; k < 5; ++k) {
            TankDraft x = u;
            if (k == 0) x.front = int16_t(thicker(h, u.front, 1)); else if (k == 1) x.gear = 1; else if (k == 2) x.radio = 1; else if (k == 3) x.purpose = uint8_t((h.purpose + 1) % 3); else if (auto e = engines(d, h); e.empty() || e.back()->id == u.engine) continue; else x.engine = e.back()->id;
            const Tank y = tank(d, h.nation, x);
            check(y.kg > t.kg || y.price > t.price || y.stands > t.stands || y.road < t.road || y.cross < t.cross || y.side < t.side, h.name + ": a gain without a price, choice " + std::to_string(k));
        }
    }
    // Aircraft: an unchanged one is itself, and changes that were made come out as they did.
    for (auto& f : d.frames) {
        const Plane m = plane(d, f.nation, usual(f));
        check(m.kg == f.kg && m.speed == f.speed && m.climb == f.climb && std::abs(m.reach - f.reach) <= 5 && m.price == f.price && m.load <= 1000 && !wrong(d, f.nation, usual(f), m).empty(), f.name + " unchanged is itself");
        for (int k = 0; k < 4; ++k) {
            PlaneDraft x = usual(f);
            if (k == 0) x.tanks = 2; else if (k == 1) x.armour = 2; else if (k == 2) x.bombs = int16_t(x.bombs + 250); else if (auto e = engines(d, f); e.empty() || e.back()->hp <= f.hp || e.back()->id == f.engine) continue; else x.engine = e.back()->id;
            const Plane y = plane(d, f.nation, x);
            check(y.price > m.price || y.speed < m.speed || y.climb < m.climb || y.reach < m.reach || y.load > m.load, f.name + ": a gain without a price");
        }
    }
    struct Flew { const char *nation, *name; PlaneDraft p; int speed, climb; };
    const Flew flew[] = {{"DE", "Bf 109 F", {"bf109", "db601e", "de1x20", 0, Fights, 1, 1}, 600, 190}, {"GB", "Spitfire V with cannon", {"spitfire", "merlin45", "gb2x20", 0, Fights, 1, 1}, 600, 165}, {"GB", "Hurricane II C", {"hurricane", "merlin20", "gb4x20", 0, Fights, 1, 1}, 540, 140}, {"SU", "Yak-1 of 1942", {"yak1", "m105pf", "su1x20", 0, Fights, 1, 1}, 592, 165}};
    for (auto& f : flew) {
        const Plane m = plane(d, f.nation, f.p), o = plane(d, f.nation, usual(*d.frame(f.nation, f.p.frame)));
        printf("%-24s %4d km/h (%d)  %4.1f m/s (%4.1f)  %4d km  %4d kg  load %4d  %6d RM  %3d days  risk %3d  worth %4d  %s\n", f.name, m.speed, f.speed, m.climb / 10.0, f.climb / 10.0, m.reach, m.kg, m.load, m.price, m.days, m.risk, worth(m, o, f.p.duty), wrong(d, f.nation, f.p, m).c_str());
        check(std::abs(m.speed - f.speed) <= 22 && std::abs(m.climb - f.climb) <= 35 && wrong(d, f.nation, f.p, m).empty(), std::string(f.name) + " flies as it did");
    }
    // Ships that were built, from the choices that were made for them.
    struct Built { const char *nation, *name; ShipDraft s; int tons, length, shaft, men, days; double millions; };
    const Built built[] = {
        {"DE", "Bismarck", {Battleship, 4, 1, 1, 1, 0, 0, "38 cm, two in a turret", 320, 30}, 41700, 251, 138000, 2065, 1515, 196.8},
        {"DE", "Scharnhorst", {Battleship, 3, 1, 1, 1, 0, 0, "28 cm, three in a turret", 350, 31}, 32000, 235, 160000, 1840, 1300, 143},
        {"GB", "King George V", {Battleship, 3, 2, 1, 1, 0, 0, "14 inch, four in a turret", 374, 28}, 37000, 227, 110000, 1420, 1440, 0},
        {"FR", "Richelieu", {Battleship, 2, 1, 1, 1, 0, 0, "380 mm, four in a turret", 330, 32}, 37850, 248, 155000, 1550, 1730, 0},
        {"DE", "Admiral Hipper", {HeavyCruiser, 4, 1, 1, 1, 12, 0, "20.3 cm, two in a turret", 80, 32}, 14250, 205, 132000, 1600, 1390, 85.9},
        {"GB", "Southampton", {LightCruiser, 4, 1, 1, 1, 6, 0, "6 inch, three in a turret", 114, 32}, 9100, 180, 75000, 750, 850, 0},
        {"GB", "Dido", {LightCruiser, 5, 1, 1, 0, 6, 0, "5.25 inch, two in a turret", 76, 32}, 5600, 156, 62000, 480, 1070, 0},
        {"DE", "Type 1936", {Destroyer, 5, 1, 1, 1, 8, 0, "12.7 cm", 0, 36}, 2410, 125, 70000, 323, 700, 13.7},
        {"GB", "Tribal", {Destroyer, 4, 1, 1, 1, 4, 0, "4.7 inch, two on a mounting", 0, 36}, 1890, 115, 44000, 219, 670, 0},
        {"DE", "Type VII C", {Submarine, 1, 0, 0, 1, 5, 0, "8.8 cm", 0, 17}, 770, 67, 2800, 44, 330, 4.7},
        {"DE", "Type IX", {Submarine, 1, 1, 0, 2, 6, 0, "10.5 cm", 0, 18}, 1120, 77, 4400, 50, 400, 6.4},
        {"GB", "T class", {Submarine, 1, 0, 0, 1, 10, 0, "4 inch", 0, 15}, 1110, 84, 2500, 56, 560, 0},
        {"GB", "Flower", {Escort, 1, 0, 1, 1, 0, 0, "4 inch", 0, 16}, 940, 62, 2750, 85, 240, 0},
        {"GB", "Ark Royal", {Carrier, 8, 1, 1, 1, 0, 6, "4 inch, two on a mounting", 114, 31}, 22000, 244, 102000, 1580, 1190, 0},
    };
    for (auto& b : built) {
        const Vessel v = vessel(d, b.nation, b.s);
        printf("%-15s %6d t (%5d)  %3d m (%3d)  %6d hp (%6d)  %4d men (%4d)  %4d days (%4d)  %5.1f m RM (%5.1f)  steel %5d  %3d mm deck  draught %.1f\n", b.name, v.tons, b.tons, v.length, b.length, v.shaft, b.shaft, v.men, b.men, v.days, b.days, v.price / 1000.0, b.millions, v.steel, v.deck, v.draught / 10.0);
        auto near = [](double x, double y, double off) { return !y || std::abs(x - y) <= y * off; };
        check(d.turret(b.nation, b.s.gun) && near(v.tons, b.tons, .18) && near(v.length, b.length, .10) && near(v.men, b.men, .35) && near(v.days, b.days, .22) && near(v.price / 1000.0, b.millions, .28), std::string(b.name) + " comes out as she was built");
    }
    for (const char* n : {"DE", "GB", "FR", "SU", "IT", "ES"}) for (int k = 0; k < kShipKinds; ++k) if (!guns(d, n, k).empty()) {
        const ShipDraft u = usual(d, n, k);
        const Vessel v = vessel(d, n, u);
        check(v.tons > 300 && v.tons < 70000 && v.days > 60 && !u.gun.empty(), std::string(n) + ": its usual " + kShipKind[k] + " is one");
        ShipDraft x = u;
        const Bounds b = bounds(k);
        if (u.belt && u.belt < b.belt[1]) { x.belt = int16_t(u.belt + 20); check(vessel(d, n, x).tons > v.tons, std::string(n) + ": armour weighs"); x = u; }
        if (u.knots < b.knots[1]) { x.knots = int16_t(u.knots + 1); check(vessel(d, n, x).tons > v.tons, std::string(n) + ": speed weighs"); }
    }
    int on = 0;
    for (auto& l : d.laid) on += l.nation == "DE" && l.laid <= calendar::dayOf(1939, 9, 1) && l.launched > calendar::dayOf(1939, 9, 1);
    printf("%zu ships laid down, %d on German slips on 1 September 1939; Blohm & Voss had %d small slips in 1936, %d in 1941\n", d.laid.size(), on, d.slips(d.yard("bv"), 2, 0), d.slips(d.yard("bv"), 2, calendar::dayOf(1941, 1, 1)));
    check(on > 5 && d.slips(d.yard("bv"), 2, calendar::dayOf(1941, 1, 1)) > d.slips(d.yard("bv"), 2, 0), "the slips are laid out");
    if (!bad) printf("all well\n");
    return bad ? 1 : 0;
}
