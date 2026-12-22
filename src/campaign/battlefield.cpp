#include "battlefield.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

namespace battlefield {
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
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
int number(const std::string& weapons, const char* what) {       // "rifles:120,81 mm mortars:6"
    size_t p = weapons.find(what);
    if (p == std::string::npos || (p = weapons.find(':', p)) == std::string::npos) return 0;
    return std::atoi(weapons.c_str() + p + 1);
}
sim::Branch branch(const std::string& b) {
    using sim::Branch;
    static const std::map<std::string, Branch> m = {{"Rifle", Branch::Rifle}, {"Cavalry", Branch::Cavalry}, {"MotorRifle", Branch::MotorRifle}, {"MachineGun", Branch::MachineGun}, {"AntiTank", Branch::AntiTank}, {"AntiAir", Branch::AntiTank},
        {"Artillery", Branch::Artillery}, {"Tank", Branch::Tank}, {"ArmouredCar", Branch::ArmouredCar}, {"Tankette", Branch::Tankette}, {"Engineer", Branch::Engineer}, {"Train", Branch::Train}};
    auto it = m.find(b);
    return it == m.end() ? Branch::Rifle : it->second;
}
}  // namespace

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
            else out.kinds.push_back({at("company_type"), at("branch"), at("weapons"), std::atoi(at("men").c_str()), nation(at("nation")), at("status") == "in game"});
        }
    }
    return true;
}

