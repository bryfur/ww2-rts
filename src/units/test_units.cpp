#include <thread>
// The picture of the battle against the battle itself: as many men, vehicles and guns as the simulation has, every loss
// lying somewhere, nobody jumping from one minute to the next, and the same picture every time. Then the same with trees,
// houses and water known, and a few made-up cases. Needs the map data.
#include "scenario/mokra.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include "../render/pack.cpp"
#include "../sound/fire.cpp"
#include "../sound/raid.cpp"
#include "cast.cpp"
#include "eyes.hpp"
#include "field.cpp"
#include "land.cpp"
#include "looks.cpp"
#include "models.cpp"
#include "relics.hpp"
#include "roads.cpp"
#include "verdict.cpp"
#include "works.cpp"
#include <chrono>
#include <fstream>
#include <sstream>

// On by a beat, as the game goes when somebody can see it; every other hour by whole minutes, as it goes when the clock runs fast.
static void onward(sim::Battle& b) { if (b.beat || b.tick / 60 % 2) b.pulse(); else b.step(); }

int main() {
    const char *d = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    std::string data = d ? d : std::string(home ? home : ".") + "/ww2-data", error;
    if (!std::filesystem::exists(data + "/europe.map")) { printf("FAIL  no map in %s: WW2_DATA names the set of tools/dev/map\n", data.c_str()); return 1; }       // never another set by itself
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) { printf("%s\n", error.c_str()); return 1; }
    sim::Battle b;
    scenario::Scene scene;
    if (!scenario::mokra(world, b, scene, {})) return 1;

    int bad = 0, lacking = 0;
    // Twenty of each kind, going by how the text ends or begins: the first words, or what is left without names and numbers.
    std::map<std::string, int> kinds;
    auto fail = [&](const std::string& what) {
        std::string kind;
        for (size_t k = 0; k < what.size() && what[k] != ':' && what.compare(k, 8, ", minute"); ++k) if (std::islower(uint8_t(what[k])) || what[k] == ' ') kind += what[k];
        if (kind.size() > 24) kind = kind.substr(kind.size() - 24);
        if (++bad; ++kinds[kind] <= 8) printf("FAULT %s\n", what.c_str());
    };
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

    // The armies of the next battles: everything in the tables has a model of its own, and the right numbers of it.
    {
        const units::Models models;
        for (int m = 0; m < units::kModels; ++m) for (int far = 0; far < 2; ++far) if (!models.range[m][far].count) fail("model " + std::to_string(m) + " is empty");
        for (int m = units::Pak36; m <= units::Flak76Tow; m += 2) if (units::muzzleOf(units::Model(m)).x < 0.3f) fail("gun " + std::to_string(m) + " has no muzzle");
        std::ifstream table("data/oob/company_types.tsv");
        std::string line;
        int kits = 0, own = 0;
        std::vector<std::string> missing;
        // A thing has a model of its own if C++ builds it, or if the file from Blender holds all that looks.tsv names for it.
        render::Pack pack;
        std::string why;
        const char* file = std::getenv("WW2_MODELS");
        const bool packed = pack.open(file ? file : data + "/models.pack", why);
        if (!packed) printf("no file of models (%s): only names are checked\n", why.c_str());
        int looked = 0;
        std::vector<std::string> awaited;                       // named in looks.tsv, and not in the file yet
        std::string country;
        auto looks = [&](const std::string& name) {
            const uint16_t l = units::lookOf(name, country);
            if (!l) return false;
            std::istringstream some(units::lookName(l));
            bool any = !packed;
            for (std::string n; some >> n;) if (packed) { if (pack.find(n) >= 0) any = true; else if (std::find(awaited.begin(), awaited.end(), n) == awaited.end()) awaited.push_back(n); }
            return looked += any, any;
        };
        while (std::getline(table, line)) {
            if (line.empty() || line[0] == '#' || line.rfind("company_type\t", 0) == 0) continue;
            std::vector<std::string> cell;
            for (std::stringstream in(line); std::getline(in, line, '\t');) cell.push_back(line);
            if (cell.size() < 7 || cell[2] == "in game") continue;     // those are checked above, as the battle has them
            units::Kit k;
            k.country = country = cell[1], k.name = cell[0], k.nation = cell[1] == "Germany" ? units::German : cell[1] == "Poland" ? units::Polish : units::Soviet, k.men = std::atoi(cell[4].c_str());
            static const std::pair<const char*, sim::Branch> branches[] = {{"Rifle", sim::Branch::Rifle}, {"Cavalry", sim::Branch::Cavalry}, {"MotorRifle", sim::Branch::MotorRifle}, {"MachineGun", sim::Branch::MachineGun}, {"AntiTank", sim::Branch::AntiTank},
                {"Artillery", sim::Branch::Artillery}, {"AntiAir", sim::Branch::AntiAir}, {"Tank", sim::Branch::Tank}, {"ArmouredCar", sim::Branch::ArmouredCar}, {"Tankette", sim::Branch::Tankette}, {"Engineer", sim::Branch::Engineer}};
            bool known = false;
            for (auto& [n, b] : branches) if (cell[3] == n) k.branch = b, known = true;
            if (!known) fail(cell[0] + " is of an unknown branch, " + cell[3]);
            k.march = k.branch == sim::Branch::MotorRifle || k.branch == sim::Branch::AntiAir ? 350 : k.branch == sim::Branch::Artillery ? 180 : 75;
            auto parts = [&](const std::string& s, std::vector<units::Kit::Part>& out) {
                std::string part;
                for (std::stringstream in(s); std::getline(in, part, ',');) if (const size_t c = part.rfind(':'); c != std::string::npos) out.push_back({part.substr(0, c), std::atoi(part.c_str() + c + 1), int(out.size())});
            };
            parts(cell[5], k.weapons), parts(cell[6], k.vehicles);
            const units::Cast c = units::make(k, 7);
            ++kits;
            int men = 0;
            for (auto& it : c.items) men += units::man(it.model);
            if (k.vehicles.empty() && men != k.men) fail(k.name + " has " + std::to_string(men) + " figures for " + std::to_string(k.men) + " men");
            auto count = [&](units::Item::Role role, int group) { return int(std::count_if(c.items.begin(), c.items.end(), [&](auto& it) { return it.role == role && it.group == group; })); };
            for (auto& v : k.vehicles) { bool yes; units::vehicleModel(v.name, k.nation, yes), yes |= looks(v.name); own += yes; if (!yes) missing.push_back(v.name); if (count(units::Item::Fighting, v.group) != v.count) fail(k.name + " has the wrong number of " + v.name); }
            for (auto& w : k.weapons) { bool yes; units::Heavy h; if (!units::weaponModel(w.name, k.nation, h, yes)) continue; yes |= looks(w.name); own += yes; if (!yes) missing.push_back(w.name); if (count(units::Item::Weapon, w.group) != w.count) fail(k.name + " has the wrong number of " + w.name); }
        }
        lacking = int(missing.size());
        bad += lacking;                                         // on a line of their own, or they would hide everything else
        printf("named in looks.tsv, not in the file:");
        for (auto& n : awaited) printf(" %s", n.c_str());
        printf("\nno model of their own:");
        for (size_t k = 0; k < missing.size(); ++k) printf("%s %s", k ? "," : "", missing[k].c_str());
        puts("");
        if (kits < 40) fail("data/oob/company_types.tsv is not there, or has shrunk");
        printf("%d company types to come, %d weapons and vehicles in them with models of their own, %zu without; %d go by a look\n", kits, own, missing.size(), looked);
        // Names without a model get something of the same side and sort.
        bool yes;
        units::Heavy h;
        if (units::vehicleModel("T-35 heavy tank", units::Soviet, yes) != units::T26 || yes || units::vehicleModel("wz. 29 armoured car", units::Polish, yes) != units::Wz34 || yes || units::vehicleModel("Panzer V", units::German, yes) != units::Pz2) fail("a strange stand-in");
        if (!units::weaponModel("203 mm howitzers", units::Soviet, h, yes) || h.model != units::Field76 || yes || units::weaponModel("sub-machine guns", units::Soviet, h, yes)) fail("a strange stand-in for a gun");
        if (units::vehicleModel("7TP", units::Polish, yes) != units::Tp7 || units::vehicleModel("TK-3 tankette", units::Polish, yes) != units::Tk3) fail("7TP or TK-3 is not known");
    }

    units::Field one, two;
    one.sync(b, b, false), two.sync(b, b, false);
    double worst = 0;
    std::string who;
    size_t dead = 0;
    int lost = 0;
    std::vector<std::vector<units::Left>> last(b.companies.size());
    std::vector<uint32_t> shown;                                // the dead the other side has seen: they stay seen
    // Fire at a place falls there, and not on whoever the battery saw last.
    size_t planned = 0, smoke = 0;
    auto plannedFire = [&](const units::Field& f, const sim::Battle& b) {
        std::map<int, std::array<float, 4>> aims;
        for (auto& r : f.volleys.back().shots) {
            const sim::Company& c = b.companies[size_t(r.s.company)];
            if (r.s.smoke != (c.aimed && c.aimSmoke && !sound::small(r.s.arm))) fail(c.name + " fires the wrong kind of shell");
            if (c.aimed && !sound::small(r.s.arm)) { auto& a = aims[r.s.company]; a[0] += r.s.tx, a[1] += r.s.ty, a[2] += 1, a[3] += bool(r.s.mark), smoke += r.s.smoke; }
        }
        for (auto& [i, a] : aims) {
            const sim::Company& c = b.companies[size_t(i)];
            ++planned;
            if (a[3] > 0) continue;                             // they come down where the battle says, if need be at the target before this one
            if (std::hypot(a[0] / a[2] - float(c.aimX), a[1] / a[2] - float(c.aimY)) > 60 + 420 / std::sqrt(a[2])) fail(c.name + " shells the wrong place, minute " + std::to_string(b.tick));
        }
    };
    // Prisoners walk off, guards and mended vehicles come back; nobody is in two places, nobody jumps.
    size_t shells = 0, thrown = 0, led = 0, homewards = 0, raids = 0, bailed = 0, fired = 0, tied = 0, held = 0;
    int crews = 0, crewsDead = 0;
    std::vector<std::pair<int, float>> coming;
    int captured = 0;
    std::map<uint32_t, std::vector<std::pair<float, float>>> walkers;
    auto partiesGo = [&](units::Field& f, const sim::Battle& b) {
        std::map<std::pair<int, int>, int> lent;
        for (auto& p : f.parties) {
            const auto& bodies = f.bodies(p.t, p.id);
            const bool first = !walkers.count(p.id);
            auto& was = walkers[p.id];
            for (size_t k = 0; k < bodies.size(); ++k) {
                float x, y, h;
                bool go;
                units::Field::at(p.t, k, 0, 1, x, y, h, go);
                if (!first && std::hypot(was[k].first - x, was[k].second - y) > 0.06f) fail("somebody jumps on his way, minute " + std::to_string(b.tick));
                units::Field::at(p.t, k, 1, 1, x, y, h, go);
                if (!first && std::hypot(was[k].first - x, was[k].second - y) > std::max(p.pace, p.haste > 0 ? 150.0f : 0.0f) * 1.6f * p.t.secs / 60 + 25) fail("a party runs, minute " + std::to_string(b.tick));
                if (first) was.push_back({x, y}); else was[k] = {x, y};
                if (p.lent[k] >= 0 && ++lent[{p.home, p.lent[k]}] > 1) fail("one man is in two places");
                if (p.lent[k] >= 0 && f.tracks[size_t(p.home)].out[size_t(p.lent[k])] != units::Track::Away) fail("a man on his way is with his company too");
                led += first && p.cast->items[k].role == units::Item::Prisoner;
            }
            const bool crew = !p.cast->items.empty() && p.cast->items[0].role == units::Item::Crewman;
            if (first && crew) bailed += p.cast->items.size();
            homewards += first && !p.prisoners && !crew;
        }
        for (size_t i = 0; i < f.tracks.size(); ++i) for (size_t k = 0; k < f.tracks[i].out.size(); ++k)
            if (f.tracks[i].out[k] == units::Track::Away && !lent.count({int(i), int(k)})) fail(b.companies[i].name + " has lost sight of somebody, minute " + std::to_string(b.tick));
    };
    const int began = b.seconds();
    size_t lying = 0;
    double behind = 0;
    std::string whoBehind;
    std::map<size_t, std::pair<int, units::Spot>> said;         // where each was said to be when the last beat ended
    size_t count = 0;
    while (b.seconds() < began + 14 * 3600) {
        sim::Battle before = b;
        onward(b), ++count;
        const float secs = float(b.seconds() - before.seconds());
        one.beat(before, b), two.beat(before, b);
        {   // Every shell the battle writes down is one that is seen to be fired, and goes to its cell.
            size_t fell = 0, seen = 0;
            for (auto& q : b.bursts) fell += q.shooter >= 0 && q.when >= before.seconds();
            for (auto& r : one.volleys.back().shots) if (r.s.mark) {
                ++seen;
                // To a centimetre: a place a tenth of a millimetre before the edge of its cell is the edge itself once it is a float.
                auto in = [](double v, bool north, int32_t cell) { return physics::cellOf(v - 0.01, north) == cell || physics::cellOf(v + 0.01, north) == cell; };
                if (!in(one.ox + double(r.s.tx), false, r.s.mark.cx) || !in(one.oy + double(r.s.ty), true, r.s.mark.cy)) fail("a shell goes elsewhere than the battle says, minute " + std::to_string(b.tick));
            }
            if (fell != seen) fail("shells fired and shells that fall are not the same number, minute " + std::to_string(b.tick));
            shells += seen;
        }
        // As long as smoke hangs in the air at the highest speed, the shot it comes from must be remembered.
        if (float(one.volleys.front().from) > std::max(float(began), float(before.seconds()) - units::kSmokeLife * sound::kFastest)) fail("shell smoke is cut off, minute " + std::to_string(b.tick));
        // Every shot comes from somebody who has the weapon and is still there, the same one every time.
        for (size_t i = count % 5; i < b.companies.size(); i += 5) {
            one.place(b, int(i)), two.place(b, int(i));
            const units::Track& t = one.tracks[i];
            for (uint32_t q = one.volleys.back().first[i]; q < one.volleys.back().first[i + 1]; ++q) {
                const units::Round &r = one.volleys.back().shots[q], &r2 = two.volleys.back().shots[q];
                ++fired, tied += r.item >= 0, held += r.s.chance > 1;
                if (r.item != r2.item || r.s.tx != r2.s.tx || r.ox != r2.ox) fail(b.companies[i].name + " fires differently the second time");
                if (!std::isfinite(r.s.x + r.ox + r.s.tx + r.aim + r.up)) fail(b.companies[i].name + " fires from nowhere");
                if (r.item < 0) continue;
                const units::Item& it = t.cast->items[size_t(r.item)];
                float x, y, h;
                bool go;
                one.at(int(i), size_t(r.item), r.s.at / secs, 1, x, y, h, go);
                if (t.left(size_t(r.item), r.s.at / secs) || r.s.vehicle != (it.role == units::Item::Fighting) || (it.group >= 0 && it.group != r.s.group)) fail(b.companies[i].name + ": the wrong one fires, minute " + std::to_string(b.tick));
                if (std::hypot(r.s.x + r.ox - x, r.s.y + r.oy - y) > (t.cast->travel == units::Travel::Rail ? 8 : 6)) fail(b.companies[i].name + ": a flash " + std::to_string(std::hypot(r.s.x + r.ox - x, r.s.y + r.oy - y)) + " m from its gun");
            }
        }
        plannedFire(one, b), partiesGo(one, b);
        // Whoever falls, falls in the beat in which the battle lost him, and is not lying there earlier.
        for (; lying < one.fallen.size(); ++lying) if (const double t = one.fallen[lying].born * 60; t < before.seconds() - 0.5 || t > b.seconds() + 0.5) fail("somebody falls at another time than the battle has it, minute " + std::to_string(b.tick));
        lying = one.fallen.size();
        if (before.beat == 0) for (auto& q : b.bombed) {
            ++raids;
            auto r = std::find_if(one.raids.begin(), one.raids.end(), [&](auto& r) { return r.tick == q.tick && r.state == sound::Raid::Hits && r.x == float(q.x) && r.y == float(q.y); });
            if (r == one.raids.end() || r->aircraft != q.aircraft) fail("a raid is not seen");
            else if (r->marks.size() != size_t(q.aircraft) || std::any_of(r->falls.begin(), r->falls.end(), [](auto& p) { return std::hypot(p.x, p.y) > 600; })) fail("bombs do not fall where the battle has them");
            if (b.tick - 1 - scenario::kStart > 40 && !std::count(coming.begin(), coming.end(), std::pair{r->tick, r->px})) fail("a raid comes out of nowhere");
        }
        if (!b.beat) coming.clear();
        if (!b.beat) for (auto& r : one.raids) if (r.state == sound::Raid::Coming) coming.push_back({r.tick, r.px});
        for (auto& r : one.raids) if (r.state == sound::Raid::Coming && r.tick * 60 < before.seconds()) fail("a raid is still coming when it is over");
        for (auto& f : one.fallen) {
            const sim::Side other = f.side == sim::Side::Germany ? sim::Side::Poland : sim::Side::Germany;
            const bool was = std::binary_search(shown.begin(), shown.end(), f.hash), is = one.shows(f, other);
            if (was && !is) fail("the dead of " + b.companies[size_t(f.company)].name + " vanish again");
            if (!is || was) continue;
            shown.insert(std::upper_bound(shown.begin(), shown.end(), f.hash), f.hash);
            const auto& c = b.companies[size_t(f.company)];
            bool near = c.seen >= 600 && (f.born > before.seconds() / 60.0 - 0.01 || std::hypot(float(c.x) / 10 - f.x, float(c.y) / 10 - f.y) < 500);
            for (auto& q : b.companies) near |= q.side == other && !q.gone() && std::hypot(float(q.x) / 10 - f.x, float(q.y) / 10 - f.y) < 760;
            if (!near) {
                float x, y, e = 1e9f;
                one.lies(f, 1, x, y);
                for (auto& q : b.companies) if (q.side == other && !q.gone()) e = std::min(e, std::hypot(float(q.x) / 10 - x, float(q.y) / 10 - y));
                char more[160];
                snprintf(more, sizeof more, ": fell %.1f minutes ago, kind %d, its company located %d now and %d before, %.0f m away, the enemy %.0f m, drawn %.0f m from its place", b.seconds() / 60.0 - f.born, int(f.kind), c.seen, before.companies[size_t(f.company)].seen, std::hypot(float(c.x) / 10 - x, float(c.y) / 10 - y), e, std::hypot(f.ox, f.oy));
                fail("the dead of " + c.name + " give it away, minute " + std::to_string(b.tick) + more);
            }
        }
        for (size_t i = 0; i < b.companies.size(); ++i) {
            const sim::Company& c = b.companies[i];
            // What goes in this minute is seen until then, and lies where it was, at any size.
            const units::Track& u = one.tracks[i];
            if (!u.leaving.empty()) one.bodies(int(i));
            for (auto& [k, f] : u.leaving) {
                if ((f > 0 && u.left(size_t(k), f - 0.01f)) || !u.left(size_t(k), f)) fail(c.name + " loses something at the wrong moment");
                if (f == 0) continue;                           // taken prisoner
                auto o = std::find_if(one.fallen.rbegin(), one.fallen.rend(), [&](auto& q) { return q.company == int(i) && q.item == k && q.model == u.cast->items[size_t(k)].model; });
                if (o == one.fallen.rend()) { fail(c.name + " loses something that does not fall"); continue; }
                thrown += o->px != 0 || o->py != 0;
                if (std::hypot(o->px, o->py) > 2.5f) fail(c.name + ": somebody is thrown too far");
                for (float size : {1.0f, 1.4f, 3.0f}) {
                    float x, y, h, p, q;
                    bool go;
                    one.at(int(i), size_t(k), f, size, x, y, h, go), one.lies(*o, size, p, q);
                    p -= o->px, q -= o->py;                    // whom a burst throws goes from there
                    if (std::hypot(x - p, y - q) > 0.1f) fail(c.name + ": a loss jumps " + std::to_string(std::hypot(x - p, y - q)) + " m when it falls");
                }
            }
            if (u.cast->travel == units::Travel::Own) {
                int hit = 0;
                for (int k = 0; k < sim::kKinds; ++k) if (int v = sim::types[c.type].vehicles[k].vehicle; v >= 0) { const int n = std::max(0, c.broken[k] + c.wrecked[k] - before.companies[i].broken[k] - before.companies[i].wrecked[k]); hit += n, crews += n * sim::vehicles[v].crew; }
                if (hit) crewsDead += before.companies[i].men - c.men;
            }
            lost += before.companies[i].men - c.men, captured += c.captured - before.companies[i].captured;
            if (c.gone()) { last[i].clear(); continue; }
            const units::Track& t = one.tracks[i];
            int men = 0, vehicles = 0;
            for (size_t k = 0; k < t.out.size(); ++k) if (!t.out[k] || t.out[k] == units::Track::Away) men += units::man(t.cast->items[k].model), vehicles += t.cast->items[k].role == units::Item::Fighting;
            const bool armour = t.cast->travel == units::Travel::Own || t.cast->travel == units::Travel::Rail;
            if (!armour && men != c.men) fail(c.name + ": " + std::to_string(men) + " figures, " + std::to_string(c.men) + " men, minute " + std::to_string(b.tick));
            if (armour && vehicles != c.vehiclesRunning()) fail(c.name + ": " + std::to_string(vehicles) + " vehicles drawn, " + std::to_string(c.vehiclesRunning()) + " run, minute " + std::to_string(b.tick));
            const auto &p = one.bodies(int(i)), &q = two.bodies(int(i));
            for (size_t k = 0; k < p.size(); ++k) {
                if (p[k].x1 != q[k].x1 || p[k].y1 != q[k].y1 || p[k].clip1 != q[k].clip1) fail(c.name + " stands differently the second time");
                if (!std::isfinite(p[k].x1 + p[k].y1 + p[k].h0 + p[k].hm + p[k].h1)) fail(c.name + " is nowhere");
                if (last[i].empty() || t.out[k]) continue;
                const units::Left& l = last[i][k];
                float x, y, h;
                bool go;
                one.at(int(i), k, 0, 1, x, y, h, go);
                if (std::hypot(l.x + l.ox - x, l.y + l.oy - y) > 0.3) fail(c.name + " jumps, minute " + std::to_string(b.tick));
                if (t.s[1].form == units::Column && t.s[2].form == units::Column) if (double far = std::hypot(p[k].x1 - p[k].x0, p[k].y1 - p[k].y0) - t.s[2].step * secs / 60; far > worst) worst = far, who = c.name + ", minute " + std::to_string(b.tick);
            }
            // The company is said to be where its men or vehicles are.
            double mx = 0, my = 0, n = 0;
            for (size_t k = 0; k < p.size(); ++k) if (units::man(t.cast->items[k].model) || t.cast->items[k].role == units::Item::Fighting) mx += t.left_[k].x + t.left_[k].ox, my += t.left_[k].y + t.left_[k].oy, ++n;
            const units::Spot m = one.middle(int(i), 1), begins = one.middle(int(i), 0);
            // And it does not wander off: those who deploy are on their way, nobody else is far from where the battle has him.
            if (t.s[2].form != units::Column) if (const double off = std::hypot(m.x - t.s[2].mx, m.y - t.s[2].my); off > behind) behind = off, whoBehind = c.name + ", minute " + std::to_string(b.tick);
            if (const auto was = said.find(i); was != said.end() && was->second.first == before.seconds() && std::hypot(was->second.second.x - begins.x, was->second.second.y - begins.y) > 12 && !(t.s[1].form == units::Column)) fail(c.name + " has a counter that jumps, minute " + std::to_string(b.tick));
            said[i] = {b.seconds(), m};
            if (std::hypot(mx / n - m.x, my / n - m.y) > 110) fail(c.name + " is drawn " + std::to_string(int(std::hypot(mx / n - m.x, my / n - m.y))) + " m from where it is said to be, minute " + std::to_string(b.tick));
            last[i] = t.left_;
        }
    }
    printf("off the road nobody is drawn more than %.0f m from where the battle has him (%s)\n", behind, whoBehind.c_str());
    if (behind > 420) fail("a company that deploys stays behind");
    for (auto& f : one.fallen) dead += f.kind == units::Fallen::Man;
    if (int(dead) != lost - captured) fail(std::to_string(lost) + " men lost, " + std::to_string(captured) + " of them captured, " + std::to_string(dead) + " lie on the field");
    if (int(led) != captured) fail(std::to_string(captured) + " men captured, " + std::to_string(led) + " led away");
    if (int(bailed) > crews - crewsDead + 25 || int(bailed) < crews - crewsDead) fail(std::to_string(crews) + " men sat in lost vehicles, " + std::to_string(crewsDead) + " died, " + std::to_string(bailed) + " got out");
    if (tied * 100 < fired * 97) fail("only " + std::to_string(tied) + " of " + std::to_string(fired) + " shots come from somebody one can see");
    if (!planned || !raids) fail("no planned bombardment or no raid was seen");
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
        f.sync(first, first, false), f.beat(first, second);
        const auto before = lying();
        f.beat(second, third);
        int run = 0;
        for (size_t k = 0; k < f.tracks[i].out.size(); ++k) run += (!f.tracks[i].out[k] || f.tracks[i].out[k] == units::Track::Away) && f.tracks[i].cast->items[k].role == units::Item::Fighting;
        if (run != 1 || lying() != before - 1) fail(c.name + " comes back with " + std::to_string(run) + " vehicles, " + std::to_string(before - lying()) + " fewer on the field");
        if (std::hypot(f.tracks[i].s[1].x, f.tracks[i].s[1].y) < 100) fail(c.name + " comes back from the corner of the map");
        break;
    }
    {   // Whoever has dug for days stands in his trench; it runs from man to man without a jump, and the wire lies beyond a grenade's throw.
        size_t men = 0, off = 0, jumps = 0, near = 0, wires = 0;
        for (int type = 0; type < sim::typeCount(); ++type) for (const int dug : {600, 700, 880, 1000}) {
            const units::Cast& c = units::castOf(type, sim::Side::Germany);
            const units::Works w = units::worksOf(c, 500, 700, 0.7f, dug, dug >= 950, 1234, {});
            if (dug < units::kLinked && !w.empty()) fail("a trench after an hour");
            if (dug < units::kLinked) continue;
            const float cd = std::cos(0.7f), sd = std::sin(0.7f);
            std::vector<units::Spot> stand;
            for (const units::Item& it : c.items) if (it.trench) {
                const float u = it.at[units::Line].y, a = it.front + units::bayAt(u, 1234, dug), x = 500 + cd * a - sd * u, y = 700 + sd * a + cd * u;
                float best = 1e9f;
                for (auto& d : w.ditches) for (size_t k = 1; k < d.at.size(); ++k) {
                    const float dx = d.at[k].x - d.at[k - 1].x, dy = d.at[k].y - d.at[k - 1].y, s = std::clamp(((x - d.at[k - 1].x) * dx + (y - d.at[k - 1].y) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
                    best = std::min(best, std::hypot(d.at[k - 1].x + dx * s - x, d.at[k - 1].y + dy * s - y));
                }
                ++men, off += best > 0.3f, stand.push_back({x, y});
            }
            for (auto& d : w.ditches) for (size_t k = 1; k < d.at.size(); ++k) jumps += std::hypot(d.at[k].x - d.at[k - 1].x, d.at[k].y - d.at[k - 1].y) > 2.2f;
            for (auto& l : w.wire) for (auto& p : l) { ++wires; for (auto& q : stand) near += std::hypot(p.x - q.x, p.y - q.y) < 30; }
        }
        printf("in the trenches: %zu men, %zu of them beside it; %zu jumps; %zu posts of wire, %zu too near\n", men, off, jumps, wires, near);
        if (!men || !wires || off || jumps || near) fail("trenches and wire do not fit the men");
    }
    {   // A broken company gives itself up to the riflemen beside it; its guards must be the riflemen's own.
        sim::Battle was;
        scenario::mokra(world, was, scene, {});
        int loser = -1, winner = -1;
        for (size_t i = 0; i < was.companies.size(); ++i) {
            const auto branch = sim::types[was.companies[i].type].branch;
            if (loser < 0 && branch == sim::Branch::Cavalry) loser = int(i);
            if (winner < 0 && branch == sim::Branch::MotorRifle) winner = int(i);
        }
        was.companies[size_t(winner)].x = was.companies[size_t(loser)].x - 1500, was.companies[size_t(winner)].y = was.companies[size_t(loser)].y;
        units::Field f;
        f.sync(was, was, false);
        walkers.clear(), led = 0;
        const size_t lay = f.fallen.size();
        size_t guards = 0;
        const int each = std::min(23, was.companies[size_t(loser)].men / 5);         // five parties, whatever the squadron's strength by the tables
        for (int k = 0; k < 90; ++k) {
            sim::Battle is = was;
            ++is.tick;
            auto& c = is.companies[size_t(loser)];
            if (k < 5) c.men = int16_t(c.men - each), c.captured = int16_t(c.captured + each), c.lost = int16_t(each);
            f.beat(was, is), partiesGo(f, is);
            for (auto& p : f.parties) guards = std::max(guards, size_t(std::count_if(p.cast->items.begin(), p.cast->items.end(), [](auto& q) { return q.role == units::Item::Guard; })));
            int men = 0;
            for (size_t q = 0; q < f.tracks[size_t(winner)].out.size(); ++q) men += (!f.tracks[size_t(winner)].out[q] || f.tracks[size_t(winner)].out[q] == units::Track::Away) && units::man(f.tracks[size_t(winner)].cast->items[q].model);
            if (men != is.companies[size_t(winner)].men) fail("guards are counted twice, or not at all");
            was = is;
        }
        if (led != size_t(each) * 5 || guards != size_t(1 + each / 10) || f.fallen.size() != lay) fail(std::to_string(led) + " of " + std::to_string(each * 5) + " led away by " + std::to_string(guards) + " guards a party, " + std::to_string(f.fallen.size() - lay) + " fall dead");
    }
    {   // Looks go by the day: every date is one, none runs backwards, and whoever has a look in one year has one in every other.
        if (units::dayOf("1939-09-01") != units::kWarDay || units::dayOf("1940-05-10") != units::kWarDay + 252 || units::dayOf("1936-03-07") != 66 || units::dayOf("1940-03-01") - units::dayOf("1940-02-28") != 2) fail("the calendar of looks.tsv is wrong");
        const auto& t = units::table();
        std::vector<int> days{units::dayOf("1936-01-01"), units::dayOf("1936-07-01")};
        days.insert(days.end(), t.days.begin(), t.days.end());
        int dated = 0;
        for (auto& l : t.lines) {
            dated += l.from > -1000000 || l.until < 1000000;
            if (l.from >= l.until) fail("a line of looks.tsv ends before it begins: " + l.part + ", " + l.model);
            for (const int d : days) if (d >= days[0] && !units::lookOf(l.part, l.nation == "*" ? "" : l.nation, d)) { fail("looks.tsv has nothing for " + l.part + ", " + l.nation + ", on day " + std::to_string(d)); break; }
        }
        printf("looks.tsv: %zu lines, %d with dates\n", t.lines.size(), dated);
    }
    {   // A company nobody has located: whoever stands near one of its dead sees him, and nobody sees the others.
        sim::Battle was;
        scenario::mokra(world, was, scene, {});
        size_t train = 0, foe = 0;
        while (train < was.companies.size() && sim::types[was.companies[train].type].branch != sim::Branch::Train) ++train;
        while (foe < was.companies.size() && was.companies[foe].side == was.companies[train].side) ++foe;
        for (size_t i = 0; i < was.companies.size(); ++i) if (i != train) was.companies[i].x = was.companies[i].y = 1000;         // everybody else is far off
        size_t dead = 0, seen = 0, wrong = 0, middle = 0;
        float longest = 0;
        for (int k = 0; k < 36; ++k) {
            units::Field f;
            auto& t = was.companies[train];
            t.seen = 0, t.fired = false, t.target = -1;
            const float a = float(k) * 0.5236f, d = 690 + float(k / 12) * 50;
            was.companies[foe].x = t.x + int32_t(std::cos(a) * d * 10), was.companies[foe].y = t.y + int32_t(std::sin(a) * d * 10);
            f.sync(was, was, false);
            sim::Battle is = was;
            ++is.tick, is.companies[train].men = int16_t(is.companies[train].men - 40);
            f.beat(was, is);
            for (auto& o : f.fallen) if (o.company == int(train)) {
                float x, y;
                f.lies(o, 1, x, y);
                const bool near = std::hypot(float(is.companies[foe].x) / 10 - x, float(is.companies[foe].y) / 10 - y) < 700, shown = f.shows(o, is.companies[foe].side);
                longest = std::max(longest, std::hypot(o.ox, o.oy)), ++dead, seen += shown, wrong += near != shown, middle += shown && std::hypot(float(is.companies[foe].x) / 10 - o.x, float(is.companies[foe].y) / 10 - o.y) >= 760;
            }
        }
        printf("dead of a train: %zu, %zu seen, %zu of those further than 760 m from its middle; they lie up to %.0f m from it\n", dead, seen, middle, double(longest));
        if (wrong || !seen || seen == dead) fail("the dead of a train are seen by the wrong people, " + std::to_string(wrong));
    }
    {   // A battle grows: other ground, somebody new before the others in the list. What lay there lies there, and no wreck twice.
        sim::Battle a;
        scenario::mokra(world, a, scene, {});
        units::Field f;
        f.sync(a, a, false);
        for (int k = 0; k < 400; ++k) { const sim::Battle was = a; a.step(), f.show(was, a); }
        const size_t lay = f.fallen.size(), n = a.companies.size();
        std::vector<std::pair<double, double>> at;
        for (auto& o : f.fallen) at.push_back({scene.x + o.x + o.ox, scene.y + o.y + o.oy});
        std::vector<int32_t> ids(n), later(n);
        for (size_t i = 0; i < n; ++i) ids[i] = 5000 + int32_t(i), later[i] = 5000 + int32_t(n - 1 - i);
        sim::Battle b = a;                                      // the same companies, the last first, and everything 1600 m further in
        for (size_t i = 0; i < n; ++i) b.companies[i] = a.companies[n - 1 - i], b.companies[i].x += 16000, b.companies[i].y += 16000;
        b.battalions.clear(), b.volleys.clear(), b.landing.clear();
        for (auto& c : b.companies) c.battalion = -1, c.target = -1;
        units::Relics relics;
        relics.bury(f, 1, scene.x, scene.y, ids);
        units::Field g;
        relics.adopt(g, 2, scene.x - 1600, scene.y - 1600, 60000, 60000, later, n);
        g.show(b, b);
        size_t moved = 0, wrong = 0;
        for (size_t k = 0; k < std::min(lay, g.fallen.size()); ++k) moved += std::hypot(scene.x - 1600 + g.fallen[k].x + g.fallen[k].ox - at[k].first, scene.y - 1600 + g.fallen[k].y + g.fallen[k].oy - at[k].second) > 0.1;
        for (size_t i = 0; i < n; ++i) {
            int lie = 0, should = 0;
            for (auto& o : g.fallen) lie += o.company == int(i) && o.kind == units::Fallen::Burnt;
            for (int k = 0; k < sim::kKinds; ++k) should += b.companies[i].wrecked[k];
            wrong += lie != should;
        }
        printf("a battle on new ground: %zu dead and wrecks; %zu lie elsewhere\n", g.fallen.size(), moved);
        if (!lay || g.fallen.size() != lay || moved || wrong || !relics.empty()) fail("a battle that grows loses its field: " + std::to_string(lay) + " lay there, " + std::to_string(wrong) + " companies have the wrong number of wrecks");
    }
    {   // Whoever is in no battle is shown only if his division is reported and somebody of ours has him before his eyes.
        auto fight = std::make_shared<sim::Battle>(), away = std::make_shared<sim::Battle>();
        scenario::mokra(world, *fight, scene, {});
        fight->tick = 5 * 60;
        const int far = fight->visibility();                    // the morning mist
        away->ground = fight->ground, away->tick = fight->tick;
        away->battalions.push_back({}), away->battalions[0].side = sim::Side::Poland;
        int ours = 0;
        while (fight->companies[size_t(ours)].side != sim::Side::Germany) ++ours;
        for (auto& c : fight->companies) if (&c != &fight->companies[size_t(ours)] && c.side == sim::Side::Germany) c.state = sim::State::Gone;
        const auto& me = fight->companies[size_t(ours)];
        for (int d = 50; d < 4000; d += 50) away->add(sim::types[0].name, "somebody", 0, me.x / 10 + d, me.y / 10, 500, 0);
        for (auto& c : away->companies) c.seen = 1000, c.moving = true;
        const std::vector<units::Eyes::Place> stands{{fight, scene.x, scene.y, true}, {away, scene.x, scene.y, false}};
        units::Eyes eyes;
        eyes.open(stands, sim::Side::Germany);
        int shown = 0, last = 1001, beyond = 0;
        for (size_t i = 0; i < away->companies.size(); ++i) {
            const int k = eyes.sees(stands[1], away->companies[i]);
            shown += k >= 300, beyond += k >= 300 && int(i + 1) * 50 > far;
            if (k > last) fail("somebody further off is seen better");
            last = k;
        }
        if (far > 1500 || !shown || beyond) fail(std::to_string(beyond) + " companies are seen through the mist, " + std::to_string(shown) + " in all");
        for (auto& c : away->companies) if (c.seen = 0; eyes.sees(stands[1], c)) fail("a company is shown whose division nobody has reported");
        for (auto& c : away->companies) c.seen = 1000;
        fight->companies[size_t(ours)].state = sim::State::Gone, eyes.open(stands, sim::Side::Germany);
        for (auto& c : away->companies) if (eyes.sees(stands[1], c)) { fail("a company is shown that nobody of ours can see"); break; }
        printf("at five in the mist one sees %d m: %d of 79 companies in a row are shown\n", far, shown);
    }
    if (std::vector<int> two_{3, 7}; units::speaker(two_, [](int i) { return i == 3; }) != 7 || units::speaker(two_, [](int) { return true; }) != 3) fail("the wrong battalion gives its name");

    {   // A village before and after: where its cottages stood lies rubble one can cross, hide in and, on tracks, drive over.
        physics::Heap h;
        std::vector<float> box;
        auto slab = [&](float x0, float y0, float x1, float y1, float z) { for (float c : {x0, y0, z, x1, y0, z, x1, y1, z, x0, y0, z, x1, y1, z, x0, y1, z}) box.push_back(c); };
        slab(-5, -3, 5, 3, 0.5f), slab(-5, -3, 5, -2.6f, 0.9f), slab(-0.5f, -0.5f, 0.5f, 0.5f, 6);                 // rubble, the stump of a wall to the south, a chimney
        const auto heap = std::make_shared<const physics::Heap>(physics::heapOf(box));
        if (heap->stubs.size() < 5 || heap->at(2.5f, 0) < 0.4f || heap->at(2.5f, 0) > 0.6f || heap->at(0, 0) > 0.7f || heap->at(9, 0) != 0) fail("a heap has the wrong shape");
        double cx, cy;
        map::project(18.9047, 50.9565, cx, cy);
        const double side = map::tileSize(map::kThings), tx = std::floor((cx - map::kX0) / side), ty = std::floor((cy - map::kY0) / side);
        auto tile = std::make_unique<map::Tile>();
        world.load(map::kThings, uint32_t(tx), uint32_t(ty), *tile);
        auto left = std::make_shared<physics::Left>();
        left->turn = 1;
        for (const map::Thing& t : tile->things) if (map::kindOf(t) == map::Cottage) {
            const float a = float(t.turn) * (6.28318f / 256);
            left->gone.push_back({t.x, t.y, t.kind}), left->ruins.push_back({float(double(t.x) / 65535 * side), float(double(t.y) / 65535 * side), std::cos(a), std::sin(a), 1, heap});
        }
        std::sort(left->gone.begin(), left->gone.end());
        physics::Lefts lefts;
        units::Land whole, now;
        whole.ox = now.ox = map::kX0 + tx * side, whole.oy = now.oy = map::kY0 + ty * side, now.left = &lefts;
        auto ms = [from = std::chrono::steady_clock::now()]() mutable { const auto t = std::chrono::steady_clock::now(); const double d = std::chrono::duration<double, std::milli>(t - from).count(); from = t; return d; };
        whole.load(world, cx, cy), now.load(world, cx, cy);
        const float mx = float(cx - now.ox), my = float(cy - now.oy);
        const int seen = now.seen(mx, my);
        lefts[uint64_t(ty) << 32 | uint64_t(tx)] = left, ms();
        double most = 0, sum = 0;
        for (int k = 0; now.heap(left->ruins[0].x, left->ruins[0].y) <= 0 && k < 4000; ++k) { ms(), now.want(world, cx, cy); const double d = ms(); most = std::max(most, d), sum += d; std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
        size_t cross = 0, tanks = 0, cars = 0, chimney = 0, lifted = 0, behind = 0, was = 0, n = left->ruins.size();
        std::vector<std::pair<float, float>> taken;
        for (const auto& r : left->ruins) {
            const float x = r.x + 2.5f * r.c, y = r.y + 2.5f * r.s;
            was += whole.clearance(x, y, 1) < 0;
            cross += now.clearance(x, y, 0.5f) >= 0.4f, tanks += now.space(x, y, 3, true) >= 1.0f, cars += now.space(x, y, 3) >= 0, chimney += now.clearance(r.x, r.y, 0.5f) < 0.2f, lifted += now.heap(x, y) > 0.4f;
            float u = x, v = y;
            behind += now.shelter(u, v, std::atan2(-r.c, r.s), 12, taken) == units::Land::Wall;
        }
        printf("%zu cottages in ruins: %zu were closed; %zu can be crossed on foot, %zu on tracks, %zu on wheels; %zu chimneys stand; %zu lift a man; %zu hide one; at most %.2f ms in a frame\n", n, was, cross, tanks, cars, chimney, lifted, behind, most);
        if (n < 10 || was < n || cross * 10 < n * 9 || tanks * 10 < n * 8 || cars || chimney < n || lifted * 10 < n * 9 || behind * 10 < n * 8) fail("a ruin is not what it looks like");
        if (now.seen(mx, my) <= seen && now.seen(float(left->ruins[0].x), float(left->ruins[0].y)) <= seen) fail("nobody is told that houses have fallen");
        for (const auto& far : {std::pair{5000.0f, 5000.0f}}) if (now.seen(far.first, far.second) != now.tiles()) fail("somebody far off hears of it");
        // One cottage falls beside a company that lies in the village: whoever's own cover stands keeps his place.
        {
            sim::Battle b;
            scenario::Scene at;
            scenario::mokra(world, b, at, {});
            int me = -1;
            for (size_t i = 0; i < b.companies.size(); ++i) if (sim::types[b.companies[i].type].branch == sim::Branch::Rifle && me < 0) me = int(i);
            for (size_t i = 0; i < b.companies.size(); ++i) if (int(i) != me) b.companies[i].state = sim::State::Gone;
            sim::Company& c = b.companies[size_t(me)];
            const auto& r = left->ruins[left->ruins.size() / 2];
            c.x = int32_t((whole.ox + double(r.x) - at.x) * 10) + 1000, c.y = int32_t((whole.oy + double(r.y) - at.y) * 10), c.goalX = c.x, c.goalY = c.y, c.path.clear(), c.moving = false, c.state = sim::State::Ready, c.dug = 200;
            units::Field g;
            physics::Lefts one;
            g.land.ox = at.x, g.land.oy = at.y, g.land.left = &one;
            for (int q = 0; q < 9; ++q) g.land.load(world, at.x + c.x / 10 + (q % 3 - 1) * 450, at.y + c.y / 10 + (q / 3 - 1) * 450);
            auto next = [&] { sim::Battle was = b; ++b.tick; g.beat(was, b); std::vector<std::pair<float, float>> p; for (auto& o : g.bodies(me)) p.push_back({o.x1 + o.ox1, o.y1 + o.oy1}); return p; };
            next(), next(), next();
            const auto before = next(), still = next();
            auto l = std::make_shared<physics::Left>();
            for (const map::Thing& t : tile->things) if (map::kindOf(t) == map::Cottage && std::fabs(float(double(t.x) / 65535 * side) - r.x) < 0.1f && std::fabs(float(double(t.y) / 65535 * side) - r.y) < 0.1f) l->gone.push_back({t.x, t.y, t.kind});
            l->ruins.push_back(r), one[uint64_t(ty) << 32 | uint64_t(tx)] = l;
            const int knew = g.land.seen(float(c.x) / 10, float(c.y) / 10);
            for (int k = 0; g.land.seen(float(c.x) / 10, float(c.y) / 10) == knew && k < 4000; ++k) g.land.want(world, at.x + c.x / 10, at.y + c.y / 10), std::this_thread::sleep_for(std::chrono::milliseconds(1));
            const auto after = next();
            size_t idle = 0, moved = 0;
            for (size_t k = 0; k < after.size() && k < before.size(); ++k) idle += std::hypot(still[k].first - before[k].first, still[k].second - before[k].second) > 2, moved += std::hypot(after[k].first - still[k].first, after[k].second - still[k].second) > 2;
            printf("a house falls 100 m from a company of %zu: %zu look for another place, %zu did so before it fell\n", after.size(), moved, idle);
            if (g.land.seen(float(c.x) / 10, float(c.y) / 10) == knew || moved > idle + 5) fail("a house that falls sends people about who have nothing to do with it");
        }
        lefts.clear();
        for (int k = 0; now.heap(left->ruins[0].x, left->ruins[0].y) > 0 && k < 4000; ++k) now.want(world, cx, cy), std::this_thread::sleep_for(std::chrono::milliseconds(1));
        for (const auto& r : left->ruins) if (now.clearance(r.x, r.y, 1) >= 0) { fail("in another war the houses do not stand again"); break; }
    }

    // The morning again among trees, houses and water: nobody stands in any of them, and few brush past one.
    sim::Battle w;
    scenario::mokra(world, w, scene, {});
    units::Field f;
    f.land.ox = scene.x, f.land.oy = scene.y;
    auto roads = std::make_shared<units::Roads>();
    roads->read(world, scene.x, scene.y, float(w.ground.w * w.ground.cell), float(w.ground.h * w.ground.cell)), f.roads = roads;
    size_t hidden[4] = {}, wrongly = 0;
    f.sync(w, w, false);
    size_t places = 0, stuck = 0, wet = 0, passes = 0, brushed = 0, jumps = 0, moved = 0, edges = 0;
    std::vector<std::vector<std::pair<float, float>>> ends(w.companies.size());
    size_t machines = 0, shotAt = 0, late = 0, off = 0, driven = 0, inside = 0, sideways = 0, met = 0, own = 0, still = 0, lastFallen = 0, ways[4][3] = {};
    for (int minute = 0; minute < 700; ++minute) {               // 100 minutes, then by beats and minutes in turn
        sim::Battle before = w;
        if (minute < 100) w.step(); else onward(w);
        if (minute < 100) { f.beat(before, w); continue; }
        const int known = f.land.tiles();
        for (size_t i = 0; i < w.companies.size(); ++i) if (!w.companies[i].gone()) for (int q = 0; q < 9; ++q) f.land.load(world, scene.x + w.companies[i].x / 10 + (q % 3 - 1) * 450, scene.y + w.companies[i].y / 10 + (q / 3 - 1) * 450);
        f.beat(before, w);
        // Every machine that is lost is hit by a shot of the list, in that second and at that place.
        for (size_t q = std::min(lastFallen, f.fallen.size()); q < f.fallen.size(); ++q) {
            const units::Fallen& o = f.fallen[q];
            if (o.kind != units::Fallen::Burnt && o.kind != units::Fallen::Broken) continue;
            ++machines;
            double best = 1e9, away = 0;
            for (auto& v : f.volleys) for (auto& r : v.shots) if (r.s.kill) {
                const double t = std::fabs(v.from + double(r.s.at) + double(r.s.flight) - double(o.born) * 60), d = std::hypot(double(r.s.tx - o.x - o.ox), double(r.s.ty - o.y - o.oy));
                if (t + d < best) best = t + d, away = d;
            }
            if (best > 100) continue;                           // grenades and bombs
            ++shotAt, late += best - away > 0.6, off += away > 3;
        }
        lastFallen = f.fallen.size();
        for (size_t i = 0; i < w.companies.size(); ++i) {
            if (w.companies[i].gone() || f.tracks[i].cast->travel == units::Travel::Rail) { ends[i].clear(); continue; }
            const units::Track& t = f.tracks[i];
            const auto& bodies = f.bodies(int(i));
            for (size_t k = 0; k < bodies.size() && minute % 20 == 0; ++k) if (const auto& p = f.places()[k]; p.by) {       // what he hides behind is between him and the enemy
                const float c = std::cos(t.s[2].dir), s = std::sin(t.s[2].dir);
                ++hidden[p.by];
                units::Spot on;
                if (p.by == units::Land::Ditch) wrongly += !roads->near({p.x, p.y}, 20, on) || (on.x - p.x) * c + (on.y - p.y) * s < 0.3f;
                else { bool any = false; for (float a = 0.4f; a < 26; a += 0.3f) for (float b : {-0.8f, 0.0f, 0.8f}) any |= f.land.clearance(p.x + c * a - s * b, p.y + s * a + c * b, 0.3f) < 0.05f; wrongly += !any; }
            }
            std::vector<std::pair<float, float>> now(bodies.size());
            for (size_t k = 0; k < bodies.size(); ++k) {
                const auto& it = t.cast->items[k];
                const float room = units::man(it.model) ? 0.4f : units::horse(it.model) ? 0.6f : 1.4f;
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
        // Vehicles: none in a house, none sideways, none in another.
        std::vector<std::array<float, 4>> seen_[6];
        for (size_t i = 0; i < w.companies.size(); ++i) {
            const units::Track& t = f.tracks[i];
            if (w.companies[i].gone() || t.cast->travel == units::Travel::Rail) continue;
            const auto& bodies = f.bodies(int(i));
            for (size_t k = 0; k < bodies.size(); ++k) {
                const auto& it = t.cast->items[k];
                if (t.out[k] || (it.role != units::Item::Fighting && it.role != units::Item::Transport) || it.model == units::Bicycle || it.model == units::Motorcycle) continue;
                float px = 0, py = 0;
                for (int q = 0; q <= 20; ++q) {
                    float x, y, h;
                    bool go;
                    f.at(int(i), k, float(q) / 20, 1, x, y, h, go);
                    if (q && go && std::hypot(x - px, y - py) > 0.4f) {
                        const float slip = std::fabs(std::remainder(std::atan2(y - py, x - px) - h, 6.28318f));
                        const bool in = f.land.clearance(x, y, 0.5f) < -0.2f, skids = std::min(slip, 3.14159f - slip) > 0.6f;
                        const int how = bodies[k].led ? 0 : bodies[k].drive >= 0 ? 1 : bodies[k].host >= 0 ? 2 : 3;
                        ++driven, inside += in, sideways += skids, ++ways[how][0], ways[how][1] += in, ways[how][2] += skids;
                    }
                    if (q % 4 == 0) seen_[q / 4].push_back({x, y, float(i), float(go)});
                    px = x, py = y;
                }
            }
        }
        for (auto& l : seen_) {
            std::sort(l.begin(), l.end());
            for (size_t a = 0; a < l.size(); ++a) for (size_t b = a + 1; b < l.size() && l[b][0] - l[a][0] < 2; ++b) if (std::fabs(l[b][1] - l[a][1]) < 2 && (l[a][3] > 0 || l[b][3] > 0)) ++met, own += l[a][2] == l[b][2], still += l[a][3] == 0 || l[b][3] == 0;
        }
    }
    printf("%zu places among %d tiles: %zu in a trunk or a wall, %zu in water; %zu moves, %.2f %% of the way too close; %zu men at a wood's edge\n", places, f.land.tiles(), stuck, wet, moved, 100.0 * double(brushed) / double(passes), edges);
    printf("%zu machines lost, %zu of them shot: %zu not in that second, %zu not at that place\n", machines, shotAt, late, off);
    printf("vehicles under way, looked at %zu times: %zu in a house, %zu sideways, %zu in one another, %zu of one company, %zu with one that stands\n", driven, inside, sideways, met, own, still);
    for (int q = 0; q < 4; ++q) printf("    %-14s %zu, %zu in a house, %zu sideways\n", (const char*[]){"on a road", "driving", "behind another", "else"}[q], ways[q][0], ways[q][1], ways[q][2]);
    if (!shotAt || late || off || shotAt * 10 < machines * 7) fail("shots and losses do not agree");
    if (inside * 5000 > driven) fail("vehicles drive through houses");
    if (sideways * 300 > driven) fail("vehicles slide sideways");
    printf("in cover: %zu behind houses, %zu behind walls, %zu in ditches\n", hidden[1], hidden[2], hidden[3]);
    if (!hidden[1] || !hidden[3] || wrongly * 20 > hidden[1] + hidden[2] + hidden[3]) fail(std::to_string(wrongly) + " take cover on the wrong side");
    if (jumps) fail(std::to_string(jumps) + " figures jump among the trees");
    if (stuck * 1000 > places) fail("too many stand in trees or houses");
    if (wet * 1000 > places) fail("too many stand in water");
    if (brushed * 200 > passes) fail("too many go through trees or houses");
    if (edges < 60000) fail("nobody uses the edge of a wood");
    // Columns keep to the roads: every figure of one, all along its bends, and none jumps from one minute to the next. They
    // stay near where the battle has them, cross water on bridges, and make room when they halt.
    for (const bool pressed : {false, true}) {
        sim::Battle r;
        scenario::mokra(world, r, scene, {});
        if (pressed) puts("once more, without the time to look for roads in the picture of the beat:");
        auto clock = std::chrono::steady_clock::now();
        auto ms = [&] { const auto t = std::chrono::steady_clock::now(); const double v = std::chrono::duration<double, std::milli>(t - clock).count(); clock = t; return v; };
        roads->read(world, scene.x, scene.y, float(r.ground.w * r.ground.cell), float(r.ground.h * r.ground.cell));
        printf("the roads of the battlefield read in %.0f ms\n", ms());
        units::Field g;
        g.land.ox = scene.x, g.land.oy = scene.y, g.roads = roads;
        g.sync(r, r, false);
        for (size_t i = 0; i < r.companies.size(); ++i) g.attend(r, r, int(i), true);
        std::vector<std::vector<std::array<float, 2>>> ends(r.companies.size());
        size_t late = 0, marching = 0, onRoad = 0, jumped = 0, wet = 0, halted = 0, clear = 0, minutes = 0;
        double astray = 0, most = 0, farthest = 0, slowest = 0, spent = 0;
        std::string whoMost, whoFar;
        size_t steps = 0;
        std::vector<units::Spot> ago(r.companies.size());       // where everybody was when the minute began
        for (const int until = r.seconds() + 480 * 60; r.seconds() < until; ++steps) {
            const sim::Battle was = r;
            if (!r.beat) for (size_t i = 0; i < ago.size(); ++i) ago[i] = {float(r.companies[i].x) / 10, float(r.companies[i].y) / 10};
            onward(r), ms();
            if (pressed) g.picture(0);
            g.beat(was, r);
            const double took = ms();
            if (pressed) {                                      // that is what the pictures after it do, each for some of them
                g.picture(1e9);
                for (size_t i = 0; i < r.companies.size(); ++i) late += g.tracks[i].astray, g.seek(r, int(i));
            }
            slowest = std::max(slowest, took), spent += took;
            for (size_t i = 0; i < r.companies.size(); ++i) {
                const units::Track& t = g.tracks[i];
                if (r.companies[i].gone() || t.cast->travel == units::Travel::Rail) { ends[i].clear(); continue; }
                const auto& bodies = g.bodies(int(i));
                std::vector<std::array<float, 2>> now(bodies.size());
                const bool on = t.s[1].form == units::Column && t.s[2].form == units::Column;
                if (on && !t.s[2].led) fail(r.companies[i].name + " does not look for a road");
                if (on) {
                    const units::Spot m = g.middle(int(i), 1);
                    // Queueing for the road is not straying. Whoever turns about while he queues has his place behind him: a lag below nothing.
                    const double away = std::hypot(m.x - float(r.companies[i].x) / 10, m.y - float(r.companies[i].y) / 10), d = away - std::fabs(double(t.lag));
                    if (away > farthest) farthest = away, whoFar = r.companies[i].name + ", minute " + std::to_string(r.tick);
                    ++minutes, astray += std::max(0.0, d);
                    if (d > most) most = d, whoMost = r.companies[i].name + ", minute " + std::to_string(r.tick);
                }
                for (size_t k = 0; k < bodies.size(); ++k) {
                    float x, y, h;
                    bool go;
                    g.at(int(i), k, 0, 1, x, y, h, go);
                    if (!ends[i].empty() && !t.out[k] && std::hypot(ends[i][k][0] - x, ends[i][k][1] - y) > 0.3f) { if (++jumped < 4) fail(r.companies[i].name + " jumps " + std::to_string(std::hypot(ends[i][k][0] - x, ends[i][k][1] - y)) + " m, minute " + std::to_string(r.tick)); }
                    if (on && !(t.cast->items[k].hosted >> units::Column & 1) && !t.cast->items[k].inside && !r.beat) for (float f : {0.25f, 0.6f, 1.0f}) {      // every minute counts once, in beats or whole
                        g.at(int(i), k, f, 1, x, y, h, go);
                        units::Spot q;
                        float half = 0;
                        const bool road = roads->near({x, y}, 12, q, &half) && std::hypot(q.x - x, q.y - y) < half + 1.2f;
                        if (t.s[2].off > 0) { if (f == 1) ++halted, clear += !road; }
                        else if (roads->near({float(r.companies[i].x) / 10, float(r.companies[i].y) / 10}, 100, q) && roads->near(ago[i], 100, q)) ++marching, onRoad += road, wet += !road && r.ground.coverAt(int32_t(x), int32_t(y)) == sim::Water;
                    }
                    g.at(int(i), k, 1, 1, x, y, h, go), now[k] = {x, y};
                }
                ends[i] = std::move(now);
            }
        }
        printf("where a road is near, %.0f %% of those on the march keep to it; %.0f m from where the battle has them, at most %.0f (%s); %.0f %% of those who halt leave it free; a step takes %.1f ms, at most %.0f\n",
            100.0 * double(onRoad) / double(marching), astray / double(minutes), most, whoMost.c_str(), 100.0 * double(clear) / double(std::max<size_t>(1, halted)), spent / double(steps), slowest);
        if (pressed) printf("%zu times a company had to wait for its road\n", late);
        if (pressed && !late) fail("nobody waited for a road, so this tests nothing");
        printf("with the queues, nobody is drawn more than %.0f m from there (%s)\n", farthest, whoFar.c_str());
        if (farthest > 1000) fail("a company is drawn too far from where it is");       // no queue may be longer, see Field::spread
        if (onRoad * 100 < marching * 80) fail("columns march across country");
        if (most > 420 || astray / double(minutes) > 130) fail("columns stray too far for the sake of a road");
        if (wet * 500 > marching) fail(std::to_string(wet) + " march through water");
        if (jumped) fail(std::to_string(jumped) + " figures jump on the road");
    }

    // Somebody looks for the first time in the middle of the battle, or again after a while: everybody is where he should be,
    // on the move if he is, and goes on without a jump. The same company looks the same whatever battle or place in it it has.
    {
        sim::Battle r;
        scenario::mokra(world, r, scene, {});
        units::Field all;
        all.sync(r, r, false);
        size_t companies = 0, formed = 0, moving = 0, right = 0, jumped = 0, wrong = 0;
        for (int minute = 0; minute < 700; ++minute) {
            sim::Battle was = r;
            if (minute % 45 == 44) r.pulse(); else r.step();     // to where there is no whole minute
            all.show(was, r);
            if (minute % 45 != 44) continue;
            units::Field late;
            late.show(was, r);
            for (size_t i = 0; i < r.companies.size(); ++i) {
                const auto& c = r.companies[i];
                if (c.gone() || was.companies[i].gone()) continue;
                const units::Track &t = late.tracks[i], &u = all.tracks[i];
                ++companies, formed += t.s[2].form == u.s[2].form && t.s[1].form == u.s[1].form;
                if (u.s[2].moving) ++moving, right += t.s[2].moving && t.s[1].moving;
                int men = 0, machines = 0;
                for (size_t k = 0; k < t.out.size(); ++k) if (!t.out[k] || t.out[k] == units::Track::Away) men += units::man(t.cast->items[k].model), machines += t.cast->items[k].role == units::Item::Fighting;
                const bool armour = t.cast->travel == units::Travel::Own || t.cast->travel == units::Travel::Rail;
                wrong += armour ? machines != c.vehiclesRunning() : men != c.men;
            }
            const sim::Battle then = r;
            sim::Battle next = r;
            next.pulse();
            std::vector<std::vector<units::Left>> ends;
            for (size_t i = 0; i < r.companies.size(); ++i) late.bodies(int(i)), ends.push_back(late.tracks[i].left_);
            late.show(then, next);
            for (size_t i = 0; i < r.companies.size(); ++i) if (!next.companies[i].gone() && !then.companies[i].gone()) {
                const auto& n = late.bodies(int(i));
                for (size_t k = 0; k < n.size(); ++k) if (!late.tracks[i].out[k]) { float x, y, h; bool go; late.at(int(i), k, 0, 1, x, y, h, go); jumped += std::hypot(ends[i][k].x + ends[i][k].ox - x, ends[i][k].y + ends[i][k].oy - y) > 0.3f; }
            }
            // Away for twenty minutes, and back: what lay there still lies there.
            const size_t lay = late.fallen.size();
            for (int k = 0; k < 20; ++k) next.step();
            const sim::Battle much = next;
            next.step(), late.show(much, next);
            if (late.fallen.size() < lay) fail("the dead are gone when one comes back");
            for (size_t i = 0; i < next.companies.size(); ++i) for (int kind = 0; kind < 2; ++kind) {
                const auto& c = next.companies[i];
                int lie = 0, should = 0;
                for (auto& f : late.fallen) lie += f.company == int(i) && f.kind == (kind ? units::Fallen::Broken : units::Fallen::Burnt);
                for (int k = 0; k < sim::kKinds; ++k) should += kind ? c.broken[k] : c.wrecked[k];
                if (!kind && lie != should) fail(c.name + ": " + std::to_string(lie) + " wrecks lie there after a gap, " + std::to_string(should) + " were lost");
            }
        }
        printf("seen for the first time in the middle: %.0f %% stand as if one had always looked, %zu of %zu that move are moving\n", 100.0 * double(formed) / double(companies), right, moving);
        if (formed * 100 < companies * 90 || right * 100 < moving * 95) fail("whoever is seen for the first time stands wrong");
        if (wrong) fail(std::to_string(wrong) + " companies have the wrong strength when first seen");
        if (jumped) fail(std::to_string(jumped) + " figures jump in the minute after they are first seen");
        // Those behind the line: as many carts, lorries and men as the table says, and nobody in armour.
        {
            const units::Cast carts = units::make(units::kitOf("supply column", sim::Branch::Rifle, units::German, 120, "rifles:120", "horse wagon:30,field kitchen:1"), 1), staff = units::make(units::kitOf("division staff", sim::Branch::MotorRifle, units::German, 90, "rifles:90", "staff car:12,lorry:14"), 1);
            auto count = [](const units::Cast& c, auto&& f) { return int(std::count_if(c.items.begin(), c.items.end(), f)); };
            auto carries = [](const units::Item& it) { return it.role == units::Item::Transport; };
            auto men = [](const units::Item& it) { return units::man(it.model); };
            if (!carts.service || !staff.service || count(carts, carries) != 31 || count(staff, carries) != 26 || count(carts, men) != 120 || count(staff, men) != 90 || carts.travel != units::Travel::Foot || staff.travel != units::Travel::Truck) fail("a supply column or a staff is dressed wrong");
            if (count(carts, [](auto& it) { return it.role == units::Item::Fighting; }) + count(staff, [](auto& it) { return it.role == units::Item::Fighting; })) fail("lorries fight");
            if (count(staff, [](auto& it) { return it.ride == 0; }) != 26) fail("a staff's cars have no drivers");
            // Coats on the road in winter; in a hospital's yard only those who nurse are not hurt.
            units::Kit on = units::kitOf("refugees", sim::Branch::Rifle, units::Polish, 60, "", "horse wagon:4");
            on.service = "refugees", on.country = "Poland", on.day = units::dayOf("1939-12-01");
            auto named = [&](const units::Cast& c, const char* part) { return count(c, [&](auto& it) { return men(it) && units::lookName(it.look).find(part) != std::string::npos; }); };
            const int warm = named(units::make(on, 1), "Winter");
            on.winter = true;
            const units::Cast cold = units::make(on, 1);
            if (warm || named(cold, "Winter") != count(cold, men)) fail("people on the road in December: " + std::to_string(named(cold, "Winter")) + " of " + std::to_string(count(cold, men)) + " in winter dress, in summer " + std::to_string(warm));
            units::Kit yard = units::kitOf("hospital", sim::Branch::Rifle, units::German, 40, "", "");
            yard.service = "hospital", yard.country = "Germany", yard.day = on.day;
            const units::Cast hurt = units::make(yard, 1);
            if (named(hurt, "Wounded") + named(hurt, "Nurse") + named(hurt, "Medic") != count(hurt, men)) fail("soldiers in full gear among a hospital's wounded");
        }
        // Mules in the mountains: one man to each, no carts and no teams, and a gun in a column is nowhere but on them. Not in Germany, and not for howitzers.
        {
            auto made = [](const char* name, sim::Branch branch, units::Nation nation, const char* country, int men, const char* weapons) {
                units::Kit k = units::kitOf(name, branch, nation, men, weapons, "");
                k.country = country, k.special = units::specialDress(name, country);
                if (branch == sim::Branch::Artillery) k.march = 130;
                return units::make(k, 1);
            };
            auto check = [&](const units::Cast& c, int men, int mules, int carts, const char* what) {
                int has = 0, on = 0, packs = 0;
                for (auto& it : c.items) {
                    has += units::man(it.model), on += it.role == units::Item::Transport;
                    if (it.role == units::Item::Team && it.host >= 0 && units::man(c.items[size_t(it.host)].model)) ++packs;
                    if (it.packed && std::fabs(it.at[units::Column].x) > c.column / 2 + 1) fail(std::string(what) + ": a gun lies beyond its column");
                }
                if (has != men || packs != mules || on != carts) fail(std::string(what) + ": " + std::to_string(has) + " men, " + std::to_string(packs) + " mules, " + std::to_string(on) + " carts and limbers");
            };
            check(made("Italian mountain battery", sim::Branch::Artillery, units::Polish, "Italy", 145, "75 mm mountain guns:4,light machine guns:2"), 145, 36, 0, "a mountain battery");
            check(made("Italian Alpine company", sim::Branch::Rifle, units::Polish, "Italy", 220, "rifles:155,light machine guns:9,heavy machine guns:3,50 mm mortars:3"), 220, 20, 0, "an Alpine company");
            check(made("Italian rifle company", sim::Branch::Rifle, units::Polish, "Italy", 145, "rifles:100,light machine guns:12"), 145, 4, 1, "an Italian rifle company");
            check(made("75 mm mountain battery", sim::Branch::Artillery, units::German, "Germany", 140, "75 mm mountain guns:4,light machine guns:2"), 140, 0, 7, "a German mountain battery");
            check(made("Greek mountain howitzer battery", sim::Branch::Artillery, units::Polish, "Greece", 175, "105 mm howitzers:4"), 175, 0, 7, "a battery of howitzers");
        }
        // A train made up by its name, with models that are not there but said to be: as many wagons that fight as the battle has.
        {
            units::wagonNamed = [](const std::string&, uint16_t& look, float& length) { return look = 0, length = 10, true; };
            units::Kit k = units::kitOf("armoured train", sim::Branch::Train, units::Polish, 190, "", "artillery wagon:2,assault wagon:2");
            k.country = "Poland", k.special = "Smialy";
            const units::Cast c = units::make(k, 1);
            units::wagonNamed = nullptr;
            int fight[2] = {};
            float least = 1e9f, most = -1e9f;
            for (auto& it : c.items) { if (it.role == units::Item::Fighting) ++fight[it.group ? 1 : 0]; least = std::min(least, it.at[0].x), most = std::max(most, it.at[0].x); }
            if (c.items.size() != 7 || fight[0] != 2 || fight[1] != 2 || std::fabs(most - least - 6 * 10.1f) > 0.1f) fail("Smialy: " + std::to_string(c.items.size()) + " wagons, " + std::to_string(fight[0]) + " and " + std::to_string(fight[1]) + " that fight, over " + std::to_string(most - least) + " m");
        }
        // Dressed as what it was: the men and guns of the outfit, and the shots of the battle's rules come from them.
        units::Field f;
        const units::Cast ranger = units::make(units::kitOf("Polish machine-gun company of 1939", sim::Branch::MachineGun, units::Polish, 200, "rifles:120,heavy machine guns:12,81 mm mortars:2", ""), 1);
        sim::Battle g;
        scenario::mokra(world, g, scene, {});
        for (auto& c : g.companies) f.dress.push_back(sim::types[c.type].branch == sim::Branch::MachineGun ? &ranger : nullptr);
        size_t shots = 0, from = 0;
        for (int minute = 0; minute < 400; ++minute) {
            const sim::Battle was = g;
            g.step(), f.show(was, g);
            for (size_t i = 0; i < g.companies.size(); ++i) if (f.dress[i]) {
                f.place(g, int(i));
                for (uint32_t q = f.volleys.back().first[i]; q < f.volleys.back().first[i + 1]; ++q) ++shots, from += f.volleys.back().shots[q].item >= 0;
            }
        }
        if (!shots || from * 100 < shots * 95) fail("only " + std::to_string(from) + " of " + std::to_string(shots) + " shots of a company in other dress come from its weapons");
    }

    // At rest in a hamlet of one, two or three yards nobody heaps a whole company into them.
    {
        sim::Battle r;
        scenario::mokra(world, r, scene, {});
        size_t foot = 0;
        while (foot < r.companies.size() && units::castOf(r.companies[foot].type, r.companies[foot].side).travel != units::Travel::Foot) ++foot;
        if (foot == r.companies.size()) foot = 0;               // riders then: men and horses
        int hamlets = 0, asked = 0;
        float offBy = 0;
        double sumOff = 0;
        size_t thickest = 0;
        units::Land ground;
        ground.ox = scene.x, ground.oy = scene.y;
        for (int y = 2000; y < r.ground.h * r.ground.cell - 2000 && hamlets < 12; y += 700) for (int x = 2000; x < r.ground.w * r.ground.cell - 2000 && hamlets < 12; x += 700) {
            for (int q = 0; q < 9; ++q) ground.load(world, scene.x + x + (q % 3 - 1) * 200, scene.y + y + (q / 3 - 1) * 200);
            for (int k = 0; k < 4000; ++k) {                    // the chart for vehicles against the things themselves
                const float u = float(x) + 350 * std::sin(float(k) * 12.9898f), v = float(y) + 350 * std::sin(float(k) * 78.233f), exact = ground.clearance(u, v, 4), rough = ground.space(u, v, 4);
                if (exact > -0.5f) { offBy = std::max(offBy, std::fabs(exact - rough)), sumOff += double(std::fabs(exact - rough)), ++asked; }
            }
            const size_t yards = ground.yards(float(x), float(y), 130, 24).size();
            if (!yards || yards > 3) continue;
            ++hamlets;
            auto& c = r.companies[foot];
            c.x = x * 10, c.y = y * 10, c.path.clear(), c.dug = 0, c.moving = c.fired = false, c.target = -1, c.suppression = 0;
            units::Field f;
            f.land.ox = scene.x, f.land.oy = scene.y;
            for (int q = 0; q < 9; ++q) f.land.load(world, scene.x + x + (q % 3 - 1) * 200, scene.y + y + (q / 3 - 1) * 200);
            f.show(r, r);
            const auto& bodies = f.bodies(int(foot));
            if (f.tracks[foot].s[2].form != units::Rest) { fail("a company left alone does not rest"); break; }
            for (size_t i = 0; i < bodies.size(); ++i) {
                size_t near = 0;
                for (size_t k = 0; k < bodies.size(); ++k) near += std::hypot(bodies[i].x1 - bodies[k].x1, bodies[i].y1 - bodies[k].y1) < 4.5f;
                thickest = std::max(thickest, near);
            }
        }
        printf("quarters in %d hamlets: at most %zu men and horses within 4.5 m of one\n", hamlets, thickest);
        printf("room for vehicles out of the chart: off by %.2f m at most, %.3f on the whole, of %d\n", double(offBy), sumOff / std::max(1, asked), asked);
        if (offBy > 0.75f || sumOff / std::max(1, asked) > 0.06) fail("the chart for vehicles is wrong");
        if (hamlets < 5 || thickest > 26) fail("a company at rest stands in a heap");
    }

    // Nobody skates: whoever is drawn at a pace between life and twenty times that seems to move as fast as such a thing can,
    // from any height. And while the pace and the height change nobody jumps, turns back or is late.
    {
        std::vector<sim::Battle> days;
        sim::Battle now;
        scenario::mokra(world, now, scene, {});
        std::vector<size_t> from;
        for (int minute = 0; minute < 345; ++minute) {
            const bool keep = (minute >= 240 && minute < 248) || (minute >= 330 && minute < 338);
            if (keep && (minute == 240 || minute == 330)) from.push_back(days.size()), days.push_back(now);
            if (!keep) now.step();
            else do now.pulse(), days.push_back(now); while (now.beat);
        }
        struct Speeds { std::vector<float> men, tanks, march, drive; } seen;
        auto film = [&](std::function<std::pair<double, double>(double)> view, bool steady) {       // times, metres of distance, by seconds
            double backwards = 0;
            size_t late = 0, off = 0, rounds = 0;
            for (size_t w = 0; w < from.size(); ++w) {
                const size_t end = w + 1 < from.size() ? from[w + 1] : days.size();
                units::Field f;
                f.sync(days[from[w]], days[from[w]], false);
                double t = 0;
                for (size_t k = from[w] + 1; k < end; ++k) {
                    const sim::Battle &was = days[k - 1], &is = days[k];
                    auto [times, dist] = view(t);
                    f.hurry = float(times) / units::drawnSize(float(dist));
                    f.beat(was, is);
                    const double secs = is.seconds() - was.seconds();
                    std::map<std::pair<size_t, size_t>, std::array<float, 3>> last;
                    double share = 0;
                    float size = units::drawnSize(float(dist));
                    for (double step = 0; share < 1; share = std::min(1.0, share + step)) {
                        std::tie(times, dist) = view(t);
                        step = times / secs / 30, t += 1 / 30.0;
                        size = units::drawnSize(float(dist)), f.hurry = float(times) / size;
                        for (size_t i = 0; i < is.companies.size(); ++i) {
                            const units::Track& c = f.tracks[i];
                            const bool marches = c.s[1].form == units::Column && c.s[2].form == units::Column && c.cast->travel != units::Travel::Rail;
                            if (was.companies[i].gone() || !c.s[2].moving || (!marches && (!c.s[2].assault || c.s[1].form != units::Line || c.s[2].form != units::Line))) continue;
                            f.bodies(int(i));
                            if (f.retime(f.tracks[i], float(share))) f.volleys.back().placed[i] = 0;
                            f.place(is, int(i));
                            for (size_t m = 0; m < c.bodies.size(); ++m) {
                                const auto& it = c.cast->items[m];
                                const units::Body& o = c.bodies[m];
                                if (marches && steady && !c.out[m] && o.host < 0 && m % 5 == 0) {
                                    float x, y, h;
                                    bool go;
                                    f.at(int(i), m, float(share), size, x, y, h, go);
                                    auto [q, fresh] = last.try_emplace({i, m}, std::array<float, 3>{x, y, 0});
                                    if (!fresh) (units::man(it.model) && it.seat == units::kClips ? seen.march : seen.drive).push_back(std::hypot(x - q->second[0], y - q->second[1]) / f.drawnAs(c, m, float(share), size) * 30), q->second = {x, y, 0};
                                    continue;
                                }
                                if (marches || c.out[m] || o.host >= 0 || (it.role != units::Item::Rifleman && it.role != units::Item::Fighting)) continue;
                                float x, y, h;
                                bool go;
                                f.at(int(i), m, float(share), size, x, y, h, go);
                                const float u = std::clamp((float(share) - o.t0) / o.dt, 0.0f, 1.0f);
                                auto [q, fresh] = last.try_emplace({i, m}, std::array<float, 3>{x, y, u});
                                if (!fresh) {
                                    backwards = std::max(backwards, double(q->second[2] - u));
                                    if (steady && u > 0 && u < 1 && go) (it.role == units::Item::Fighting ? seen.tanks : seen.men).push_back(std::hypot(x - q->second[0], y - q->second[1]) / size * 30);
                                    if (share + step >= 1 && o.t0 + o.dt > 1.001f) ++late;
                                    q->second = {x, y, u};
                                }
                            }
                        }
                    }
                    if (!steady) for (size_t i = 0; i < is.companies.size(); ++i) if (f.volleys.back().placed[i])
                        for (uint32_t q = f.volleys.back().first[i]; q < f.volleys.back().first[i + 1]; ++q) {
                            const units::Round& r = f.volleys.back().shots[q];
                            if (r.item < 0 || r.s.at / float(secs) < f.tracks[i].retimed || f.tracks[i].cast->travel == units::Travel::Rail) continue;
                            float x, y, h;
                            bool go;
                            f.at(int(i), size_t(r.item), r.s.at / float(secs), 1, x, y, h, go), ++rounds;
                            off += std::hypot(r.s.x + r.ox - x, r.s.y + r.oy - y) > 6;
                        }
                }
            }
            if (backwards > 1e-4) fail("somebody turns back when the pace changes: " + std::to_string(backwards));
            if (late) fail(std::to_string(late) + " men are not there when the minute ends");
            if (!steady && (off || !rounds)) fail(std::to_string(off) + " of " + std::to_string(rounds) + " shots come from where the man was before the pace changed");
        };
        auto at = [](std::vector<float>& v, double q) { std::sort(v.begin(), v.end()); return v.empty() ? 0.0f : v[size_t(q * double(v.size() - 1))]; };
        for (double times : {1.0, 3.0, 10.0, 20.0}) for (double dist : {150.0, 600.0, 2000.0}) {
            if (times / units::drawnSize(float(dist)) > units::kTooFast) { printf("%3.0f times from %4.0f m: counters\n", times, dist); continue; }
            seen = {};
            film([&](double) { return std::pair{times, dist}; }, true);
            const float men = at(seen.men, 0.99), half = at(seen.men, 0.5), tanks = at(seen.tanks, 0.99), slow = at(seen.tanks, 0.5);
            printf("%3.0f times from %4.0f m: men run at %.1f, at most %.1f m/s; tanks drive at %.0f, at most %.0f km/h\n", times, dist, half, men, slow * 3.6f, tanks * 3.6f);
            if (!seen.march.empty()) printf("                      on the march: men %.1f, at most %.1f m/s", at(seen.march, 0.5), at(seen.march, 0.99));
            if (!seen.drive.empty()) printf("%s; riders and vehicles %.0f, at most %.0f km/h", seen.march.empty() ? "                      on the march" : "", at(seen.drive, 0.5) * 3.6f, at(seen.drive, 0.99) * 3.6f);
            puts("");
            if (seen.men.empty() || men > 7.5f || tanks * 3.6f > 75) fail("they skate");
        }
        film([](double t) { const double d = 1000 * std::exp(1.6 * std::sin(t * 0.7)); return std::pair{std::min(10.0, std::max(3.0, d / 120)), d}; }, false);
        film([](double t) { return std::pair{std::exp(1.5 * (1 + std::sin(t * 0.9))), 700.0}; }, false);
    }
    printf("%zu bombardments of a place, %zu smoke shells, %zu raids; %d captured, %zu parties home; %zu men got out of their vehicles; %zu of %zu shots have a man or gun behind them, %zu were not fired because everybody ran\n", planned, smoke, raids, captured, homewards, bailed, tied, fired, held);
    printf("%d men lost, %zu on the field, %zu fallen in all; %zu shells of the record seen to fall, %zu men thrown by them; on the march nobody goes more than %.0f m further in a minute than his company (%s)\n", lost, dead, one.fallen.size(), shells, thrown, worst, who.c_str());
    for (auto& [kind, n] : kinds) if (n > 8) printf("%d faults like \"%s\"\n", n, kind.c_str());
    if (bad) printf("units FAILED, %d faults, %d of them missing models\n", bad, lacking);
    else puts("units passed");
    return bad != 0;
}
