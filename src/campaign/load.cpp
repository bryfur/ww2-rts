// Fills a Campaign from the text files. Formats: docs/areas.md for data/oob, the head of each file for data/campaign.
// The files are written by several hands, so this reads what it can, guesses where it must, and says what it guessed.
#include "campaign.hpp"
#include "calendar.hpp"
#include "kin.hpp"
#include "map/self.hpp"
#include "map/weather.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>

namespace campaign {
namespace {

struct Table {
    std::map<std::string, size_t> column;
    std::vector<std::vector<std::string>> rows;
    static inline thread_local std::string wrong;               // the first row with more cells than there are columns, since readStart began: "units.tsv:12: 9 cells under 8 columns"
    bool read(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        int line = 0;
        for (std::string l; std::getline(f, l);) {
            ++line;
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (l.empty() || l[0] == '#') continue;
            std::vector<std::string> v;
            for (size_t a = 0;;) {
                size_t b = l.find('\t', a);
                v.push_back(l.substr(a, b == std::string::npos ? b : b - a));
                if (b == std::string::npos) break;
                a = b + 1;
            }
            if (column.empty()) for (size_t i = 0; i < v.size(); ++i) column[v[i]] = i;
            else {
                if (v.size() > column.size() && wrong.empty()) wrong = path + ":" + std::to_string(line) + ": " + std::to_string(v.size()) + " cells under " + std::to_string(column.size()) + " columns";
                rows.push_back(std::move(v));
            }
        }
        return !column.empty();
    }
    // Rows of another table behind these, by the names of its columns; those off the chart and those whose id is here already are left out.
    void add(const Table& o) {
        std::map<std::string, bool> have;
        for (auto& q : rows) have[text(q, "id")] = true;
        for (auto& q : o.rows) {
            const double lon = o.number(q, "lon", 999), lat = o.number(q, "lat", 999);
            if (have.count(o.text(q, "id")) || lon > 900 || lat > 900 || !map::ball::charted(lon, lat)) continue;
            std::vector<std::string> v(column.size());
            for (auto& [name, i] : column) v[i] = o.text(q, name.c_str());
            rows.push_back(std::move(v));
        }
    }
    std::string text(const std::vector<std::string>& r, const char* c) const {
        auto it = column.find(c);
        return it == column.end() || it->second >= r.size() ? std::string() : r[it->second];
    }
    double number(const std::vector<std::string>& r, const char* c, double otherwise) const {
        std::string s = text(r, c);
        char* end;
        double v = std::strtod(s.c_str(), &end);
        return end == s.c_str() ? otherwise : v;
    }
};

// Lower case without accents, for comparing names from different sources.
std::string plain(const std::string& s) {
    static const std::map<std::string, char> fold = {{"ą", 'a'}, {"ć", 'c'}, {"ę", 'e'}, {"ł", 'l'}, {"Ł", 'l'}, {"ń", 'n'}, {"ó", 'o'}, {"ś", 's'}, {"Ś", 's'}, {"ź", 'z'}, {"ż", 'z'}, {"Ż", 'z'},
        {"ä", 'a'}, {"ö", 'o'}, {"ü", 'u'}, {"é", 'e'}, {"è", 'e'}, {"É", 'e'}, {"á", 'a'}, {"í", 'i'}, {"č", 'c'}, {"ř", 'r'}, {"š", 's'}, {"ž", 'z'}, {"ý", 'y'}};
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (auto it = fold.find(s.substr(i, 2)); it != fold.end()) o += it->second, ++i;
        else o += char(std::tolower(static_cast<unsigned char>(s[i])));
    }
    return o;
}
bool letter(char c) { return std::isalnum(static_cast<unsigned char>(c)); }
// Does `name` contain one of the alternatives, starting at a word? Short ones ("XV") must be whole words.
bool matches(const std::string& name, const std::string& alternatives) {
    std::string n = plain(name), a;
    for (std::istringstream s(alternatives); std::getline(s, a, '|');) {
        a = plain(a);
        for (size_t p = n.find(a); p != std::string::npos; p = n.find(a, p + 1)) {
            bool starts = !p || !letter(n[p - 1]), ends = p + a.size() == n.size() || !letter(n[p + a.size()]);
            if (starts && (ends || a.size() > 4)) return true;
        }
    }
    return false;
}

int32_t hourOf(const std::string& date, int32_t otherwise) {
    int day;
    return calendar::read(date.c_str(), day) ? day * 24 : otherwise;
}

std::vector<double> numbers(const std::string& s) {
    std::vector<double> v;
    std::istringstream i(s);
    for (double d; i >> d;) v.push_back(d);
    return v;
}
}  // namespace

Files findFiles(const std::string& program) {
    namespace fs = std::filesystem;
    std::error_code e;
    std::vector<fs::path> roots;
    if (const char* d = std::getenv("WW2_GAME")) roots.push_back(d);
    for (fs::path p : {fs::absolute(fs::path(program), e).parent_path(), fs::current_path(e), map::self().parent_path()})
        for (int i = 0; i < 4 && !p.empty(); ++i, p = p.parent_path()) roots.push_back(p);
    for (auto& r : roots)
        if (fs::exists(r / "data/campaign/plans.tsv", e)) {
            const char* other = std::getenv("WW2_OOB");
            return {other ? other : (r / "data/oob").generic_string(), (r / "data/campaign").generic_string()};
        }
    return {"data/oob", "data/campaign"};
}

std::vector<Start> readStarts(const Files& f, bool all) {
    std::vector<Start> out;
    Table t;
    if (t.read(f.own + "/../starts.tsv")) for (auto& r : t.rows) {
        Start s;
        s.id = t.text(r, "id"), s.title = t.text(r, "title"), s.hour = std::clamp(int(t.number(r, "hour", 0)), 0, 23);
        if (!calendar::read(s.id.c_str(), s.day) || s.day < 0 || (s.title == "-" && !all)) continue;
        std::string one;
        for (std::istringstream w(t.text(r, "files")); w >> one;) if (const size_t eq = one.find('='); eq != std::string::npos) s.files[one.substr(0, eq)] = one.substr(eq + 1);
        out.push_back(std::move(s));
    }
    if (out.empty()) out.push_back({"1939-09-01", "1 September 1939", calendar::dayOf(1939, 9, 1), 4, {}});      // the day the usual files describe
    return out;
}