namespace {
struct Order { std::string name, type; float scale = 1; };                      // a company to be put on the ground
struct Group { std::string name; std::vector<Order> companies; enum Job : uint8_t { Line, Guns, AntiTank, Scouts, Engineers, Tanks } job = Line; };

// The company type of the battle that comes nearest to one of data/oob: itself when it exists, else the same branch, of the
// same nation if there is one, with as many weapons as it should have.
std::string nearest(const Layout& l, const Campaign& c, const std::string& name, uint8_t nation, float& scale) {
    scale = 1;
    if (sim::typeByName(name.c_str()) >= 0) return name;
    const Kind* k = nullptr;
    for (auto& q : l.kinds) if (q.name == name) k = &q;
    if (!k) return "";
    if (k->branch == "AntiAir") return "";                       // the battle has no aircraft guns yet
    const sim::Branch b = branch(k->branch);
    std::string best;
    int score = -1;
    for (auto& q : l.kinds) {
        int t = sim::typeByName(q.name.c_str());
        if (t < 0 || sim::types[t].branch != b) continue;
        int s = (q.nation == nation ? 4 : c.friends(q.nation, nation) ? 2 : 0) + (std::abs(q.men - k->men) < 40 ? 1 : 0);
        // German riflemen on foot are nearest to the Polish company in the battle's list, not to the motorised one: they march.
        if (s > score) score = s, best = q.name;
    }
    if (b == sim::Branch::Artillery && !best.empty()) {
        int guns = 0;
        for (const char* w : {"guns", "howitzers"}) guns = std::max(guns, number(k->weapons, w));
        scale = guns ? std::clamp(float(guns) / 4, 0.5f, 1.5f) : 1;
        if (has(k->weapons, "150 mm") || has(k->weapons, "152 mm") || has(k->weapons, "155 mm")) best = sim::typeByName("105 mm battery") >= 0 ? "105 mm battery" : best, scale *= 1.3f;
        if (has(k->weapons, "infantry guns") || has(k->weapons, "regimental")) best = "horse artillery battery", scale = std::min(scale, 1.0f);
    }
    return best;
}

// Puts a division's companies together into battalions, by the role column.
std::vector<Group> battalions(const Layout& l, const Campaign& c, const Unit& u, std::vector<std::string>& notes) {
    const Type& t = c.types[size_t(u.type)];
    std::map<std::string, std::vector<const Row*>> roles;
    std::vector<std::string> order;
    std::string id = t.id;
    for (auto& r : l.rows) if (r.type == id) { if (!roles.count(r.role)) order.push_back(r.role); roles[r.role].push_back(&r); }
    std::vector<Row> made;
    if (roles.empty()) {                                        // France, Britain, the neutrals: infantry by the number of battalions
        notes.push_back("no company layout for " + t.name + ": battalions of three rifle and one machine-gun company");
        const int n = std::max(1, t.battalions);
        made = {{id, "Polish rifle company", "rifle battalions", 3 * n}, {id, "Polish machine-gun company", "rifle battalions", n}, {id, "horse artillery battery", "artillery", std::max(1, t.guns / 4)}, {id, "cavalry anti-tank platoon", "anti-tank battalion", t.antiTank / 4}};
        if (t.tanks > 20) made.push_back({id, "light tank company", "tank battalions", t.tanks / 21});
        for (auto& r : made) if (r.count > 0) { if (!roles.count(r.role)) order.push_back(r.role); roles[r.role].push_back(&r); }
    }
    std::vector<Group> out;
    size_t line = 0;                                            // where the fighting battalions begin and end
    std::vector<std::pair<std::string, int>> loose;             // companies regiments keep for themselves: shared out afterwards
    for (auto& role : order) {
        auto& rows = roles[role];
        if (has(role, "replacement")) continue;                 // stays behind
        int total = 0, least = 1 << 20;
        for (auto* r : rows) total += r->count, least = std::min(least, r->count);
        if (role == "regiments" || role == "brigade" || role == "division") { for (auto* r : rows) loose.push_back({r->company, r->count}); continue; }
        const bool guns = has(role, "artillery"), many = has(role, "battalions") || has(role, "regiment") || has(role, "brigade");
        int n = guns ? (total + 2) / 3 : many ? least >= 2 ? least : std::max(1, total / 4) : 1;
        const size_t first = out.size();
        for (int i = 0; i < n; ++i) {
            Group g;
            g.job = guns ? Group::Guns : has(role, "anti-tank") ? Group::AntiTank : has(role, "reconn") ? Group::Scouts : has(role, "engineer") ? Group::Engineers : has(role, "panzer") || has(role, "tank") || has(role, "armoured") ? Group::Tanks : Group::Line;
            g.name = (n > 1 ? std::to_string(i + 1) + ". " : "") + (guns ? "Artillery" : g.job == Group::AntiTank ? "Anti-tank" : g.job == Group::Scouts ? "Reconnaissance" : g.job == Group::Engineers ? "Engineers" : g.job == Group::Tanks ? "Tanks" : has(role, "cavalry") ? "Cavalry" : has(role, "horse") ? "Artillery" : "Infantry");
            out.push_back(g);
        }
        int at_ = 0;
        for (auto* r : rows) for (int k = 0; k < r->count; ++k) out[first + size_t(guns ? std::min(n - 1, at_++ / 3) : k * n / r->count)].companies.push_back({"", r->company, 1});
        if (out[first].job == Group::Line) line = std::max(line, out.size());
    }
    std::vector<size_t> fighting;
    for (size_t i = 0; i < out.size(); ++i) if (out[i].job == Group::Line) fighting.push_back(i);
    if (fighting.empty()) for (size_t i = 0; i < out.size(); ++i) fighting.push_back(i);
    if (fighting.empty()) return out;
    for (auto& [type, n] : loose) for (int k = 0; k < n; ++k) out[fighting[size_t(k) * fighting.size() / size_t(std::max(1, n))]].companies.push_back({"", type, 1});
    for (auto& g : out) {
        std::vector<Order> kept;
        for (auto& o : g.companies) {
            float scale;
            std::string type = nearest(l, c, o.type, u.nation, scale);
            if (type.empty()) continue;
            o.name = std::to_string(kept.size() + 1) + "./" + g.name, o.type = type, o.scale = scale, kept.push_back(o);
        }
        g.companies = std::move(kept);
    }
    std::erase_if(out, [](const Group& g) { return g.companies.empty(); });
    return out;
}

struct Spot { double x, y; };                                   // map metres
}  // namespace

