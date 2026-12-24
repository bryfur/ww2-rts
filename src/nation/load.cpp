// Reads data/nation/*.tsv: the only part of this library that touches files. Columns are described in docs/economy.md.
#include "nation/nation.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>

namespace nation {
namespace {

struct Table {
    std::string file;
    std::vector<std::string> columns;
    std::vector<std::vector<std::string>> rows;
    std::vector<int> line;
    mutable std::string wrong;                                  // the first cell that is not what it should be
    bool read(const std::string& path, std::string& error) {
        std::ifstream in(path);
        if (!in) { error = "cannot read " + path; return false; }
        file = path;
        std::string s;
        for (int n = 1; std::getline(in, s); ++n) {
            if (!s.empty() && s.back() == '\r') s.pop_back();
            if (s.empty() || s[0] == '#') continue;
            std::vector<std::string> cells;
            for (size_t at = 0;;) { size_t e = s.find('\t', at); cells.push_back(s.substr(at, e - at)); if (e == std::string::npos) break; at = e + 1; }
            if (columns.empty()) columns = cells; else cells.resize(columns.size()), rows.push_back(cells), line.push_back(n);
        }
        return true;
    }
    const std::string& at(size_t row, const char* column) const {
        static const std::string none;
        auto c = std::find(columns.begin(), columns.end(), column);
        return c == columns.end() ? none : rows[row][size_t(c - columns.begin())];
    }
    double number(size_t row, const char* column) const {       // empty is 0; anything else must be a number to its end
        const std::string& s = at(row, column);
        char* end = nullptr;
        const double v = std::strtod(s.c_str(), &end);
        if ((*end != 0 || !std::isfinite(v)) && wrong.empty()) wrong = where(row) + ": '" + s + "' in " + column + " is not a number";
        return v;
    }
    int64_t scaled(size_t row, const char* column = "value") const;
    std::string where(size_t row) const { return file + ":" + std::to_string(line[row]); }
};

// Everything in the economy is kept in kilograms, heads, thousandths of a mark and so on; the files say what they mean.
int64_t scaled(double v, const std::string& unit, bool& known) {
    static const std::pair<const char*, double> units[] = {{"t", 1e3}, {"kt", 1e6}, {"Mt", 1e9}, {"thousand", 1e3}, {"million", 1e6}, {"MRM", 1e3}, {"kRM", 1}};
    for (auto& u : units) if (unit == u.first) return int64_t(std::llround(v * u.second));
    known = unit.empty();
    return int64_t(std::llround(v));
}
int64_t Table::scaled(size_t row, const char* column) const {
    bool known = true;
    const int64_t v = nation::scaled(number(row, column), at(row, "unit"), known);
    if (!known && wrong.empty()) wrong = where(row) + ": unknown unit '" + at(row, "unit") + "'";
    return v;
}
template <size_t N> int pick(const char* const (&names)[N], const std::string& s) {
    for (size_t i = 0; i < N; ++i) if (s == names[i]) return int(i);
    return -1;
}
const char* const kMatId[kMats] = {"coal", "ore", "steel", "copper", "aluminium", "rubber", "explosive", "avgas", "petrol", "diesel", "fueloil", "grain"};
const char* const kPlantId[kPlants + 1] = {"mines", "oremines", "steelworks", "synthetic", "refinery", "buna", "smelters", "powder", "floor"};
const char* const kShopId[kShops] = {"ammo", "guns", "tanks", "trucks", "planes", "ships", "rail", "civil"};
const char* const kShellId[kShells] = {"small", "light", "heavy", "armour", "flak", "bombs"};
const char* const kPoolId[kPools] = {"farm", "base", "arms", "build", "transport", "civil"};
const char* const kServiceId[kServices] = {"army", "air", "navy"};
const char* const kFrontId[kFronts] = {"east", "west", "north", "south", "home"};
const char* const kKindId[kKinds] = {"rifle", "mg", "mortar", "infantry_gun", "at_gun", "field_gun", "heavy_howitzer", "siege_gun", "flak_light", "flak_heavy", "light_tank", "medium_tank",
    "support_tank", "heavy_tank", "assault_gun", "tank_hunter", "carrier", "tractor", "truck", "fighter", "heavy_fighter", "bomber", "dive_bomber", "transport_plane", "other_plane",
    "submarine", "warship", "locomotive", "wagon", "civil_goods"};
// What the war asks of the fronts each day, in the order Replay::rate keeps it.
enum Need { NShells, NPetrol, NDiesel, NAvgas, NDead, NHurt, NTrains, NTanks, NPlanes, NGuns, NTrucks, NPart, kNeeds = NPart + kShells };
const char* const kNeedId[NPart] = {"shells", "petrol", "diesel", "avgas", "dead", "hurt", "trains", "tanks", "planes", "guns", "trucks"};

bool curve(Files& f, const std::string& id, int month, int64_t v) {
    Data& d = *f.data;
    Curve* c = id == "productivity" ? &d.productivity : id == "copper_shell" ? &d.copperShell : id == "copper_arms" ? &d.copperArms : id == "steel_shell" ? &d.steelShell
        : id == "foreign" ? &d.foreign : id == "harvest" ? &d.harvest : id == "rail_weather" ? &d.railWeather : id == "camps" ? &d.camps
        : id == "money" ? &d.money : id == "power" ? &d.power : id == "market" ? &d.market : id == "exports" ? &d.exports : id == "invisibles" ? &d.invisibles : id == "invisibles_free" ? &d.invisiblesFree : id == "labour_service" ? &d.labour : id == "income" ? &d.income : nullptr;
    if (!c && id.rfind("route.", 0) == 0) { int r = d.route(std::string_view(id).substr(6)); if (r >= 0) c = &d.routes[size_t(r)].scale; }
    if (!c) return false;
    c->at.push_back({month, v});
    return true;
}
bool event(Economy* e, Replay* r, const Data& d, const std::string& key, int64_t v, int from = -1) {       // with nulls: is the key known?
    size_t dot = key.find('.');
    std::string a = key.substr(0, dot), b = dot == std::string::npos ? "" : key.substr(dot + 1);
    if (a == "region") { int i = d.region(b); if (i >= 0 && e) e->hold(i, int(v)); return i >= 0; }
    if (a == "route") { int i = d.route(b); if (i >= 0 && e) e->route(i, v != 0); return i >= 0; }
    if (a == "seize") {                                         // tonnes, or pieces
        int m = pick(kMatId, b), g = d.design(b);
        if (e && m >= 0) e->seize(Mat(m), v * 1000, from); else if (e && g >= 0) e->seize(g, v, from);
        return m >= 0 || g >= 0;
    }
    if (a == "gain") {                                          // what a country brings: thousands of RM, or thousands of people
        if (e) b == "exchange" ? e->gain(v, from) : e->join(b == "workers" ? v * 1000 : 0, b == "men" ? v * 1000 : 0, b == "trained" ? v * 1000 : 0);
        return b == "exchange" || b == "workers" || b == "men" || b == "trained";
    }
    if (a == "cause") {                                         // of the plan; the campaign asks its governments instead
        for (size_t i = 0; i < d.causes.size(); ++i) if (d.causes[i].word == b) { if (e) e->learn(int(i)); return true; }
        return false;
    }
    if (a == "war") { if (e) e->mobilise(); return true; }
    if (a == "officers") { if (e) e->officers(v); return true; }
    if (a == "recall") return true;                             // recalls() reads it
    if (a == "bomb") {
        int p = pick(kPlantId, b), s = pick(kShopId, b);
        if (e && p >= 0 && p < kPlants) e->bomb(Plant(p), int(v)); else if (e && s >= 0) e->bomb(Shop(s), int(v));
        return p >= 0 || s >= 0;
    }
    if (a == "need" || a == "away") {
        size_t dot2 = b.find('.');
        int f = pick(kFrontId, b.substr(0, dot2));
        if (f < 0 || dot2 == std::string::npos) return false;
        std::string what = b.substr(dot2 + 1);
        int n = pick(kNeedId, what), c = what.rfind("part_", 0) == 0 ? pick(kShellId, what.substr(5)) : -1;
        if (n < 0 && c < 0) return false;
        if (r && a == "need") r->rate[f][n >= 0 ? n : NPart + c] = v;       // the others: beyond()
        return true;
    }
    return false;
}
// The establishments that history had, added up from the companies of data/oob: the same that stand on the battlefield.
// data/oob, from data/nation or from the folder of another country's economy.
std::string oobOf(const std::string& folder) { return std::filesystem::exists(folder + "/../oob") ? folder + "/../oob/" : folder + "/../../../oob/"; }
bool patterns(const std::string& folder, const std::string& own, Data& d, Table& t, std::string& error) {
    const std::string oob = oobOf(folder);
    std::map<std::string, std::vector<std::array<std::string, 3>>> parts;                       // owner: part, its kind, count
    std::map<std::string, std::string> goods[2], kind;          // equipment of a company and of a support unit; economy's kind of a weapon
    std::map<std::string, std::array<int, 3>> types;            // men, horses, lorries and tractors
    auto open = [&](const std::string& path) { t = {}; return t.read(path, error); };
    if (!open(oob + "structure.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) if (t.at(i, "role") != "field replacement battalion") parts[t.at(i, "owner")].push_back({t.at(i, "part"), t.at(i, "part_kind"), t.at(i, "count")});
    if (!open(oob + "company_types.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) goods[0][t.at(i, "company_type")] = t.at(i, "equipment");
    if (!open(oob + "support_units.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) goods[1][t.at(i, "id")] = t.at(i, "equipment");
    if (!open(oob + "equipment.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) kind[t.at(i, "id")] = t.at(i, "kind");
    if (!open(oob + "division_types.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) types[t.at(i, "type")] = {int(t.number(i, "men")), int(t.number(i, "horses")), int(t.number(i, "trucks"))};
    if (!open(own)) return false;
    std::vector<uint8_t> real(d.types.size());
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Pattern w;
        w.type = d.type(t.at(i, "type")), w.name = t.at(i, "pattern");
        auto of = types.find(w.name);
        if (w.type < 0 || of == types.end() || !parts.count(w.name)) { error = t.where(i) + ": no such type, or no structure for " + w.name; return false; }
        if (!readDate(t.at(i, "from"), w.from)) { error = t.where(i) + ": bad date"; return false; }
        w.men = of->second[0], w.horses = of->second[1];
        std::string missing;
        std::function<void(const std::string&, int, int)> add = [&](const std::string& owner, int n, int deep) {
            for (auto& p : parts[owner]) {
                const int count = n * std::atoi(p[2].c_str());
                if (p[1] == "formation") { if (deep < 8) add(p[0], count, deep + 1); continue; }
                if (p[1] == "company") {
                    auto c = std::find_if(w.companies.begin(), w.companies.end(), [&](auto& x) { return x.first == p[0]; });
                    if (c == w.companies.end()) w.companies.push_back({p[0], count}); else c->second += count;
                }
                std::istringstream in(goods[p[1] != "company"][p[0]]);
                for (std::string x; in >> x;) {
                    const size_t at = x.find(':');
                    const int k = at == std::string::npos ? -1 : pick(kKindId, kind[x.substr(0, at)]);
                    if (k < 0) missing = x; else w.need[k] += count * std::atoi(x.c_str() + at + 1);
                }
            }
        };
        add(w.name, 1, 0);
        if (!missing.empty()) { error = t.where(i) + ": " + w.name + " has equipment the economy does not know: " + missing; return false; }
        w.need[Tractor] = int(t.number(i, "tractor")), w.need[Truck] = std::max(0, of->second[2] - w.need[Tractor]);
        if (!real[size_t(w.type)] && w.from <= d.begins + 31) {  // the real ones take the place of ours; one that comes later stands beside it
            real[size_t(w.type)] = 1;
            std::erase_if(d.army, [&](auto& a) { return a.first == w.type; });
            d.patterns[size_t(w.type)] = w;
            if (const int n = int(t.number(i, "start"))) d.army.push_back({w.type, n});
        } else {
            d.patterns.push_back(w);
            if (const int n = int(t.number(i, "start"))) d.army.push_back({int(d.patterns.size()) - 1, n});
        }
    }
    if (!t.wrong.empty()) { error = t.wrong; return false; }
    return true;
}
// The divisions of the plan: the rows of data/oob/raising.tsv whose step is in steps.tsv.
bool planned(const std::string& folder, const std::string& own, const std::string& causes, Data& d, Table& t, std::string& error) {
    struct Step { std::string id; std::vector<std::string> units, needs; int type, first, last; bool turns; };
    std::vector<Step> steps;
    auto split = [](const std::string& s) { std::vector<std::string> v; std::istringstream in(s); for (std::string x; std::getline(in, x, ',');) if (!x.empty()) v.push_back(x); return v; };
    auto cause = [&](const std::string& w) { for (size_t i = 0; i < d.causes.size(); ++i) if (d.causes[i].word == w) return int(i); return -1; };
    if (t = {}; !t.read(causes, error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) { Cause c{t.at(i, "cause")}; if (!readDate(t.at(i, "history"), c.history)) { error = t.where(i) + ": bad date"; return false; } d.causes.push_back(c); }
    if (t = {}; !t.read(own, error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Step s{t.at(i, "step"), split(t.at(i, "units")), split(t.at(i, "needs")), d.type(t.at(i, "type")), -1, -1, t.number(i, "turns") != 0};
        if (s.type < 0) { error = t.where(i) + ": no such type"; return false; }
        if ((!t.at(i, "first").empty() && !readDate(t.at(i, "first"), s.first)) || (!t.at(i, "last").empty() && !readDate(t.at(i, "last"), s.last))) { error = t.where(i) + ": bad date"; return false; }
        steps.push_back(s);
    }
    if (t = {}; !t.read(oobOf(folder) + "raising.tsv", error)) return false;
    // An id of 1936 lacks the m of those that got lorries in 1937.
    auto same = [](std::string a, std::string b) { for (auto* x : {&a, &b}) if (x->size() > 5 && x->compare(0, 5, "ger_d") == 0 && x->back() == 'm') x->pop_back(); return a == b; };
    std::vector<std::vector<std::string>> parents;
    for (auto& s : steps) {
        std::vector<size_t> rows;
        for (size_t i = 0; i < t.rows.size(); ++i) if (t.at(i, "level") == "division" && (s.units.empty() ? t.at(i, "step") == s.id : std::any_of(s.units.begin(), s.units.end(), [&](auto& u) { return u.back() == '*' ? t.at(i, "step") == s.id && t.at(i, "id").rfind(u.substr(0, u.size() - 1), 0) == 0 : u == t.at(i, "id"); }))) rows.push_back(i);
        if (rows.empty()) { error = own + ": nothing in raising.tsv for " + s.id; return false; }
        for (size_t k = 0; k < rows.size(); ++k) {
            const size_t i = rows[k];
            Planned p;
            int day = 0;
            p.id = t.at(i, "id"), p.name = t.at(i, "name"), p.garrison = t.at(i, "garrison"), p.step = s.id, p.lon = t.number(i, "lon"), p.lat = t.number(i, "lat"), p.type = s.type, p.turns = s.turns;
            if (const size_t cut = p.name.find(" (motorised)"); cut != std::string::npos) p.name.erase(cut);      // as yet on foot
            if (!readDate(t.at(i, "raised"), day)) { error = t.where(i) + ": bad date"; return false; }
            int from = d.begins;
            for (auto& w : s.needs) { const int c = cause(w); if (c < 0) { error = own + ": no such cause " + w; return false; } p.causes.push_back(c), from = std::max(from, d.causes[size_t(c)].history); }
            p.there = !s.turns && day < d.begins, p.history = s.turns ? s.first : day;
            // By the plan it is fit on that day, so it is begun as long before as it learns; or the step says between which days its divisions are begun.
            const int lead = std::min(int(t.number(i, "months") * 30), d.types[size_t(s.type)].weeks * 7);
            const int begun = s.first < 0 ? day - lead : s.last < 0 || rows.size() < 2 ? s.first : s.first + int((s.last - s.first) * int(k) / int(rows.size() - 1));
            p.after = std::max(0, begun - from), p.called = int(t.number(i, "months") * 30 + 0.5);
            d.plan.push_back(p), parents.push_back(split(t.at(i, "parents")));
        }
    }
    for (size_t i = 0; i < d.plan.size(); ++i) for (auto& w : parents[i]) {
        Planned& p = d.plan[i];
        const size_t had = p.parents.size();
        for (size_t k = 0; k < d.plan.size(); ++k) if (k != i && !d.plan[k].turns && same(d.plan[k].id, w)) p.parents.push_back(int(k));
        if (p.parents.size() == had) p.made.push_back(w);
    }
    if (!t.wrong.empty()) { error = t.wrong; return false; }
    return true;
}
}  // namespace

int kindOf(std::string_view id) { return pick(kKindId, std::string(id)); }
bool load(const std::string& folder, Files& f, std::string& error, const std::string& start) {
    Data& d = *f.data;
    d.folder = folder;
    if (!readDate(start, d.begins)) { error = "no such start: " + start; return false; }
    auto at = [&](const std::string& name) { const std::string own = folder + "/" + start + "/" + name; return !start.empty() && std::filesystem::exists(own) ? own : folder + "/" + name; };
    auto fail = [&](const Table& t, size_t row, const std::string& why) { error = t.where(row) + ": " + why; return false; };
    Table t;
    // Before the next file is read, the last one must have been sound.
    // What every country has in common lies beside Germany's: how strong the powers were, and the calendars.
    auto open = [&](const char* name) {
        if (!t.wrong.empty()) { error = t.wrong; return false; }
        t = Table();
        std::string file = *name ? at(name) : "";
        if (*name && !std::filesystem::exists(file) && std::filesystem::exists(folder + "/../../../nation/" + name)) file = folder + "/../../../nation/" + name;
        return !*name || t.read(file, error);
    };
    std::vector<const int64_t*> given;

    if (!open("start.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const std::string key = t.at(i, "key");
        const int64_t v = t.scaled(i);
        size_t dot = key.find('.');
        std::string a = key.substr(0, dot), b = dot == std::string::npos ? "" : key.substr(dot + 1);
        int64_t* to = nullptr;
        int n = -1;
        if (a == "stock" && (n = pick(kMatId, b)) >= 0) to = &d.stock[n];
        if (a == "shells" && (n = pick(kShellId, b)) >= 0) to = &d.shells[n];
        if (a == "capacity" && (n = pick(kPlantId, b)) >= 0 && n < kPlants) to = &d.capacity[n];
        if (a == "norm" && (n = pick(kPlantId, b)) >= 0 && n < kPlants) to = &d.norm[n];
        if (a == "floor" && (n = pick(kShopId, b)) >= 0) to = &d.floor[n];
        if (a == "men" && (n = pick(kPoolId, b)) >= 0) to = &d.men[n];
        if (a == "women" && (n = pick(kPoolId, b)) >= 0) to = &d.women[n];
        if (a == "foreign" && (n = pick(kPoolId, b)) >= 0) to = &d.foreignShare[n];
        if (a == "service" && (n = pick(kServiceId, b)) >= 0) to = &d.service[n];
        if (to) *to = v, given.push_back(to);
        else if (dot == std::string::npos || a == "war") d.tune.push_back({key, v});
        else return fail(t, i, "unknown key " + key);
    }

    auto all = [&](const char* what, const int64_t* v, int n) {
        for (int i = 0; i < n; ++i) if (std::find(given.begin(), given.end(), v + i) == given.end()) { error = folder + "/start.tsv lacks one of the " + what; return false; }
        return true;
    };
    if (!all("stock", d.stock, kMats) || !all("shells", d.shells, kShells) || !all("capacity", d.capacity, kPlants) || !all("floor", d.floor, kShops) || !all("men", d.men, kPools) || !all("women", d.women, kPools)
        || !all("foreign", d.foreignShare, kPools) || !all("service", d.service, kServices)) return false;
    for (int i = 0; i < kPlants; ++i) if (d.capacity[i] <= 0) { error = folder + "/start.tsv: capacity of " + kPlantId[i] + " must be more than nothing"; return false; }
    for (int i = 0; i < kPlants; ++i) if (!d.norm[i]) d.norm[i] = d.capacity[i];

    if (std::filesystem::exists(folder + "/names.tsv")) {
        if (!open("names.tsv")) return false;
        d.names = {}, d.names.german = false;
        for (size_t i = 0; i < t.rows.size(); ++i) {
            const std::string key = t.at(i, "key"), text = t.at(i, "text");
            std::string* to = key == "land" ? &d.names.land : key == "people" ? &d.names.people : key == "books" ? &d.names.books : key == "weak" ? &d.names.weak : key == "money" ? &d.names.money : key == "bank" ? &d.names.bank : key == "boats" ? &d.names.boats : key == "builders" ? &d.names.builders : key == "office.army" ? &d.names.army : key == "office.arms" ? &d.names.arms : key == "office.air" ? &d.names.air : key == "office.labour" ? &d.names.hands : key == "office.fuel" ? &d.names.fuel : key == "office.rail" ? &d.names.rail : key == "forced" ? &d.names.forced : key == "holder" ? &d.names.holder : key == "labour" ? &d.names.labour : nullptr;
            if (to) *to = text; else if (key == "rate") d.names.rate = std::max(1e-6, std::atof(text.c_str())); else return fail(t, i, "unknown name " + key);
        }
    }

    if (!open("designs.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Design g;
        int kind = pick(kKindId, t.at(i, "kind")), shop = pick(kShopId, t.at(i, "shop"));
        if (kind < 0 || shop < 0) return fail(t, i, "unknown kind or shop");
        g.id = t.at(i, "id"), g.name = t.at(i, "name"), g.kind = Kind(kind), g.shop = Shop(shop);
        if (!readDate(t.at(i, "from"), g.from)) return fail(t, i, "bad date");
        g.price = int64_t(t.number(i, "price_rm")), g.steel = int64_t(t.number(i, "steel_kg")), g.aluminium = int64_t(t.number(i, "aluminium_kg")), g.rubber = int64_t(t.number(i, "rubber_kg"));
        g.build = int(t.number(i, "build_months")), g.learn = int(t.number(i, "learn")), g.stock = int64_t(t.number(i, "stock")), g.fielded = int64_t(t.number(i, "fielded"));
        if (g.price <= 0 || g.build > 13) return fail(t, i, "bad price or building time");
        d.designs.push_back(g);
    }
    if (d.designs.size() > size_t(kDesigns)) { error = "too many designs"; return false; }

    if (!open("regions.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Region r;
        r.id = t.at(i, "id"), r.name = t.at(i, "name");
        for (int p = 0; p <= kPlants; ++p) r.share[p] = int(t.number(i, kPlantId[p]));
        r.held = int(t.number(i, "held")), r.work = int(t.number(i, "working")), r.taken = t.at(i, "taken_from"), r.ownOre = int(t.number(i, "own_ore")), r.moves = int(t.number(i, "moves"));
        d.regions.push_back(r);
    }

    if (!open("routes.tsv")) return false;
    static const char* const months[12] = {"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Route r;
        const int m = pick(kMatId, t.at(i, "good"));
        r.design = m < 0 ? d.design(t.at(i, "good")) : -1;
        if (m < 0 && r.design < 0) return fail(t, i, "unknown good");
        r.id = t.at(i, "id"), r.name = t.at(i, "name"), r.mat = Mat(std::max(0, m));
        if (!t.at(i, "from").empty() && !readDate(t.at(i, "from"), r.from)) return fail(t, i, "bad date");
        if (!t.at(i, "until").empty() && !readDate(t.at(i, "until"), r.until)) return fail(t, i, "bad date");
        for (int k = 0; k < 12; ++k) r.month[k] = int64_t(std::llround(t.number(i, months[k]) * (r.design >= 0 ? 1e3 : 1e6)));
        if (r.design >= 0 && std::any_of(std::begin(r.month), std::end(r.month), [](int64_t n) { return n > 0; })) d.designs[size_t(r.design)].abroad = true;      // what goes out is made at home
        r.pay = int(t.number(i, "pay")), r.open = t.number(i, "open") != 0, r.price = int64_t(t.number(i, "price")), r.free = int(t.number(i, "free"));
        r.sea = t.at(i, "sea"), r.blockade = t.number(i, "blockade") != 0, r.dial = t.number(i, "dial") != 0, r.late = t.number(i, "dial") == 2;
        d.routes.push_back(r);
    }

    if (d.routes.size() > size_t(kRoutes)) { error = "too many routes"; return false; }

    if (!open("curves.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        int day;
        if (!readDate(t.at(i, "month"), day)) return fail(t, i, "bad date");
        if (!curve(f, t.at(i, "id"), t.at(i, "id") == "harvest" ? dateOf(day).year : monthOf(day), t.scaled(i))) return fail(t, i, "unknown curve");
    }

    if (!open("types.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Type y;
        y.id = t.at(i, "id"), y.name = t.at(i, "name"), y.men = int(t.number(i, "men")), y.horses = int(t.number(i, "horses")), y.weeks = int(t.number(i, "weeks")), y.division = t.number(i, "division") != 0, y.wave = int(t.number(i, "wave")), y.air = t.at(i, "service") == "air";
        std::istringstream in(t.at(i, "equipment"));
        for (std::string w; in >> w;) {
            size_t eq = w.find('=');
            int k = pick(kKindId, w.substr(0, eq));
            if (k < 0 || eq == std::string::npos) return fail(t, i, "unknown equipment " + w);
            y.need[k] = std::atoi(w.c_str() + eq + 1);
        }
        d.types.push_back(y);
        const int n = int(t.number(i, "start"));
        Pattern w;                                              // ours, unless establishments.tsv has real ones
        w.type = int(i), w.men = y.men, w.horses = y.horses, std::copy(y.need, y.need + kKinds, w.need);
        d.patterns.push_back(w);
        if (n) d.army.push_back({int(i), n});
    }
    if (d.types.size() > 16) { error = "too many types of division"; return false; }
    for (size_t i = 0; i < t.rows.size(); ++i) if (const std::string b = t.at(i, "becomes"); !b.empty() && (d.types[i].becomes = d.type(b)) < 0) return fail(t, i, "becomes an unknown type " + b);

    for (size_t i = 0; i < t.rows.size(); ++i) {
        const std::string o = t.at(i, "offer");
        d.types[i].offer = o == "armoured" ? Type::Armoured : o == "infantry" ? Type::Infantry : Type::No;
        if (!t.at(i, "since").empty() && !readDate(t.at(i, "since"), d.types[i].since)) return fail(t, i, "bad date");
        std::istringstream in(t.at(i, "turns"));
        for (std::string w; in >> w;) if (const int k = d.type(w); k >= 0) d.types[i].turns.push_back(k); else return fail(t, i, "turns into an unknown type " + w);
    }

    if (!patterns(folder, at("establishments.tsv"), d, t, error)) return false;

    if (std::filesystem::exists(folder + "/" + start + "/steps.tsv") && !planned(folder, at("steps.tsv"), at("causes.tsv"), d, t, error)) return false;
    if (!open("pipeline.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        int day, p = pick(kPlantId, t.at(i, "plant"));
        if (p < 0 || p >= kPlants || !readDate(t.at(i, "month"), day)) return fail(t, i, "bad plant or date");
        if (const int m = monthOf(day) - monthOf(d.begins); m < 1 || m > 23) return fail(t, i, "works on the way must be finished in the two years after the start");
        d.pipeline.push_back({p, monthOf(day), t.scaled(i)});
    }

    if (!open("cohorts.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {                // births to men fit to serve: the factors are in start.tsv
        double men = t.number(i, "births") * double(d.get("cohort_fit")) / 1000;
        d.cohorts.push_back({int(t.number(i, "born")), std::max<int64_t>(0, int64_t(men - t.number(i, "serving")))});
    }

    if (!open("food.tsv")) return false;
    if (t.rows.size() > size_t(kLands)) { error = "food.tsv: more lands than the books have room for"; return false; }
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Land l{t.at(i, "name"), d.region(t.at(i, "region")), {}};
        if (l.region < 0) return fail(t, i, "no such region");
        static const char* const year[kHarvests] = {"1939", "1940", "1941", "1942", "1943", "1944"};
        l.workers = int(t.number(i, "workers"));
        if (int day = 0; l.workers) { if (!readDate(t.at(i, "since"), day)) return fail(t, i, "bad date"); l.since = monthOf(day); }
        for (int k = 0; k < kHarvests; ++k) l.month[k] = int64_t(t.number(i, year[k]) * 1e6);
        d.lands.push_back(l);
    }

    // The record of the war, and for a start before it that of the years between.
    if (!open("")) return false;
    for (const std::string& file : {start.empty() ? std::string() : folder + "/" + start + "/facts.tsv", folder + "/facts.tsv"}) if (!file.empty()) {
    if (!std::filesystem::exists(file) && file != folder + "/facts.tsv") continue;
    if (t = Table(); !t.read(file, error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        int day;
        if (!readDate(t.at(i, "month"), day)) return fail(t, i, "bad date");
        Fact x{monthOf(day), t.at(i, "text"), t.at(i, "source"), t.at(i, "confidence")};
        std::istringstream place(t.at(i, "place"));
        if (place >> x.lon >> x.lat) x.placed = true; else if (!t.at(i, "place").empty()) return fail(t, i, "place is not a longitude and a latitude");
        x.by = t.at(i, "by"), x.own = x.by.empty() || t.at(i, "own") == "1";
        d.facts.push_back(x);
    }
    }

    for (int which = 0; which < 2; ++which) {
        if (!open(which ? "events_history.tsv" : "choices_history.tsv")) return false;
        auto& list = which ? f.events : f.choices;
        for (size_t i = 0; i < t.rows.size(); ++i) {
            Change c{0, t.at(i, "key"), t.scaled(i), t.at(i, "source"), which ? t.at(i, "needs") : ""};
            if (const std::string whose = which ? t.at(i, "from") : ""; !whose.empty()) {
                auto at = std::find(d.robbed.begin(), d.robbed.end(), whose);
                c.from = int(at - d.robbed.begin());
                if (at == d.robbed.end()) d.robbed.push_back(whose);
            }
            if (which) c.war = t.at(i, "war");
            if (!c.needs.empty() && d.region(c.needs) < 0) return fail(t, i, "unknown region " + c.needs);
            if (!readDate(t.at(i, "date"), c.day)) return fail(t, i, "bad date");
            Policy probe;
            if (which ? !event(nullptr, nullptr, d, c.key, 0) : !set(probe, d, c.key, 0)) return fail(t, i, "unknown key " + c.key);
            if (!which && c.day <= d.begins) set(f.start, d, c.key, c.value);
            list.push_back(c);
        }
        std::stable_sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.day < b.day; });
    }

    // Or they stand in a file of their own, for a country whose great war comes on a day that nobody knows: the first row's date is the day it begins.
    if (const std::string own = at("choices_war.tsv"); std::filesystem::exists(own)) {
        if (!open("choices_war.tsv")) return false;
        for (size_t i = 0; i < t.rows.size(); ++i) {
            Change c{0, t.at(i, "key"), t.scaled(i), t.at(i, "source"), ""};
            Policy probe;
            if (!readDate(t.at(i, "date"), c.day)) return fail(t, i, "bad date");
            if (!set(probe, d, c.key, 0)) return fail(t, i, "unknown key " + c.key);
            f.called.push_back(c);
        }
        std::stable_sort(f.called.begin(), f.called.end(), [](auto& a, auto& b) { return a.day < b.day; });
        f.from = f.called.empty() ? 0 : f.called.front().day;
        f.beside = std::none_of(f.called.begin(), f.called.end(), [](auto& c) { return c.key.rfind("steel.", 0) == 0; });
    } else
    // A start in peace whose own decisions end with the peace goes on, once war has come, with those that the same country took in its war.
    if (const std::string war = folder + "/choices_history.tsv"; !start.empty() && std::filesystem::exists(folder + "/" + start) && !f.choices.empty()) {
        if (!open("")) return false;
        f.from = dayOf({1939, 9, 1});
        if (f.choices.back().day <= f.from && d.begins < f.from) {
            if (t = Table(); !t.read(war, error)) return false;
            for (size_t i = 0; i < t.rows.size(); ++i) {
                Change c{0, t.at(i, "key"), t.scaled(i), t.at(i, "source"), ""};
                Policy probe;
                if (!readDate(t.at(i, "date"), c.day)) return fail(t, i, "bad date");
                if (!set(probe, d, c.key, 0)) return fail(t, i, "unknown key " + c.key);
                f.called.push_back(c);
            }
            std::stable_sort(f.called.begin(), f.called.end(), [](auto& a, auto& b) { return a.day < b.day; });
        }
    }

    if (std::filesystem::exists(folder + "/targets.tsv") || std::filesystem::exists(folder + "/" + start + "/targets.tsv")) {
        if (!open("targets.tsv")) return false;
        for (size_t i = 0; i < t.rows.size(); ++i) d.targets.push_back({int(t.number(i, "year")), t.at(i, "series"), t.at(i, "words"), t.at(i, "unit"), t.at(i, "source"), t.number(i, "value"), t.number(i, "scale")});
    }

    if (!open("history.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Series s;
        int a, b;
        if (!readDate(t.at(i, "from"), a) || !readDate(t.at(i, "to"), b)) return fail(t, i, "bad date");
        s.id = t.at(i, "series"), s.from = monthOf(a), s.to = monthOf(b), s.value = t.number(i, "per_month");
        s.unit = t.at(i, "unit"), s.source = t.at(i, "source"), s.confidence = t.at(i, "confidence"), s.note = t.at(i, "note");
        f.history.push_back(s);
    }

    if (!open("nations.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schedule::Line l;
        if (!readDate(t.at(i, "date"), l.day)) return fail(t, i, "bad date");
        l.nation = t.at(i, "nation"), l.what = t.at(i, "what"), l.amount = int64_t(t.number(i, "amount")), l.note = t.at(i, "note"), l.source = t.at(i, "source");
        f.others.lines.push_back(l);
    }
    if (!open("powers.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        int day;
        if (!readDate(t.at(i, "month"), day)) return fail(t, i, "bad date");
        f.powers.points.push_back({t.at(i, "nation"), t.at(i, "what"), monthOf(day), t.number(i, "value"), t.at(i, "source"), t.at(i, "note")});
        if (auto& p = f.powers.points; p.size() > 1 && p[p.size() - 2].nation == p.back().nation && p[p.size() - 2].what == p.back().what && p[p.size() - 2].month >= p.back().month) return fail(t, i, "the points of one line must follow each other in time");
    }
    if (!open("")) return false;
    std::stable_sort(f.others.lines.begin(), f.others.lines.end(), [](auto& a, auto& b) { return a.day < b.day; });

    auto has = [&](const char* key) { return std::any_of(d.tune.begin(), d.tune.end(), [&](auto& x) { return x.first == key; }); };
    for (int m = 0; m < kMats; ++m) d.hoard[m] = d.get(std::string("hoard_") + kMatId[m], 6);
    d.buys = has("buys_in_war"), d.peace = has("exchange") && !has("at_war");
    if (d.peace) {                                              // rows "war.KEY" take the place of KEY with mobilisation
        auto war = std::make_shared<Data>(d);
        for (auto& x : war->tune) if (auto w = std::find_if(d.tune.begin(), d.tune.end(), [&](auto& y) { return y.first == "war." + x.first; }); w != d.tune.end()) x.second = w->second;
        // What the balance of payments was in peace it is not in a war: a country that goes on buying has the curves of its war.
        if (d.buys && std::filesystem::exists(folder + "/" + start)) {
            if (t = Table(); !t.read(folder + "/curves.tsv", error)) return false;
            war->exports.at.clear(), war->invisibles.at.clear(), war->invisiblesFree.at.clear();
            for (size_t i = 0; i < t.rows.size(); ++i) {
                const std::string id = t.at(i, "id");
                Curve* c = id == "exports" ? &war->exports : id == "invisibles" ? &war->invisibles : id == "invisibles_free" ? &war->invisiblesFree : nullptr;
                if (int day; c && readDate(t.at(i, "month"), day)) c->at.push_back({monthOf(day), t.scaled(i)});
            }
        }
        d.war = war;
    }

    // A dry month names every figure the rules ask for, so that a missing one is an error here and not a silent zero.
    Economy e;
    e.policy = f.start, e.policy.comb = 1000;
    e.begin(f.data);
    for (int i = 0; i < 365; ++i) e.day({});
    if (!d.missing.empty()) {
        error = folder + "/start.tsv lacks:";
        for (auto& m : d.missing) error += " " + m;
        return false;
    }
    return true;
}

std::string findData(const std::string& program) {
    namespace fs = std::filesystem;
    std::error_code ec;
    std::vector<fs::path> tries;
    fs::path here = fs::absolute(program, ec).parent_path();
    for (fs::path p : {here, fs::current_path(ec)})
        for (int i = 0; i < 5 && !p.empty(); ++i, p = p.parent_path()) tries.push_back(p / "data" / "nation");
    for (auto& p : tries) if (fs::exists(p / "start.tsv", ec)) return p.generic_string();
    return "data/nation";
}

// ---- The war as it went ---------------------------------------------------------------------------------------
bool governs(std::string_view key) { return key == "week" || key == "money"; }
namespace {
// Of a day in peace history's list; in a war that came out of it the war's own, from the day it began, whatever the calendar says.
template <class F> void today(const Files& f, const Economy& e, F&& each) {
    const int war = f.called.empty() ? 0 : e.warSince(), day = e.today();
    for (auto& c : f.choices) if (c.day == day && (!war || f.beside || c.key == "money")) each(c);
    if (war) for (auto& c : f.called) if (war + 1 + std::max(0, c.day - f.from) == day) each(c);
}
}  // namespace
Policy asHistory(const Files& f, const Economy& e) {
    Policy p = f.start;
    const int war = f.called.empty() ? 0 : e.warSince(), day = e.today();
    for (auto& c : f.choices) if (c.day <= day && (!war || f.beside || c.day <= war || c.key == "money")) set(p, *e.data, c.key, c.value);
    if (war) for (auto& c : f.called) if (war + 1 + std::max(0, c.day - f.from) <= day) set(p, *e.data, c.key, c.value);
    // Divisions once raised are not raised again.
    std::fill(std::begin(p.raise), std::end(p.raise), 0), std::fill(std::begin(p.disband), std::end(p.disband), 0), std::fill(std::begin(p.convert), std::end(p.convert), 0);
    return p;
}
void lapse(const Files& f, Economy& e) {
    e.expire();
    today(f, e, [&](const Change& c) { if (governs(c.key)) e.rule(c.key, c.value); });
}
void decide(const Files& f, Economy& e) {
    e.expire();
    today(f, e, [&](const Change& c) { e.rule(c.key, c.value); });
}
void decree(Economy& e, const std::string& key, int64_t value, int until) { e.answer(key, 0, value, until); }
void tilt(Economy& e, const std::string& key, int percent, int until) { e.answer(key, std::max(1, percent), 0, until); }
int64_t recalls(const Files& f, int day, const std::function<bool(const std::string&)>& fought) {
    int64_t men = 0;
    for (auto& c : f.events) if (c.day <= day && c.key == "recall" && (c.war.empty() || fought(c.war))) men = c.value;
    return men;
}
bool happen(const Change& c, Economy& e) { return event(&e, nullptr, *e.data, c.key, c.value, c.from); }
std::vector<const Fact*> record(const Data& d, int month) {
    std::vector<const Fact*> out;
    for (auto& f : d.facts) if (f.month == month) out.push_back(&f);
    return out;
}
void ask(const Economy& e, Demand& q, const int64_t (&weight)[kFronts]) {
    const Data& d = *e.data;
    int64_t need[kKinds] = {}, have[kKinds] = {}, all = 0;
    e.establishment(need);
    for (size_t i = 0; i < d.designs.size(); ++i) have[d.designs[i].kind] += e.fielded(int(i));
    need[Fighter] = d.get("squadrons_fighters") * 1000, need[Heavyfighter] = d.get("squadrons_heavy_fighters") * 1000, need[Bomber] = d.get("squadrons_bombers") * 1000;
    need[DiveBomber] = d.get("squadrons_dive_bombers") * 1000, need[TransportPlane] = d.get("squadrons_transports") * 1000;
    for (int64_t w : weight) all += w;
    for (int f = 0; f < kFronts; ++f) for (int k = 0; k < kKinds; ++k) if (need[k] > have[k]) q.front[f].want[k] = (need[k] - have[k]) / 15 * weight[f] / std::max<int64_t>(1, all);
}

namespace {
// What the rows need.FRONT.WHAT ask of one front in a day.
void pour(const Economy& e, const int64_t* r, int64_t toll, int dim, decltype(Demand::front[0]) o) {
    const Data& d = *e.data;
    int64_t w = 0;
    for (int c = 0; c < kShells; ++c) w += r[NPart + c];
    for (int c = 0; c < kShells; ++c) o.shells[c] += w ? r[NShells] * 1000 * r[NPart + c] / w : 0;
    o.fuel[0] += r[NAvgas] * 1000, o.fuel[1] += r[NPetrol] * 1000, o.fuel[2] += r[NDiesel] * 1000;
    o.dead += r[NDead] * toll / 1000 / dim, o.hurt += r[NHurt] * toll / 1000 / dim, o.trains += int32_t(r[NTrains]);
    for (size_t i = 0; i < d.designs.size(); ++i) {             // losses as thousandths of what is in service, a month
        auto& g = d.designs[i];
        const int64_t per = g.kind >= LightTank && g.kind <= TankHunter ? r[NTanks] : g.kind >= Fighter && g.kind <= OtherPlane ? r[NPlanes]
            : g.kind <= SiegeGun ? r[NGuns] : g.kind == Truck || g.kind == Tractor || g.kind == Carrier ? r[NTrucks] : 0;
        const int64_t lost = e.fielded(int(i)) * per / 1000 / dim;
        o.lost[i] += lost;
        if (g.kind >= LightTank && g.kind <= TankHunter) o.broken[i] += lost / 2;
    }
}
}  // namespace
void beyond(const Files& f, const Economy& e, Demand& d) {
    int64_t rate[kFronts][kNeeds] = {};
    bool any = false;
    for (auto& c : f.events) if (c.day > e.today()) break; else if (c.key.rfind("away.", 0) == 0) {
        const size_t dot = c.key.find('.', 5);
        const int at = pick(kFrontId, c.key.substr(5, dot - 5)), n = pick(kNeedId, c.key.substr(dot + 1)), s = c.key.compare(dot + 1, 5, "part_") == 0 ? pick(kShellId, c.key.substr(dot + 6)) : -1;
        rate[at][n >= 0 ? n : NPart + s] = c.value, any = true;
    }
    if (!any) return;
    const Date t = dateOf(e.today());
    for (int k = 0; k < kFronts; ++k) pour(e, rate[k], 1000, daysIn(t.year, t.month), d.front[k]);
}

Demand Replay::day(Economy& e) {
    const Data& d = *e.data;
    const int today = e.today();
    if (choices) decide(files, e); else lapse(files, e);
    for (; event < files.events.size() && files.events[event].day <= today; ++event) nation::event(&e, this, d, files.events[event].key, files.events[event].value, files.events[event].from);

    Demand q;
    const Date t = dateOf(today);
    const int dim = daysIn(t.year, t.month);
    int64_t mine[kFronts], active = 0;
    const int64_t lacking = std::max<int64_t>(0, e.establishment() - e.field());
    // History's losses are those of history's army. A smaller one loses fewer; one that is badly armed, supplied or trained loses
    // more for the same work. The measure is last month's, and the weights are ours.
    int64_t toll = 1000;
    if (!e.months().empty()) {
        const Month& m = e.months().back();
        toll = m.manned * (1000 + std::max<int64_t>(0, d.get("armed_enough") - m.armed) + std::max<int64_t>(0, d.get("supplied_enough") - m.supplied) + 2 * (1000 - m.drilled)) / 1000;
    }
    // Each front asks in proportion to what it goes through, the rest is for the troops at home.
    for (int f = 0; f < kFronts; ++f) active += rate[f][NDead] + rate[f][NShells];
    for (int f = 0; f < kFronts; ++f) mine[f] = active ? rate[f][NDead] + rate[f][NShells] : f == Home;
    ask(e, q, mine);
    for (int f = 0; f < kFronts; ++f) {
        auto& r = rate[f];
        auto& o = q.front[f];
        pour(e, r, toll, dim, o);
        o.men = lacking / 15 * mine[f] / std::max<int64_t>(1, active);
    }
    beyond(files, e, q);
    if (e.peace()) if (std::any_of(files.events.begin(), files.events.end(), [](auto& c) { return c.key == "recall"; })) e.recall(recalls(files, today, [](auto&) { return true; }));
    return q;
}

}  // namespace nation
