// Weapons, vehicles and company types of the battle. The numbers, with their sources and with what is ours in them, are in
// data/oob: weapons.tsv, vehicles.tsv, company_types.tsv. This file only reads them; the build puts them into the program.
//
// Penetration is millimetres of plate at 30 degrees, compared with plate as built. A minute of a battery's fire is two or
// three rounds a gun, so the 90 minutes of a light field howitzer are one issue of 225 rounds (from memory, to be confirmed);
// the column has one more for the day. "soft", "noise", "shots" and "hit500" are effects of one weapon in one minute; for
// the first fifteen weapons they were fitted with the battle runner, for the others derived from those by rule.
#include "sim.hpp"
#include "tables.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>

namespace sim {
namespace {
struct Tables {
    std::deque<std::string> names;                              // they stay where they are
    std::vector<Weapon> weapons;
    std::vector<Vehicle> vehicles;
    std::vector<CompanyType> types;
    std::map<std::string, int> weapon, vehicle, type;
};
struct Sheet {                                                  // tab-separated, the first line names the columns, # comments
    std::vector<std::string> head;
    std::vector<std::vector<std::string>> rows;
    explicit Sheet(const std::string& text) {
        for (size_t at = 0; at < text.size();) {
            size_t end = text.find('\n', at);
            if (end == std::string::npos) end = text.size();
            std::string line = text.substr(at, end - at);
            at = end + 1;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> v;
            for (size_t a = 0;;) { const size_t b = line.find('\t', a); v.push_back(line.substr(a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) break; a = b + 1; }
            if (head.empty()) head = v; else rows.push_back(v);
        }
    }
    std::string of(const std::vector<std::string>& r, const char* column) const {
        for (size_t i = 0; i < head.size() && i < r.size(); ++i) if (head[i] == column) return r[i];
        return "";
    }
};
bool read(const std::string& w, const std::string& v, const std::string& t, Tables& out, std::string& error) {
    auto keep = [&](const std::string& s) { out.names.push_back(s); return out.names.back().c_str(); };
    auto number = [](const std::string& s) { return s.empty() ? 0.0f : std::strtof(s.c_str(), nullptr); };
    const Sheet ws(w), vs(v), ts(t);
    for (auto& r : ws.rows) {
        auto n = [&](const char* c) { return number(ws.of(r, c)); };
        const std::string name = ws.of(r, "name");
        if (name.empty() || out.weapon.count(name)) return error = "weapons.tsv: no name, or twice: " + name, false;
        out.weapon[name] = int(out.weapons.size());
        // By name, here and below: several hands add columns, and one in the wrong place would be taken for its neighbour without a word.
        out.weapons.push_back({.name = keep(name), .range = int(n("range")), .soft = n("soft"), .noise = n("noise"), .shots = n("shots"), .hit500 = n("hit500"),
                               .pierce100 = n("p100"), .pierce500 = n("p500"), .pierce1000 = n("p1000"), .indirect = n("indirect") != 0, .minutes = int(n("minutes")),
                               .least = int(n("min_range")), .smoke = n("smoke") != 0, .shell = n("shell_kg"), .calibre = n("calibre_mm"), .speed = n("velocity_ms"), .airRange = n("air_range"), .air = n("air"), .rate = n("rate")});
    }
    auto find = [&](const std::map<std::string, int>& m, const std::string& name) { auto i = m.find(name); return i == m.end() ? -1 : i->second; };
    for (auto& r : vs.rows) {
        auto n = [&](const char* c) { return number(vs.of(r, c)); };
        const std::string name = vs.of(r, "name"), gun = vs.of(r, "gun");
        const Vehicle q{.name = keep(name), .front = n("front"), .side = n("side"), .road = int(n("road")), .cross = int(n("cross")), .crew = int(n("crew")),
                        .weapon = find(out.weapon, vs.of(r, "weapon")), .gun = gun.empty() ? -1 : find(out.weapon, gun), .tonnes = n("tonnes")};
        if (name.empty() || out.vehicle.count(name) || q.weapon < 0 || (!gun.empty() && q.gun < 0) || q.front <= 0 || q.side <= 0) return error = "vehicles.tsv: " + name + " has no name, no plate or an unknown weapon", false;
        out.vehicle[name] = int(out.vehicles.size()), out.vehicles.push_back(q);
    }
    static const std::map<std::string, Branch> branches = {{"Rifle", Branch::Rifle}, {"Cavalry", Branch::Cavalry}, {"MotorRifle", Branch::MotorRifle}, {"MachineGun", Branch::MachineGun}, {"AntiTank", Branch::AntiTank}, {"Artillery", Branch::Artillery},
        {"Tank", Branch::Tank}, {"ArmouredCar", Branch::ArmouredCar}, {"Tankette", Branch::Tankette}, {"Engineer", Branch::Engineer}, {"Train", Branch::Train}, {"AntiAir", Branch::AntiAir}};
    for (auto& r : ts.rows) {
        const std::string name = ts.of(r, "company_type"), usual = ts.of(r, "typical");
        const auto b = branches.find(ts.of(r, "branch"));
        CompanyType q{};
        q.name = keep(name), q.nation = keep(ts.of(r, "nation")), q.men = int(number(ts.of(r, "men"))), q.march = int(number(ts.of(r, "march"))), q.assault = int(number(ts.of(r, "assault")));
        q.usual = usual == "rifle" ? Usual::Rifle : usual == "gun" ? Usual::Gun : usual == "tank" ? Usual::Tank : Usual::No;
        for (auto& g : q.group) g.weapon = -1, g.count = 0;
        for (auto& g : q.vehicles) g.vehicle = -1, g.count = 0;
        if (name.empty() || out.type.count(name) || b == branches.end() || q.men < 1 || q.march < 1 || q.assault < 1) return error = "company_types.tsv: " + name + ": name, branch, men or pace", false;
        q.branch = b->second;
        auto list = [&](const std::string& s, const std::map<std::string, int>& known, int room, auto put) {     // "rifles:120,light machine guns:9"
            int k = 0;
            for (size_t a = 0; a < s.size();) {
                size_t end = s.find(',', a);
                if (end == std::string::npos) end = s.size();
                const std::string one = s.substr(a, end - a);
                const size_t colon = one.rfind(':');
                const int what = colon == std::string::npos ? -1 : find(known, one.substr(0, colon)), n = colon == std::string::npos ? 0 : std::atoi(one.c_str() + colon + 1);
                if (what < 0 || n < 1 || k >= room) return false;
                put(k++, what, n), a = end + 1;
            }
            return true;
        };
        const bool ok = list(ts.of(r, "weapons"), out.weapon, kGroups, [&](int k, int w_, int n) { q.group[k].weapon = w_, q.group[k].count = n; }) &&
                        list(ts.of(r, "vehicles"), out.vehicle, kKinds, [&](int k, int v_, int n) { q.vehicles[k].vehicle = v_, q.vehicles[k].count = n; });
        const bool wheels = q.branch == Branch::Tank || q.branch == Branch::ArmouredCar || q.branch == Branch::Tankette || q.branch == Branch::Train;
        if (!ok || wheels != (q.vehicles[0].vehicle >= 0) || wheels == (q.group[0].weapon >= 0) || ((q.branch == Branch::AntiTank || q.branch == Branch::AntiAir) && q.group[1].weapon < 0)) return error = "company_types.tsv: " + name + ": its weapons or vehicles", false;
        out.type[name] = int(out.types.size()), out.types.push_back(q);
    }
    if (out.weapons.empty() || out.types.empty()) return error = "no weapons or no companies", false;
    return true;
}
Tables& tables() {
    static Tables t = [] { Tables q; std::string error; if (!read(k_weapons, k_vehicles, k_company_types, q, error)) { std::fprintf(stderr, "%s\n", error.c_str()); std::abort(); } return q; }();
    return t;
}
}  // namespace

const Weapon* weapons = tables().weapons.data();
const Vehicle* vehicles = tables().vehicles.data();
const CompanyType* types = tables().types.data();

bool define(const std::string& w, const std::string& v, const std::string& t, std::string& error) {
    Tables q;
    if (!read(w, v, t, q, error)) return false;
    tables() = std::move(q);
    weapons = tables().weapons.data(), vehicles = tables().vehicles.data(), types = tables().types.data();
    return true;
}
int typeByName(const char* n) { auto i = tables().type.find(n); return i == tables().type.end() ? -1 : i->second; }
int typeCount() { return int(tables().types.size()); }
int weaponCount() { return int(tables().weapons.size()); }
int usualType(const char* nation, Usual what) {
    const auto& all = tables().types;
    for (size_t i = 0; i < all.size(); ++i) if (all[i].usual == what && !std::strcmp(all[i].nation, nation)) return int(i);
    return -1;
}
}  // namespace sim
