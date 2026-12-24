#include "design.hpp"
#include "nation/build.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace design {
using campaign::Campaign, campaign::Country, campaign::Design, campaign::Type;
using namespace nation;
namespace {
using Table = std::vector<std::map<std::string, std::string>>;
bool read(const std::string& path, Table& out, std::string& error) {
    std::ifstream f(path);
    if (!f) return error = "cannot read " + path, false;
    std::vector<std::string> head;
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#') continue;
        std::vector<std::string> v;
        for (size_t a = 0;;) { const size_t b = l.find('\t', a); v.push_back(l.substr(a, b == l.npos ? b : b - a)); if (b == l.npos) break; a = b + 1; }
        if (head.empty()) { head = v; continue; }
        std::map<std::string, std::string> r;
        for (size_t i = 0; i < head.size() && i < v.size(); ++i) r[head[i]] = v[i];
        out.push_back(std::move(r));
    }
    return true;
}
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
bool line(Arm a) { return a == Foot || a == Wheels || a == Armour; }

// Which arm a row of a division belongs to; kArms: with its regiments, or it stays behind.
int armOf(const Kind& k, const std::string& role) {
    if (has(role, "replacement")) return -1;
    if (k.branch == "AntiAir") return AntiAir;
    if (k.branch == "Artillery" || has(role, "artillery")) return k.branch == "AntiTank" ? AntiTank : role == "regiments" || role == "brigade" ? int(kArms) : k.mm >= 140 ? Heavy : Light;
    if (has(role, "engineer")) return Engineers;
    if (has(role, "reconn") || has(role, "divisional cavalry")) return Scouts;
    if (role == "regiments" || role == "brigade") return kArms;
    if (k.branch == "AntiTank") return AntiTank;
    if (role == "division") return kArms;
    if (k.branch == "Tank" || k.branch == "Tankette") return Armour;
    return k.march >= 230 ? Wheels : Foot;
}
// How many battalions the companies of one role make: as deploy::unfold() has it.
int battalions(const std::vector<Design::Row>& rows, const std::string& role) {
    if (const size_t at = role.find('#'); at != role.npos) return std::max(1, std::atoi(role.c_str() + at + 1));         // drawn up here: it says so itself
    int total = 0, least = 1 << 20;
    for (auto& r : rows) if (r.role == role) total += r.count, least = std::min<int>(least, r.count);
    int n = least >= 2 ? least : std::max(1, total / 4);
    if (total < n * 2) n = std::max(1, (total + 1) / 3);
    return n;
}
const Kind& kindOf_(const Yard& y, const std::string& company) { static const Kind none; const auto k = y.kinds.find(company); return k == y.kinds.end() ? none : k->second; }
const std::vector<Design::Row>& rowsOf(const Yard& y, const Campaign& c, int type) {
    static const std::vector<Design::Row> none;
    const Type& t = c.types[size_t(type)];
    if (t.own >= 0) return c.designs[size_t(t.own)].rows;
    const auto it = y.rows.find(t.id);
    return it == y.rows.end() ? none : it->second;
}
// The rows of one arm. Machine guns and heavy weapons belong to the battalions whose role they share, whatever they ride on themselves.
std::vector<Design::Row> of(const Yard& y, const std::vector<Design::Row>& rows, int arm) {
    std::map<std::string, std::array<int, kArms>> in;           // [role]: companies of rifles on foot and on wheels
    auto heavy = [&](const Design::Row& r) { const std::string& b = kindOf_(y, r.company).branch; return b == "MachineGun" || b == "Artillery" || b == "ArmouredCar"; };
    for (auto& r : rows) if (const int a = armOf(kindOf_(y, r.company), r.role); a == Foot || a == Wheels) in.try_emplace(r.role).first->second[size_t(a)] += heavy(r) ? 0 : r.count;
    std::vector<Design::Row> out;
    for (auto& r : rows) {
        int a = armOf(kindOf_(y, r.company), r.role);
        if ((a == Foot || a == Wheels) && heavy(r)) if (auto& n = in[r.role]; n[Foot] != n[Wheels]) a = n[Foot] > n[Wheels] ? Foot : Wheels;
        if (a == arm) out.push_back(r);
    }
    return out;
}
Count countRows(const Yard& y, const std::vector<Design::Row>& rows) {
    Count n{};
    for (int a = 0; a < kArms; ++a) {
        const auto mine = of(y, rows, a);
        std::vector<std::string> done;                          // a role is one body of battalions, whatever companies are in it
        for (auto& r : mine) {
            if (!line(Arm(a))) { n[size_t(a)] += r.count; continue; }
            if (std::find(done.begin(), done.end(), r.role) != done.end()) continue;
            done.push_back(r.role), n[size_t(a)] += battalions(mine, r.role);
        }
    }
    return n;
}
std::vector<Design::Row> loose(const Yard& y, const std::vector<Design::Row>& rows) {
    std::vector<Design::Row> out;
    for (auto& r : rows) if (armOf(kindOf_(y, r.company), r.role) == kArms) out.push_back(r);
    return out;
}
void put(std::vector<Design::Row>& to, const Design::Row& r, int n) {
    if (n <= 0) return;
    const auto same = std::find_if(to.begin(), to.end(), [&](auto& x) { return x.company == r.company && x.role == r.role; });
    if (same != to.end()) same->count = int16_t(same->count + n); else to.push_back({r.company, r.role, int16_t(n)});
}
void add(std::vector<Design::Row>& to, const std::vector<Design::Row>& rows, int n, int of) {       // in proportion
    if (of > 0 && n > 0) for (auto& r : rows) put(to, r, std::max(1, (r.count * n * 2 + of) / (of * 2)));
}
// So many battalions, or companies, of one arm: battalions more or fewer are of the sort there is most of; companies divide as they do now, and there are exactly so many.
void arm(std::vector<Design::Row>& to, const std::vector<Design::Row>& rows, int a, int n) {
    if (n <= 0) return;
    if (!line(Arm(a))) {
        int all = 0, given = 0;
        for (auto& r : rows) all += r.count;
        std::vector<std::pair<int, size_t>> rest;
        std::vector<int> get(rows.size());
        for (size_t i = 0; i < rows.size() && all; ++i) given += get[i] = rows[i].count * n / all, rest.push_back({-(rows[i].count * n % all), i});
        std::stable_sort(rest.begin(), rest.end());
        for (size_t i = 0; given < n && !rest.empty(); ++i, ++given) ++get[rest[i % rest.size()].second];
        for (size_t i = 0; i < rows.size(); ++i) put(to, rows[i], get[i]);
        return;
    }
    std::vector<std::pair<std::string, int>> roles;
    int all = 0;
    for (auto& r : rows) if (std::none_of(roles.begin(), roles.end(), [&](auto& x) { return x.first == r.role; })) roles.push_back({r.role, battalions(rows, r.role)}), all += roles.back().second;
    const auto was = roles;
    std::stable_sort(roles.begin(), roles.end(), [](auto& x, auto& y) { return x.second > y.second; });
    if (n >= all) roles[0].second += n - all;
    else for (int less = all - n; auto& r : roles) { const int k = std::min(less, r.second); r.second -= k, less -= k; }
    for (auto& r : rows) for (auto& now : roles) if (now.first == r.role) for (auto& old : was) if (old.first == r.role && now.second > 0) put(to, {r.company, r.role.substr(0, r.role.find('#')) + "#" + std::to_string(now.second), 1}, std::max(1, (r.count * now.second * 2 + old.second) / (old.second * 2)));
}
struct Sum { double men = 0, horses = 0, lorries = 0, guns = 0, tanks = 0; int need[kKinds] = {}; };
Sum total(const Yard& y, const std::vector<Design::Row>& rows) {
    Sum s;
    for (auto& r : rows) if (!has(r.role, "replacement")) {
        const Kind& k = kindOf_(y, r.company);
        s.men += k.men * r.count, s.horses += k.horses * r.count, s.lorries += k.lorries * r.count;
        if (k.branch == "Artillery") s.guns += k.guns * r.count;
        for (int i = 0; i < kKinds; ++i) s.need[i] += k.need[i] * r.count;
    }
    return s;
}
}  // namespace