// The companies of a battalion that a corps has lent.
std::vector<Order> lent(const Campaign& c, const Troop& t) {
    const TroopType& y = c.troopTypes[size_t(t.type)];
    const bool german = c.nations[t.nation].name == "Germany";
    std::vector<Order> out;
    auto add = [&](const char* type, int n, float scale) { for (int i = 0; i < n; ++i) out.push_back({std::to_string(i + 1) + "./" + t.name, type, scale}); };
    switch (y.arm) {
        case TroopType::Artillery: case TroopType::Train: if (t.guns > 0) add(y.calibre >= 100 ? "105 mm battery" : "horse artillery battery", std::max(1, (t.guns + 2) / 4), (y.calibre >= 200 ? 1.8f : y.calibre >= 140 ? 1.3f : 1.0f) * float(t.guns) / float(4 * std::max(1, (t.guns + 2) / 4))); break;
        case TroopType::AntiTank: add(german ? "German anti-tank company" : "cavalry anti-tank platoon", std::max(1, t.guns / (german ? 12 : 4)), 1); break;
        case TroopType::Infantry: add(german ? "German machine-gun company" : "Polish machine-gun company", 3, 1); break;
        case TroopType::Engineer: add("German engineer company", 3, 1); break;
        case TroopType::Scouts: add("armoured car company", 1, 1); break;
        case TroopType::Tank: add(t.tanks <= 13 * 2 && !german ? "tankette squadron" : "light tank company", std::max(1, (t.tanks + 10) / (t.tanks <= 26 && !german ? 13 : 21)), 1); break;
    }
    return out;
}

// A line an armoured train can use: the battle knows only lines that run north and south. The longest one through the ground, or nothing.
std::vector<int32_t> trainLine(map::World& world, const sim::Battle& b, const scenario::Scene& at) {
    const double w = b.ground.w * b.ground.cell, h = b.ground.h * b.ground.cell;
    auto seg = world.rail(at.x, at.y, at.x + w, at.y + h);
    const int step = 200, rows = int(h) / step;
    std::vector<std::vector<int32_t>> cross(size_t(rows) + 1);  // where lines cut each row
    for (size_t k = 0; k + 3 < seg.size(); k += 4) {
        double x0 = seg[k] - at.x, y0 = seg[k + 1] - at.y, x1 = seg[k + 2] - at.x, y1 = seg[k + 3] - at.y;
        if (y0 > y1) std::swap(x0, x1), std::swap(y0, y1);
        for (int r = std::max(0, int(std::ceil(y0 / step))); r <= rows && r * step <= y1; ++r) if (y1 > y0) if (double x = x0 + (x1 - x0) * (r * step - y0) / (y1 - y0); x >= 0 && x <= w) cross[size_t(r)].push_back(int32_t(x));
    }
    std::vector<int32_t> best;
    for (int r = 0; r <= rows; ++r) for (int32_t x : cross[size_t(r)]) {
        std::vector<int32_t> line{x, r * step};
        int32_t at_ = x;
        for (int q = r + 1; q <= rows; ++q) {
            int32_t next = -1;
            for (int32_t o : cross[size_t(q)]) if (std::abs(o - at_) < 500 && (next < 0 || std::abs(o - at_) < std::abs(next - at_))) next = o;
            if (next < 0) break;
            line.push_back(next), line.push_back(q * step), at_ = next;
        }
        if (line.size() > best.size()) best = std::move(line);
    }
    return best.size() >= 2 * 40 ? best : std::vector<int32_t>{};                       // eight kilometres at least
}

