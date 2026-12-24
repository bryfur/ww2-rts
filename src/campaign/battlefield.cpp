#include "battlefield.hpp"
#include "calendar.hpp"
#include "deploy.hpp"
#include "map/land.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>

namespace battlefield {
std::vector<uint8_t> camps(const campaign::Campaign& c);         // fights.cpp
using namespace campaign;

// ---- Where ----------------------------------------------------------------------------------------------------
std::vector<Clash> clashes(const Campaign& c, uint8_t nation) {
    std::map<int, Clash> by;
    auto fights = [](const Unit& u) { return u.inField() && u.state != State::Away && u.state != State::Mobilising; };
    for (size_t i = 0; i < c.units.size(); ++i) {
        const Unit& u = c.units[i];
        if (!fights(u) || !c.war(u.nation) || u.mission != Mission::Attack) continue;
        // The square it attacks, or the one it is about to run into.
        int to = u.assault >= 0 ? u.assault : u.next >= 0 ? u.next : u.path.empty() ? -1 : u.path.back();
        if (to < 0 || c.ground->apart(u.cell, to) != 1) continue;
        bool foe = false;
        for (int j : c.at(to)) foe |= fights(c.units[size_t(j)]) && c.enemies(u.nation, c.units[size_t(j)].nation);
        if (!foe) continue;
        Clash& k = by[to];
        k.cell = to, k.attackers.push_back(int(i)), k.hours = k.attackers.size() == 1 ? (u.assault >= 0 ? 0 : 3) : std::min(k.hours, u.assault >= 0 ? 0 : 3);
        k.defenders.clear();
        for (int j : c.at(to)) if (fights(c.units[size_t(j)]) && c.enemies(u.nation, c.units[size_t(j)].nation)) k.defenders.push_back(j);
    }
    std::vector<Clash> out;
    for (auto& [cell, k] : by) {
        bool ours = false;
        for (auto* l : {&k.attackers, &k.defenders}) for (int i : *l) ours |= c.units[size_t(i)].nation == nation;
        if (ours) out.push_back(k);
    }
    auto size = [&](const Clash& k) { float p = 0; for (auto* l : {&k.attackers, &k.defenders}) for (int i : *l) p += c.power(c.units[size_t(i)], true); return p - 20.0f * float(k.hours); };
    std::stable_sort(out.begin(), out.end(), [&](const Clash& a, const Clash& b) { return size(a) > size(b); });
    return out;
}

// ---- What a division is made of -------------------------------------------------------------------------------
namespace {
std::vector<std::string> cut(const std::string& l) {
    std::vector<std::string> v;
    for (size_t a = 0;;) { size_t b = l.find('\t', a); v.push_back(l.substr(a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) return v; a = b + 1; }
}
}  // namespace

namespace {
// "1938-05 1939-08", years or months; nothing: it was always there. As map::World reads it (test_peace.cpp compares the two); on 1 September 1939 all of it stands.
Built builtFrom(const std::string& s, double x, double y) {
    Built b;
    b.lot = map::unit32(map::mix32(int32_t(x), int32_t(y), 87));
    auto digit = [&](size_t i) { return i < s.size() && std::isdigit(uint8_t(s[i])); };
    std::vector<std::pair<int, int>> v;                     // year, month or 0
    for (size_t i = 0; i < s.size();) {
        if (!digit(i)) { ++i; continue; }
        const int y = std::atoi(s.c_str() + i);
        int m = 0;
        i += 4;
        if (i < s.size() && s[i] == '-' && digit(i + 1) && digit(i + 2) && !digit(i + 3)) m = std::atoi(s.c_str() + i + 1), i += 3;
        if (y > 1800 && y < 2000) v.push_back({y, m});
    }
    if (v.empty()) return b;
    b.from = calendar::dayOf(v[0].first, v[0].second ? v[0].second : 1, 1);
    b.to = std::min(calendar::dayOf(v.back().first, v.back().second ? v.back().second : 12, 28), calendar::dayOf(1939, 9, 1));
    return b;
}
std::pair<int, int> townOf(double x, double y) { return {int(std::floor(x / 3000)), int(std::floor(y / 3000))}; }
// What a division of this type needs in its town, and what of it is not provided for: battalions, and the houses of its guns, engineers and so on.
std::vector<std::pair<const char*, int>> needs(const campaign::Type& t) {
    const bool horse = t.kind == campaign::Type::Cavalry;
    return {{"line", std::clamp(t.battalions, 1, 9)}, {"guns", std::min(3, (t.guns + 11) / 24)}, {"anti_tank", t.antiTank > 8 ? 1 : 0}, {"engineers", horse || t.men < 6000 ? 0 : 1}, {"scouts", horse || t.men < 6000 ? 0 : 1}, {"tanks", std::min(4, (t.tanks + 40) / 80)}};
}
}  // namespace

std::vector<Quarter> quartersOf(const Layout& l, const Campaign& c, int unit) {
    const campaign::Unit& u = c.units[size_t(unit)];
    if (const auto it = l.quarters.find(u.id); it != l.quarters.end() && u.district < 0) return it->second;         // while it lives there
    const int at = u.camp >= 0 ? u.camp : u.cell;
    if (at < 0) return {};
    const double x = c.ground->mapX(at), y = c.ground->mapY(at);
    const auto here = townOf(x, y);
    const auto had = l.yards.find(here);
    int n = had == l.yards.end() ? 0 : had->second;
    for (int i = 0; i < unit; ++i) {                            // whoever came to this town before him, gone or not: nobody moves house because of another
        const campaign::Unit& o = c.units[size_t(i)];
        const int q = o.camp >= 0 ? o.camp : -1;
        if (q < 0 || l.quarters.count(o.id) || townOf(c.ground->mapX(q), c.ground->mapY(q)) != here) continue;
        for (auto& [job, k] : needs(c.types[size_t(o.type)])) n += k;
    }
    std::vector<Quarter> out;
    for (auto& [job, k] : needs(c.types[size_t(u.type)])) for (int i = 0; i < k; ++i) out.push_back({job, i, x, y, n++});
    return out;
}

Layout::Day Layout::dayOff(const std::vector<Rest>& rests, int day) {
    const calendar::Date d = calendar::dateOf(day);
    const int week = ((day + 2) % 7 + 7) % 7;                   // Monday is 0: 1 January 1936 was a Wednesday
    for (auto& r : rests) if (day >= r.from && day < r.until) {
        if (std::find(r.days.begin(), r.days.end(), d.month * 100 + d.day) != r.days.end()) return Off;
        if (r.sixth) return d.day % 6 == 0 ? Off : Work;        // the 31st belongs to no week, and is worked
        break;
    }
    return week == 6 ? Off : week == 5 ? Short : Work;
}

bool Layout::inCamp(const std::vector<Rest>& rests, const Quarter& q, int day) {
    if (q.job != "line") return false;
    const calendar::Date d = calendar::dateOf(day);
    for (auto& r : rests) if (day >= r.from && day < r.until) {
        const int now = d.month * 100 + d.day;
        if (!r.camp || now < r.camp || now > r.home) return false;
        return !r.turn || (day - calendar::dayOf(d.year, r.camp / 100, r.camp % 100)) / (7 * r.turn) % 3 == q.number / 3 % 3;
    }
    return false;
}

bool readLayout(const std::string& oob, const Campaign& c, Layout& out, std::string& error) {
    auto nation = [&](const std::string& n) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
    for (auto* name : {"company_layout.tsv", "company_types.tsv"}) {
        std::ifstream f(oob + "/" + name);
        if (!f) return error = std::string("cannot read ") + oob + "/" + name, false;
        std::vector<std::string> head;
        for (std::string l; std::getline(f, l);) {
            if (l.empty() || l[0] == '#') continue;
            auto v = cut(l);
            if (head.empty()) { head = v; continue; }
            auto at = [&](const char* k) { for (size_t i = 0; i < head.size() && i < v.size(); ++i) if (head[i] == k) return v[i]; return std::string(); };
            if (!std::strcmp(name, "company_layout.tsv")) out.rows.push_back({at("type"), at("company_type"), at("role"), std::atoi(at("count").c_str())});
            else out.kinds.push_back({at("company_type"), at("branch"), at("weapons"), at("vehicles"), std::atoi(at("men").c_str()), nation(at("nation")), at("status") == "in game"});
            if (std::strcmp(name, "company_layout.tsv")) {
                // Whoever has no horses and is quick rides, though the list of what it fights with does not say on what.
                Kind& k = out.kinds.back();
                k.march = std::atoi(at("march").c_str());
                if (k.vehicles.empty() && k.march >= 230 && !std::atoi(at("horses").c_str()) && k.branch != "Train" && k.name.find("cycle") == std::string::npos)
                    k.lorries = std::max((k.men + 12) / 14, std::atoi(at("vehicles_all").c_str())), k.vehicles = "lorry:" + std::to_string(k.lorries);
            }
        }
    }
    for (size_t i = 0; i < out.rows.size(); ++i) out.rowsOf[out.rows[i].type].push_back(int(i));
    for (size_t i = 0; i < out.kinds.size(); ++i) {
        out.kindOf.try_emplace(out.kinds[i].name, int(i));
        if ((out.kinds[i].type = sim::typeByName(out.kinds[i].name.c_str())) >= 0) out.known.push_back(int(i));
    }
    // What does not fight: found by taking each division type apart down to its last part.
    std::map<std::string, std::vector<std::map<std::string, std::string>>> table;
    // The places of a start are those of its own file; those of peace are read for every start: the barracks stand, whoever has left them.
    std::string places = "positions.tsv";
    for (auto& s : readStarts({oob, oob + "/../campaign"}, true)) if (s.day * 24 + s.hour == c.start) places = s.file("positions", places);
    for (const std::string name : {"structure", "support_units", "positions", "peace"}) {
        std::ifstream f(oob + "/" + (name == "positions" ? places : name == "peace" ? "positions_1936-01-01.tsv" : name + ".tsv"));
        std::vector<std::string> head;
        for (std::string l; std::getline(f, l);) {
            if (l.empty() || l[0] == '#') continue;
            auto v = cut(l);
            if (head.empty()) { head = v; continue; }
            std::map<std::string, std::string> r;
            for (size_t i = 0; i < head.size() && i < v.size(); ++i) r[head[i]] = v[i];
            table[name].push_back(std::move(r));
        }
    }
    struct Cut { int kind, count; };
    std::map<std::string, Cut> made;                            // [support unit]: companies of about 150 men
    for (auto& r : table["support_units"]) {
        const int men = std::atoi(r["men"].c_str()), horses = std::atoi(r["horses"].c_str()), lorries = std::atoi(r["vehicles"].c_str()), cycles = std::atoi(r["motorcycles"].c_str()), n = std::max(1, (men + 75) / 150);
        Kind k;
        k.name = r["name"], k.branch = "Rifle", k.men = men / n, k.nation = nation(r["nation"]), k.service = r["kind"], k.horses = horses / n;
        k.weapons = "rifles:" + std::to_string(k.men * 2 / 3);
        auto add = [&](const char* what, int count) { if (count > 0) k.vehicles += (k.vehicles.empty() ? "" : ",") + std::string(what) + ":" + std::to_string(count); };
        // Of a unit's horses some are ridden; the rest draw wagons, two and four to one. Invented, as the numbers in the file say they are.
        add("horse wagon", horses * 3 / 10 / n), add(k.service == "medical" ? "ambulance" : k.service == "staff" ? "staff car" : "lorry", lorries / n), add("motorcycle", cycles / n);
        if (k.men >= 90) add("field kitchen", 1);
        made[r["id"]] = {int(out.kinds.size()), n}, out.kinds.push_back(std::move(k));
    }
    std::map<std::string, std::vector<const std::map<std::string, std::string>*>> parts;
    for (auto& r : table["structure"]) parts[r["owner"]].push_back(&r);
    std::function<void(const std::string&, const std::string&, int, int)> take = [&](const std::string& type, const std::string& owner, int count, int depth) {
        for (auto* r : parts[owner]) {
            const int n = count * std::atoi(r->at("count").c_str());
            if (r->at("part_kind") == "formation" && depth < 9) take(type, r->at("part"), n, depth + 1);
            else if (auto m = made.find(r->at("part")); r->at("part_kind") == "support" && m != made.end() && r->at("part").find("repl") == std::string::npos) {
                const int all = n * m->second.count;
                auto same = std::find_if(out.services.begin(), out.services.end(), [&](const Support& s) { return s.type == type && s.kind == m->second.kind; });
                if (same != out.services.end()) same->count += all;
                else out.services.push_back({type, m->second.kind, all});
            }
        }
    };
    for (auto& t : c.types) if (parts.count(t.id)) take(t.id, t.id, 1, 0);
    for (auto& r : table["positions"]) {
        if (r["mission"] == "garrison" || std::atof(r["km_from_unit"].c_str()) > 12 || r["job"].empty() || (r["regiment"].empty() && r["battalion"].empty())) continue;       // detached, or not said which part it is
        Part p;
        p.unit = r["unit"], p.job = r["job"], p.regiment = std::atoi(r["regiment"].c_str()), p.battalion = std::atoi(r["battalion"].c_str());
        map::project(std::atof(r["lon"].c_str()), std::atof(r["lat"].c_str()), p.x, p.y);
        const double a = std::atof(r["facing"].c_str()) * 0.017453292519943295;
        p.faceX = std::sin(a), p.faceY = std::cos(a);
        if (const double w = std::atof(r["width_km"].c_str()); w > 0) p.width = std::clamp(w, 1.0, 12.0) * 1000;
        const std::string& m = r["mission"];
        p.works = m == "works";
        p.line = p.works || m == "hold" || m == "attack" || m == "screen";
        for (auto& u : c.units) if (u.id == p.unit) p.cell = u.cell;
        if (p.cell >= 0) out.parts.push_back(std::move(p));
    }
    if (std::ifstream f(oob + "/../map/barracks.tsv"); f) for (std::string l; std::getline(f, l);) {
        const auto v = cut(l);
        if (l.empty() || l[0] == '#' || v.size() < 5 || v[0] == "layout") continue;
        out.plans[v[0]].push_back({v[1], std::atof(v[2].c_str()), std::atof(v[3].c_str()), std::atof(v[4].c_str()) * 0.017453292519943295});
    }
    if (std::ifstream f(oob + "/../map/garrisons.tsv"); f) for (std::string l; std::getline(f, l);) {
        const auto v = cut(l);
        if (l.empty() || l[0] == '#' || v.size() < 6 || v[0] == "country") continue;
        out.looks[v[0]] = {v[1], v[2], v[4], v[5], std::atoi(v[3].c_str())};
    }
    if (std::ifstream f(oob + "/days_off.tsv"); f) for (std::string l; std::getline(f, l);) {
        const auto v = cut(l);
        if (l.empty() || l[0] == '#' || v.size() < 5 || v[0] == "country") continue;
        Layout::Rest r;
        if (!v[1].empty()) calendar::read(v[1].c_str(), r.from);
        if (!v[2].empty()) calendar::read(v[2].c_str(), r.until);
        r.sixth = v[3] == "sixth";
        for (size_t at = 0; at + 5 <= v[4].size(); at += 6) r.days.push_back(std::atoi(v[4].c_str() + at) * 100 + std::atoi(v[4].c_str() + at + 3));
        if (int a, b, x, y; v.size() > 8 && std::sscanf(v[7].c_str(), "%d-%d %d-%d", &a, &b, &x, &y) == 4) r.camp = a * 100 + b, r.home = x * 100 + y, r.turn = std::atoi(v[8].c_str());
        out.rests[v[0]].push_back(std::move(r));
    }
    // ---- Barracks. A town's are counted in the order of the file; three for a regiment of foot, one for any other part that is named. What is not named lives in the division's own town.
    auto lodge = [&](const std::string& unit, const std::string& job, int number, double x, double y) {
        int& n = out.yards[townOf(x, y)];
        out.quarters[unit].push_back({job, number, x, y, n++});
    };
    std::map<std::string, std::map<std::string, int>> had;      // [division][job]
    for (auto& r : table["peace"]) if (r["mission"] == "garrison" && !r["job"].empty() && !r["lat"].empty()) {
        double x, y;
        map::project(std::atof(r["lon"].c_str()), std::atof(r["lat"].c_str()), x, y);
        int& n = had[r["unit"]][r["job"]];
        for (int k = 0; k < (r["job"] == "line" && r["battalion"].empty() ? 3 : 1); ++k) lodge(r["unit"], r["job"], n++, x, y);
    }
    for (auto& u : c.units) {
        const bool camps = u.home;               // at peace now; of the others only the houses of the file stand
        if (u.cell < 0 || (!camps && !had.count(u.id))) continue;
        const auto& t = c.types[size_t(u.type)];
        const int at = camps && u.camp >= 0 ? u.camp : u.cell;
        double x = c.ground->mapX(at), y = c.ground->mapY(at), least = 1e18;
        const double cx = x, cy = y;
        for (auto& q : out.quarters[u.id]) if (const double d = std::hypot(q.x - cx, q.y - cy); d < least) least = d, x = q.x, y = q.y;
        auto& mine = had[u.id];
        for (auto [job, n] : needs(t))
            if (!mine.count(job) && (camps || std::string(job) != "line")) for (int k = 0; k < n; ++k) lodge(u.id, job, k, x, y);
    }
    // ---- Lines of concrete (data/map/forts.tsv), each half kilometre to the garrison nearest to it.
    struct Garrison { const campaign::Unit* u; double x, y; };
    std::vector<Garrison> all;
    for (auto& u : c.units) if (u.cell >= 0 && (c.types[size_t(u.type)].kind == campaign::Type::Fortress || u.name.rfind("Frontier Guard", 0) == 0) && u.id.rfind("garrison:", 0) != 0) all.push_back({&u, c.ground->mapX(u.cell), c.ground->mapY(u.cell)});
    // Who held which piece, as far as it is known (sectors_1939-09.tsv: straight from one end to the other, not the trace of the works); else who is nearest.
    struct Piece { const Garrison* g; double ax, ay, bx, by; };
    std::vector<Piece> pieces;
    if (std::ifstream f(oob + "/sectors_1939-09.tsv"); f) for (std::string l; std::getline(f, l);) {
        const auto v = cut(l);
        if (l.empty() || l[0] == '#' || v.size() < 10) continue;
        for (auto& g : all) if (g.u->id == v[0]) {
            Piece p{&g, 0, 0, 0, 0};
            map::project(std::atof(v[6].c_str()), std::atof(v[5].c_str()), p.ax, p.ay), map::project(std::atof(v[9].c_str()), std::atof(v[8].c_str()), p.bx, p.by);
            pieces.push_back(p);
        }
    }
    auto nearest = [&](uint8_t who, double x, double y) {
        const Garrison* best = nullptr;
        double far = 15e3;
        for (auto& p : pieces) if (p.g->u->nation == who) {
            const double dx = p.bx - p.ax, dy = p.by - p.ay, t = std::clamp(((x - p.ax) * dx + (y - p.ay) * dy) / std::max(1.0, dx * dx + dy * dy), 0.0, 1.0);
            if (const double q = std::hypot(p.ax + dx * t - x, p.ay + dy * t - y); q < far) far = q, best = p.g;
        }
        if (best) return best;
        far = 45e3;
        for (auto& g : all) if (const double q = std::hypot(g.x - x, g.y - y); g.u->nation == who && q < far) far = q, best = &g;
        return best;
    };
    // Towards the neighbour: whichever side of the line has another country within 25 km; else away from who holds it.
    auto face = [&](Works::At& a, double nx, double ny, const Garrison& g) {
        int side = 0;
        for (int k = 1; k <= 5 && !side; ++k) for (const int s : {1, -1}) if (const int q = c.ground->cellAt(a.x + nx * s * k * 5000, a.y + ny * s * k * 5000); !side && q >= 0 && c.ground->home[size_t(q)] && c.ground->home[size_t(q)] != g.u->nation) side = s;
        if (!side) side = (a.x - g.x) * nx + (a.y - g.y) * ny >= 0 ? 1 : -1;
        a.faceX = nx * side, a.faceY = ny * side;
    };
    if (std::ifstream f(oob + "/../map/forts.tsv"); f) for (std::string l; std::getline(f, l);) {
        const auto v = cut(l);
        if (l.empty() || l[0] == '#' || v.size() < 8 || v[5] == "disarmed") continue;
        const uint8_t who = nation(v[1]);
        const int stands = v.size() > 9 ? std::atoi(v[9].c_str()) : 0;
        const std::string when = v.size() > 10 ? v[10] : "";
        if (v[2] != "line") {                                   // works round a point look away from it; of old forts only the casemates count
            double lon, lat;
            map::Fort fort;
            fort.kind = map::Fort::Area, fort.width = float(std::atof(v[3].c_str())), fort.strength = float(std::atof(v[4].c_str())), fort.xy = {0, 0};
            if (!stands || std::sscanf(v[7].c_str(), "%lf %lf", &lon, &lat) != 2) continue;
            map::project(lon, lat, fort.xy[0], fort.xy[1]);
            auto& r = out.rings[who];
            if (!r) r = std::make_shared<std::vector<Layout::Ring>>();
            r->push_back({fort.xy[0], fort.xy[1], fort.width * 1000.0, stands, v[5] == "old" ? 4 : 1, builtFrom(when, fort.xy[0], fort.xy[1])});
            for (auto& q : map::pillboxes(fort)) {
                const double dx = q.x - fort.xy[0], dy = q.y - fort.xy[1], far = std::max(1.0, std::hypot(dx, dy));
                r->back().all.push_back({q.x, q.y, dx / far, dy / far, stands, builtFrom(when, q.x, q.y)});
            }
            if (v[5] == "old") continue;                        // the map does not show their casemates
            auto& each = out.concrete[who];
            if (!each) each = std::make_shared<std::vector<Works::At>>();
            each->insert(each->end(), r->back().all.begin(), r->back().all.end());
            continue;
        }
        if (v[5] == "old") continue;
        std::vector<std::pair<double, double>> p;
        for (const char* s = v[7].c_str(); s && *s; s = std::strchr(s, ';') ? std::strchr(s, ';') + 1 : nullptr) if (double lon, lat, x, y; std::sscanf(s, "%lf %lf", &lon, &lat) == 2) map::project(lon, lat, x, y), p.push_back({x, y});
        for (size_t i = 0; i + 1 < p.size(); ++i) {
            const double dx = p[i + 1].first - p[i].first, dy = p[i + 1].second - p[i].second, len = std::max(1.0, std::hypot(dx, dy));
            for (double s = 0; s < len; s += 500) {
                Works::At a{p[i].first + dx * s / len, p[i].second + dy * s / len, 1, 0};
                if (const Garrison* g = nearest(who, a.x, a.y)) face(a, -dy / len, dx / len, *g), out.works[g->u->id].line.push_back(a);
            }
        }
        map::Fort fort;
        fort.width = float(std::atof(v[3].c_str())), fort.strength = float(std::atof(v[4].c_str()));
        for (auto& q : p) fort.xy.push_back(q.first), fort.xy.push_back(q.second);
        if (fort.strength <= 0 || p.size() < 2) continue;
        auto& each = out.concrete[who];
        if (!each) each = std::make_shared<std::vector<Works::At>>();
        for (auto& q : map::pillboxes(fort)) {
            Works::At a{q.x, q.y, 1, 0, stands, builtFrom(when, q.x, q.y)};
            size_t k = 0;                                       // it faces as the piece of line it belongs to
            double far = 1e18;
            for (size_t i = 0; i + 1 < p.size(); ++i) for (double t = 0; t <= 1; t += 0.05) if (const double e = std::hypot(p[i].first + (p[i + 1].first - p[i].first) * t - q.x, p[i].second + (p[i + 1].second - p[i].second) * t - q.y); e < far) far = e, k = i;
            const double dx = p[k + 1].first - p[k].first, dy = p[k + 1].second - p[k].second, len = std::max(1.0, std::hypot(dx, dy));
            campaign::Unit none;
            none.nation = who;
            const Garrison* g = nearest(who, a.x, a.y);
            face(a, -dy / len, dx / len, g ? *g : Garrison{&none, a.x, a.y}), each->push_back(a);
        }
    }
    // The French works by name; those of the Alps are all the line there is.
    if (std::ifstream f(oob + "/positions_forts_1940-05-10.tsv"); f) for (std::string l; std::getline(f, l);) {
        const auto v = cut(l);
        if (l.empty() || l[0] == '#' || v.size() < 11 || (v[5] != "great" && v[5] != "small")) continue;
        for (auto& g : all) if (g.u->id == v[1]) {
            Works::At a{0, 0, 1, 0, v[5] == "great" ? 420 : 240};      // French: ours, see forts.tsv
            map::project(std::atof(v[3].c_str()), std::atof(v[2].c_str()), a.x, a.y);
            Works& w = out.works[v[1]];
            const Works::At* by = nullptr;
            double far = 12e3;
            for (auto& q : w.line) if (const double e = std::hypot(q.x - a.x, q.y - a.y); e < far) far = e, by = &q;
            if (by) a.faceX = by->faceX, a.faceY = by->faceY;
            else face(a, 1, 0, g);
            if (v[5] == "great" && !v[10].empty()) w.great.push_back(a);
            if (!by) w.line.push_back(a);
        }
    }
    for (auto& g : all) if (auto it = out.works.find(g.u->id); it != out.works.end()) it->second.cell = g.u->cell;
    return true;
}

bool ground(map::World& world, const std::string& scene, sim::Battle& b, scenario::Scene& at, int day, deploy::Chart* chart) {
    if (scene == "mokra") return scenario::mokra(world, b, at, {});       // a war saved during its first battle
    double lat, lon;
    int tiles, tx, ty, wide, high;
    scenario::Field f(world, b, at);
    if (std::sscanf(scene.c_str(), "tiles:%d:%d:%d:%d", &tx, &ty, &wide, &high) == 4) {       // so many whole tiles of the map: Fights
        if (wide < 1 || high < 1 || wide > 16 || high > 16 || tx < 0 || ty < 0) return false;
        const double tile = map::tileSize(10);
        if (chart) chart->cut(tx, ty, wide, high, b.ground, at);
        else map::unproject(map::kX0 + (tx + wide / 2.0) * tile, map::kY0 + (ty + high / 2.0) * tile, lon, lat), f.cut(lat, lon, wide, high);
        if (std::abs(at.x - (map::kX0 + tx * tile)) > 1 || std::abs(at.y - (map::kY0 + ty * tile)) > 1) return false;
    } else if (std::sscanf(scene.c_str(), "sector:%lf:%lf:%d", &lat, &lon, &tiles) == 3 && tiles >= 1 && tiles <= 8) f.cut(lat, lon, tiles, tiles);
    else return false;
    // Railways and roads cross water on bridges. The map does not say which bridges stood, so every railway crossing has one, and
    // where there is none for 5 km one is put in at the narrowest place: engineers had the time.
    auto& g = b.ground;
    auto wet = [&](int x, int y) { return g.inside(x, y) && g.cover[g.at(x, y)] == sim::Water; };
    auto bridge = [&](int x, int y) { for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) if (wet(x + i, y + j)) g.edge[g.at(x + i, y + j)] = sim::Crossing; };
    auto rail = world.rail(at.x, at.y, at.x + g.w * g.cell, at.y + g.h * g.cell);
    std::vector<std::pair<int, int>> made;
    for (size_t k = 0; k + 3 < rail.size(); k += 4) {
        int n = int(std::hypot(rail[k + 2] - rail[k], rail[k + 3] - rail[k + 1]) / 16) + 1;
        for (int q = 0; q <= n; ++q) {
            int x = int((rail[k] + (rail[k + 2] - rail[k]) * q / n - at.x) / g.cell), y = int((rail[k + 1] + (rail[k + 3] - rail[k + 1]) * q / n - at.y) / g.cell);
            if (wet(x, y)) bridge(x, y), made.push_back({x, y});
        }
    }
    const int reach = 5000 / g.cell;
    for (int y = reach / 2; y < g.h; y += reach) for (int x = reach / 2; x < g.w; x += reach) {
        int best = 1 << 20, bx = -1, by = -1, dx = 0, dy = 0;
        for (int j = y - reach / 2; j < y + reach / 2; j += 3) for (int i = x - reach / 2; i < x + reach / 2; i += 3) {
            if (!wet(i, j)) continue;
            for (auto [ux, uy] : {std::pair{1, 0}, {0, 1}, {1, 1}, {1, -1}}) {
                int a = 0, z = 0;
                while (a < 40 && wet(i - ux * (a + 1), j - uy * (a + 1))) ++a;
                while (z < 40 && wet(i + ux * (z + 1), j + uy * (z + 1))) ++z;
                if (a + z + 1 < best && a < 40 && z < 40) best = a + z + 1, bx = i - ux * a, by = j - uy * a, dx = ux, dy = uy;
            }
        }
        if (bx < 0 || best > 30) continue;                      // no river here, or a lake
        bool near = false;
        for (auto& m : made) near |= std::abs(m.first - bx) < reach / 2 && std::abs(m.second - by) < reach / 2;
        if (near) continue;
        for (int q = 0; q < best; ++q) bridge(bx + dx * q, by + dy * q);
        made.push_back({bx, by});
    }
    g.prepare();
    // Whole, all of them: who has the war at hand knows better, Campaign::lend().
    std::vector<sim::Bridge> all;
    for (const map::Bridge& q : world.bridges(at.x, at.y, at.x + g.w * g.cell, at.y + g.h * g.cell, 6, day)) if (q.kind == map::CrossingKind::RoadBridge || q.kind == map::CrossingKind::RailBridge)
        all.push_back({.id = q.id, .x = int32_t(q.x - at.x), .y = int32_t(q.y - at.y), .length = int32_t(q.length), .rail = q.kind == map::CrossingKind::RailBridge});
    b.add(all);
    return true;
}

sim::Bunker bunker(const Works::At& a, const Campaign& c, double x, double y, sim::Side side) {
    sim::Bunker b;
    b.id = sim::placeId(a.x, a.y), b.x = int32_t(std::lround(a.x - x)), b.y = int32_t(std::lround(a.y - y));
    b.faceX = int16_t(std::lround(a.faceX * 1000)), b.faceY = int16_t(std::lround(a.faceY * 1000));
    b.stands = b.built = int16_t(a.stands), b.wire = 1000, b.side = side;      // laid in peace
    if (const auto* w = c.wornAt(b.id)) {
        b.stands = w->stands, b.wire = w->wire, b.mines = w->mines, b.since = w->since;
        if (w->gone()) b.state = w->state == Campaign::Worn::Blown ? sim::Bunker::Blown : sim::Bunker::Broken, b.known = 3;
    }
    return b;
}
std::vector<sim::Bunker> works(const Layout& l, const Campaign& c, double x, double y, double wide, double high) {
    std::vector<sim::Bunker> out;
    const auto camp = camps(c);
    auto take = [&](uint8_t who, const std::vector<Works::At>& all) {
        for (auto& a : all) if (a.stands > 0 && a.x > x && a.y > y && a.x < x + wide && a.y < y + high && a.when.by(c.hour / 24)) {
            const int cell = c.ground->cellAt(a.x, a.y);
            const uint8_t holds = cell >= 0 && c.owner[size_t(cell)] ? c.owner[size_t(cell)] : who;
            out.push_back(bunker(a, c, x, y, camp[holds] ? sim::Side::Poland : sim::Side::Germany));
        }
    };
    for (auto& [who, all] : l.concrete) take(who, *all);
    for (auto& [who, all] : l.rings) for (auto& r : *all) take(who, r.all);
    return out;
}

struct Spot { double x, y; };                                   // map metres
Field raise(map::World& world, deploy::Chart& chart, const Layout& layout, Campaign& c, const Clash& k, std::string& error, int minute) {
    Field f;
    const Ground& g = *c.ground;
    // A division may have gone into another battle since the clash was looked up: then there may be nobody left on one side.
    auto free = [&](const std::vector<int>& l) { return std::any_of(l.begin(), l.end(), [&](int i) { return c.units[size_t(i)].inField() && c.units[size_t(i)].state != State::Away; }); };
    if (!free(k.attackers) || !free(k.defenders)) return error = "nobody to fight", std::move(f);
    // The ground: around the line between them, with a square of depth on each side.
    Spot from{0, 0}, to{g.mapX(k.cell), g.mapY(k.cell)};
    for (int i : k.attackers) from.x += g.mapX(c.units[size_t(i)].cell) / double(k.attackers.size()), from.y += g.mapY(c.units[size_t(i)].cell) / double(k.attackers.size());
    const Spot mid{(from.x + to.x) / 2, (from.y + to.y) / 2};
    double lon, lat;
    map::unproject(mid.x, mid.y, lon, lat);
    char scene[64];
    std::snprintf(scene, sizeof scene, "sector:%.4f:%.4f:4", lat, lon);
    auto b = std::make_unique<sim::Battle>();
    if (!ground(world, scene, *b, f.scene, c.hour / 24)) return error = "no ground for " + std::string(scene), std::move(f);
    c.lend(b->bridges, camps(c)), b->span();
    b->add(works(layout, c, f.scene.x, f.scene.y, b->ground.w * b->ground.cell, b->ground.h * b->ground.cell));
    b->tick = minute >= 0 ? minute : c.hour * 60, b->begins = c.midnight() * 60, b->seed = c.seed ^ uint64_t(c.since()) * 1000003u ^ uint64_t(k.cell);

    // The light and the sky of that day and place: sky.cpp. Its light begins some twenty minutes before the sun is up, as people aim by it.
    if (c.season) {
        const int noon = int(std::lround((13 - lon / 15) * 60)), half = std::clamp(c.lit(k.cell) * 15 / 2 - 20, 30, 660);
        b->weather.dawn = std::max(1, noon - half), b->weather.dusk = std::min(1438, noon + half), b->weather.flying = c.fair(k.cell, false) > 0;
    }

    // Germany and its friends are the battle's first side, whoever attacks; in a war without them whoever camps() names first.
    const uint8_t a0 = c.units[size_t(k.attackers[0])].nation, d0 = c.units[size_t(k.defenders[0])].nation;
    const auto camp = camps(c);
    const uint8_t first = camp[a0] && !camp[d0] ? d0 : a0;
    std::vector<int> who = k.attackers;
    who.insert(who.end(), k.defenders.begin(), k.defenders.end());
    const Sector s = c.open(who);
    f.tie.sector = s.id, f.tie.hour = c.hour, f.tie.start = b->tick, f.tie.scene = scene, f.tie.x = f.scene.x, f.tie.y = f.scene.y, f.tie.forces = s.forces;

    for (auto& q : s.forces) {                                  // everybody from where he is now
        const Unit& u = c.units[size_t(q.unit)];
        const bool attacks = std::find(k.attackers.begin(), k.attackers.end(), q.unit) != k.attackers.end();
        const Spot& foe = attacks ? to : from;
        const deploy::Aim aim{attacks, foe.x, foe.y, u.nation == first || c.friends(u.nation, first) ? sim::Side::Germany : sim::Side::Poland};
        for (auto& sh : deploy::put(chart, *b, f.scene, c, layout, q.unit, aim, f.notes)) f.tie.shares.push_back(std::move(sh));
    }
    for (auto& s : f.tie.shares) for (int i : s.companies) s.shells += b->companies[size_t(i)].reserve;
    b->changed();
    f.battle = std::move(b);
    return f;
}

Tie joinMokra(Campaign& c, const sim::Battle& b, const scenario::Scene& scene) {
    Tie t;
    t.hour = c.hour, t.start = b.tick, t.scene = "mokra", t.x = scene.x, t.y = scene.y;
    std::vector<int> who;
    for (auto* name : {"4th Panzer Division", "Volhynian Cavalry Brigade"}) for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].name == name && c.units[i].inField()) who.push_back(int(i));
    if (who.size() != 2) return t;
    const Sector s = c.open(who);
    t.sector = s.id, t.forces = s.forces;
    for (int side = 0; side < 2; ++side) {
        Share h;
        h.unit = who[size_t(side)];
        for (size_t i = 0; i < b.companies.size(); ++i) {
            const auto& m = b.companies[i];
            if (int(m.side) != side) continue;
            const auto br = sim::types[m.type].branch;
            h.companies.push_back(int(i)), h.men += m.men, h.shells += m.reserve;
            if (br == sim::Branch::Tank || br == sim::Branch::Tankette) h.tanks += m.vehiclesRunning();
            if (br == sim::Branch::Artillery) h.guns += m.arms[0];
        }
        for (size_t i = 0; i < b.headquarters.size(); ++i) if (int(b.headquarters[i].side) == side) h.hq = int(i);
        t.shares.push_back(h);
    }
    return t;
}