int typeOf(const Campaign& c, const Country& k, int what, int day) {
    const Data& d = *k.files->data;
    const std::string& name = d.patterns[size_t(d.coming(what, day))].name;
    int first = -1;
    for (size_t i = 0; i < c.types.size(); ++i) if (c.types[i].nation == k.nation && c.types[i].own < 0) {
        if (!name.empty() && c.types[i].id == name) return int(i);
        const auto& q = k.kinds[i];
        if (first < 0 && std::find(q.begin(), q.end(), what) != q.end()) first = int(i);
    }
    return first;
}

bool open(const std::string& oob, const Campaign& c, uint8_t nation, Yard& y, std::string& error) {
    const Country* k = c.books(nation);
    if (!k) return error = "no books", false;
    Table equipment, companies, layout;
    if (!read(oob + "/equipment.tsv", equipment, error) || !read(oob + "/company_types.tsv", companies, error) || !read(oob + "/company_layout.tsv", layout, error)) return false;
    std::map<std::string, int> kind;
    for (auto& r : equipment) kind[r["id"]] = nation::kindOf(r["kind"]);
    y = {}, y.nation = nation, y.day = c.hour / 24;
    for (auto& r : companies) {
        Kind q;
        q.branch = r["branch"], q.men = std::atoi((r["establishment"].empty() ? r["men"] : r["establishment"]).c_str()), q.horses = std::atoi(r["horses"].c_str()), q.lorries = std::atoi(r["vehicles_all"].c_str()), q.march = std::atoi(r["march"].c_str());
        q.mm = std::atoi(r["weapons"].c_str());
        if (const size_t at = r["weapons"].find(':'); at != std::string::npos && r["weapons"].find("mortar") > at) q.guns = std::atoi(r["weapons"].c_str() + at + 1);
        std::istringstream in(r["equipment"]);
        for (std::string x; in >> x;) if (const size_t at = x.find(':'); at != std::string::npos) if (const auto e = kind.find(x.substr(0, at)); e != kind.end() && e->second >= 0) q.need[e->second] += std::atoi(x.c_str() + at + 1);
        if (!q.march) q.march = q.horses || !q.lorries ? 75 : 300;
        y.kinds[r["company_type"]] = q;
    }
    for (auto& r : layout) y.rows[r["type"]].push_back({r["company_type"], r["role"], int16_t(std::atoi(r["count"].c_str()))});
    // A kind whose companies are not in the list has those of the kind that comes after it: the motorised division of 1938 those of 1939.
    const Data& d = *k->files->data;
    for (size_t i = 0; i < c.types.size(); ++i) if (const Type& t = c.types[i]; t.nation == nation && t.own < 0 && !y.rows.count(t.id)) for (int16_t q : k->kinds[i]) for (auto& p : d.patterns) if (p.type == q && !y.rows.count(t.id) && y.rows.count(p.name)) y.rows[t.id] = y.rows[p.name];
    // Of every arm the battalions of the first kind of division that has it: those that can be raised, in the order in which they are offered.
    std::vector<int> from;
    for (auto& w : wants(k->economy)) for (auto& o : w.of) if (o.kind == Work::Raise) if (const int t = typeOf(c, *k, o.what, y.day); t >= 0) from.push_back(t);
    for (size_t i = 0; i < c.types.size(); ++i) if (c.types[i].nation == nation && c.types[i].own < 0 && !k->kinds[i].empty() && !c.types[i].local && c.types[i].kind != Type::Fortress && std::any_of(c.units.begin(), c.units.end(), [&](auto& u) { return u.type == int(i); })) from.push_back(int(i));
    for (const bool wheels : {false, true}) for (int pass = 0; pass < 2; ++pass) for (int t : from) if ((pass == 1) != (c.types[size_t(t)].motorised == wheels)) {
        const auto& rows = rowsOf(y, c, t);
        const Count n = countRows(y, rows);
        for (int a = 0; a < kArms; ++a) if (Block& b = y.block[wheels][a]; !b.of && n[size_t(a)]) b.rows = of(y, rows, a), b.of = n[size_t(a)], b.type = t;
        for (const Arm a : {Foot, Wheels}) if (Block& b = y.block[wheels][a]; b.type == t && n[size_t(a)] >= n[size_t(a == Foot ? Wheels : Foot)]) b.loose = loose(y, rows);
    }
    return true;
}

