#include "deploy.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace deploy {
using namespace campaign;
using battlefield::Kind;
using battlefield::Layout;
using battlefield::Row;
namespace {
constexpr int kLate = 60;                                       // minutes the picture is behind the theatre, for its next hour to be known; and a few more
constexpr int kHurry = 6 * 60, kSettled = 10 * 60;              // from then on whoever is late hurries; by then everybody is there: posts.cpp counts on it
double dist(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }
Point heading(int d) { const double l = d & 1 ? 1.41421356 : 1; return {kDx[d] / l, kDy[d] / l}; }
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
uint32_t scramble(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h ^ h >> 15; }
bool rails(const Company& c) { return sim::types[c.type].branch == sim::Branch::Train; }
bool tanks(const sim::CompanyType& t) { return t.branch == sim::Branch::Tank || t.branch == sim::Branch::Tankette; }

// The company type of the battle that comes nearest to one of data/oob: itself when it exists, else the same branch, of the
// same nation if there is one, with as many weapons as it should have.
std::string nearest(const Layout& l, const Campaign& c, const std::string& name, uint8_t nation, float& scale) {
    scale = 1;
    const auto at = l.kindOf.find(name);
    if (at == l.kindOf.end()) return sim::typeByName(name.c_str()) >= 0 ? name : "";
    const Kind* k = &l.kinds[size_t(at->second)];
    if (k->type >= 0) return name;
    const sim::Branch b = branch(k->branch);
    std::string best;
    int score = -1;
    for (int i : l.known) {
        const Kind& q = l.kinds[size_t(i)];
        if (sim::types[q.type].branch != b) continue;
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

// How long a company is on the road. The formations are src/units/cast.cpp's; this comes within a few metres of them.
double lengthOf(const sim::CompanyType& t, int men) {
    int vehicles = 0;
    const int guns = t.branch == sim::Branch::Artillery || t.branch == sim::Branch::AntiTank ? 4 : 0;
    for (auto& v : t.vehicles) if (v.vehicle >= 0) vehicles += v.count;
    if (vehicles) return vehicles * 17;
    if (has(t.name, "motorcycle")) return men / 3 * 5.2;
    if (t.march >= 230) return std::max(2, (men + 12) / 14) * (guns ? 26 : 19);
    if (t.branch == sim::Branch::Cavalry || t.march >= 130) return men / 3 * 3.4 + guns * 20 + 25;
    return men / 4 * 1.5 + guns * 20 + 36;
}

// A division without a layout of its own: what such a division had anywhere, by its numbers of battalions, guns and tanks.
std::vector<Row> standIn(const Type& t) {
    const int n = std::max(1, t.battalions);
    std::vector<Row> made;
    auto add = [&](const char* company, const char* role, int count) { if (count > 0) made.push_back({t.id, company, role, count}); };
    if (t.kind == Type::Cavalry) add("uhlan squadron", "cavalry regiments", 4 * n), add("cavalry machine-gun squadron", "cavalry regiments", n), add("horse artillery battery", "horse artillery", t.guns / 4), add("cavalry anti-tank platoon", "anti-tank battalion", t.antiTank / 4);
    else if (t.motorised) add("motorised rifle company", "rifle battalions", 3 * n), add("German machine-gun company", "rifle battalions", n), add("105 mm battery", "artillery", t.guns / 4), add("German anti-tank company", "anti-tank battalion", t.antiTank / 12), add("motorcycle company", "reconnaissance", 1);
    else add("Polish rifle company", "rifle battalions", 3 * n), add("Polish machine-gun company", "rifle battalions", n), add("horse artillery battery", "artillery", t.guns / 4), add("cavalry anti-tank platoon", "anti-tank battalion", t.antiTank / 4), add("German engineer company", "engineer battalion", n >= 6 ? 2 : 0);
    if (t.tanks >= 40) add("light tank company", "tank battalions", t.tanks / 21);
    else add("tankette squadron", "tank battalions", t.tanks / 10);
    return made;
}

struct Order { std::string name, type; float scale = 1; };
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
}  // namespace

// ---- What a division is made of --------------------------------------------------------------------------------
// Puts its companies together into battalions, by the role column.
Roll unfold(const Layout& l, const Campaign& c, int unit, std::vector<std::string>& notes) {
    const Unit& u = c.units[size_t(unit)];
    const Type& t = c.types[size_t(u.type)];
    std::map<std::string, std::vector<const Row*>> roles;
    std::vector<std::string> order;
    std::vector<Row> drawn;                                     // of one a player has drawn up
    if (t.own >= 0) {
        for (auto& r : c.designs[size_t(t.own)].rows) drawn.push_back({t.id, r.company, r.role, r.count});
        for (auto& r : drawn) { if (!roles.count(r.role)) order.push_back(r.role); roles[r.role].push_back(&r); }
    } else if (const auto own = l.rowsOf.find(t.id); own != l.rowsOf.end()) for (int i : own->second) { const Row& r = l.rows[size_t(i)]; if (!roles.count(r.role)) order.push_back(r.role); roles[r.role].push_back(&r); }
    std::vector<Row> made;
    if (roles.empty()) {
        notes.push_back("no company layout for " + t.name + ": companies of the same kind from other armies, by its battalions, guns and tanks");
        made = standIn(t);
        for (auto& r : made) { if (!roles.count(r.role)) order.push_back(r.role); roles[r.role].push_back(&r); }
    }
    struct Set { Group g; std::vector<std::string> kinds; };
    std::vector<Set> out;
    std::vector<std::pair<std::string, int>> loose;             // companies regiments keep for themselves: shared out afterwards
    for (auto& role : order) {
        auto& rows = roles[role];
        if (has(role, "replacement")) continue;                 // stays behind
        int total = 0, least = 1 << 20;
        for (auto* r : rows) total += r->count, least = std::min(least, r->count);
        if (role == "regiments" || role == "brigade" || role == "division") { for (auto* r : rows) loose.push_back({r->company, r->count}); continue; }
        const bool guns = has(role, "artillery"), many = has(role, "battalions") || has(role, "regiment") || has(role, "brigade");
        int n = guns ? (total + 2) / 3 : many ? least >= 2 ? least : std::max(1, total / 4) : 1;
        // As many battalions as the rarest company says, when every battalion has one; not where a row only counts companies
        // of one kind, like the eighteen squadrons of a British armoured division: those go by three.
        if (many && total < n * 2) n = std::max(1, (total + 1) / 3);
        // The frontier guards are counted by companies alone: twenty-eight of them are seven battalions and not one that marches in fourteen rows.
        if (!guns && n == 1 && total > 8) n = (total + 2) / 4;
        if (const size_t at = role.find('#'); at != role.npos) n = std::clamp(std::atoi(role.c_str() + at + 1), 1, 30);      // one that a player has drawn up says how many
        const size_t first = out.size();
        for (int i = 0; i < n; ++i) {
            Set s;
            s.g.job = guns ? Group::Guns : has(role, "anti-tank") ? Group::AntiTank : has(role, "reconn") ? Group::Scouts : has(role, "engineer") ? Group::Engineers : has(role, "panzer") || has(role, "tank") || has(role, "armoured") ? Group::Tanks : Group::Line;
            s.g.name = (n > 1 ? std::to_string(i + 1) + ". " : "") + (guns ? "Artillery" : s.g.job == Group::AntiTank ? "Anti-tank" : s.g.job == Group::Scouts ? "Reconnaissance" : s.g.job == Group::Engineers ? "Engineers" : s.g.job == Group::Tanks ? "Tanks" : has(role, "cavalry") ? "Cavalry" : has(role, "horse") ? "Artillery" : "Infantry");
            out.push_back(std::move(s));
        }
        int at = 0;
        for (auto* r : rows) for (int k = 0; k < r->count; ++k) out[first + size_t(guns ? std::min(n - 1, at++ / 3) : k * n / r->count)].kinds.push_back(r->company);
    }
    std::vector<size_t> fighting;
    for (size_t i = 0; i < out.size(); ++i) if (out[i].g.job == Group::Line) fighting.push_back(i);
    if (fighting.empty()) for (size_t i = 0; i < out.size(); ++i) fighting.push_back(i);
    if (!fighting.empty()) for (auto& [type, n] : loose) for (int k = 0; k < n; ++k) out[fighting[size_t(k) * fighting.size() / size_t(std::max(1, n))]].kinds.push_back(type);
    Roll r;
    for (auto& s : out) {
        for (auto& kind : s.kinds) {
            Company m;
            const std::string type = nearest(l, c, kind, u.nation, m.guns);
            m.type = sim::typeByName(type.c_str());
            if (m.type < 0) continue;
            if (tanks(sim::types[m.type])) m.type = c.carries(u.nation, m.type, u.id, int(r.companies.size()));         // some of them have a tank of its own drawing: arsenal.cpp
            const auto& ct = sim::types[m.type];
            int men = ct.men;
            if (const auto k = l.kindOf.find(kind); kind != type && k != l.kindOf.end()) m.kind = k->second, men = l.kinds[size_t(m.kind)].men, m.fights = l.kinds[size_t(m.kind)].branch != "AntiAir";
            m.name = std::to_string(s.g.companies.size() + 1) + "./" + s.g.name + " " + u.name, m.group = int(r.groups.size()), m.length = lengthOf(ct, men), m.pace = ct.march;
            if (m.kind >= 0) if (const Kind& q = l.kinds[size_t(m.kind)]; q.march > 0) if (m.pace = q.march; q.lorries) m.length = q.lorries * 19;
            s.g.companies.push_back(int(r.companies.size()));
            if (m.fights) {
                r.men += ct.men;
                if (tanks(ct)) for (auto& v : ct.vehicles) if (v.vehicle >= 0) r.tanks += v.count;
            }
            r.companies.push_back(std::move(m));
        }
        if (!s.g.companies.empty()) r.groups.push_back(std::move(s.g));
    }
    // Behind them everybody else, last in the count so that the fighting companies keep their numbers.
    static const std::pair<const char*, const char*> names[] = {{"staff", "Staffs"}, {"signals", "Signals"}, {"engineers", "Bridging"}, {"supply", "Supply"}, {"medical", "Medical"}, {"maintenance", "Workshops"}, {"other", "Services"}};
    for (auto& [service, name] : names) {
        Group g;
        g.job = Group::Services, g.name = name;
        for (auto& q : l.services) if (q.type == t.staffs() && l.kinds[size_t(q.kind)].service == service) for (int k = 0; k < q.count; ++k) {
            const Kind& kind = l.kinds[size_t(q.kind)];
            const bool wheels = kind.horses * 8 < kind.men && (number(kind.vehicles, "lorry") + number(kind.vehicles, "staff car") + number(kind.vehicles, "ambulance")) * 12 > kind.men;
            Company m;
            m.type = sim::typeByName(wheels ? "motorised rifle company" : "Polish rifle company"), m.kind = q.kind, m.fights = false, m.group = int(r.groups.size());
            m.name = std::to_string(g.companies.size() + 1) + "./" + name + " " + u.name, m.pace = wheels ? 300 : 75;
            m.length = (number(kind.vehicles, "lorry") + number(kind.vehicles, "staff car") + number(kind.vehicles, "ambulance") + number(kind.vehicles, "kitchen")) * 17 + number(kind.vehicles, "wagon") * 11 + number(kind.vehicles, "motorcycle") * 5 + (wheels ? 0 : kind.men * 0.2) + 5;
            g.companies.push_back(int(r.companies.size())), r.companies.push_back(std::move(m));
        }
        if (!g.companies.empty()) r.groups.push_back(std::move(g));
    }
    for (size_t ti = 0; ti < c.troops.size(); ++ti) {
        const Troop& tr = c.troops[ti];
        if (tr.with != unit || tr.men <= 0 || c.hour < tr.there) continue;
        const TroopType& y = c.troopTypes[size_t(tr.type)];
        std::vector<Order> list = lent(c, tr);
        if (y.arm == TroopType::Train) list = {{tr.name, "armoured train", 1}};
        if (list.empty()) continue;
        static constexpr Group::Job jobs[] = {Group::Guns, Group::Machine, Group::AntiTank, Group::Engineers, Group::Scouts, Group::Tanks, Group::Guns};       // by TroopType::Arm
        Group g;
        g.name = tr.name, g.troop = int(ti), g.job = jobs[int(y.arm)];
        for (size_t k = 0; k < list.size(); ++k) {
            Company m;
            m.type = sim::typeByName(list[k].type.c_str()), m.name = list[k].name, m.guns = list[k].scale, m.group = int(r.groups.size()), m.troop = int(ti), m.number = int(k);
            m.strength = std::clamp(float(tr.men) / float(std::max(1, y.men)), 0.1f, 1.0f);
            m.length = lengthOf(sim::types[m.type], sim::types[m.type].men), m.pace = sim::types[m.type].march;
            g.companies.push_back(int(r.companies.size())), r.companies.push_back(std::move(m));
        }
        if (y.arm == TroopType::Tank) {                         // what it has left, shared out evenly
            int full = 0, before = 0, given = 0;
            auto all = [](const Company& m) { int n = 0; for (auto& v : sim::types[m.type].vehicles) if (v.vehicle >= 0) n += v.count; return n; };
            for (int k : g.companies) full += all(r.companies[size_t(k)]);
            const double part = std::clamp(double(tr.tanks) / std::max(1, full), 0.0, 1.0);
            for (int k : g.companies) before += all(r.companies[size_t(k)]), r.companies[size_t(k)].tanks = int(std::lround(before * part)) - given, given += r.companies[size_t(k)].tanks;
        }
        r.groups.push_back(std::move(g));
    }
    // Where history had them on the first morning.
    static const std::pair<const char*, Group::Job> jobs[] = {{"line", Group::Line}, {"tanks", Group::Tanks}, {"guns", Group::Guns}, {"scouts", Group::Scouts}, {"anti_tank", Group::AntiTank}, {"engineers", Group::Engineers}};
    const auto own = l.works.find(u.id);
    const bool lined = own != l.works.end() && own->second.line.size() >= 4;       // the regiments that man it lie along it, see below
    for (auto& [job, is] : jobs) {
        std::vector<size_t> mine;
        for (size_t i = 0; i < r.groups.size(); ++i) if (r.groups[i].troop < 0 && r.groups[i].job == is) mine.push_back(i);
        const size_t n = mine.size();
        if (!n) continue;
        // Battalions to a regiment: three on foot, two in a motorised or tank regiment; a regiment of cavalry is one group.
        const size_t to = is == Group::Tanks ? 2 : is != Group::Line || t.kind == Type::Cavalry ? 1 : n >= 9 ? 3 : n >= 4 ? 2 : 1;
        for (int exact = 0; exact < 2; ++exact) for (auto& q : l.parts) if (q.unit == u.id && q.job == job && (q.battalion > 0) == (exact > 0) && !(lined && q.works)) {
            const size_t first = q.regiment ? size_t(q.regiment - 1) * to : 0;
            const Point face{q.faceX, q.faceY};
            if (r.stations.empty()) r.stations.resize(r.groups.size()), r.origin = q.cell;
            if (exact) { if (const size_t k = first + size_t(q.battalion - 1); k < n) r.stations[mine[k]] = {{q.x, q.y}, face, q.width, q.line}; continue; }
            // Only the regiment's place is known: battalions side by side on its front, the third of three behind the others.
            const size_t many = std::min(to, first < n ? n - first : 0), abreast = many == 3 ? 2 : many;
            for (size_t k = 0; k < many; ++k) {
                const double across = k < abreast ? (double(k) - double(abreast - 1) / 2) * q.width / double(abreast) : 0, back = k < abreast ? 0 : 1800;
                r.stations[mine[first + k]] = {{q.x + face.y * across - face.x * back, q.y - face.x * across - face.y * back}, face, q.width / double(std::max<size_t>(1, abreast)), q.line};
            }
        }
    }
    // Its barracks: each battalion the next of its kind, whoever has none of his own with the guns or, failing that, with the first. In peace there are no columns and staffs to be seen.
    r.quarters = battlefield::quartersOf(l, c, unit), r.rests = l.restsOf(c.nations[u.nation].name);
    if (!r.quarters.empty()) {
        auto of = [&](const char* job) { std::vector<int> v; for (size_t i = 0; i < r.quarters.size(); ++i) if (r.quarters[i].job == job) v.push_back(int(i)); return v; };
        std::map<int, int> count;
        for (auto& g : r.groups) {
            const auto name = std::find_if(std::begin(jobs), std::end(jobs), [&](auto& q) { return q.second == g.job; });
            std::vector<int> mine = name == std::end(jobs) ? std::vector<int>() : of(name->first);
            if (mine.empty()) mine = of("guns");
            if (mine.empty()) mine = {0};
            r.lodges.push_back(g.job == Group::Services || g.troop >= 0 ? -1 : mine[size_t(count[g.job]++) % mine.size()]);
        }
    }
    // Of its country's works those that stand: built by now, and not broken since.
    using At = battlefield::Works::At;
    const int today = c.hour / 24;
    auto standing = [&](const std::vector<At>& all) {
        std::vector<At> some;
        for (At w : all) if (w.when.by(today)) {
            const auto* worn = c.worn.empty() ? nullptr : c.wornAt(sim::placeId(w.x, w.y));
            if (worn && worn->gone()) continue;
            if (worn) w.stands = worn->stands;
            some.push_back(w);
        }
        return some;
    };
    if (auto it = l.concrete.find(u.nation); it != l.concrete.end()) {
        const auto& all = it->second;
        r.concrete = c.worn.empty() && std::all_of(all->begin(), all->end(), [&](auto& w) { return w.when.by(today); }) ? all : std::make_shared<std::vector<At>>(standing(*all));
    }
    if (auto it = l.rings.find(u.nation); it != l.rings.end()) {
        auto some = std::make_shared<std::vector<battlefield::Layout::Ring>>();
        for (auto q : *it->second) if (q.when.by(today)) if (q.all = standing(q.all); !q.all.empty()) some->push_back(std::move(q));
        r.rings = std::move(some);
    }
    // A garrison lies along its line, a battalion beside the other, with the guns in the great works and behind.
    if (lined && r.stations.empty()) {
        const auto& w = own->second;
        // Its first regiment at the end where history had it.
        const battlefield::Part *low = nullptr, *high = nullptr;
        for (auto& q : l.parts) if (q.unit == u.id && q.works && q.job == "line") {
            const auto rank = [](const battlefield::Part& v) { return std::pair(v.regiment, v.battalion); };
            if (!low || rank(q) < rank(*low)) low = &q;
            if (!high || rank(*high) < rank(q)) high = &q;
        }
        const auto apart = [](const battlefield::Part* q, const At& a) { return std::hypot(q->x - a.x, q->y - a.y); };
        const bool turned = low && low != high && apart(low, w.line.back()) + apart(high, w.line.front()) < apart(low, w.line.front()) + apart(high, w.line.back());
        r.stations.resize(r.groups.size()), r.origin = w.cell, r.garrison = true;
        for (const Group::Job is : {Group::Line, Group::Guns, Group::AntiTank}) {
            std::vector<size_t> mine;
            for (size_t i = 0; i < r.groups.size(); ++i) if (r.groups[i].troop < 0 && r.groups[i].job == is) mine.push_back(i);
            for (size_t k = 0; k < mine.size(); ++k) {
                const bool inside = is == Group::Guns && k < w.great.size();
                const auto& a = inside ? w.great[k] : w.line[(2 * (turned && is == Group::Line ? mine.size() - 1 - k : k) + 1) * w.line.size() / (2 * mine.size())];
                const double back = inside ? 0 : is == Group::Guns ? 2600 : is == Group::AntiTank ? 600 : 0;
                r.stations[mine[k]] = {{a.x - a.faceX * back, a.y - a.faceY * back}, {a.faceX, a.faceY}, is == Group::Line ? std::clamp(double(w.line.size()) * 500 / double(mine.size()), 900.0, 4000.0) : 1200, true};
            }
        }
    }
    return r;
}

// ---- Places ---------------------------------------------------------------------------------------------------
void Division::places(Chart& chart, const Ground& g, const Roll& r, const Post& p, std::vector<Point>& companies, std::vector<Point>& centres, std::vector<Point>& faces) {
    companies.assign(r.companies.size(), {}), centres.assign(r.groups.size(), {});
    Point own{g.mapX(p.cell), g.mapY(p.cell)}, ahead_ = heading(p.facing);
    const bool rest = p.kind != Post::Line && p.kind != Post::Assault, attacks = p.kind == Post::Assault;
    // As long as it has not left the square of the first morning its battalions keep the places history gave them; the rest
    // of the division lines up behind them.
    std::vector<uint8_t> kept(r.groups.size(), 0);
    if (!attacks && !r.stations.empty()) {
        Point sum, face;
        int n = 0;
        if (r.origin == p.cell) for (size_t i = 0; i < r.stations.size(); ++i) if (const Station& s = r.stations[i]; s.width > 0) {
            kept[i] = 1;
            if (s.line) sum.x += s.at.x, sum.y += s.at.y, face.x += s.face.x, face.y += s.face.y, ++n;
        }
        if (const double l = std::hypot(face.x, face.y); n > 1 && l > 0.3) ahead_ = {face.x / l, face.y / l}, own = {sum.x / n - ahead_.x * 2500, sum.y / n - ahead_.y * 2500};
    }
    const double fx = ahead_.x, fy = ahead_.y, rx = fy, ry = -fx;
    faces.assign(r.companies.size(), ahead_);
    if (p.kind == Post::Garrison && !r.lodges.empty()) {
        std::vector<int> lodged(r.quarters.size(), 0);
        for (size_t i = 0; i < r.groups.size(); ++i) {
            const int q = r.lodges[i];
            if (q < 0) { centres[i] = own; for (int k : r.groups[i].companies) companies[size_t(k)] = own; continue; }
            const auto& w = r.quarters[size_t(q)];
            const Chart::Yard y = chart.yard(w.x, w.y, w.place);
            centres[i] = y.at;
            for (int k : r.groups[i].companies) companies[size_t(k)] = before(y, lodged[size_t(q)]++), faces[size_t(k)] = y.ahead;
        }
        return;
    }
    std::vector<uint8_t> quarters(r.companies.size(), rest);     // lies in houses and along streets
    if (rest) {                                                 // in and around the villages, each division from another one on
        auto homes = chart.villages(own.x - kCell / 2, own.y - kCell / 2, own.x + kCell / 2, own.y + kCell / 2);
        if (homes.size() > 14) homes.resize(14);
        for (int k = 0; homes.size() < 5 && k < 9; ++k) if (const Point q = chart.dry(own.x + (k % 3 - 1) * 2500, own.y + (k / 3 - 1) * 2500, 1500, true); std::none_of(homes.begin(), homes.end(), [&](Point h) { return dist(h, q) < 1500; })) homes.push_back(q);
        if (homes.empty()) homes.push_back(own);
        std::vector<int> used(homes.size(), 0);
        for (size_t i = 0; i < r.groups.size(); ++i) {
            const size_t v = (i + size_t(p.slot) * 5) % homes.size();
            centres[i] = homes[v];
            for (int k : r.groups[i].companies) {               // round it in a spiral
                const int q = used[v]++;
                const double a = q * 2.399963 + double(v), d = 60 + 95 * std::sqrt(double(q));
                companies[size_t(k)] = {homes[v].x + std::cos(a) * d, homes[v].y + std::sin(a) * d};
            }
        }
    } else {
        // The defender's foremost line lies 2.5 km before the middle of its square, the attacker comes up to 2 km from it. Divisions
        // of one side on a square share its width.
        const double width = double(kCell) / p.slots, shift = (p.slot - (p.slots - 1) / 2.0) * width, front = attacks ? double(kCell) * (p.facing & 1 ? 1.42 : 1) - 2500 - 2000 : 2500;
        std::vector<size_t> fighting;
        for (size_t i = 0; i < r.groups.size(); ++i) if (!kept[i] && r.groups[i].troop < 0 && (r.groups[i].job == Group::Line || r.groups[i].job == Group::Tanks)) fighting.push_back(i);
        const size_t ahead = std::max<size_t>(1, attacks ? (fighting.size() + 1) / 2 : (fighting.size() * 2 + 2) / 3);
        int behind[8] = {}, guests = 0;
        for (size_t i = 0; i < r.groups.size(); ++i) {
            const Group& o = r.groups[i];
            if (o.job == Group::Services || kept[i]) continue;
            const size_t rank = size_t(std::find(fighting.begin(), fighting.end(), i) - fighting.begin());
            double along, across, wide;                         // metres forward and to the right of the square's middle
            if (rank < fighting.size()) {
                const bool lead = rank < ahead;
                const size_t row = lead ? ahead : fighting.size() - ahead, col = lead ? rank : rank - ahead;
                across = shift + (double(col) + 0.5 - double(row) / 2) * width * 0.92 / double(std::max<size_t>(1, row));
                along = lead ? front : front - (attacks ? 1800 : 2600), wide = width * 0.92 / double(std::max<size_t>(1, lead ? row : 4));
            } else if (o.troop >= 0) {                          // behind the others, guns with the guns, tanks and sappers with the reserve
                along = front - (o.job == Group::Guns ? 4200 : o.job == Group::Machine ? 500 : o.job == Group::AntiTank ? 900 : 2400), across = shift + (double(guests++ % 5) - 2) * width * 0.16, wide = 1500;
            } else {
                static constexpr double back[] = {0, 3300, 700, -600, 2200, 0, 0, 0};
                const int n = behind[o.job]++;                  // of its kind
                along = front - back[o.job] - (n / 3) * 500, across = shift + (double(n % 3) - 1) * width * 0.27, wide = o.job == Group::AntiTank && !attacks ? width * 0.7 : 1700;
            }
            wide = std::clamp(wide, 600.0, 4000.0);
            Point to{own.x + fx * along + rx * across, own.y + fy * along + ry * across};
            // Where the country has built in concrete, whoever defends goes into it if it lies about where he would stand.
            if (r.concrete && !attacks && rank < ahead) {
                double near = 3500;
                const Point want = to;
                for (auto& q : *r.concrete) if (const double e = std::hypot(q.x - want.x, q.y - want.y); e < near && q.faceX * fx + q.faceY * fy > 0.2) near = e, to = {q.x, q.y};
            }
            centres[i] = chart.dry(to.x, to.y, 2500, false);
            const double n = double(o.companies.size()), step = std::min(450.0, std::max(150.0, wide / std::max(1.0, n)));
            for (size_t j = 0; j < o.companies.size(); ++j) {
                const double jx = (double(j) - (n - 1) / 2) * step, jy = j % 2 ? -300 : 0;
                companies[size_t(o.companies[j])] = {centres[i].x + rx * jx + fx * jy, centres[i].y + ry * jx + fy * jy};
            }
        }
        // The staffs of the battalions some hundred metres behind them; everybody else in the villages behind the guns.
        // Where the enemy is behind them too, they crowd together in their own square.
        const double deep = p.shut ? 3800 : 7000, most = p.shut ? 6200 : 11500, least = p.shut ? 1400 : 4300, round_ = p.shut ? 3200 : 5500;
        const Point rear{own.x + fx * (front - deep) + rx * shift, own.y + fy * (front - deep) + ry * shift};
        std::vector<Point> homes;
        for (const Point q : chart.villages(rear.x - round_, rear.y - round_, rear.x + round_, rear.y + round_)) {
            const double along = (q.x - own.x) * fx + (q.y - own.y) * fy, across = (q.x - own.x) * rx + (q.y - own.y) * ry - shift;
            if (homes.size() < 9 && along < front - least && along > front - most && std::fabs(across) < std::max(2500.0, width / 2)) homes.push_back(q);
        }
        for (int k = 0; homes.size() < 3 && k < 6; ++k) homes.push_back(chart.dry(rear.x + rx * (k % 3 - 1) * width * 0.3 - fx * (k / 3) * (p.shut ? 900 : 2000), rear.y + ry * (k % 3 - 1) * width * 0.3 - fy * (k / 3) * (p.shut ? 900 : 2000), 2500, true));
        std::vector<int> used(homes.size(), 0);
        size_t staffs = 0, v = 0;
        std::vector<Point> front_;
        for (size_t i = 0; i < r.groups.size(); ++i) if (r.groups[i].troop < 0 && (r.groups[i].job == Group::Line || r.groups[i].job == Group::Tanks)) front_.push_back(kept[i] ? r.stations[i].at : centres[i]);
        for (size_t i = 0; i < r.groups.size(); ++i) if (r.groups[i].job == Group::Services) {
            centres[i] = homes[v % homes.size()];
            for (int k : r.groups[i].companies) {
                if (r.groups[i].name == "Staffs" && staffs < front_.size()) {
                    const Point q = front_[staffs++];
                    companies[size_t(k)] = {q.x - fx * 700 + rx * 120, q.y - fy * 700 + ry * 120};
                    continue;
                }
                const size_t h = v++ % homes.size();
                const int q = used[h]++;
                const double a = q * 2.399963 + double(h), d = 60 + 95 * std::sqrt(double(q));
                companies[size_t(k)] = {homes[h].x + std::cos(a) * d, homes[h].y + std::sin(a) * d};
            }
        }
    }
    for (size_t i = 0; i < r.groups.size(); ++i) if (kept[i]) {
        const Station& s = r.stations[i];
        const Group& o = r.groups[i];
        centres[i] = chart.dry(s.at.x, s.at.y, 2500, false);
        const double n = double(o.companies.size()), step = std::clamp(s.width / std::max(1.0, n), 150.0, 700.0);
        for (size_t j = 0; j < o.companies.size(); ++j) {
            const size_t k = size_t(o.companies[j]);
            const double jx = (double(j) - (n - 1) / 2) * step, jy = j % 2 ? -300 : 0, a = double(j) * 2.399963, d = 60 + 95 * std::sqrt(double(j));
            companies[k] = s.line ? Point{centres[i].x + s.face.y * jx + s.face.x * jy, centres[i].y - s.face.x * jx + s.face.y * jy} : Point{centres[i].x + std::cos(a) * d, centres[i].y + std::sin(a) * d};
            faces[k] = s.face, quarters[k] = !s.line;
        }
    }
    // Every company of a garrison, and of a defender's first line, takes one of the works near its place.
    if (r.concrete && !attacks) {
        std::vector<uint8_t> taken(r.concrete->size(), 0);
        for (size_t i = 0; i < r.groups.size(); ++i) if (r.groups[i].troop < 0 && r.groups[i].job == Group::Line && (kept[i] ? r.stations[i].line : !rest)) for (int k : r.groups[i].companies) {
            Point& q = companies[size_t(k)];
            size_t best = taken.size();
            double near = 700;
            for (size_t j = 0; j < taken.size(); ++j) if (!taken[j]) {
                const auto& w = (*r.concrete)[j];
                if (std::fabs(w.x - q.x) > near || std::fabs(w.y - q.y) > near) continue;
                if (const double e = std::hypot(w.x - q.x, w.y - q.y); e < near) near = e, best = j;
            }
            if (best == taken.size()) continue;
            const auto& w = (*r.concrete)[best];
            taken[best] = 1, q = {w.x - w.faceX * 25, w.y - w.faceY * 25}, faces[size_t(k)] = {w.faceX, w.faceY};
        }
    }
    // On dry land, at rest beside a street, and nobody on top of somebody else. On a narrow strip of coast they come together where there is land.
    const Point land = chart.dry(own.x, own.y, 9000, false);
    for (int round = 0; round < 4; ++round) {
        for (size_t i = 0; i < companies.size(); ++i) {
            Point& q = companies[i];
            q = quarters[i] && round < 2 ? chart.street(q.x, q.y, 260) : chart.dry(q.x, q.y, 2500, false);        // quarters lie along the streets: src/units puts men and lorries there
            if (const auto job = r.groups[size_t(r.companies[i].group)].job; !quarters[i] && (job == Group::Guns || job == Group::Tanks)) q = chart.dry(q.x, q.y, 700, true);       // batteries and tanks want room and a view
            if (chart.cover(q.x, q.y) == sim::Water) { const double a = double(i) * 2.399963, d = 90 * std::sqrt(double(i)); q = chart.dry(land.x + std::cos(a) * d, land.y + std::sin(a) * d, 9000, false); }
        }
        for (int pass = 0; pass < 40; ++pass) {
            bool any = false;
            for (size_t i = 0; i < companies.size(); ++i) for (size_t j = i + 1; j < companies.size(); ++j) {
                const double need = quarters[i] && quarters[j] ? 125 : 165;
                double dx = companies[j].x - companies[i].x, dy = companies[j].y - companies[i].y, d = std::hypot(dx, dy);
                if (d >= need) continue;
                if (d < 1) dx = std::cos(double(i * 7 + j)), dy = std::sin(double(i * 7 + j)), d = 1;
                // Whoever is only lent gives way, so that the division stands the same with him and without.
                const double by = need - d + 2, mine = r.companies[j].troop >= 0 && r.companies[i].troop < 0 ? 0 : 0.5;
                companies[i].x -= dx / d * by * mine, companies[i].y -= dy / d * by * mine, companies[j].x += dx / d * by * (1 - mine), companies[j].y += dy / d * by * (1 - mine), any = true;
            }
            if (!any) break;
        }
    }
    for (auto& q : companies) if (chart.cover(q.x, q.y) == sim::Water) q = chart.dry(q.x, q.y, 9000, false);
    for (size_t i = 0; i < companies.size(); ++i) if (rails(r.companies[i])) companies[i] = chart.station(companies[i].x, companies[i].y);
}

// ---- Marching -------------------------------------------------------------------------------------------------
Point Division::Lane::point(double s, Point* to) const {
    if (legs.empty()) return {};
    size_t i = 0;
    while (i + 1 < legs.size() && s > at[i + 1]) ++i;
    return legs[i]->point(s - at[i], to);
}
double Division::Lane::nearest(Point q, double from, double to) const {
    double best = 1e18, s = from;
    for (size_t i = 0; i < legs.size(); ++i) {
        const double a = std::max(from, at[i]) - at[i], b = std::min(to, at[i + 1]) - at[i];
        if (a > b) continue;
        double off;
        const double here = legs[i]->nearest(q, a, b, &off);
        if (off < best) best = off, s = at[i] + here;
    }
    return s;
}
// Five crossroads to a square: in the middle, and one towards each corner, so that up to three columns march side by side.
Point Division::crossing(int cell, int which) {
    static constexpr double dx[] = {0, -2300, 2300, 2300, -2300}, dy[] = {0, 2300, -2300, 2300, -2300};
    return chart_.crossroads(ground_->mapX(cell) + dx[which], ground_->mapY(cell) + dy[which]);
}
double Division::along(const Lane& l, const Post& p) const {
    for (size_t i = l.cells.size(); i-- > 0;) if (l.cells[i] == p.cell) {
        if (p.next >= 0 && i + 1 < l.cells.size() && l.cells[i + 1] == p.next) return l.at[i] + (l.at[i + 1] - l.at[i]) * std::min(1000, p.gone) / 1000;
        return l.at[i];
    }
    return l.at.empty() ? 0 : l.at.back();
}

// Lengthens the roads to the square it marches to; begins new ones when it comes from somewhere else, or turns off.
void Division::march(const Post& p) {
    const int d = ground_->direction(p.cell, p.next);
    // Marching north-east, the corners south-east and north-west lie side by side; the other two would lie one behind the other.
    // It is a matter of the leg alone: what lies further back is forgotten in time, and must not matter.
    auto pick = [&](size_t lane) { return !lane ? 0 : d == 3 || d == 7 ? int(lane) + 2 : int(lane); };
    for (size_t k = 0; k < lanes_.size(); ++k) {
        Lane& l = lanes_[k];
        int i = int(l.cells.size()) - 1;
        while (i >= 0 && l.cells[size_t(i)] != p.cell) --i;
        if (i < 0) l = {}, l.cells = {p.cell}, l.which = {pick(k)}, l.at = {0}, i = 0;
        else if (size_t(i) + 1 < l.cells.size() && l.cells[size_t(i) + 1] == p.next) continue;
        l.cells.resize(size_t(i) + 1), l.which.resize(size_t(i) + 1), l.at.resize(size_t(i) + 1), l.legs.resize(size_t(i));
        const int to = pick(k);
        l.legs.push_back(chart_.way(crossing(p.cell, l.which.back()), crossing(p.next, to)));
        l.cells.push_back(p.next), l.which.push_back(to), l.at.push_back(l.at.back() + l.legs.back()->length());
    }
}

void Division::send(int i, Point to, int wait) { walk_[size_t(i)] = {rails(roll_.companies[size_t(i)]) ? chart_.line(now_[size_t(i)].at, to) : chart_.way(now_[size_t(i)].at, to), 0, 0, wait, false}; }
void Division::join(int i) {
    Walker& w = walk_[size_t(i)];
    const Lane& l = lanes_[size_t(lane_[size_t(i)])];
    // Not far ahead of its own place in the column, or it would march against the others.
    const double slot = std::clamp(from_[size_t(lane_[size_t(i)])] - behind_[size_t(i)], 0.0, l.at.back());
    w.enter = l.nearest(now_[size_t(i)].at, slot, std::min(slot + 4000, l.at.back())), w.column = true, w.gone = 0, w.wait = 0, w.since = minute_;
    w.way = chart_.way(now_[size_t(i)].at, l.point(w.enter));
}

Division::Division(Chart& chart, std::shared_ptr<const Ground> ground, Roll roll, const Unit& u) : chart_(chart), ground_(std::move(ground)), roll_(std::move(roll)), unit_(u) {
    lag_ = 6 + int(scramble(u.id) % 14);                        // orders do not reach every division on the stroke of the hour
    const size_t n = roll_.companies.size();
    now_.resize(n), walk_.resize(n), lane_.assign(n, 0), behind_.assign(n, 0);
    // The order of march: scouts, fighting battalions with the guns among them, the rest; on one, two or three roads.
    const auto fighting = std::count_if(roll_.groups.begin(), roll_.groups.end(), [](const Group& g) { return g.job != Group::Services && g.troop < 0; });
    const size_t lanes = fighting >= 9 ? 3 : fighting >= 5 ? 2 : 1;
    lanes_.resize(lanes);
    std::vector<std::pair<int, int>> order;
    int seen[8] = {};
    for (size_t i = 0; i < roll_.groups.size(); ++i) {
        static constexpr int first[] = {10, 25, 60, 0, 40, 12, 200, 0}, step[] = {10, 10, 5, 5, 5, 10, 5, 0};
        const int job = roll_.groups[i].job, k = seen[job]++;
        order.push_back({roll_.groups[i].troop >= 0 ? 1000 + int(i) : first[job] + step[job] * k, int(i)});
    }
    std::sort(order.begin(), order.end());
    std::vector<double> tail(lanes, 0), lead(lanes, 0);
    for (auto [when, i] : order) {
        const size_t k = size_t(std::min_element(tail.begin(), tail.end()) - tail.begin());
        for (int m : roll_.groups[size_t(i)].companies) lane_[size_t(m)] = int(k), behind_[size_t(m)] = tail[k] + roll_.companies[size_t(m)].length / 2, tail[k] += roll_.companies[size_t(m)].length + 30;
        tail[k] += 90;
        if (roll_.groups[size_t(i)].job != Group::Services && roll_.groups[size_t(i)].troop < 0) lead[k] = tail[k];
    }
    for (size_t m = 0; m < n; ++m) behind_[m] -= lead[size_t(lane_[m])] / 3;           // the theatre's division is where a third of its fighting troops has passed
    from_.assign(lanes, 0), to_.assign(lanes, 0), long_ = tail;
}

const Post& Division::postAt(int hour) const {
    size_t i = unit_.been.size() - 1;
    while (i > 0 && unit_.been[i].hour > hour) --i;
    return unit_.been[i];
}

// Where they were when what the war remembers of them begins: settled, or where a battle left them.
void Division::begin(int minute) {
    std::vector<Point> centres, at;
    size_t first = 0;
    if (!unit_.stood.empty()) for (size_t i = 0; i < unit_.been.size(); ++i) if (unit_.been[i].kind == Post::Battle) first = i;
    const Post& p = unit_.been[first];
    const int next = first + 1 < unit_.been.size() ? unit_.been[first + 1].hour * 60 : minute;
    Post q = p;
    if (p.kind == Post::Battle) q.kind = Post::Line;            // those who do not fight are behind the line meanwhile
    places(chart_, *ground_, roll_, q, at, centres, faces_);
    for (size_t i = 0; i < now_.size(); ++i) now_[i] = {at[i], faces_[i], true, false, true};
    if (p.kind == Post::Garrison) home_ = at;
    post_ = p, hour_ = -(1 << 20), minute_ = std::min(minute, next), since_ = minute_ - kSettled;
    if (p.kind == Post::Battle) {
        for (auto& q : unit_.stood) for (size_t i = q.troop < 0 ? size_t(std::max<int>(0, q.number)) : 0; i < now_.size(); ++i) {
            const Company& m = roll_.companies[i];
            if (q.troop < 0 ? int(i) != q.number : m.troop != q.troop || m.number != q.number) { if (q.troop < 0) break; continue; }
            now_[i] = {{double(q.x), double(q.y)}, {q.faceX / 1000.0, q.faceY / 1000.0}, true, false, true}, now_[i].men = q.men;
            break;
        }
    } else if (p.kind == Post::March) {                         // on the road already
        minute_ = std::min(minute, p.hour * 60), march(p);
        for (size_t i = 0; i < now_.size(); ++i) {
            const Lane& l = lanes_[size_t(lane_[i])];
            const double s = std::clamp(along(l, p) - behind_[i], 0.0, l.at.back());
            now_[i].at = l.point(s, &now_[i].face), now_[i].settled = false;
            walk_[i] = {chart_.way(now_[i].at, now_[i].at), 0, s, 0, true};
        }
    } else if (p.kind == Post::Loading || p.kind == Post::Unloading) minute_ = std::min(minute, p.hour * 60), post_.kind = p.kind == Post::Loading ? Post::Rest : Post::Riding;
    if (p.kind == Post::Riding || p.kind == Post::Unloading || p.kind == Post::Gone) for (auto& q : now_) q.here = false;
    if (p.kind == Post::Garrison && !roll_.lodges.empty()) for (size_t i = 0; i < now_.size(); ++i) now_[i].here = roll_.lodges[size_t(roll_.companies[i].group)] >= 0;
    if (p.kind == Post::Garrison && !roll_.lodges.empty()) routine(minute_);        // whoever is out already is met out there
}

// What happens in an hour of the theatre: from its state when the hour began to that at its end.
void Division::plan(int hour) {
    const Post a = postAt(hour), b = postAt(hour + 1);
    hour_ = hour;
    see();
    if (post_.kind == Post::Garrison && b.kind != Post::Garrison) for (auto& q : now_) {      // called up: whoever lives in another town is with the others when they set out
        q.out = 1, q.drill = false;
        if (const Point own{ground_->mapX(b.cell), ground_->mapY(b.cell)}; b.kind != Post::Rest && dist(q.at, own) > 9000) q.at = chart_.station(own.x, own.y);
    }
    if (b.kind == Post::March) {
        const std::vector<Lane> old = lanes_;
        if (post_.kind != Post::March) for (auto& l : lanes_) l = {};
        march(b);
        for (size_t k = 0; k < lanes_.size(); ++k) from_[k] = along(lanes_[k], a), to_[k] = along(lanes_[k], b);
        if (post_.kind != Post::March) since_ = minute_;
        for (size_t i = 0; i < walk_.size(); ++i) {
            const size_t k = size_t(lane_[i]);
            const Walker& w = walk_[i];
            // Still on the way it is on: the new road goes on where the old one ended.
            const double s = w.enter + (w.way ? std::max(0.0, w.gone - w.way->length()) : 0);
            bool same = w.column && post_.kind == Post::March && !old[k].legs.empty() && !lanes_[k].legs.empty() && old[k].legs[0] == lanes_[k].legs[0];
            for (size_t q = 0; same && q < old[k].legs.size() && old[k].at[q] < s; ++q) same = q < lanes_[k].legs.size() && lanes_[k].legs[q] == old[k].legs[q];
            if (!same) join(int(i));
        }
        for (auto& q : now_) q.here = true;
        post_ = b;
        return;
    }
    const bool standing = b.kind == Post::Garrison || b.kind == Post::Rest || b.kind == Post::Line || b.kind == Post::Assault;
    if (standing && post_.kind == b.kind && post_.cell == b.cell && post_.facing == b.facing && post_.slot == b.slot && (b.kind == Post::Rest || b.kind == Post::Garrison || (post_.slots == b.slots && post_.shut == b.shut))) return;       // shut: staffs and columns come closer
    if (!standing && post_.kind == b.kind && (b.kind != Post::Battle || post_.cell == b.cell)) return;
    std::vector<Point> at, centres;
    const int n = int(walk_.size());
    const Post was = post_;
    post_ = b, since_ = minute_, arrives_ = false;
    if (b.kind == Post::Battle) {                               // somebody else moves those who fight now
        Post q = b;
        q.kind = Post::Line, places(chart_, *ground_, roll_, q, at, centres, faces_);
        for (int i = 0; i < n; ++i) if (!roll_.companies[size_t(i)].fights) send(i, at[size_t(i)], 0);
        return;
    }
    if (b.kind == Post::Riding || b.kind == Post::Gone) { for (auto& q : now_) q.here = false; return; }
    places(chart_, *ground_, roll_, b, at, centres, faces_);
    if (b.kind == Post::Loading || b.kind == Post::Unloading) {
        const Point ramp = chart_.station(ground_->mapX(b.cell), ground_->mapY(b.cell));
        const int all = std::max(1, b.gone) * 60;
        for (int i = 0; i < n; ++i) {
            const int when = all * i / std::max(1, n);
            if (b.kind == Post::Loading) send(i, ramp, 0), walk_[size_t(i)].wait = std::max(0, when - int(walk_[size_t(i)].way->length() / roll_.companies[size_t(i)].pace));
            else now_[size_t(i)].at = ramp, now_[size_t(i)].here = false, send(i, at[size_t(i)], when);
        }
        return;
    }
    if ((was.kind == Post::Unloading || was.kind == Post::Riding) && ground_->apart(was.cell, b.cell) > 2) {       // the theatre put it down further on: it gets off there
        const Point ramp = chart_.station(ground_->mapX(b.cell), ground_->mapY(b.cell));
        for (auto& q : now_) q.at = ramp;
    }
    // Out of the barracks into the field, or home into them: whoever lives in another town goes by rail and is there in some hours.
    if (b.kind == Post::Garrison) home_ = at;
    if (was.kind == Post::Garrison || b.kind == Post::Garrison) for (int i = 0; i < n; ++i) {
        auto& q = now_[size_t(i)];
        const bool lives = roll_.lodges.empty() || roll_.lodges[size_t(roll_.companies[size_t(i)].group)] >= 0;
        q.out = 1, q.drill = false;
        if (b.kind == Post::Garrison && !lives) { q.here = false, walk_[size_t(i)] = {}; continue; }
        if (was.kind == Post::Garrison && !lives) q.at = at[size_t(i)];
        if (dist(q.at, at[size_t(i)]) > 9000) q.at = chart_.station(at[size_t(i)].x, at[size_t(i)].y);
        send(i, at[size_t(i)], 30 + i * 240 / std::max(1, n)), q.here = false, arrives_ = true;
    }
    else for (int i = 0; i < n; ++i) {                          // everybody walks over, one battalion after the other
        if (was.kind == Post::March && rails(roll_.companies[size_t(i)])) now_[size_t(i)].at = at[size_t(i)];        // an armoured train has come along its line meanwhile
        send(i, at[size_t(i)], was.kind == Post::March ? 0 : roll_.companies[size_t(i)].group * 2 + i % 3);
        now_[size_t(i)].here = true;
    }
}

void Division::step(int minute) {
    const int t = minute - kLate - lag_, hour = t >= 0 ? t / 60 : -((59 - t) / 60);
    if (hour != hour_) plan(hour);
    minute_ = minute;
    if (post_.kind == Post::Gone || post_.kind == Post::Riding) return;
    if (post_.kind == Post::Garrison && minute - since_ >= kSettled && !roll_.lodges.empty()) return routine(minute);
    const double f = double(t - hour * 60 + 1) / 60;
    for (size_t i = 0; i < walk_.size(); ++i) {
        Walker& w = walk_[i];
        Body& b = now_[i];
        b.moving = b.column = false;
        if (!w.way) { b.settled = true; continue; }
        if (post_.kind == Post::Battle && roll_.companies[i].fights) continue;
        const int age = minute - std::max(since_, w.since);
        const double own = w.way->length(), pace = roll_.companies[i].pace * (age > kHurry ? 4 : 1);
        double goal = own;
        if (w.column) {
            const size_t k = size_t(lane_[i]);
            goal = own + std::min(from_[k] + (to_[k] - from_[k]) * f - behind_[i], lanes_[k].at.back()) - w.enter;
        } else if (w.wait > 0) { --w.wait, w.since = minute; continue; }
        if (post_.kind == Post::Unloading || arrives_) b.here = true;
        if (rails(roll_.companies[i])) { b.here = !w.column; if (w.column) continue; }      // an armoured train keeps to its line, and is there when the others have arrived
        const double gone = std::max(w.gone, std::min(w.gone + pace, goal));
        if (gone >= goal - 1) w.since = minute;                 // only those who are late hurry
        b.moving = gone > w.gone + 1, b.column = w.column && (gone > own || b.moving), b.settled = !w.column && gone >= own - 0.5;
        w.gone = gone;
        if (b.settled && post_.kind == Post::Loading) b.here = false;
    }
}
// Where that is on the map: worked out only when somebody asks, not for every minute on the way there.
void Division::see() {
    if (post_.kind == Post::Garrison && minute_ - since_ >= kSettled && !roll_.lodges.empty()) return;      // routine() has seen to it
    for (size_t i = 0; i < walk_.size(); ++i) {
        const Walker& w = walk_[i];
        if (!w.way || w.gone <= 0 || (w.column && rails(roll_.companies[i]))) continue;
        const double own = w.way->length();
        now_[i].at = w.column && w.gone > own ? lanes_[size_t(lane_[i])].point(w.enter + w.gone - own, &now_[i].face) : w.way->point(w.gone, &now_[i].face);
        if (now_[i].settled) now_[i].face = faces_[i];
    }
    for (auto& b : now_) if (!b.men) b.here = false;            // nobody is left of it
}
// Half a day after a battle a division has sorted itself out: posts.cpp forgets what each company had left.
void Division::hear(const Unit& u) {
    if (!unit_.stood.empty() && u.stood.empty()) for (auto& b : now_) { if (!b.men) b.here = true; b.men = -1; }
    unit_ = u;
}

void Division::to(int minute) {
    if (unit_.been.empty() || now_.empty()) return;
    if (minute_ < 0) begin(minute);
    while (minute_ < minute) step(minute_ + 1);
    see();
}

void Division::ahead(int i, double metres, std::vector<Point>& out) const {
    out.clear();
    const Walker& w = walk_[size_t(i)];
    if (!w.way) return;
    const double own = w.way->length();
    auto cut = [&](const Way& y, double a, double b) { for (size_t k = 0; k < y.p.size(); ++k) if (y.at[k] > a + 1 && y.at[k] < b) out.push_back(y.p[k]); if (b > a + 1) out.push_back(y.point(b)); };
    if (w.gone < own) cut(*w.way, w.gone, std::min(own, w.gone + metres));
    const double left = metres - std::max(0.0, own - w.gone);
    if (!w.column || left <= 0) return;
    const Lane& l = lanes_[size_t(lane_[size_t(i)])];
    const double a = w.enter + std::max(0.0, w.gone - own), b = std::min(l.at.back(), a + left);
    for (size_t k = 0; k < l.legs.size(); ++k) if (l.at[k + 1] > a && l.at[k] < b) cut(*l.legs[k], std::max(0.0, a - l.at[k]), std::min(l.legs[k]->length(), b - l.at[k]));
}

// ---- By rail -------------------------------------------------------------------------------------------------
std::vector<Train> trains(Chart& chart, const Ground& g, const Unit& u, int minute) {
    std::vector<Train> out;
    auto centre = [&](int cell) { return chart.station(g.mapX(cell), g.mapY(cell)); };
    std::vector<std::pair<double, int>> at;                     // minute, square: the first train's way
    for (auto& p : u.been) {
        if (p.kind == Post::Loading) at.clear(), at.push_back({p.hour * 60.0 + p.gone * 60.0, p.cell});
        else if (p.kind == Post::Riding || p.kind == Post::Unloading) at.push_back({p.hour * 60.0, p.cell});
        else at.clear();
    }
    if (at.empty()) return out;
    const Post& last = u.been.back();
    const double now = minute - kLate - 6 - int(scramble(u.id) % 14);
    if (last.kind == Post::Loading) {                           // in the station: some way of the line on either side of it
        const Point s = centre(last.cell);
        for (int d = 0; d < 8; ++d) if (const int c = g.step(last.cell, d); c >= 0 && g.rail[size_t(last.cell)] >> d & 1) {
            auto l = chart.line(centre(c), s);
            out.push_back({0, l, l->length(), l->length()});
            break;
        }
        return out;
    }
    auto way = std::make_shared<Way>();
    std::vector<double> mark{0};
    way->add(centre(at[0].second));
    for (size_t i = 1; i < at.size(); ++i) {
        if (at[i].second != at[i - 1].second) for (const Point q : chart.line(way->p.back(), centre(at[i].second))->p) way->add(q);
        mark.push_back(way->length());
    }
    auto along = [&](double t) {
        size_t i = 1;
        while (i < at.size() && at[i].first < t) ++i;
        if (i >= at.size()) return mark.back();
        return mark[i - 1] + (mark[i] - mark[i - 1]) * std::clamp((t - at[i - 1].first) / std::max(1.0, at[i].first - at[i - 1].first), 0.0, 1.0);
    };
    double ahead = 1e18;
    for (int k = 0; k < 60; ++k) {
        const double t = now - k * 30;
        if (t < at[0].first) break;
        // They arrive, stand for half an hour, and make room for the next.
        if (at.size() > 1 && last.kind == Post::Unloading && along(t) >= mark.back() - 1 && t - 30 > at.back().first) continue;
        const double s = std::min(along(t), ahead - 900);       // a signal keeps them apart
        if (s <= 0) break;
        out.push_back({k, way, s, std::min(along(t + 1), ahead - 900)}), ahead = s;
    }
    return out;
}

// The works he has where he has settled to stay: those of concrete at which he stands, with those within a few hundred metres that stand as much; the rest of him lies in the trenches between them.
// Among old forts a garrison fights on the ramparts and has casemates to go to, four for a company, ours; in an area with new works a company or battery has one. The war knows only on which square
// they are, so half of one more.
void behindWalls(sim::Company& m, const Roll& r, bool fortress, const Group& o, Point at) {
    const bool crew = fortress && o.job != Group::Tanks && o.job != Group::Services;
    if (o.job != Group::Line && !crew) return;
    int stands = 0, posts = 0;
    if (r.concrete && o.job == Group::Line) for (auto& q : *r.concrete) if (std::fabs(q.x - at.x) < 60 && std::fabs(q.y - at.y) < 60) stands = std::max(stands, q.stands);
    if (stands) for (auto& q : *r.concrete) posts += q.stands >= stands && std::fabs(q.x - at.x) < 350 && std::fabs(q.y - at.y) < 350;
    if (!stands && crew && r.rings) for (auto& q : *r.rings) if (std::hypot(q.x - at.x, q.y - at.y) < q.reach + kCell / 2.0) stands = q.stands, posts = q.posts;
    if (stands) sim::shelter(m, stands, posts), m.wire = 1000;     // laid in peace
}

// Into a battle. Whoever stands beside works goes into them by himself, sim::Battle::garrison(). But among forts nobody knows which of them a company of the garrison has, only on which
// square it stands: it gets the nearest that are free, and they are where it is.
static void casemates(sim::Battle& b, int id, const Roll& r, const Group& o, Point at, const Campaign& c, const scenario::Scene& scene) {
    if (!r.rings || o.job == Group::Tanks || o.job == Group::Services) return;
    const sim::Company& m = b.companies[size_t(id)];
    if (std::any_of(b.bunkers.begin(), b.bunkers.end(), [&](auto& q) { return !q.gone() && q.holder < 0 && q.side == m.side && std::abs(q.x - m.x / 10) < 60 && std::abs(q.y - m.y / 10) < 60; })) return;
    for (auto& q : *r.rings) if (std::hypot(q.x - at.x, q.y - at.y) < q.reach + kCell / 2.0) {
        auto near = q.all;
        std::sort(near.begin(), near.end(), [&](auto& a, auto& z) { const double p = std::hypot(a.x - at.x, a.y - at.y), s = std::hypot(z.x - at.x, z.y - at.y); return p != s ? p < s : a.x < z.x; });
        int n = 0;
        for (auto& a : near) {
            if (n >= q.posts) break;
            sim::Bunker mine = battlefield::bunker(a, c, scene.x, scene.y, m.side);
            auto it = std::find_if(b.bunkers.begin(), b.bunkers.end(), [&](auto& p) { return p.id == mine.id; });
            if (it != b.bunkers.end()) { if (it->gone() || it->holder >= 0) continue; mine = *it; }
            const double t = n * 2.399963, d = q.posts > 1 ? 60 * std::sqrt(n + 0.5) : 0;
            mine.x = m.x / 10 + int32_t(d * std::cos(t)), mine.y = m.y / 10 + int32_t(d * std::sin(t)), mine.holder = id, mine.side = m.side, ++n;
            if (it != b.bunkers.end()) *it = mine; else b.add(std::vector<sim::Bunker>{mine});
        }
        if (n) return;
    }
}

void running(const Company& e, int16_t (&n)[sim::kKinds]) {
    if (e.tanks < 0) return;
    int full = 0, before = 0, given = 0;
    for (int16_t v : n) full += v;
    for (int16_t& v : n) before += v, v = int16_t(full ? int64_t(before) * std::min(e.tanks, full) / full - given : 0), given += v;
}

// ---- Into a battle --------------------------------------------------------------------------------------------
Division muster(Chart& chart, const Campaign& c, const Layout& l, int unit, int minute, std::vector<std::string>& notes) {
    Unit now = c.units[size_t(unit)];                           // about to fight: from where they are
    if (now.stood.empty()) while (now.been.size() > 1 && now.been.back().kind == Post::Battle) now.been.pop_back();
    Division d(chart, c.ground, unfold(l, c, unit, notes), now);
    d.to(minute);
    return d;
}
std::vector<battlefield::Share> put(Chart& chart, sim::Battle& b, const scenario::Scene& scene, const Campaign& c, const Layout& l, int index, const Aim& aim, std::vector<std::string>& notes) {
    return put(chart, b, scene, c, muster(chart, c, l, index, b.tick, notes), index, aim);
}
std::vector<battlefield::Share> put(Chart& chart, sim::Battle& b, const scenario::Scene& scene, const Campaign& c, const Division& d, int index, const Aim& aim) {
    const Unit& u = c.units[size_t(index)];
    const Type& t = c.types[size_t(u.type)];
    const Ground& g = *c.ground;
    const Roll& r = d.roll();
    const double w = b.ground.w * b.ground.cell, h = b.ground.h * b.ground.cell;
    auto in = [&](Point q, int32_t& ox, int32_t& oy) {           // inside, on dry land near by
        ox = int32_t(std::clamp(std::round(q.x - scene.x), 200.0, w - 200)), oy = int32_t(std::clamp(std::round(q.y - scene.y), 200.0, h - 200));
        for (int k = 0; k < 40; ++k) for (int e = 0; e < 8; ++e) {
            const int32_t x = ox + kDx[e] * k * 64, y = oy + kDy[e] * k * 64;
            if (x > 100 && y > 100 && x < w - 100 && y < h - 100 && (b.ground.coverAt(x, y) != sim::Water || b.ground.edge[b.ground.at(x / b.ground.cell, y / b.ground.cell)] == sim::Crossing)) { ox = x, oy = y; return; }
        }
    };
    // Where its battalions are to fight: lined up towards the foe, on its part of the square. Its companies come from where they are.
    const Point own{g.mapX(u.cell), g.mapY(u.cell)};
    Post stand = u.been.empty() ? Post{} : u.been.back();
    stand.kind = aim.attacks ? Post::Assault : Post::Line, stand.cell = u.cell;
    if (std::hypot(aim.x - own.x, aim.y - own.y) > 100) stand.facing = int8_t(int(std::lround(std::atan2(aim.y - own.y, aim.x - own.x) / 0.78539816339744831) + 8) & 7);
    const double fx = heading(stand.facing).x, fy = heading(stand.facing).y, rx = fy, ry = -fx;
    const double width = double(kCell) / stand.slots, shift = (stand.slot - (stand.slots - 1) / 2.0) * width;
    std::vector<Point> spots, centres, faces;
    Division::places(chart, g, r, stand, spots, centres, faces);
    battlefield::Share sh;                                      // the division's own, and one for each battalion lent to it
    std::vector<battlefield::Share> extra;
    sh.unit = index;
    const float have = std::clamp(float(u.men) / float(std::max(1, t.men)), 0.1f, 1.0f), armour = r.tanks ? std::clamp(float(u.tanks) / float(r.tanks), 0.0f, 1.0f) : 0.0f;
    std::map<int, int> left;                                    // men a battle left each company
    for (auto& q : u.stood) if (q.troop < 0) left[q.number] = q.men;
    std::vector<size_t> fighting;
    for (size_t i = 0; i < r.groups.size(); ++i) if (r.groups[i].troop < 0 && (r.groups[i].job == Group::Line || r.groups[i].job == Group::Tanks)) fighting.push_back(i);
    const size_t ahead = std::max<size_t>(1, aim.attacks ? (fighting.size() + 1) / 2 : (fighting.size() * 2 + 2) / 3);
    const float open = aim.attacks ? 0.0f : c.opened(u.cell, u.nation);         // what the attackers' patrols have found: the same as in Campaign::fight()
    std::vector<int> mine;
    for (size_t i = 0; i < r.groups.size(); ++i) {
        const Group& o = r.groups[i];
        if (std::none_of(o.companies.begin(), o.companies.end(), [&](int k) { return r.companies[size_t(k)].fights; })) continue;
        if (o.troop >= 0) extra.push_back({}), extra.back().unit = index, extra.back().troop = o.troop;
        battlefield::Share& share = o.troop >= 0 ? extra.back() : sh;
        const size_t rank = size_t(std::find(fighting.begin(), fighting.end(), i) - fighting.begin());
        sim::Task task{b.tick, sim::Mission::Reserve, 0, 0, 0, 0, 1500, 0};
        if (rank < fighting.size()) {
            const bool lead = aim.attacks || r.origin != stand.cell || r.stations.empty() || !(r.stations[i].width > 0) ? rank < ahead : r.stations[i].line;
            task.width = int(width * 0.92 / double(std::max<size_t>(1, lead ? ahead : 4)));
            task.mission = !aim.attacks && lead ? sim::Mission::Hold : sim::Mission::Reserve;
        } else {
            if (o.job == Group::Guns) task.mission = sim::Mission::Support, task.width = 1800;
            if (o.job == Group::Machine && !aim.attacks) task.mission = sim::Mission::Hold;
            if (o.job == Group::AntiTank && o.troop < 0 && !aim.attacks) task.mission = sim::Mission::Hold, task.width = int(width * 0.7);
        }
        sim::Battalion n;
        n.name = o.troop >= 0 ? o.name : o.name + " " + u.name, n.side = aim.side, n.delay = o.troop >= 0 ? 20 : 15, n.faceX = int32_t(fx * 1000), n.faceY = int32_t(fy * 1000);
        in(centres[i], task.x, task.y), n.rallyX = task.x, n.rallyY = task.y, task.width = std::clamp(task.width, 600, 4000);
        n.plan = {task};
        const int bn = int(b.battalions.size());
        b.battalions.push_back(n), mine.push_back(bn);
        for (int k : o.companies) {
            const Company& e = r.companies[size_t(k)];
            const Division::Body& at = d.bodies()[size_t(k)];
            const auto was = e.troop >= 0 ? left.end() : left.find(k);
            if (!e.fights || (was != left.end() && was->second <= 0)) continue;
            // Of a garrison only those whose works lie on this ground: the others stay in theirs.
            if (r.garrison && r.origin == u.cell && e.troop < 0 && (at.at.x < scene.x + 150 || at.at.y < scene.y + 150 || at.at.x > scene.x + w - 150 || at.at.y > scene.y + h - 150)) continue;
            int32_t x, y;
            in(at.at, x, y);
            const char* type = sim::types[e.type].name;
            if (rails(e)) {     // on a line it can use, else its guns fight from where it stopped
                if (b.rail.empty()) b.rail = chart.trainLine(b.ground, scene);
                if (b.rail.empty()) type = "horse artillery battery";
                else { size_t near = 0; for (size_t q = 0; q + 1 < b.rail.size(); q += 2) if (std::hypot(b.rail[q] - x, b.rail[q + 1] - y) < std::hypot(b.rail[near] - x, b.rail[near + 1] - y)) near = q; x = b.rail[near], y = b.rail[near + 1]; }
            }
            const bool dug = at.settled && !at.moving && !(u.away > 200 && e.troop < 0 && i % 3 == 2);       // quiet.cpp: a third of its battalions were at school, and come up into the open
            const int id = b.add(type, e.name, bn, x, y, c.skilled(u, sim::types[e.type].branch, e.troop >= 0 ? 540 : u.experience), !dug ? 0 : r.garrison && r.origin == u.cell && r.stations[i].line ? std::max<int>(u.dug, 800) : task.mission == sim::Mission::Hold ? int(float(u.dug) * (1 - open)) : u.dug / 3);
            if (id < 0) continue;
            sim::Company& m = b.companies[size_t(id)];
            const auto& ct = sim::types[m.type];
            m.men = m.start = int16_t(std::max(8.0f, float(m.men) * (e.troop >= 0 ? e.strength : have)));
            if (was != left.end()) m.men = m.start = int16_t(std::clamp(was->second, 8, std::max(8, ct.men)));
            for (auto& w_ : m.arms) if (w_ > 0) w_ = int16_t(std::max(1L, std::lround(float(w_) * (e.troop >= 0 ? (ct.branch == sim::Branch::Artillery ? 1.0f : e.strength) : have) * (ct.branch == sim::Branch::Artillery ? e.guns : 1.0f))));
            if (tanks(ct) && e.troop < 0) for (auto& v : m.running) v = int16_t(std::lround(float(v) * armour));
            running(e, m.running);
            if (const auto [k, part] = c.failing(u.nation, m.type); k >= 0) { const int n = std::min<int>(m.running[k], int(std::lround(float(m.running[k]) * float(part) / 1000))); m.running[k] = int16_t(m.running[k] - n), m.broken[k] = int16_t(m.broken[k] + n); }       // a new model with its faults: arsenal.cpp
            m.cohesion = int16_t(std::clamp<int>(u.cohesion, 250, 1000)), m.fatigue = u.fatigue;
            m.faceX = int32_t(at.face.x * 1000), m.faceY = int32_t(at.face.y * 1000);
            // What it has built in quiet months: posts of logs and earth that stand a field gun's shell, for as many of its companies as there are, and wire before them.
            if (const int made = c.earth.empty() || !dug || aim.attacks || e.troop >= 0 || o.job != Group::Line || m.works ? 0 : int(float(c.made(u.cell, u.nation)) * (1 - open)); made > 150 && (k * 617 + 300) % 1000 < made) sim::shelter(m, 80, 4), m.wire = int16_t(made);
            if (dug && !aim.attacks && e.troop < 0 && t.kind == Type::Fortress) casemates(b, id, r, o, at.at, c, scene);
            for (auto& a : m.ammo) a = int16_t(int(a) * std::clamp(u.ammo + 200, 200, 1000) / 1000);
            m.reserve = int16_t(int(m.reserve) * std::clamp<int>(u.ammo, 0, 1000) / 1000);
            share.companies.push_back(id), share.numbers.push_back(int16_t(e.troop >= 0 ? e.number : k)), share.men += m.men;
            if (tanks(ct)) share.tanks += m.vehiclesRunning();
            if (ct.branch == sim::Branch::Artillery) share.guns += m.arms[0];
        }
    }
    // The division's staff, with the ground it is to take or keep.
    sim::Headquarters hq;
    hq.name = u.name, hq.side = aim.side, hq.battalions = mine, hq.mission = aim.attacks ? sim::Mission::Attack : sim::Mission::Hold;
    in(aim.attacks ? Point{aim.x + rx * shift, aim.y + ry * shift} : own, hq.goalX, hq.goalY);
    hq.start = b.tick + (aim.attacks ? 90 : 0), hq.end = b.tick + 24 * 60, hq.delay = std::clamp<int>(c.nations[u.nation].planHours * 5, 25, 90), hq.look = b.tick;
    auto across = [&](double deep) {
        sim::Line line{};
        in({own.x + fx * deep - rx * width * 0.46 + rx * shift, own.y + fy * deep - ry * width * 0.46 + ry * shift}, line.x0, line.y0);
        in({own.x + fx * deep + rx * width * 0.46 + rx * shift, own.y + fy * deep + ry * width * 0.46 + ry * shift}, line.x1, line.y1);
        return line;
    };
    if (!aim.attacks) hq.lines = {across(2500), across(-200)};
    sh.hq = int(b.headquarters.size());
    for (int n : mine) b.battalions[size_t(n)].hq = sh.hq;
    b.headquarters.push_back(hq);
    b.changed(), b.garrison(true);
    // A garrison in works has one line, the one they are in, and none behind it to fall back to: whoever is sent out of concrete into a field does not come back to it.
    if (!aim.attacks && (t.kind == Type::Fortress || (r.garrison && r.origin == u.cell))) {
        double sum = 0;
        int n = 0;
        for (auto& q : b.bunkers) if (q.holder >= 0 && std::find(sh.companies.begin(), sh.companies.end(), q.holder) != sh.companies.end()) sum += (scene.x + q.x - own.x) * fx + (scene.y + q.y - own.y) * fy, ++n;
        if (n) b.headquarters[size_t(sh.hq)].lines = {across(sum / n)};
    }
    std::vector<battlefield::Share> out;
    std::erase_if(extra, [](const battlefield::Share& x) { return x.companies.empty(); });
    for (auto& x : extra) x.hq = sh.hq;
    out.push_back(std::move(sh)), out.insert(out.end(), extra.begin(), extra.end());
    return out;
}

void recognise(battlefield::Tie& t, const Campaign& c, const Layout& l, const sim::Battle& b) {
    for (auto& s : t.shares) if (s.troop < 0 && s.numbers.empty() && s.unit >= 0 && size_t(s.unit) < c.units.size()) {
        std::vector<std::string> notes;
        const Roll r = unfold(l, c, s.unit, notes);
        std::vector<uint8_t> used(r.companies.size(), 0);
        s.numbers.assign(s.companies.size(), -1);
        for (int same = 1; same >= 0; --same) for (size_t k = 0; k < s.companies.size(); ++k) for (size_t q = 0; q < used.size() && s.numbers[k] < 0; ++q) {
            const sim::Company& m = b.companies[size_t(s.companies[k])];
            const Company& o = r.companies[q];
            if (!used[q] && o.fights && o.troop < 0 && (same ? o.type == m.type : sim::types[o.type].branch == sim::types[m.type].branch)) s.numbers[k] = int16_t(q), used[q] = 1;
        }
    }
}

void leave(Campaign& c, const Layout& l, const battlefield::Tie& tie, const sim::Battle& b) {
    battlefield::Tie t = tie;
    recognise(t, c, l, b);
    for (auto& s : t.shares) if (s.unit >= 0 && size_t(s.unit) < c.units.size()) c.units[size_t(s.unit)].stood.clear();
    for (auto& s : t.shares) if (s.unit >= 0 && size_t(s.unit) < c.units.size()) for (size_t k = 0; k < s.companies.size() && k < s.numbers.size(); ++k) {
        if (s.companies[k] < 0 || size_t(s.companies[k]) >= b.companies.size() || s.numbers[k] < 0) continue;
        const sim::Company& m = b.companies[size_t(s.companies[k])];
        c.units[size_t(s.unit)].stood.push_back({s.numbers[k], int32_t(std::lround(t.x + m.x / 10.0)), int32_t(std::lround(t.y + m.y / 10.0)), int16_t(m.gone() ? 0 : std::max<int>(1, m.men)), int16_t(std::clamp(m.faceX, -1000, 1000)), int16_t(std::clamp(m.faceY, -1000, 1000)), s.troop});
    }
}

Extent extent(const Division& d) {
    Extent e{1e18, 1e18, -1e18, -1e18};
    const auto& u = d.unit();
    const double cx = d.homeX(), cy = d.homeY();                // of a garrison along thirty kilometres only those near its square count
    for (size_t i = 0; i < d.bodies().size(); ++i) if (const auto& b = d.bodies()[i]; b.here && d.roll().companies[i].fights && (u.cell < 0 || std::hypot(b.at.x - cx, b.at.y - cy) < 14e3)) e = {std::min(e.x0, b.at.x), std::min(e.y0, b.at.y), std::max(e.x1, b.at.x), std::max(e.y1, b.at.y)};
    if (e.x0 > e.x1) e = {cx - 2000, cy - 2000, cx + 2000, cy + 2000};
    return e;
}
}  // namespace deploy