Outcome settle(const Campaign& c, const Tie& t, const sim::Battle& b) {
    Outcome o;
    o.sector = t.sector, o.hours = std::max(0, b.tick - t.start) / 60;
    for (auto& s : t.shares) {
        const Force* q = nullptr;
        for (auto& f : t.forces) if (f.unit == s.unit) q = &f;
        if (!q) continue;
        int men = 0, taken = 0, broken = 0, wrecked = 0, guns = 0;
        double cohesion = 0, fatigue = 0, weight = 0, x = 0, y = 0, on = 0, shells = 0, full = 0;
        for (int i : s.companies) {
            if (i < 0 || size_t(i) >= b.companies.size()) continue;
            const auto& m = b.companies[size_t(i)];
            const auto& ct = sim::types[m.type];
            const bool armour = ct.branch == sim::Branch::Tank || ct.branch == sim::Branch::Tankette;
            men += m.men, taken += m.captured;
            if (armour) for (int k = 0; k < sim::kKinds; ++k) broken += m.broken[k], wrecked += m.wrecked[k];
            if (ct.branch == sim::Branch::Artillery) guns += m.gone() ? 0 : m.arms[0];
            // A division's spirit is that of its companies by their size at the start; those that ran or are gone weigh as broken.
            const double w = std::max<int>(1, m.start);
            cohesion += w * (m.gone() ? 0 : m.state == sim::State::Routed ? std::min<int>(150, m.cohesion) : m.cohesion), fatigue += w * m.fatigue, weight += w;
            shells += m.reserve, full += ct.branch == sim::Branch::Artillery ? 1000 : 2000;
            if (!m.gone() && m.state != sim::State::Routed) x += w * m.x / 10.0, y += w * m.y / 10.0, on += w;
        }
        const int lost = std::max(0, s.men - men);
        if (s.troop >= 0) {                                     // lent troops: their own account, in the measure of what was on the field
            if (size_t(s.troop) >= c.troops.size()) continue;
            const Troop& w = c.troops[size_t(s.troop)];
            o.troops.push_back({s.troop, std::max(0, w.men - lost), s.guns > 0 ? w.guns * guns / s.guns : w.guns, std::max(0, w.tanks - (s.tanks > 0 ? w.tanks * std::min(s.tanks, wrecked + broken / 2) / s.tanks : 0)), std::min(taken, lost)});
            continue;
        }
        Outcome::Line l;
        l.unit = s.unit, l.men = std::max(0, q->men - lost), l.prisoners = std::min(taken, lost);
        const Unit& u = c.units[size_t(s.unit)];                // away, so nothing but this has touched it
        l.broken = u.broken + std::min(broken, q->tanks), l.tanks = std::max(0, q->tanks - broken - wrecked);
        l.guns = std::max(0, q->guns - std::max(0, s.guns - guns));
        // Men behind the line steady the rest a little: a tenth of the way back to what it was.
        l.cohesion = weight > 0 ? int(cohesion / weight * 0.9 + q->cohesion * 0.1) : q->cohesion, l.fatigue = weight > 0 ? int(fatigue / weight) : q->fatigue;
        l.ammo = std::clamp(q->ammo - (full > 0 ? int((s.shells - shells) * 1000 / full) : 0), 0, 1000), l.supply = std::max(0, q->supply - o.hours * 6), l.fuel = std::max(0, q->fuel - o.hours * 10);
        l.cell = on > 0 ? c.ground->cellAt(t.x + x / on, t.y + y / on) : q->cell;
        o.lines.push_back(l);
    }
    // Two enemies cannot stand on one square: who has more spirit left keeps it, the other falls back to where it came from or beyond.
    for (auto& a : o.lines) for (auto& d : o.lines) if (&a != &d && a.cell == d.cell && c.enemies(c.units[size_t(a.unit)].nation, c.units[size_t(d.unit)].nation)) {
        Outcome::Line& weak = a.cohesion * a.men < d.cohesion * d.men ? a : d;
        const Outcome::Line& strong = &weak == &a ? d : a;
        const Force *w = nullptr, *s = nullptr;
        for (auto& f : t.forces) { if (f.unit == weak.unit) w = &f; if (f.unit == strong.unit) s = &f; }
        if (w->cell != strong.cell) { weak.cell = w->cell; continue; }
        const Ground& g = *c.ground;                            // it stood there: one square away from where the other came
        int best = weak.cell;
        double far = -1;
        for (int k = 0; k < 8; ++k) if (int n = g.step(strong.cell, k); n >= 0 && g.land[size_t(n)] && c.friends(c.units[size_t(weak.unit)].nation, c.owner[size_t(n)]) && !c.hostileNear(n, c.units[size_t(weak.unit)].nation)) if (double m = g.metres(n, s->cell); m > far) far = m, best = n;
        if (best == weak.cell) for (int k = 0; k < 8; ++k) if (int n = g.step(strong.cell, k); n >= 0 && g.land[size_t(n)] && c.friends(c.units[size_t(weak.unit)].nation, c.owner[size_t(n)])) if (double m = g.metres(n, s->cell); m > far) far = m, best = n;
        weak.cell = best;
    }
    return o;
}