Count count(const Yard& y, const Campaign& c, int type) { return countRows(y, rowsOf(y, c, type)); }
Count count(const Yard& y, const Design& d) { return countRows(y, d.rows); }
Count most(const Yard& y) {
    static constexpr Count bound = {12, 12, 6, 18, 9, 9, 6, 6, 6};             // ours: more than any division of the war had
    Count n{};
    for (int a = 0; a < kArms; ++a) n[size_t(a)] = y.block[0][a].of || y.block[1][a].of ? bound[size_t(a)] : 0;
    return n;
}
std::string wrong(const Count& n) {
    const int line = n[Foot] + n[Wheels] + n[Armour];
    if (line < 3) return "A division needs at least three battalions.";
    if (line > 15) return "One staff cannot lead more than fifteen battalions.";
    return "";
}

Design draw(const Yard& y, const Campaign& c, int type, const Count& n, const std::string& name) {
    const Country& k = *c.books(y.nation);
    const Data& d = *k.files->data;
    const Type& t = c.types[size_t(type)];
    const auto& was = rowsOf(y, c, type);
    const Count had = countRows(y, was);
    Design out;
    out.nation = y.nation, out.name = name, out.base = t.own >= 0 ? c.designs[size_t(t.own)].base : t.id;
    const bool before = t.motorised, wheels = !n[Foot] || (before && had[Foot]);         // Britain's infantry walks in the battle and has lorries for the way there
    for (int a = 0; a < kArms; ++a) {
        if (had[size_t(a)] && (wheels == before || a <= Armour || a == AntiTank || a == AntiAir)) {
            arm(out.rows, of(y, was, a), a, n[size_t(a)]);
        } else {
            arm(out.rows, y.block[wheels][a].rows, a, n[size_t(a)]);
        }
    }
    // What its regiments have for themselves, guns for the infantry most of all, goes with their battalions: those of a division that rides, if there is one that has any.
    const int now = n[Foot] + n[Wheels], then = had[Foot] + had[Wheels];
    const Block& other_ = y.block[wheels][wheels ? Wheels : Foot];
    if (wheels != before && !other_.loose.empty()) add(out.rows, other_.loose, now, other_.of); else add(out.rows, loose(y, was), now, then);
    // What does not fight, staffs and columns, grows with the division; its horses and lorries are those of a division that moves like it.
    const Sum a = total(y, was), b = total(y, out.rows);
    struct Rear { double men, horses, lorries; };
    auto rear = [&](int type_) {
        const Type& q = c.types[size_t(type_)];
        const Sum s = total(y, rowsOf(y, c, type_));
        const double f = std::max(1.0, s.men);
        return Rear{std::max(0.1, q.men / f - 1), std::max(0.0, q.horses - s.horses) / f, std::max(0.0, q.trucks - s.lorries) / f};
    };
    auto onWheels = [&](const std::vector<Design::Row>& rows) {  // how much of its line rides
        double all = 0, ride = 0;
        for (int i : {int(Foot), int(Wheels), int(Armour)}) { double m = 0; for (auto& r : of(y, rows, i)) m += kindOf_(y, r.company).men * r.count; all += m, ride += i == Foot ? 0 : m; }
        return all > 0 ? ride / all : 0;
    };
    Rear r = rear(type);
    const double w0 = onWheels(was), w1 = onWheels(out.rows);
    if (const int other = y.block[w1 > w0][w1 > w0 ? Wheels : Foot].type; other >= 0 && std::fabs(w1 - w0) > 0.01) {
        const Rear q = rear(other);
        const double part = w1 > w0 ? (w1 - w0) / (1 - w0) : (w0 - w1) / w0;
        r.horses += (q.horses - r.horses) * part, r.lorries += (q.lorries - r.lorries) * part;
    }
    out.men = int32_t(std::lround(b.men * (1 + r.men))), out.horses = int32_t(std::lround(b.horses + b.men * r.horses)), out.trucks = int32_t(std::lround(b.lorries + b.men * r.lorries));
    if (n == had) out.men = t.men, out.horses = t.horses, out.trucks = t.trucks;
    if (wheels && !t.horses) out.horses = 0;                    // no horse keeps up with lorries
    if (wheels && !before) out.horses = 0;
    // Its weapons: those of the economy's own pattern, with what the companies more or fewer carry.
    int what = -1;
    for (int16_t q : k.kinds[size_t(type)]) if (what < 0) what = q;
    const Pattern* p = &d.patterns[size_t(d.coming(what, y.day))];
    if (t.own >= 0) for (auto& q : d.patterns) if (q.name == t.id) p = &q;
    for (int i = 0; i < kKinds; ++i) out.need[i] = std::max(0, p->need[i] + b.need[i] - a.need[i]);
    out.need[Rifle] = std::max(0, out.need[Rifle] + int(((out.men - b.men) - (t.men - a.men)) * 0.7));          // the men behind have rifles too
    const int before_ = p->need[Tractor], pull = std::min(out.trucks, before == wheels && y.block[wheels][wheels ? Wheels : Foot].type >= 0 ? wheels ? 100 : 20 : before_);
    out.need[Tractor] = pull, out.need[Truck] = out.trucks - pull;
    if (!n[Armour]) for (int i = LightTank; i <= TankHunter; ++i) out.need[i] = had[Armour] ? std::max(0, b.need[i]) : p->need[i];
    int tanks = 0, old = 0;
    for (int i = LightTank; i <= TankHunter; ++i) tanks += b.need[i], old += a.need[i];
    out.tanks = std::max(0, t.tanks + tanks - old), out.guns = std::max(0, t.guns + int(b.guns - a.guns)), out.antiTank = std::max(0, t.antiTank + b.need[nation::AntiTank] - a.need[nation::AntiTank]);
    out.battalions = std::max(1, t.battalions + n[Foot] + n[Wheels] + n[Armour] - had[Foot] - had[Wheels] - had[Armour]);
    // How it moves and what the staffs take it for.
    const int riders = y.block[1][Wheels].type, walkers = y.block[0][Foot].type;
    out.motorised = wheels, out.armoured = wheels && n[Armour] >= 2;
    out.speed = wheels == before ? t.speed : wheels ? riders >= 0 ? c.types[size_t(riders)].speed : 100 : walkers >= 0 ? c.types[size_t(walkers)].speed : 28;
    out.kind = out.armoured ? Type::Panzer : wheels ? Type::Motor : before ? Type::Infantry : t.kind == Type::Panzer ? Type::Infantry : t.kind;
    // Trained as those are whose trade it learns.
    int ride = t.motorised && !t.armoured ? type : -1;
    for (size_t i = 0; i < c.types.size() && ride < 0; ++i) if (c.types[i].nation == y.nation && c.types[i].own < 0 && c.types[i].motorised && !c.types[i].armoured && c.types[i].men > 8000 && !k.kinds[i].empty()) ride = int(i);
    const int like = out.armoured ? t.armoured ? type : y.block[1][Armour].type : wheels ? ride >= 0 ? ride : riders : before ? walkers : type;
    out.what = int16_t(what);
    if (like >= 0 && !k.kinds[size_t(like)].empty()) out.what = k.kinds[size_t(like)][0];
    return out;
}
}  // namespace design