bool readSchisms(const Files& f, const Ground& g, const Campaign& c, std::vector<Schism>& out, std::string& error);          // load_split.cpp
bool readStart(const Files& f, map::World& world, std::shared_ptr<Ground> g, Campaign& c, std::string& error, std::vector<std::string>& notes, const std::string& which, const std::string& country) {
    Table::wrong.clear();
    g = std::make_shared<Ground>(*g);                           // a start puts its owners, works and towns on a copy: on the same one twice the towns shrank by a third each time
    Start at;
    { auto all = readStarts(f, true); auto it = which.empty() ? all.begin() : std::find_if(all.begin(), all.end(), [&](const Start& s) { return s.id == which; }); if (it == all.end()) { error = "no such start: " + which; return false; } at = *it; }
    c.start = c.hour = at.day * 24 + at.hour;
    auto oob = [&](const char* part, const std::string& usual) { const std::string n = at.file(part, usual); return n.empty() ? n : f.oob + "/" + n; };
    auto own = [&](const char* part, const std::string& usual) { const std::string n = at.file(part, usual); return n.empty() ? n : f.own + "/" + n; };
    c.nations.assign(kNations, {});
    std::map<std::string, uint8_t> byName;
    for (auto& k : world.countries) if (k.id < kNations && !kin::find(k.name)) c.nations[k.id].name = k.name, byName[plain(k.name)] = k.id;
    for (auto [a, b] : {std::pair{"ussr", "soviet union"}, {"great britain", "united kingdom"}, {"britain", "united kingdom"}, {"uk", "united kingdom"}, {"british india", "united kingdom"}, {"australia", "united kingdom"}, {"new zealand", "united kingdom"}, {"free city of danzig", "danzig"}})
        if (byName.count(b)) byName[a] = byName[b];
    auto nation = [&](const std::string& n) { auto it = byName.find(plain(n)); return it == byName.end() ? uint8_t(0) : it->second; };
    // A file that is there and cannot be read ends the start, with its name and line: a war without governments, books or ships looks like a war and is none.
    auto torn = [&](const std::string& what, std::string why) {
        if (const size_t at = why.find("data/"), end = why.find(':', at); at != why.npos && end != why.npos && why.find(' ', at) > end) why = std::filesystem::path(why.substr(0, end)).lexically_normal().string() + why.substr(end);        // "data/countries/FR/letters.txt:120", and not by way of data/campaign/../states/..
        if (const size_t from = why.find("/data/"); from != why.npos) why.erase(0, from + 1);
        return error = "A file that tells of " + what + " cannot be read. " + why, false;
    };
    auto open = [&](Table& t, const std::string& path) { if (path.empty() || t.read(path)) return true; error = "cannot read " + path; return false; };
    // A part of a start may stand in several files: "units.tsv+../world/units_1939-09-01.tsv".
    auto join = [&](Table& t, const std::string& names) {
        std::istringstream all(names);
        bool first = true;
        for (std::string one; std::getline(all, one, '+'); first = false) {
            if (first) { if (!t.read(f.oob + "/" + one)) return false; continue; }
            if (Table more; g->south() && more.read(f.oob + "/" + one)) t.add(more);
        }
        return !names.empty();
    };
    auto place = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return g->cellAt(x, y); };

    // Before the war much land was another's: Austria, Bohemia, Memel. The map is that of September 1939.
    if (at.day < calendar::dayOf(1939, 9, 1)) if (const auto by = world.ownersOn(at.day); !by.empty() && !g->area.empty())
        for (int q : g->landCells) if (const size_t a = g->area[size_t(q)]; a && a < by.size() && by[a]) g->home[size_t(q)] = by[a];
    // The Free City joined Germany on the first morning.
    if (uint8_t a = nation("Danzig"), b = nation("Germany"); a && b && at.day >= calendar::dayOf(1939, 9, 1)) for (auto& o : g->home) if (o == a) o = b;

    // How nations fight, and who marches with whom.
    Table t;
    if (!open(t, own("nations", "nations.tsv"))) return false;
    for (auto& r : t.rows) {
        uint8_t n = nation(t.text(r, "nation"));
        if (!n) { notes.push_back("nations.tsv: no country " + t.text(r, "nation")); continue; }
        auto& k = c.nations[n];
        k.skill = int8_t(t.number(r, "skill", 0)), k.planHours = int8_t(t.number(r, "plan_hours", 24)), k.boldness = int16_t(t.number(r, "boldness", 150)), k.replace = int16_t(t.number(r, "replace", 0)), k.rear = k.rearLeft = int32_t(t.number(r, "rear", 0));
        std::string a;
        for (std::istringstream s(t.text(r, "allies")); std::getline(s, a, ',');) if (uint8_t o = nation(a)) k.friends.add(o);
    }

    if (g->south()) {
        c.bound.assign(kNations, {});
        for (auto [power, land] : {std::pair{"Italy", "Libya"}, {"United Kingdom", "Egypt"}, {"United Kingdom", "Palestine"}, {"United Kingdom", "Transjordan"}, {"United Kingdom", "Kuwait"}})
            if (const uint8_t a = nation(power), b = nation(land); a && b) c.bind(a, b), c.nations[a].friends.add(b), c.nations[b].friends.add(a);
        if (const uint8_t a = nation("United Kingdom"), b = nation("Iraq"); a && b) c.nations[b].opens.add(a);        // by the treaty of 1930: its air bases, and the way to them
    }

    // Lines on the ground.
    Table l;
    if (!open(l, own("lines", "lines.tsv"))) return false;
    g->pact.assign(g->size(), 0);
    for (auto& r : l.rows) {
        auto p = numbers(l.text(r, "points"));
        bool pact = l.text(r, "kind") == "pact";
        uint8_t n = nation(l.text(r, "nation"));
        std::vector<std::pair<double, double>> m;
        for (size_t i = 0; i + 1 < p.size(); i += 2) { double x, y; map::project(p[i], p[i + 1], x, y); m.push_back({x, y}); }
        if (!pact) {
            Ground::Works w;
            w.strength = uint8_t(l.number(r, "strength", 0));
            calendar::span(l.text(r, "built"), w.from, w.to);
            for (size_t i = 0; i < m.size(); ++i) for (int s = 0; s <= 40; ++s) {
                auto a = m[i], b = m[std::min(i + 1, m.size() - 1)];
                int q = g->cellAt(a.first + (b.first - a.first) * s / 40, a.second + (b.second - a.second) * s / 40);
                if (q >= 0 && g->land[size_t(q)] && g->home[size_t(q)] == n) g->fort[size_t(q)] = std::max(g->fort[size_t(q)], w.strength), w.cells.push_back(q);
            }
            if (!w.cells.empty()) g->works.push_back(std::move(w));
        } else for (int q : g->landCells) if (g->home[size_t(q)] == n) {        // east of the line at this northing
            double y = g->mapY(q), at = m.empty() ? 1e9 : y > m.front().second ? m.front().first : m.back().first;
            for (size_t i = 0; i + 1 < m.size(); ++i) if (y <= m[i].second && y > m[i + 1].second) at = m[i].first + (m[i + 1].first - m[i].first) * (y - m[i].second) / (m[i + 1].second - m[i].second);
            g->pact[size_t(q)] = g->mapX(q) > at;
        }
    }

    // Towns.
    Table k;
    if (!open(k, own("cities", "cities.tsv"))) return false;
    for (auto& q : g->cities) q.people = q.people * 2 / 3;
    // Places the map's towns leave out, a fortress for one, are given with their position.
    for (auto& r : k.rows) if (double lon = k.number(r, "lon", 999); lon < 900) if (int q = place(lon, k.number(r, "lat", 0)); q >= 0 && g->land[size_t(q)] && g->city[size_t(q)] < 0)
        g->city[size_t(q)] = int16_t(g->cities.size()), g->cities.push_back({k.text(r, "name"), q, 0, g->home[size_t(q)], false});
    c.stock.assign(g->cities.size(), 0);
    for (size_t i = 0; i < g->cities.size(); ++i) {
        auto& q = g->cities[i];
        for (auto& r : k.rows) if (plain(k.text(r, "name")) == plain(q.name)) q.people = int(k.number(r, "people", q.people)), c.stock[i] = int16_t(k.number(r, "stores", 0) * 24), q.garrison = int(k.number(r, "garrison", 0));
        q.strong = q.capital || q.garrison || c.stock[i] >= 15 * 24;
        if (!c.stock[i]) c.stock[i] = int16_t(std::min(2400, q.people * 24 / 60));
    }

    // Kinds of division.
    Table d;
    {   // more than one file, with a plus between: a start in peace has divisions of a later year too, when they are raised
        std::istringstream names(at.file("types", "division_types.tsv"));
        for (std::string one; std::getline(names, one, '+');) {
            if (one.find("/world/") != std::string::npos && !g->south()) continue;       // kinds that stand in the south only: a war without it does not know them
            Table more;
            if (!open(more, f.oob + "/" + one)) return false;
            if (d.column.empty()) { d = std::move(more); continue; }
            for (auto& r : more.rows) {
                std::vector<std::string> v(d.column.size());
                for (auto& [name, i] : d.column) v[i] = more.text(r, name.c_str());
                d.rows.push_back(std::move(v));
            }
        }
    }
    std::map<std::string, int> typeAt;
    for (auto& r : d.rows) {
        Type y;
        y.id = d.text(r, "type");
        y.name = d.text(r, "name").empty() ? d.text(r, "type") : d.text(r, "name"), y.nation = nation(d.text(r, "nation"));
        y.men = int(d.number(r, "men", 0)), y.horses = int(d.number(r, "horses", 0)), y.trucks = int(d.number(r, "trucks", 0)), y.tanks = int(d.number(r, "tanks", 0));
        y.guns = int(d.number(r, "guns", 0)), y.antiTank = int(d.number(r, "at_guns", 0)), y.battalions = int(d.number(r, "battalions", 0));
        std::string m = d.text(r, "motorised"), a = d.text(r, "armoured"), n = plain(d.text(r, "type") + " " + y.name);
        auto yes = [](const std::string& s) { return !s.empty() && s != "0" && s != "no" && s != "false"; };
        auto has = [&](std::initializer_list<const char*> w) { for (auto* q : w) if (n.find(q) != std::string::npos) return true; return false; };
        y.motorised = yes(m), y.armoured = yes(a);
        y.kind = y.armoured || has({"panzer", "tank", "armoured", "armored", "light div", "mechanised div", "mechanized div"}) ? Type::Panzer : y.motorised ? Type::Motor : has({"cavalry", "mounted", "kawaler"}) ? Type::Cavalry
               : has({"mountain", "gebirg", "alpine", "alpin"}) ? Type::Mountain : has({"garrison", "fortress", "fortif", "coast"}) ? Type::Fortress : Type::Infantry;
        y.local = has({"frontier guard", "home guard", "ss battalion", "naval assault"});
        if (!y.men) y.men = y.kind == Type::Panzer ? 10000 : 14000, notes.push_back("no men given for " + y.name);
        y.speed = int(d.number(r, "speed_km_day", y.motorised ? 100 : y.kind == Type::Cavalry ? 45 : 25));
        typeAt[plain(d.text(r, "type"))] = int(c.types.size());
        c.types.push_back(y);
    }
    if (c.types.empty()) { error = "no division types"; return false; }

    // Headquarters and divisions.
    Table u;
    if (!join(u, at.file("units", "units.tsv"))) { error = "cannot read " + oob("units", "units.tsv"); return false; }
    std::map<std::string, const std::vector<std::string>*> rowAt;
    for (auto& r : u.rows) rowAt[u.text(r, "id")] = &r;
    std::map<std::string, int> hqAt;
    auto levelOf = [&](const std::vector<std::string>& r) {
        std::string s = plain(u.text(r, "level"));
        return s == "corps" ? 1 : s == "army" ? 2 : s == "army_group" || s == "front" || s == "army group" ? 3 : 0;
    };
    for (auto& r : u.rows) if (int lv = levelOf(r)) {
        Hq h;
        h.id = u.text(r, "id"), h.name = u.text(r, "name"), h.commander = u.text(r, "commander"), h.nation = nation(u.text(r, "nation")), h.level = uint8_t(lv);
        if (!h.nation) { notes.push_back(h.name + ": no country " + u.text(r, "nation")); continue; }
        double lon = u.number(r, "lon", 999), lat = u.number(r, "lat", 999);
        if (lon < 900 && lat < 900) h.cell = place(lon, lat);
        hqAt[h.id] = int(c.hqs.size());
        c.hqs.push_back(h);
    }
    auto above = [&](std::string id) {                          // the nearest corps or higher staff
        for (int i = 0; i < 8 && !id.empty(); ++i) {
            if (auto h = hqAt.find(id); h != hqAt.end()) return h->second;
            auto it = rowAt.find(id);
            if (it == rowAt.end()) break;
            id = u.text(*it->second, "parent");
        }
        return -1;
    };
    for (auto& r : u.rows) if (auto h = hqAt.find(u.text(r, "id")); h != hqAt.end()) c.hqs[size_t(h->second)].parent = int16_t(above(u.text(r, "parent")));
    // A battalion is counted in the division or brigade it stands with. One that stands by itself, more than half a square away, is a unit of its own, and may hold a place in
    // another country: the garrison of the Westerplatte in the harbour of Danzig. That square is its nation's as long as it holds out.
    auto spot = [&](const Table& u, const std::vector<std::string>& r) { const double lon = u.number(r, "lon", 999), lat = u.number(r, "lat", 999); return lon < 900 && lat < 900 ? place(lon, lat) : -1; };
    auto away = [&](const Table& t, const std::vector<std::string>& r, const std::vector<std::string>& other) { double x, y, a, b; map::project(0, t.number(r, "lon", 0), t.number(r, "lat", 0), x, y), map::project(0, u.number(other, "lon", 0), u.number(other, "lat", 0), a, b); return std::hypot(x - a, y - b); };
    auto alone = [&](const Table& t, const std::vector<std::string>& r) { auto p = rowAt.find(t.text(r, "parent")); const int q = spot(t, r); return q >= 0 && g->home[size_t(q)] && (p == rowAt.end() || levelOf(*p->second) || spot(u, *p->second) < 0 || away(t, r, *p->second) > 4000); };
    std::map<int, uint8_t> foothold;
    for (auto& r : u.rows) if (plain(u.text(r, "level")) == "battalion" && alone(u, r)) if (const uint8_t n = nation(u.text(r, "nation")), o = g->home[size_t(spot(u, r))]; n && o && o != n && plain(u.text(r, "type")).find("garrison") != std::string::npos) foothold[spot(u, r)] = n;
    // Most of such a square may be the harbour: it is land to stand on all the same.
    for (auto [q, n] : foothold) if (!g->land[size_t(q)]) g->land[size_t(q)] = uint8_t(Land::Plain), g->landCells.insert(std::lower_bound(g->landCells.begin(), g->landCells.end(), q), q);
    std::vector<int> crowd(g->size());                        // divisions placed on each square so far
    int unplaced = 0;
    std::set<std::string> known;                                // a division that is there already does not come a second time
    int twice = 0;
    auto divisions = [&](const Table& u, std::vector<Unit>& into, bool now) { for (auto& r : u.rows) {
        std::string lv = plain(u.text(r, "level"));
        if (levelOf(r) || (lv != "division" && lv != "brigade" && lv != "regiment" && !(lv == "battalion" && alone(u, r)))) continue;
        if (auto p = rowAt.find(u.text(r, "parent")); p != rowAt.end() && plain(u.text(*p->second, "level")) == "division") continue;      // counted in its division
        if (!u.text(r, "id").empty() && !known.insert(u.text(r, "id")).second) { ++twice; continue; }
        Unit v;
        v.id = u.text(r, "id"), v.name = u.text(r, "name"), v.nation = nation(u.text(r, "nation")), v.hq = int16_t(above(u.text(r, "parent")));
        if (!v.nation) { notes.push_back(v.name + ": no country " + u.text(r, "nation")); continue; }
        auto ty = typeAt.find(plain(u.text(r, "type")));
        if (ty == typeAt.end()) {                               // any type of the same nation with a like name, or its first
            int best = -1;
            std::string n = plain(v.name + " " + u.text(r, "type"));
            for (size_t i = 0; i < c.types.size(); ++i) if (c.types[i].nation == v.nation) {
                auto kd = c.types[i].kind;
                bool fits = (kd == Type::Cavalry && n.find("cav") != n.npos) || (kd == Type::Panzer && (n.find("panzer") != n.npos || n.find("tank") != n.npos)) || (kd == Type::Infantry && n.find("inf") != n.npos);
                if (best < 0 || fits) { best = int(i); if (fits) break; }
            }
            if (best < 0) { notes.push_back(v.name + ": unknown type " + u.text(r, "type")); continue; }
            notes.push_back(v.name + ": unknown type '" + u.text(r, "type") + "', taken for " + c.types[size_t(best)].name);
            v.type = int16_t(best);
        } else v.type = int16_t(ty->second);
        const Type& y = c.types[size_t(v.type)];
        double lon = u.number(r, "lon", 999), lat = u.number(r, "lat", 999), pct = u.number(r, "strength_pct", 100) / 100;
        for (auto p = u.text(r, "parent"); lon > 900 && rowAt.count(p); p = u.text(*rowAt[p], "parent")) lon = u.number(*rowAt[p], "lon", 999), lat = u.number(*rowAt[p], "lat", 999);
        int cell = lon < 900 && lat < 900 ? place(lon, lat) : -1;
        if (cell < 0) { ++unplaced; continue; }
        // The nearest square of its own (or a friend's) land with room.
        int best = -1;
        double far = 1e18;
        for (int ring = 0; ring < 12 && best < 0; ++ring)
            for (int dy = -ring; dy <= ring; ++dy) for (int dx = -ring; dx <= ring; ++dx) {
                int qx = g->x(cell) + dx, qy = g->y(cell) + dy;
                if (std::max(std::abs(dx), std::abs(dy)) != ring || qx < 0 || qy < 0 || qx >= g->w || qy >= g->h) continue;
                int q = qy * g->w + qx;
                uint8_t o = g->home[size_t(q)];
                if (auto f = foothold.find(q); now && f != foothold.end()) o = f->second;
                double m = g->metres(cell, q);
                // A later one need only have land: whose it is on the day it arrives, nobody knows yet.
                if (g->land[size_t(q)] && (!now || ((o == v.nation || c.passes(v.nation, o)) && crowd[size_t(q)] < 3)) && m < far) best = q, far = m;
            }
        if (best < 0) { notes.push_back(v.name + " (" + u.text(r, "nation") + ") has no land of its own near " + u.text(r, "lat") + " N " + u.text(r, "lon") + " E: left out"); continue; }
        crowd[size_t(best)] += now;
        v.cell = best;
        v.men = v.start = int32_t(y.men * pct), v.tanks = int16_t(y.tanks * pct), v.guns = int16_t(y.guns * pct);
        v.ready = hourOf(u.text(r, "available"), 0);
        // Training, read from the kind of division. Invented.
        std::string n = plain(d.rows[size_t(v.type)][0] + " " + y.name);
        auto has = [&](std::initializer_list<const char*> w) { for (auto* q : w) if (n.find(q) != std::string::npos) return true; return false; };
        v.experience = int16_t(has({"4th", "4.w", "wave4", "wave_4", "landwehr"}) ? 380 : has({"3rd", "3.w", "wave3", "wave_3", "reserve", "garrison", "fortress", "border", "frontier", "series b", "serie b"}) ? 360 : has({"2nd", "wave2", "wave_2"}) ? 440 : 540);
        v.dug = v.ready <= c.midnight() ? 350 : 0;
        into.push_back(std::move(v));
    } };
    divisions(u, c.units, true);
    Table young;
    if (join(young, at.file("later", "units_later.tsv"))) divisions(young, c.later, false);
    Table ships;
    if (ships.read(oob("moves", "moves.tsv"))) for (auto& r : ships.rows)
        for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].id == ships.text(r, "id"))
            if (int q = place(ships.number(r, "lon", 0), ships.number(r, "lat", 0)); q >= 0 && g->land[size_t(q)]) c.passages.push_back({int(i), hourOf(ships.text(r, "date"), -1), q});
    if (c.units.empty()) { error = "no divisions in " + oob("units", "units.tsv"); return false; }
    if (twice) notes.push_back(std::to_string(twice) + " divisions stand in two files of this start and were taken once");
    if (unplaced) notes.push_back(std::to_string(unplaced) + " divisions have no position and were left out");

    // Troops of corps and armies.
    Table ct, cu;
    if (ct.read(oob("trooptypes", "corps_troop_types.tsv")) && cu.read(oob("troops", "corps_troops.tsv"))) {
        std::map<std::string, int> kind;
        for (auto& r : ct.rows) {
            TroopType y;
            const std::string arm = ct.text(r, "arm"), moves = ct.text(r, "moves"), gun = ct.text(r, "gun");
            y.id = ct.text(r, "type");
            y.arm = arm == "infantry" ? TroopType::Infantry : arm == "antitank" ? TroopType::AntiTank : arm == "engineer" ? TroopType::Engineer : arm == "reconnaissance" ? TroopType::Scouts : arm == "armour" ? TroopType::Tank : arm == "armoured_train" ? TroopType::Train : TroopType::Artillery;
            y.moves = moves == "horse" ? TroopType::Horse : moves == "rail" ? TroopType::Rail : moves == "static" ? TroopType::Fixed : TroopType::Motor;
            y.men = int(ct.number(r, "men", 0)), y.guns = int(ct.number(r, "guns", 0)), y.tanks = int(ct.number(r, "tanks", 0));
            // "8x 15 cm sFH 18, 4x 10 cm K 18": the first calibre named is that of most of its guns.
            for (size_t i = 0; i < gun.size() && !y.calibre; ++i) if (std::isdigit(static_cast<unsigned char>(gun[i])) && (!i || !std::isalnum(static_cast<unsigned char>(gun[i - 1])))) {
                char* end;
                const double v = std::strtod(gun.c_str() + i, &end);
                while (*end == ' ') ++end;
                if (!std::strncmp(end, "cm", 2)) y.calibre = int(v * 10); else if (!std::strncmp(end, "mm", 2)) y.calibre = int(v); else while (i < gun.size() && gun[i] != ' ') ++i;
            }
            kind[plain(y.id)] = int(c.troopTypes.size()), c.troopTypes.push_back(y);
        }
        int lost = 0;
        for (auto& r : cu.rows) {
            Troop q;
            auto k = kind.find(plain(cu.text(r, "type")));
            q.id = cu.text(r, "id"), q.name = cu.text(r, "name"), q.nation = nation(cu.text(r, "nation")), q.hq = int16_t(above(cu.text(r, "parent"))), q.ready = hourOf(cu.text(r, "available"), 0);
            q.cell = place(cu.number(r, "lon", 0), cu.number(r, "lat", 0));
            if (k == kind.end() || !q.nation || q.hq < 0 || q.cell < 0) { ++lost; continue; }
            const TroopType& y = c.troopTypes[size_t(k->second)];
            q.type = int16_t(k->second), q.men = y.men, q.guns = int16_t(y.guns), q.tanks = int16_t(y.tanks), c.troops.push_back(q);
        }
        if (lost) notes.push_back(std::to_string(lost) + " corps troops have no headquarters or type and were left out");
    }

    // Intentions. A corps without one follows its army; an army without one stands.
    Table p;
    if (!open(p, own("plans", "plans.tsv"))) return false;
    for (auto& r : p.rows) {
        uint8_t n = nation(p.text(r, "nation"));
        bool found = false;
        for (auto& h : c.hqs) {
            if (h.nation != n || !(matches(h.name, p.text(r, "hq")) || matches(h.id, p.text(r, "hq")))) continue;
            if (h.stance != Stance::Stand) continue;
            found = c.nations[n].plans = true;
            std::string s = p.text(r, "stance"), leg;
            h.stance = s == "attack" ? Stance::Attack : s == "hold" ? Stance::Hold : s == "demonstrate" ? Stance::Demonstrate : Stance::Stand;
            for (std::istringstream i(p.text(r, "legs")); std::getline(i, leg, ';');) {
                size_t a = leg.find_first_not_of(' '), b = leg.find_first_of("0123456789", a == std::string::npos ? 0 : a);
                if (a == std::string::npos || b == std::string::npos) continue;
                auto v = numbers(leg.substr(b));
                Leg q;
                q.name = leg.substr(a, b - a), q.name.erase(q.name.find_last_not_of(' ') + 1);
                if (v.size() >= 2) q.cell = place(v[0], v[1]);
                if (v.size() >= 4) q.end = place(v[2], v[3]);
                if (q.cell >= 0) h.legs.push_back(q);
            }
        }
        if (!found) notes.push_back("plans.tsv: no headquarters " + p.text(r, "nation") + ", " + p.text(r, "hq"));
    }

    // Staffs formed later, after the intentions: those are for the ones of September 1939.
    for (auto& r : young.rows) if (int lv = levelOf(r)) {
        Hq h;
        h.id = young.text(r, "id"), h.name = young.text(r, "name"), h.commander = young.text(r, "commander"), h.nation = nation(young.text(r, "nation")), h.level = uint8_t(lv);
        if (h.nation) c.hqs.push_back(h);
    }
    Table ch;
    if (ch.read(oob("changes", "unit_changes.tsv"))) for (auto& r : ch.rows) {
        Change q;
        const std::string w = ch.text(r, "change");
        q.what = w == "convert" ? Change::Convert : w == "into" ? Change::Into : w == "furlough" ? Change::Furlough : w == "disband" ? Change::Disband : Change::Rename;
        q.id = ch.text(r, "id"), q.name = ch.text(r, "name"), q.hour = hourOf(ch.text(r, "date"), -1), q.ready = hourOf(ch.text(r, "ready"), 0);
        std::string one;
        for (std::istringstream s(ch.text(r, "into")); s >> one;) q.into.push_back(one);
        if (auto t = typeAt.find(plain(ch.text(r, "type"))); t != typeAt.end()) q.type = t->second;
        else if (!ch.text(r, "type").empty()) notes.push_back("unit_changes.tsv: " + q.id + ": unknown type " + ch.text(r, "type"));
        q.needs = ch.text(r, "needs");
        if (q.hour >= c.midnight()) c.changes.push_back(q);
    }
    if (Table rb; rb.read(oob("rebuilt", "rebuilt.tsv"))) for (auto& r : rb.rows) if (rb.text(r, "becomes").empty()) {
        Rebuilt q;
        q.id = rb.text(r, "id"), q.invaded = rb.text(r, "when") == "invaded";
        std::string one;
        for (std::istringstream s(rb.text(r, "made_of")); s >> one;) q.from.push_back(one);
        c.rebuilt.push_back(std::move(q));
    }
    std::stable_sort(c.changes.begin(), c.changes.end(), [](const Change& a, const Change& b) { return a.hour < b.hour; });

    // A corps held directly by an army group, with no army above it, goes to the nearest army that attacks.
    for (auto& h : c.hqs) if (h.level == 1 && h.parent >= 0 && c.hqs[size_t(h.parent)].level == 3 && h.cell >= 0) {
        int best = -1;
        for (size_t i = 0; i < c.hqs.size(); ++i) if (auto& a = c.hqs[i]; a.level == 2 && a.parent == h.parent && a.stance == Stance::Attack && a.cell >= 0 && (best < 0 || g->metres(a.cell, h.cell) < g->metres(c.hqs[size_t(best)].cell, h.cell))) best = int(i);
        if (best >= 0) h.parent = int16_t(best);
    }

    // Aircraft.
    Table a;
    if (!open(a, own("wings", "air.tsv"))) return false;
    for (auto& r : a.rows) {
        Wing w;
        std::string s = a.text(r, "role");
        w.name = a.text(r, "name"), w.nation = nation(a.text(r, "nation")), w.role = s == "fighter" ? Role::Fighter : s == "dive" ? Role::Dive : s == "recon" ? Role::Recon : Role::Bomber;
        w.planes = w.start = int16_t(a.number(r, "planes", 0)), w.quality = int16_t(a.number(r, "quality", 100)), w.reach = int16_t(a.number(r, "reach_km", 300));
        w.cell = place(a.number(r, "lon", 0), a.number(r, "lat", 0));
        if (w.nation && w.cell >= 0) c.wings.push_back(w);
    }
    for (auto& w : c.wings) w.ready = w.planes;
    // With the real groups and squadrons in data/oob, those replace the ones above. Quality and reach still come from air.tsv, by nation and kind.
    Table sq;
    if (join(sq, at.file("air", "air_units.tsv"))) {
        std::map<std::string, int> commands, flying;
        for (auto& r : sq.rows) if (sq.text(r, "level") == "command") {
            AirHq q;
            q.id = sq.text(r, "id"), q.name = sq.text(r, "name"), q.commander = sq.text(r, "commander"), q.nation = nation(sq.text(r, "nation"));
            commands[q.id] = int(c.airHqs.size()), c.airHqs.push_back(std::move(q));
        }
        auto above = [&](const std::string& id) { auto it = commands.find(id); return int16_t(it == commands.end() ? -1 : it->second); };
        for (auto& r : sq.rows) if (sq.text(r, "level") == "command") c.airHqs[size_t(commands[sq.text(r, "id")])].parent = above(sq.text(r, "parent"));
        std::vector<Wing> made;
        for (auto& r : sq.rows) {
            if (sq.text(r, "level") != "unit") continue;
            const std::string s = sq.text(r, "role");
            auto is = [&](std::initializer_list<const char*> l) { for (auto* q : l) if (s == q) return true; return false; };
            Wing w;
            if (is({"fighter", "heavy fighter", "night fighter", "mixed"})) w.role = Role::Fighter;
            else if (is({"bomber", "light bomber", "heavy bomber", "long-range bomber", "torpedo bomber"})) w.role = Role::Bomber;
            else if (is({"dive bomber", "ground attack"})) w.role = Role::Dive;
            else if (is({"reconnaissance", "observation"})) w.role = Role::Recon;
            else if (is({"transport"})) w.role = Role::Transport;
            else continue;                                      // naval and weather flights, staffs
            w.nation = nation(sq.text(r, "nation")), w.cell = place(sq.number(r, "lon", 0), sq.number(r, "lat", 0));
            const double fit = sq.number(r, "serviceable", -1), all = sq.number(r, "strength", -1);
            w.planes = int16_t(all > 0 ? all : fit > 0 ? fit * 1.15 : 0), w.ready = int16_t(fit >= 0 ? std::min<double>(fit, w.planes) : w.planes * 0.85);        // the usual state of a force in peace
            if (!w.nation || w.cell < 0 || !g->land[size_t(w.cell)] || w.planes <= 0) continue;
            w.start = w.planes, w.quality = 70, w.reach = w.role == Role::Transport ? 600 : 350, w.name = sq.text(r, "name"), w.plane = sq.text(r, "aircraft"), w.air = above(sq.text(r, "parent"));
            for (auto& o : c.wings) if (o.nation == w.nation && o.role == w.role) { w.quality = o.quality, w.reach = o.reach; break; }
            flying[sq.text(r, "id")] = int(made.size()), made.push_back(std::move(w));
        }
        if (!made.empty()) {
            std::erase_if(c.wings, [&](const Wing& o) { return std::any_of(made.begin(), made.end(), [&](const Wing& w) { return w.nation == o.nation; }); });
            const int before = int(c.wings.size());
            c.wings.insert(c.wings.end(), made.begin(), made.end());
            if (Table m; m.read(oob("airmoves", "air_moves.tsv"))) for (auto& r : m.rows) {
                auto it = flying.find(m.text(r, "id"));
                const int cell = place(m.number(r, "lon", 0), m.number(r, "lat", 0));
                if (it == flying.end() || cell < 0) { notes.push_back("air_moves.tsv: no squadron " + m.text(r, "id")); continue; }
                c.airMoves.push_back({hourOf(m.text(r, "date"), 0), before + it->second, cell});
            }
        }
    }

    // The timeline: what each line does is read from its words.
    Table e;
    if (!open(e, oob("timeline", "timeline.tsv"))) return false;
    Table acts;
    acts.read(oob("actions", "timeline_actions.tsv"));
    for (auto& r : e.rows) {
        Turn q;
        q.hour = hourOf(e.text(r, "date"), -1), q.nation = nation(e.text(r, "nation")), q.text = e.text(r, "event"), q.condition = e.text(r, "condition"), q.fallback = e.text(r, "fallback");
        if (q.hour < c.midnight() || !q.nation) continue;
        std::string s = plain(q.text);
        auto has = [&](std::initializer_list<const char*> w) { for (auto* z : w) if (s.find(z) != std::string::npos) return true; return false; };
        // timeline_actions.tsv says exactly what a line does; without it, the words have to do.
        bool told = false;
        std::vector<Turn> more;                                 // against each of several countries one: Belgium, the Netherlands and Luxembourg in May 1940
        for (auto& y : acts.rows) if (acts.text(y, "date") == e.text(r, "date") && nation(acts.text(y, "nation")) == q.nation) {
            std::string what = acts.text(y, "action"), target = acts.text(y, "target");
            uint8_t to = nation(target);
            if ((what != "war" && what != "mobilise" && what != "enter") || (to && s.find(plain(target)) == std::string::npos)) continue;
            if (acts.text(y, "note").find("player's choice") != std::string::npos) q.condition = "Player's choice";
            Turn& one = told ? more.emplace_back(q) : q;
            one.against = to;
            one.what = what == "mobilise" ? Turn::Mobilise : what == "enter" ? Turn::Note : has({"declares war"}) ? Turn::War : Turn::Enter;
            if (told && one.what != Turn::War && one.what != Turn::Enter) more.pop_back();
            told = true;
        }
        if (told || !acts.rows.empty()) { c.timeline.push_back(q), c.timeline.insert(c.timeline.end(), more.begin(), more.end()); continue; }
        size_t at = std::string::npos;
        for (auto& [name, id] : byName) if (id != q.nation && name.size() > 3) if (size_t w = s.find(name); w < at) at = w, q.against = id;
        if (q.against && has({"declares war", "war on", "at war with"}) && !has({"not declare", "does not"})) q.what = Turn::War;
        else if (q.against && has({"invade", "enter", "attack", "crosses into"})) q.what = Turn::Enter;
        else if (has({"mobilis", "mobiliz"})) q.what = Turn::Mobilise;
        c.timeline.push_back(q);
    }
    // Bridges that stood prepared. The nearest one of its kind within half a kilometre is meant.
    if (Table t; t.read(oob("bridges", "bridges.tsv"))) for (auto& r : t.rows) {
        double x, y, near = 500;
        map::project(t.number(r, "lon", 0), t.number(r, "lat", 0), x, y);
        const bool rail = t.text(r, "kind") == "rail";
        Campaign::Charge q{{}, t.text(r, "from").empty() ? c.start : hourOf(t.text(r, "from"), 0), t.text(r, "name")};
        for (const map::Bridge& b : world.bridges(x - 500, y - 500, x + 500, y + 500, 6, at.day)) if (b.kind == (rail ? map::CrossingKind::RailBridge : map::CrossingKind::RoadBridge))
            if (const double d = std::hypot(b.x - x, b.y - y); d < near) near = d, q.bridge.id = b.id, q.bridge.length = int16_t(std::min(b.length, 30000.0f)), q.bridge.cell = g->cellAt(b.x, b.y);
        // On a frontier it belongs to the square on its side: at Tczew the far bank was Danzig's.
        q.bridge.nation = nation(t.text(r, "nation"));
        if (q.bridge.cell >= 0 && g->home[size_t(q.bridge.cell)] != q.bridge.nation) {
            double best = 1e18;
            int own_ = -1;
            for (int d = 0; d < 8; ++d) if (const int n = g->step(q.bridge.cell, d); n >= 0 && g->home[size_t(n)] == q.bridge.nation) if (const double far = std::hypot(g->mapX(n) - x, g->mapY(n) - y); far < best) best = far, own_ = n;
            if (own_ >= 0) q.bridge.cell = own_;
        }
        q.bridge.rail = rail, q.bridge.delay = int16_t(t.number(r, "delay", 60)), q.bridge.sure = int16_t(t.number(r, "sure", 900));
        if (q.bridge.id && q.bridge.nation && q.bridge.cell >= 0) c.charges.push_back(q);
        else notes.push_back("bridges.tsv: no bridge or no country for " + t.text(r, "name"));
    }
    // Who had promised help to whom.
    Table h;
    if (!open(h, own("answers", "answers.tsv"))) return false;
    for (auto& r : h.rows) {
        Answers w;
        w.nation = nation(h.text(r, "nation")), w.victim = nation(h.text(r, "victim")), w.by = nation(h.text(r, "attacker")), w.days = int(h.number(r, "days", 2)), w.war = h.text(r, "answer") == "war", w.text = h.text(r, "text");
        if (w.nation && w.victim) c.answers.push_back(w);
        else notes.push_back("answers.tsv: no country " + h.text(r, "nation") + " or " + h.text(r, "victim"));
    }
    // How far the player's armies go to meet an enemy who falls upon a neighbour: inward.cpp.
    Table far_;
    if (!open(far_, own("inward", "inward.tsv"))) return false;
    auto courses = std::make_shared<std::vector<Campaign::Course>>();
    for (auto& r : far_.rows) {
        Campaign::Course k;
        k.nation = nation(far_.text(r, "power")), k.host = nation(far_.text(r, "host")), k.with = nation(far_.text(r, "needs"));
        if (!k.nation || !k.host || (!far_.text(r, "needs").empty() && !k.with)) continue;       // a start without that country
        k.word = far_.text(r, "course"), k.text = far_.text(r, "text"), k.river = far_.text(r, "river"), k.question = far_.text(r, "question"), k.share = int(far_.number(r, "share", 0)), k.answer = int(far_.number(r, "answer", 0));
        std::istringstream places(far_.text(r, "line"));
        for (std::string one; std::getline(places, one, ';');) if (double lon, lat, x, y; std::sscanf(one.c_str(), "%lf %lf", &lon, &lat) == 2) map::project(lon, lat, x, y), k.line.push_back({x, y});
        if (k.share && k.line.size() < 2) return error = "inward.tsv: " + k.word + ": no line", false;
        courses->push_back(std::move(k));
    }
    c.courses = std::move(courses);
    // The weather the armies feel: sky.cpp.
    if (!std::getenv("WW2_NO_WEATHER")) {
        auto season = std::make_shared<Season>();
        std::string bad;
        if (!readSeason(f.own, *season, bad)) notes.push_back("no weather for the armies: " + bad);
        else {
            c.season = season, c.skyReal = season->get("real", 14);
            if (!readRoads(world.folder + "europe.roads", *g) && !readRoads(f.own + "/../map/roads_1939.sq", *g)) notes.push_back("nobody has counted the roads of this map: there are as many as is usual in each country");
            if (!sumRoads(f.own + "/roads.tsv", c.nations, *g)) notes.push_back("nobody knows how many roads each country had");
            if (c.sky = map::Weather::of(world.folder + "europe.sky", bad); !c.sky) notes.push_back("the seasons as they usually are: " + bad);
        }
    }
    // What each supreme command holds to be true of war: supreme.cpp.
    auto doctrines_ = std::make_shared<std::vector<command::Doctrine>>();
    if (std::string bad; !command::read(f.own + "/../command/doctrine.tsv", *doctrines_, bad)) return torn("how its armies fight", bad);
    c.doctrines = doctrines_;
    // Governments, and what they need of this map. Then the timeline keeps only what happens on the first day, and what comes with a date from
    // outside the map; all else is for them to decide.
    auto states_ = std::make_shared<states::Data>();
    states_->world = !std::getenv("WW2_NO_WORLD");               // and the powers beyond the chart: beyond.cpp
    if (std::string bad; std::getenv("WW2_NO_STATES")) notes.push_back("no governments: the timeline decides");
    else if (!states::read(f.own + "/../states", at.file("states", at.id), *states_, bad)) return torn("its governments, or a letter to one of them", bad);
    else {
        Cabinets& k = c.cabinets;
        readBeyond(f.own + "/../world", world, at.day, *states_, c, notes);
        for (size_t p = 0; p < states_->powers.size(); ++p) k.nation.push_back(states_->far(int(p)) ? c.afar ? (*c.afar)[p - states_->first].nation : uint8_t(0) : nation(states_->powers[p].name));
        for (size_t p = 0; p < k.nation.size(); ++p) if (k.nation[p]) k.power[k.nation[p]] = int8_t(p);
        for (auto& q : states_->questions) {
            k.gives.emplace_back();
            if (q.target >= 0 && (states_->far(q.target) || (q.claimant >= 0 && states_->far(q.claimant)))) continue;          // land beyond the chart is no area of it
            for (auto& name : q.gives) {
                size_t i = 0;
                while (i < world.areas.size() && world.areas[i].name != name) ++i;
                if (i < world.areas.size()) k.gives.back().push_back(uint8_t(i)); else if (!world.areas.empty()) notes.push_back("questions.tsv: the map has no area " + name);
            }
        }
        k.data = k.plain = states_;
        readAfield(f.own + "/../world", world, at.day, *states_, c, notes);
        // Countries that may split in two: data/split.
        auto schisms_ = std::make_shared<std::vector<Schism>>();
        if (std::string worse; !readSchisms(f, *g, c, *schisms_, worse)) return torn("its civil wars", worse);
        if (!schisms_->empty()) c.schisms = std::move(schisms_);
        // Who lives where, and what was wanted: for the table at which wars end.
        auto accords = std::make_shared<peace::Data>();
        if (std::string worse; !peace::read(f.own + "/../peace", *states_, *accords, worse)) return torn("how wars end", worse);
        else if (!world.areas.empty()) {
            c.affairs.data = accords;
            for (auto& a : world.areas) c.affairs.land.push_back(int16_t(accords->land(a.name)));
            c.affairs.was = world.ownersOn(0);
        }
        std::erase_if(c.timeline, [&](const Turn& t) { return t.hour >= at.day * 24 + 24 && t.condition.rfind("Date", 0) != 0; });
    }
    std::stable_sort(c.timeline.begin(), c.timeline.end(), [](const Turn& x, const Turn& y) { return x.hour < y.hour; });
    c.ground = g;

    // How each army mobilises. The start of 1939 finds them called up already, with days of its own in units.tsv.
    if (Table m; m.read(oob("mobilise", "mobilise.tsv"))) for (auto& r : m.rows) if (m.text(r, "start") == at.id) {
        Wave w;
        double a = 0, b = 0;
        const std::string days = m.text(r, "days"), many = m.text(r, "divisions");
        const int n = std::sscanf(days.c_str(), "%lf-%lf", &a, &b);
        int least = 0, most = 0;
        if (std::sscanf(many.c_str(), "%d-%d", &least, &most) < 2) most = least;
        if (!(w.nation = nation(m.text(r, "nation"))) || n < 1) { notes.push_back("mobilise.tsv: " + m.text(r, "nation") + ", " + m.text(r, "wave")); continue; }
        w.first = int16_t(std::lround(a * 2)), w.last = int16_t(std::lround((n > 1 ? b : a) * 2)), w.divisions = int16_t(most), w.name = m.text(r, "wave");
        c.waves.push_back(std::move(w));
    }
    // Nobody goes to war on the first day of a start in peace: the men that are there are the peace army, in its garrisons.
    const bool peace = c.timeline.empty();
    if (peace) for (Unit& v : c.units) if (const Type& y = c.types[size_t(v.type)]; v.men < y.men) v.peace = v.men, v.start = y.men, v.tanks = int16_t(y.tanks), v.guns = int16_t(y.guns);
    for (size_t n = 1; n < c.nations.size(); ++n) c.assignWaves(uint8_t(n), !peace);
    c.fieldArmies();

    std::string why;
    // What the others raise from then on, and what their call-ups make: growth.cpp.
    if (const std::string file = oob("growth", ""), lists = oob("reserves", ""); peace && c.cabinets && !file.empty()) {
        const auto& d = *c.cabinets.data;
        std::map<std::string, const std::vector<std::string>*> row39;
        std::map<std::string, int> when;                        // the day on which it was so in history: the zero from which its lead is counted
        std::set<std::string> made;
        Table all, done, orders, rise, list;
        if (all.read(f.oob + "/units.tsv")) for (auto& r : all.rows) row39[all.text(r, "id")] = &r;
        int day = 0;
        if (done.read(f.own + "/../states/done.tsv")) for (auto& r : done.rows) if (done.text(r, "start") == "1939-09-01" && calendar::read(done.text(r, "day").c_str(), day)) when[done.text(r, "fact")] = day;
        if (orders.read(f.oob + "/decisions.tsv")) for (auto& r : orders.rows) if (calendar::read((orders.text(r, "month") + "-15").c_str(), day)) when.try_emplace(orders.text(r, "id"), day);
        auto waveOf = [&](uint8_t n, int level) { int most = -1; for (auto& w : c.waves) most += w.nation == n; return int16_t(std::min(level, most)); };
        int strange = 0;
        auto unitOf = [&](const Table& t, const std::vector<std::string>& r, const std::string& type, const std::string& parent, Growth& q) {
            Unit& v = q.unit;
            v.id = t.text(r, "id"), v.name = t.text(r, "name"), q.from = parent;
            const Unit* near_ = nullptr;
            for (auto& p : c.units) if (p.id == parent) near_ = &p;
            auto ty = typeAt.find(plain(type));
            if (ty == typeAt.end()) { ++strange; return false; }
            const Type& y = c.types[size_t(v.type = int16_t(ty->second))];
            v.nation = y.nation, v.start = v.men = y.men, v.tanks = int16_t(y.tanks), v.guns = int16_t(y.guns), v.hq = near_ ? near_->hq : int16_t(-1), v.experience = near_ ? near_->experience : int16_t(500);
            const double lon = t.number(r, "lon", 999), lat = t.number(r, "lat", 999);
            v.cell = lon < 900 && lat < 900 ? place(lon, lat) : near_ ? near_->cell : -1;
            if (v.cell < 0 || !g->land[size_t(v.cell)]) v.cell = near_ ? near_->cell : -1;
            return v.nation && v.cell >= 0;
        };
        if (!lists.empty() && list.read(lists)) for (auto& r : list.rows) {
            Growth q;
            int a = 0, b = 0;
            if (!unitOf(list, r, list.text(r, "type"), list.text(r, "from"), q)) { notes.push_back("reserves: " + list.text(r, "id") + " has no kind or no place"); continue; }
            if (std::sscanf(list.text(r, "days").c_str(), "%d-%d", &a, &b) < 2) b = a;
            q.days = int16_t((a + b) / 2), q.arms = int16_t(list.number(r, "arms_pct", 100)), q.wave = waveOf(q.unit.nation, int(list.number(r, "wave", 1)));
            if (q.wave < 0) continue;
            made.insert(q.unit.id), c.growth.push_back(std::move(q));
        }
        if (rise.read(file)) for (auto& r : rise.rows) if (const std::string id = rise.text(r, "id"); id.rfind("ger_", 0) != 0 && rise.text(r, "level") != "regiment") {
            // The same formation under a new name or number is no new one: it keeps the name it has.
            if (rise.number(r, "months", 0) <= 0 || rise.text(r, "made_of").find("old name") != std::string::npos) continue;
            Growth q;
            const auto row = row39.find(id);
            const std::string parents = rise.text(r, "parents"), needs = rise.text(r, "needs");
            int raised = 0;
            if (row == row39.end() || !unitOf(rise, r, all.text(*row->second, "type"), parents.substr(0, parents.find(',')), q)) { notes.push_back("raising.tsv: " + id + " has no kind or no place"); continue; }
            if (!states::parse(d, needs, q.needs, why)) { notes.push_back("raising.tsv: " + id + ": " + why); continue; }
            q.takes = int16_t(std::lround(rise.number(r, "months", 0) * 30));
            int level = 0, last = at.day;
            for (auto& x : q.needs) if (x.kind == states::Fact::Level) level = x.b;
            if (level) {                                        // it stands because the army is called up: with that wave, unless the list has it already
                if (made.count(id)) continue;
                std::erase_if(q.needs, [](auto& x) { return x.kind == states::Fact::Level; });
                if (!q.needs.empty()) { notes.push_back("raising.tsv: " + id + " waits for more than the call-up: left out"); continue; }
                q.days = std::max<int16_t>(2, q.takes), q.wave = waveOf(q.unit.nation, level - 1);
                if (q.wave < 0) continue;
            } else {
                std::istringstream in(needs);
                for (std::string w; std::getline(in, w, ',');) if (const auto k = when.find(w); k != when.end()) last = std::max(last, k->second);
                if (calendar::read(rise.text(r, "raised").c_str(), raised)) q.after = int16_t(std::max(0, raised - q.takes - last));
            }
            c.growth.push_back(std::move(q));
        }
        c.grown.assign(c.growth.size(), -1);
        if (strange) notes.push_back(std::to_string(strange) + " divisions to come are of a kind that no file of types has");
    }

    // The economies, and how their regions and divisions lie on this map. Without them the war runs on transport alone.
    c.player = nation(country.empty() ? "Germany" : country);
    if (!c.player && c.afar) for (auto& b : *c.afar) if (b.nation && c.nations[b.nation].name == country) c.player = b.nation;          // Japan, China: its desk and its war afield, as long as it has no ground
    if (!c.player) { error = "no such country at this start: " + country; return false; }
    auto books = [&](Country& k, uint8_t whose, const std::string& folder, const std::string& links) {
        auto files = std::make_shared<nation::Files>();
        Table link;
        if (!whose) return false;
        // Books are kept for the days that have a folder of their own, and for those the tables of September 1939 still fit. For any other start, May 1940, there are none, and that is no torn file.
        const bool loaded = nation::load(folder, *files, why, at.id);
        if (!loaded && at.id != "1939-09-01" && !std::filesystem::is_directory(folder + "/" + at.id)) return notes.push_back("no books of " + c.nations[whose].name + " for " + at.id + ": " + why), why.clear(), false;
        if (!loaded || !link.read(links)) return torn("the books of " + c.nations[whose].name, why.empty() ? "cannot read " + links : why);
        const auto& d = *files->data;
        k.planHours = c.nations[whose].planHours;
        k.nation = whose, k.kinds.resize(c.types.size()), k.regions.resize(d.regions.size());
        for (auto& r : link.rows) {
            const std::string what = link.text(r, "what"), key = link.text(r, "key");
            std::istringstream list(link.text(r, "value"));
            if (what == "type") {
                auto at = typeAt.find(plain(key));
                if (at == typeAt.end()) { notes.push_back(links + ": no type " + key); continue; }
                for (std::string one; list >> one;) if (int i = d.type(one); i >= 0) k.kinds[size_t(at->second)].push_back(int16_t(i)); else notes.push_back(links + ": the economy has no division type " + one);
            } else if (int i = d.region(key); i >= 0) {
                for (std::string one; std::getline(list, one, ';');) {
                    const size_t digit = one.find_first_of("-0123456789");
                    auto v = numbers(digit == std::string::npos ? "" : one.substr(digit));
                    const int cell = v.size() == 2 ? place(v[0], v[1]) : -1;
                    if (cell >= 0 && g->land[size_t(cell)]) k.regions[size_t(i)].push_back(cell); else notes.push_back(links + ": no land at" + one);
                }
            } else notes.push_back(links + ": no region " + key);
        }
        k.files = std::move(files);
        return true;
    };
    if (!std::getenv("WW2_NO_ECONOMY")) {
        if (!books(c.home, nation("Germany"), nation::findData(f.own), own("economy", "economy.tsv")) && !error.empty()) return false;
        // Which of the others have one at this start, and whether it runs whoever plays or only when he plays that country.
        if (Table e; e.read(f.own + "/../countries/economies.tsv")) for (auto& r : e.rows) if (e.text(r, "start") == at.id) {
            const uint8_t n = nation(e.text(r, "nation"));
            if (!n || (e.text(r, "when") != "always" && n != c.player)) continue;
            Country k;
            k.id = e.text(r, "id"), k.raises = false;
            const std::string folder = f.own + "/../countries/" + k.id;
            if (!books(k, n, folder + "/economy", folder + "/links.tsv")) { if (!error.empty()) return false; continue; }
            c.lands.push_back(std::move(k));
        }
        // Everybody else has them by one rule: lands.cpp. The player's are there on the first morning; Spain of 1936 has none, for it is soon two.
        if (std::filesystem::exists(f.own + "/../countries/lands_economy.tsv")) c.countries = f.own + "/../countries";
        c.plainBooks = std::getenv("WW2_NO_LANDS") != nullptr;
        if (c.player && !c.books(c.player) && !c.keepBooks(c.player, &why) && !why.empty()) notes.push_back("no war economy of " + c.nations[c.player].name + ": " + why), why.clear();
    }
    // Who leads what, and who he was: people.cpp. Without the table a commander is a name on a card.
    std::vector<std::string> books_;                            // commanders*.tsv and characters*.tsv, whoever has written them
    { std::error_code none; for (auto& e : std::filesystem::directory_iterator(f.oob, none)) if (const std::string n = e.path().filename().string(); n.ends_with(".tsv") && (n.starts_with("commanders") || n.starts_with("characters"))) books_.push_back(n); }
    std::sort(books_.begin(), books_.end());
    auto all_ = [&](const char* first) { Table sum; for (auto& n : books_) if (Table t; n.starts_with(first) && t.read(f.oob + "/" + n)) { if (sum.column.empty()) sum = std::move(t); else if (t.column == sum.column) for (auto& r : t.rows) sum.rows.push_back(std::move(r)); else notes.push_back(n + " has other columns than the first of its kind"); } return sum; };
    if (Table men = all_("commanders"); !men.column.empty()) {
        auto d = std::make_shared<People>();
        auto date = [](const std::string& s, bool& rough) { int y = 0, m = 0, k = 0; const int n = std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &k); rough = n < 3; return n < 1 ? 0 : calendar::dayOf(y, n > 1 ? m : 7, n > 2 ? k : 1); };
        if (Table t; t.read(f.oob + "/ranks.tsv")) for (auto& r : t.rows) if (const uint8_t n = nation(t.text(r, "nation"))) {
            const int grade = int(t.number(r, "grade", 0));
            auto& q = d->ladder[{n, grade}];
            for (std::istringstream w(t.text(r, "rank")); std::getline(w, q.rank, '|');) q.all.push_back(q.rank);
            if (!q.all.empty()) q.rank = q.all.front();
            std::string post;
            for (std::istringstream w(t.text(r, "post")); w >> post;) d->due[{n, post == "corps" ? 1 : post == "army" ? 2 : post == "army_group" ? 3 : 0}] = grade;
        }
        auto add = [&](Man m) { d->byId[m.id] = int(d->men.size()), d->byName.emplace(std::pair{m.nation, m.name}, int(d->men.size())), d->men.push_back(std::move(m)); };
        for (auto& r : men.rows) {
            Man m;
            bool rough = false;
            m.id = men.text(r, "id"), m.name = men.text(r, "name"), m.nation = nation(men.text(r, "nation")), m.known = true;
            if (!m.nation || m.id.empty() || d->byId.count(m.id)) continue;
            for (int k = 0; auto* w : {"rank_1936", "rank_1939", "rank_1940", "rank_highest"}) m.rank[k] = men.text(r, w), m.grade[k] = int8_t(d->gradeOf(m.nation, m.rank[k])), ++k;
            m.died = date(men.text(r, "died"), rough), m.born = date(men.text(r, "born"), m.bornYear);
            m.verdict = men.text(r, "war_crimes"), m.note = men.text(r, "note"), m.source = men.text(r, "source");
            if (!men.text(r, "posts_1939").empty()) m.posts.push_back(calendar::dayOf(1939, 9, 1));
            if (!men.text(r, "posts_1940").empty()) m.posts.push_back(calendar::dayOf(1940, 5, 10));
            for (std::istringstream w(men.text(r, "posts_other")); w >> why;) if (int day = 0; calendar::read(why.substr(0, 10).c_str(), day)) m.posts.push_back(day);
            why.clear();
            const int at_ = int(d->men.size());
            for (std::istringstream w(men.text(r, "also")); std::getline(w >> std::ws, why, ';');) d->byName.emplace(std::pair{m.nation, why}, at_);
            why.clear();
            add(std::move(m));
        }
        for (const Table t = all_("characters"); auto& r : t.rows) {
            const auto who = d->byId.find(t.text(r, "id"));
            const std::string dial = t.text(r, "dial"), value = t.text(r, "value");
            const int k = dial == "risk" ? 0 : dial == "pace" ? 1 : dial == "obedience" ? 2 : dial == "craft" ? 3 : -1;
            if (who == d->byId.end() || k < 0) { notes.push_back("characters.tsv: " + t.text(r, "id") + ", " + dial); continue; }
            auto& q = d->men[size_t(who->second)].dial[k];
            q.why = t.text(r, "why"), q.source = t.text(r, "source");
            q.value = k < 3 ? int8_t(std::clamp(t.number(r, "value", 0), -2.0, 2.0)) : int8_t(value == "armour" ? 1 : value == "plan" ? 2 : value == "defence" ? 3 : value == "mountains" ? 4 : 0);
        }
        if (Table t; t.read(f.oob + "/purged.tsv")) for (auto& r : t.rows) if (const auto who = d->byId.find(t.text(r, "id")); who != d->byId.end()) if (int day = 0; calendar::read(t.text(r, "day").c_str(), day)) d->men[size_t(who->second)].taken = day, d->men[size_t(who->second)].fate = t.text(r, "what");
        // The posts of this start, divisions too. Whoever has no row is a name.
        for (const Table* t : {&u, &young}) for (auto& r : t->rows) if (const std::string who = t->text(r, "commander"), id = t->text(r, "id"); !who.empty() && !id.empty()) if (const uint8_t n = nation(t->text(r, "nation"))) {
            d->at.emplace(id, who);
            if (d->named(n, who) >= 0) continue;
            Man m;
            m.id = "name:" + who, m.name = who, m.nation = n;
            if (!d->byId.count(m.id)) add(std::move(m));
        }
        c.roll = std::move(d);
    } else notes.push_back("no commanders.tsv");
    // The navies: data/navy, beside this area's folder. Without them the sea is empty, as it was.
    std::string dry;
    if (navy::Files at{f.own + "/../navy", f.oob, f.own + "/../units"}; !std::getenv("WW2_NO_NAVY") && std::filesystem::exists(at.navy + "/classes.tsv") && !navy::read(at, world, c.start / 24, c.sea, dry, notes)) {
        if (dry != "no sea on the map") return torn("its navies", dry);
        notes.push_back("no navies: " + dry), c.sea = {};       // a map from before there were any
    }
    if (c.sea && c.farLand) {
        std::map<std::string, uint8_t> number;
        for (size_t n = c.nations.size(); n-- > 1;) if (!c.nations[n].name.empty()) number[c.nations[n].name] = uint8_t(n);
        navy::enroll({f.own + "/../navy", f.oob, f.own + "/../units"}, c.start / 24, [&](const std::string& who) { const auto n = number.find(who); return n == number.end() ? uint8_t(0) : n->second; }, c.sea, notes);
        if (auto book = std::make_shared<navy::Book>(*c.sea.book); true) { for (size_t n = size_t(kFar); n < c.nations.size() && n < book->nations.size(); ++n) book->nations[n] = c.nations[n].name; c.sea.book = std::move(book); }
    }
    // How well everybody finds out about everybody: data/intelligence. Without it all services are alike, and nobody has agents.
    if (const std::string folder = f.own + "/../intelligence"; std::filesystem::exists(folder + "/services.tsv")) {
        auto d = std::make_shared<Intelligence>();
        if (Table t; t.read(folder + "/services.tsv")) for (auto& r : t.rows) {
            Bureau b;
            b.id = t.text(r, "id"), b.name = t.text(r, "name"), b.police = t.text(r, "police"), b.truth = t.text(r, "truth"), b.reason = t.text(r, "reason");
            b.craft = int16_t(std::clamp(t.number(r, "craft", 100), 30.0, 200.0)), b.guard = int16_t(std::clamp(t.number(r, "guard", 100), 30.0, 300.0)), b.listens = int16_t(std::clamp(t.number(r, "listens", 100), 0.0, 300.0)), b.ruses = int16_t(std::clamp(t.number(r, "ruses", 0), 0.0, 100.0)), b.agents = int16_t(std::clamp(t.number(r, "agents", 1), 0.0, 9.0));
            d->bureaus.push_back(std::move(b));
        }
        auto day = [](const std::string& s) { int y = 0, m = 0, k = 0; return std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &k) == 3 ? calendar::dayOf(y, m, k) : 0; };
        if (Table t; t.read(folder + "/codes.tsv")) for (auto& r : t.rows) d->codes.push_back({t.text(r, "by"), t.text(r, "of"), t.text(r, "name"), t.text(r, "text"), t.text(r, "source"), day(t.text(r, "from")), day(t.text(r, "until")), int16_t(std::clamp(t.number(r, "reads", 0), 0.0, 900.0))});
        if (Table t; t.read(folder + "/names.tsv")) for (auto& r : t.rows) d->names.push_back({t.text(r, "of"), t.text(r, "name")});
        c.services = std::move(d);
    } else notes.push_back("no data/intelligence");
    // Laboratories and doctrine: data/research. Without them everybody has what he had in history, on the day he had it.
    if (const std::string folder = f.own + "/../research"; !std::getenv("WW2_NO_RESEARCH") && std::filesystem::exists(folder + "/history.tsv")) {
        auto d = std::make_shared<research::Data>();
        if (!research::load(folder, *d, dry)) return torn("its laboratories", dry);
        {
            for (size_t k = 0; k < d->countries.size(); ++k) if (const uint8_t n = nation(d->countries[k].name)) c.science[n] = int8_t(k + 1), c.planOfFiles[n] = c.nations[n].planHours;
            c.lab.luck = !std::getenv("WW2_NO_LUCK");
            c.lab.begin(std::move(d), at.day, c.seed ^ 0x5e5e);
            c.lab.led = c.science[c.player] - 1;
        }
    }
    // What weapons of one's own are made of: data/arsenal. Without it nobody draws any.
    if (const std::string folder = f.own + "/../arsenal"; std::filesystem::exists(folder + "/hulls.tsv")) {
        auto d = std::make_shared<arsenal::Data>();
        if (!arsenal::load(folder, *d, dry)) return torn("its drawing boards", dry);
        c.drafting = std::move(d);
    }
    if (!Table::wrong.empty()) return torn("this war", Table::wrong);
    if (c.cabinets) c.cabinets.states.player = c.cabinets.power[c.player], c.cabinets.states.begin(c.cabinets.data, at.day, c.seed), c.dawn();
    c.reports = !std::getenv("WW2_NO_REPORTS");
    if (const char* w = std::getenv("WW2_AFIELD")) c.farAhead(std::atoi(w)), c.events.clear();
    if (const char* on = std::getenv("WW2_RISING")) if (int d = 0; calendar::read(std::string(on).substr(0, 10).c_str(), d)) c.riseOn = d, c.riseId = std::string(on).size() > 11 ? on + 11 : "";       // tests and pictures: 1936-04-20, or 1939-10-20:coup for another row of data/split/splits.tsv than the first
    c.begin(), c.eras();
    if (c.lab) c.study();                                       // the first morning: who is whose friend
    return true;
}
}  // namespace campaign