bool ground(map::World& world, const std::string& scene, sim::Battle& b, scenario::Scene& at) {
    if (scene == "mokra") return scenario::mokra(world, b, at, {});       // a war saved during its first battle
    double lat, lon;
    int tiles, tx, ty, wide, high;
    scenario::Field f(world, b, at);
    if (std::sscanf(scene.c_str(), "tiles:%d:%d:%d:%d", &tx, &ty, &wide, &high) == 4) {       // so many whole tiles of the map: Fights
        if (wide < 1 || high < 1 || wide > 16 || high > 16 || tx < 0 || ty < 0) return false;
        const double tile = map::tileSize(10);
        map::unproject(map::kX0 + (tx + wide / 2.0) * tile, map::kY0 + (ty + high / 2.0) * tile, lon, lat);
        f.cut(lat, lon, wide, high);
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
    return true;
}

Field raise(map::World& world, const Layout& layout, Campaign& c, const Clash& k, std::string& error) {
    Field f;
    const Ground& g = *c.ground;
    if (k.attackers.empty() || k.defenders.empty()) return error = "nobody to fight", std::move(f);
    // The ground: around the line between them, with a square of depth on each side.
    Spot from{0, 0}, to{g.mapX(k.cell), g.mapY(k.cell)};
    for (int i : k.attackers) from.x += g.mapX(c.units[size_t(i)].cell) / double(k.attackers.size()), from.y += g.mapY(c.units[size_t(i)].cell) / double(k.attackers.size());
    const Spot mid{(from.x + to.x) / 2, (from.y + to.y) / 2};
    double lon, lat;
    map::unproject(mid.x, mid.y, lon, lat);
    char scene[64];
    std::snprintf(scene, sizeof scene, "sector:%.4f:%.4f:4", lat, lon);
    auto b = std::make_unique<sim::Battle>();
    if (!ground(world, scene, *b, f.scene)) return error = "no ground for " + std::string(scene), std::move(f);
    b->tick = c.hour * 60, b->seed = c.seed ^ uint64_t(c.hour) * 1000003u ^ uint64_t(k.cell);

    // Germany and its friends are the battle's first side, whoever attacks.
    const uint8_t a0 = c.units[size_t(k.attackers[0])].nation, d0 = c.units[size_t(k.defenders[0])].nation;
    uint8_t first = a0;
    for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == "Germany") first = c.friends(uint8_t(i), d0) ? d0 : a0;
    std::vector<int> who = k.attackers;
    who.insert(who.end(), k.defenders.begin(), k.defenders.end());
    const Sector s = c.open(who);
    f.tie.sector = s.id, f.tie.hour = c.hour, f.tie.start = b->tick, f.tie.scene = scene, f.tie.x = f.scene.x, f.tie.y = f.scene.y, f.tie.forces = s.forces;

    const double w = b->ground.w * b->ground.cell, h = b->ground.h * b->ground.cell;
    auto put = [&](double x, double y, int32_t& ox, int32_t& oy) {                       // inside, on dry land near by
        ox = int32_t(std::clamp(x - f.scene.x, 200.0, w - 200)), oy = int32_t(std::clamp(y - f.scene.y, 200.0, h - 200));
        for (int r = 0; r < 40; ++r) for (int d = 0; d < 8; ++d) {
            int32_t x_ = ox + kDx[d] * r * 64, y_ = oy + kDy[d] * r * 64;
            if (x_ > 100 && y_ > 100 && x_ < w - 100 && y_ < h - 100 && b->ground.coverAt(x_, y_) != sim::Water) { ox = x_, oy = y_; return; }
        }
    };
    std::map<int, int> nth;                                     // divisions already placed on each square
    std::map<int, int> full;
    for (auto& q : s.forces) ++full[q.cell];
    for (auto& q : s.forces) {
        const Unit& u = c.units[size_t(q.unit)];
        const Type& t = c.types[size_t(u.type)];
        const bool attacks = std::find(k.attackers.begin(), k.attackers.end(), q.unit) != k.attackers.end();
        const sim::Side side = u.nation == first || c.friends(u.nation, first) ? sim::Side::Germany : sim::Side::Poland;
        // Across the way to the enemy: forward is a unit vector, right is to its right.
        const Spot own{g.mapX(q.cell), g.mapY(q.cell)}, foe = attacks ? to : from;
        double fx = foe.x - own.x, fy = foe.y - own.y, l = std::max(1.0, std::hypot(fx, fy));
        fx /= l, fy /= l;
        const double rx = fy, ry = -fx;
        // Two divisions of one side on a square share its width.
        const int share = full[q.cell], me = nth[q.cell]++;
        const double width = 8000.0 / share, shift = (me - (share - 1) / 2.0) * width;
        // The defender's foremost line lies 2.5 km before the middle of its square, the attacker comes up to 2 km from it.
        const double gap = std::min(l, 8000.0 * 1.42), front = attacks ? gap - 2500 - 2000 : 2500;
        Share sh;
        sh.unit = q.unit;
        std::vector<Group> groups = battalions(layout, c, u, f.notes);
        std::vector<size_t> fighting;
        for (size_t i = 0; i < groups.size(); ++i) if (groups[i].job == Group::Line || groups[i].job == Group::Tanks) fighting.push_back(i);
        const size_t ahead = std::max<size_t>(1, attacks ? (fighting.size() + 1) / 2 : (fighting.size() * 2 + 2) / 3);
        int paper = 0, tanks = 0;                               // men and tanks of the companies at full strength
        for (auto& o : groups) for (auto& e : o.companies) { const auto& ct = sim::types[sim::typeByName(e.type.c_str())]; paper += ct.men; for (auto& v : ct.vehicles) if (v.vehicle >= 0 && (ct.branch == sim::Branch::Tank || ct.branch == sim::Branch::Tankette)) tanks += v.count; }
        const float have = std::clamp(float(q.men) / float(std::max(1, t.men)), 0.1f, 1.0f), armour = tanks ? std::clamp(float(q.tanks) / float(tanks), 0.0f, 1.0f) : 0.0f;
        std::vector<int> mine;
        for (size_t i = 0; i < groups.size(); ++i) {
            const Group& o = groups[i];
            const size_t rank = size_t(std::find(fighting.begin(), fighting.end(), i) - fighting.begin());
            double along, across;                               // metres forward and to the right of the square's middle
            sim::Task task{b->tick, sim::Mission::Reserve, 0, 0, 0, 0, 1500, 0};
            if (rank < fighting.size()) {
                const bool lead = rank < ahead;
                const size_t row = lead ? ahead : fighting.size() - ahead, col = lead ? rank : rank - ahead;
                across = shift + (double(col) + 0.5 - double(row) / 2) * width * 0.92 / double(std::max<size_t>(1, row));
                along = lead ? front : front - (attacks ? 1800 : 2600);
                task.width = int(width * 0.92 / double(std::max<size_t>(1, lead ? row : 4)));
                task.mission = !attacks && lead ? sim::Mission::Hold : sim::Mission::Reserve;
            } else {
                const double back[] = {0, 3300, 700, -600, 2200, 0};
                along = front - back[o.job], across = shift + (double(i % 3) - 1) * width * 0.25;
                if (o.job == Group::Guns) task.mission = sim::Mission::Support, task.width = 1800;
                if (o.job == Group::AntiTank && !attacks) task.mission = sim::Mission::Hold, task.width = int(width * 0.7);
            }
            sim::Battalion n;
            n.name = o.name + " " + u.name, n.side = side, n.delay = 15, n.faceX = int32_t(fx * 1000), n.faceY = int32_t(fy * 1000);
            const double px = own.x + fx * along + rx * across, py = own.y + fy * along + ry * across;
            put(px, py, task.x, task.y), n.rallyX = task.x, n.rallyY = task.y, task.width = std::clamp(task.width, 600, 4000);
            n.plan = {task};
            const int bn = int(b->battalions.size());
            b->battalions.push_back(n), mine.push_back(bn);
            for (size_t j = 0; j < o.companies.size(); ++j) {
                const Order& e = o.companies[j];
                const double jx = (double(j) - double(o.companies.size() - 1) / 2) * std::min(450.0, double(task.width) / double(o.companies.size())), jy = j % 2 ? -300 : 0;
                int32_t x, y;
                put(px + rx * jx + fx * jy, py + ry * jx + fy * jy, x, y);
                const int id = b->add(e.type.c_str(), e.name + " " + u.name, bn, x, y, q.experience, task.mission == sim::Mission::Hold ? q.dug : q.dug / 3);
                if (id < 0) continue;
                sim::Company& m = b->companies[size_t(id)];
                const auto& ct = sim::types[m.type];
                m.men = m.start = int16_t(std::max(8.0f, float(m.men) * have));
                for (auto& w_ : m.arms) if (w_ > 0) w_ = int16_t(std::max(1L, std::lround(float(w_) * have * (ct.branch == sim::Branch::Artillery ? e.scale : 1.0f))));
                if (ct.branch == sim::Branch::Tank || ct.branch == sim::Branch::Tankette) for (auto& v : m.running) v = int16_t(std::lround(float(v) * armour));
                m.cohesion = int16_t(std::clamp(q.cohesion, 250, 1000)), m.fatigue = int16_t(q.fatigue), m.faceX = n.faceX, m.faceY = n.faceY;
                for (auto& a : m.ammo) a = int16_t(int(a) * std::clamp(q.ammo + 200, 200, 1000) / 1000);
                m.reserve = int16_t(int(m.reserve) * std::clamp(q.ammo, 0, 1000) / 1000);
                sh.companies.push_back(id), sh.men += m.men;
                if (ct.branch == sim::Branch::Tank || ct.branch == sim::Branch::Tankette) sh.tanks += m.vehiclesRunning();
                if (ct.branch == sim::Branch::Artillery) sh.guns += m.arms[0];
            }
        }
        // What its corps and army have lent it: behind the others, guns with the guns, tanks and sappers with the reserve.
        std::vector<Share> extra;
        for (size_t ti = 0; ti < c.troops.size(); ++ti) {
            const Troop& tr = c.troops[ti];
            if (tr.with != q.unit || tr.men <= 0 || c.hour < tr.there) continue;
            const TroopType& y = c.troopTypes[size_t(tr.type)];
            std::vector<Order> list = lent(c, tr);
            if (list.empty()) continue;
            if (y.arm == TroopType::Train && b->rail.empty()) b->rail = trainLine(world, *b, f.scene);
            const bool train = y.arm == TroopType::Train && !b->rail.empty(), gun = y.arm == TroopType::Artillery || y.arm == TroopType::Train;
            if (train) list = {{tr.name, "armoured train", 1}};
            const double along = front - (gun ? 4200 : y.arm == TroopType::Infantry ? 500 : y.arm == TroopType::AntiTank ? 900 : 2400), across = shift + (double(ti % 5) - 2) * width * 0.16;
            sim::Battalion n;
            n.name = tr.name, n.side = side, n.delay = 20, n.faceX = int32_t(fx * 1000), n.faceY = int32_t(fy * 1000);
            sim::Task task{b->tick, gun ? sim::Mission::Support : y.arm == TroopType::Infantry && !attacks ? sim::Mission::Hold : sim::Mission::Reserve, 0, 0, 0, 0, 1500, 0};
            put(own.x + fx * along + rx * across, own.y + fy * along + ry * across, task.x, task.y), n.rallyX = task.x, n.rallyY = task.y, n.plan = {task};
            const int bn = int(b->battalions.size());
            b->battalions.push_back(n), mine.push_back(bn);
            Share x;
            x.unit = q.unit, x.troop = int(ti);
            const float full = std::clamp(float(tr.men) / float(std::max(1, y.men)), 0.1f, 1.0f);
            for (size_t j = 0; j < list.size(); ++j) {
                int32_t px, py;
                put(own.x + fx * along + rx * (across + (double(j) - double(list.size() - 1) / 2) * 350), own.y + fy * along + ry * (across + (double(j) - double(list.size() - 1) / 2) * 350), px, py);
                if (train) { size_t near = 0; for (size_t r = 0; r + 1 < b->rail.size(); r += 2) if (std::abs(b->rail[r + 1] - py) < std::abs(b->rail[near + 1] - py)) near = r; px = b->rail[near], py = b->rail[near + 1]; }
                const int id = b->add(list[j].type.c_str(), list[j].name, bn, px, py, 540, q.dug / 3);
                if (id < 0) continue;
                sim::Company& m = b->companies[size_t(id)];
                const auto& kind = sim::types[m.type];
                m.men = m.start = int16_t(std::max(8.0f, float(m.men) * full));
                for (auto& w_ : m.arms) if (w_ > 0) w_ = int16_t(std::max(1L, std::lround(float(w_) * (kind.branch == sim::Branch::Artillery ? list[j].scale : full))));
                m.cohesion = int16_t(std::clamp(q.cohesion, 250, 1000)), m.faceX = n.faceX, m.faceY = n.faceY;
                x.companies.push_back(id), x.men += m.men;
                if (kind.branch == sim::Branch::Tank || kind.branch == sim::Branch::Tankette) x.tanks += m.vehiclesRunning();
                if (kind.branch == sim::Branch::Artillery) x.guns += m.arms[0];
            }
            extra.push_back(x);
        }

        // The division's staff, with the ground it is to take or keep.
        sim::Headquarters hq;
        hq.name = u.name, hq.side = side, hq.battalions = mine, hq.mission = attacks ? sim::Mission::Attack : sim::Mission::Hold;
        put(to.x + (attacks ? rx * shift : 0), to.y + (attacks ? ry * shift : 0), hq.goalX, hq.goalY);
        hq.start = b->tick + (attacks ? 90 : 0), hq.end = b->tick + 24 * 60, hq.delay = std::clamp<int>(c.nations[u.nation].planHours * 5, 25, 90), hq.look = b->tick;
        if (!attacks) for (double deep : {2500.0, -200.0}) {
            sim::Line line{};
            put(own.x + fx * deep - rx * width * 0.46 + rx * shift, own.y + fy * deep - ry * width * 0.46 + ry * shift, line.x0, line.y0);
            put(own.x + fx * deep + rx * width * 0.46 + rx * shift, own.y + fy * deep + ry * width * 0.46 + ry * shift, line.x1, line.y1);
            hq.lines.push_back(line);
        }
        sh.hq = int(b->headquarters.size());
        for (int n : mine) b->battalions[size_t(n)].hq = sh.hq;
        b->headquarters.push_back(hq);
        f.tie.shares.push_back(sh);
        for (auto& x : extra) x.hq = sh.hq, f.tie.shares.push_back(x);
    }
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
            h.companies.push_back(int(i)), h.men += m.men;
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
        l.broken = std::min(broken, q->tanks), l.tanks = std::max(0, q->tanks - broken - wrecked);
        l.guns = std::max(0, q->guns - std::max(0, s.guns - guns));
        // Men behind the line steady the rest a little: a tenth of the way back to what it was.
        l.cohesion = weight > 0 ? int(cohesion / weight * 0.9 + q->cohesion * 0.1) : q->cohesion, l.fatigue = weight > 0 ? int(fatigue / weight) : q->fatigue;
        l.ammo = std::clamp(int(q->ammo * (full > 0 ? 0.35 + 0.65 * std::min(1.0, shells / full) : 1.0)), 0, 1000), l.supply = std::max(0, q->supply - o.hours * 6), l.fuel = std::max(0, q->fuel - o.hours * 10);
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
    o << "tie3 " << sector << ' ' << hour << ' ' << start << ' ' << scene << ' ' << x << ' ' << y << ' ' << shares.size() << ' ' << forces.size() << '\n';
    for (auto& s : shares) { o << s.unit << ' ' << s.troop << ' ' << s.hq << ' ' << s.men << ' ' << s.tanks << ' ' << s.guns << ' ' << s.companies.size(); for (int i : s.companies) o << ' ' << i; o << '\n'; }
    for (auto& f : forces) o << f.unit << ' ' << f.men << ' ' << f.tanks << ' ' << f.guns << ' ' << f.cohesion << ' ' << f.supply << ' ' << f.fatigue << ' ' << f.dug << ' ' << f.experience << ' ' << f.facing << ' ' << int(f.mission) << ' ' << f.cell << ' ' << f.assault << ' ' << f.target << ' ' << f.ammo << ' ' << f.fuel << '\n';
    std::string s = o.str();
    return {s.begin(), s.end()};
}
bool Tie::load(const std::vector<uint8_t>& b) {
    std::istringstream i(std::string(b.begin(), b.end()));
    Tie t;
    std::string magic;
    size_t n = 0, m = 0;
    if (!(i >> magic >> t.sector >> t.hour >> t.start >> t.scene >> t.x >> t.y >> n >> m) || magic != "tie3" || n > 1000 || m > 1000) return false;
    for (size_t k = 0; k < n; ++k) {
        Share s;
        size_t c = 0;
        if (!(i >> s.unit >> s.troop >> s.hq >> s.men >> s.tanks >> s.guns >> c) || c > 100000) return false;
        for (int v; c && i >> v; --c) s.companies.push_back(v);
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