// ---- Beside the battle in the file ---------------------------------------------------------------------------
std::vector<uint8_t> Tie::save() const {
    std::ostringstream o;
    o.precision(17);
    o << "tie5 " << sector << ' ' << hour << ' ' << start << ' ' << scene << ' ' << x << ' ' << y << ' ' << shares.size() << ' ' << forces.size() << '\n';
    for (auto& s : shares) { o << s.unit << ' ' << s.troop << ' ' << s.hq << ' ' << s.men << ' ' << s.tanks << ' ' << s.guns << ' ' << s.shells << ' ' << s.companies.size(); for (int i : s.companies) o << ' ' << i; o << ' ' << s.numbers.size(); for (int i : s.numbers) o << ' ' << i; o << '\n'; }
    for (auto& f : forces) o << f.unit << ' ' << f.men << ' ' << f.tanks << ' ' << f.guns << ' ' << f.cohesion << ' ' << f.supply << ' ' << f.fatigue << ' ' << f.dug << ' ' << f.experience << ' ' << f.facing << ' ' << int(f.mission) << ' ' << f.cell << ' ' << f.assault << ' ' << f.target << ' ' << f.ammo << ' ' << f.fuel << '\n';
    std::string s = o.str();
    return {s.begin(), s.end()};
}
bool Tie::load(const std::vector<uint8_t>& b) {
    std::istringstream i(std::string(b.begin(), b.end()));
    Tie t;
    std::string magic;
    size_t n = 0, m = 0;
    if (!(i >> magic >> t.sector >> t.hour >> t.start >> t.scene >> t.x >> t.y >> n >> m) || magic != "tie5" || n > 1000 || m > 1000) return false;
    for (size_t k = 0; k < n; ++k) {
        Share s;
        size_t c = 0;
        if (!(i >> s.unit >> s.troop >> s.hq >> s.men >> s.tanks >> s.guns >> s.shells >> c) || c > 100000) return false;
        for (int v; c && i >> v; --c) s.companies.push_back(v);
        if (!(i >> c) || c > 100000) return false;
        for (int v; c && i >> v; --c) s.numbers.push_back(int16_t(v));
        t.shares.push_back(s);
    }
    for (size_t k = 0; k < m; ++k) {
        Force f{};
        int mission = 0;
        if (!(i >> f.unit >> f.men >> f.tanks >> f.guns >> f.cohesion >> f.supply >> f.fatigue >> f.dug >> f.experience >> f.facing >> mission >> f.cell >> f.assault >> f.target >> f.ammo >> f.fuel)) return false;
        f.mission = Mission(mission), t.forces.push_back(f);
    }
    *this = std::move(t);
    return true;
}
}  // namespace battlefield