// ---- In the war ------------------------------------------------------------------------------------------------
namespace campaign {
// The types of the war, the patterns of the economy and what stands for what, anew out of the files and the designs. Files never change: a country with designs has a copy.
void Campaign::learn() {
    std::erase_if(types, [](auto& t) { return t.own >= 0; });
    auto each = [&](Country& k) {
        if (!k) return;
        k.kinds.resize(types.size());
        const auto old = k.files;
        if (k.plain) k.files = k.plain;
        if (std::any_of(designs.begin(), designs.end(), [&](auto& d) { return d.nation == k.nation && d.what >= 0; }) || std::any_of(arms.begin(), arms.end(), [&](auto& a) { return a.nation == k.nation; })) {
            if (!k.plain) k.plain = k.files;
            auto f = std::make_shared<nation::Files>(*k.plain);
            auto with = [&](const nation::Data& d) {
                auto out = std::make_shared<nation::Data>(d);
                for (size_t i = 0; i < designs.size(); ++i) if (const Design& q = designs[i]; q.nation == k.nation && q.what >= 0) {
                    nation::Pattern p;
                    p.type = q.what, p.from = 1 << 28, p.name = "own:" + std::to_string(i + 1), p.title = q.name, p.men = q.men, p.horses = q.horses, std::copy(q.need, q.need + nation::kKinds, p.need);
                    for (auto& r : q.rows) p.companies.push_back({r.company, r.count});
                    out->patterns.push_back(std::move(p));
                }
                draft(k.nation, *out);
                return out;
            };
            f->data = with(*k.plain->data);
            if (k.plain->data->war) f->data->war = with(*k.plain->data->war);
            k.files = std::move(f);
        }
        if (old != k.files) k.economy.data = old->data->war && k.economy.data == old->data->war ? k.files->data->war : std::shared_ptr<const nation::Data>(k.files->data);
    };
    each(home);
    for (auto& k : lands) each(k);
    for (size_t i = 0; i < designs.size(); ++i) {
        const Design& q = designs[i];
        Type t;
        t.name = q.name, t.id = "own:" + std::to_string(i + 1), t.own = int16_t(i), t.base = q.base, t.nation = q.nation, t.men = q.men, t.horses = q.horses, t.trucks = q.trucks, t.tanks = q.tanks, t.guns = q.guns, t.antiTank = q.antiTank, t.battalions = q.battalions, t.speed = q.speed;
        t.motorised = q.motorised, t.armoured = q.armoured, t.kind = Type::Kind(q.kind);
        types.push_back(t);
        for (Country* k : [&] { std::vector<Country*> all{&home}; for (auto& l : lands) all.push_back(&l); return all; }()) if (*k) k->kinds.push_back(k->nation == q.nation && q.what >= 0 ? std::vector<int16_t>{q.what} : std::vector<int16_t>());
    }
    invent();
}
int Campaign::draw(Design d) {
    const Country* k = books(d.nation);
    if (!k || d.name.empty() || d.rows.empty() || d.men <= 0 || d.what < 0 || size_t(d.what) >= k->files->data->types.size() || designs.size() >= 24) return -1;
    for (auto& q : designs) if (q.nation == d.nation && q.name == d.name) return -1;
    designs.push_back(std::move(d)), learn();
    return int(designs.size()) - 1;
}
int Campaign::patternOf(int design) const {
    if (design < 0 || size_t(design) >= designs.size()) return -1;
    const Country* k = books(designs[size_t(design)].nation);
    const auto& all = k->files->data->patterns;
    for (size_t i = 0; i < all.size(); ++i) if (!all[i].title.empty() && all[i].name == "own:" + std::to_string(design + 1)) return int(i);
    return -1;
}
bool Campaign::designsFit() const {
    for (auto& d : designs) {
        const Country* k = books(d.nation);
        if (d.what >= 0 && (!k || size_t(d.what) >= k->files->data->types.size())) return false;        // -1: of a country at war with itself, which has no books
        if (d.men <= 0 || d.men > 40000 || d.horses < 0 || d.trucks < 0 || d.tanks < 0 || d.guns < 0 || d.antiTank < 0 || d.speed <= 0 || d.kind > Type::Fortress || d.name.empty() || d.rows.empty()) return false;
        for (auto& r : d.rows) if (r.count <= 0 || r.count > 200) return false;
        for (int n : d.need) if (n < 0) return false;
    }
    auto sound = [](const Country& k) {
        const auto& p = k.files->data->patterns;
        for (auto& f : k.economy.formations()) if (f.pattern < 0 || size_t(f.pattern) >= p.size()) return false;
        for (auto& w : k.economy.works()) if (w.kind <= nation::Work::Turn && (w.amount < 0 || size_t(w.amount) > p.size())) return false;
        return true;
    };
    if (home && !sound(home)) return false;
    for (auto& k : lands) if (!sound(k)) return false;
    return true;
}
}  // namespace campaign
