// Reads data/arsenal/*.tsv: the only part of this library that touches files. A name nobody knows is an error.
#include "arsenal.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace arsenal {
const char* const kShipKind[kShipKinds] = {"battleship", "aircraft carrier", "heavy cruiser", "light cruiser", "destroyer", "submarine", "escort"};
namespace {
struct Table {
    std::string file;
    std::vector<std::string> columns;
    std::vector<std::vector<std::string>> rows;
    std::vector<int> line;
    bool read(const std::string& path, std::string& error) {
        std::ifstream in(path);
        if (!in) return error = "cannot read " + path, false;
        file = path;
        std::string s;
        for (int n = 1; std::getline(in, s); ++n) {
            if (!s.empty() && s.back() == '\r') s.pop_back();
            if (s.empty() || s[0] == '#') continue;
            std::vector<std::string> cells;
            for (size_t at = 0;;) { const size_t e = s.find('\t', at); cells.push_back(s.substr(at, e - at)); if (e == std::string::npos) break; at = e + 1; }
            if (columns.empty()) { columns = cells; continue; }
            if (cells.size() != columns.size()) return error = path + ":" + std::to_string(n) + ": " + std::to_string(cells.size()) + " columns instead of " + std::to_string(columns.size()), false;
            rows.push_back(cells), line.push_back(n);
        }
        return true;
    }
    const std::string& at(size_t r, const char* c) const { static const std::string none; const auto i = std::find(columns.begin(), columns.end(), c); return i == columns.end() ? none : rows[r][size_t(i - columns.begin())]; }
    int number(size_t r, const char* c) const { return std::atoi(at(r, c).c_str()); }
    float real(size_t r, const char* c) const { return std::strtof(at(r, c).c_str(), nullptr); }
    int tonnes(size_t r, const char* c) const { return int(std::lround(std::strtod(at(r, c).c_str(), nullptr) * 1000)); }
    std::string where(size_t r) const { return file + ":" + std::to_string(line[r]) + ": "; }
};
bool month(const std::string& s, int& day, int otherwise) {     // YYYY-MM or a whole date; nothing: `otherwise`
    int y = 0, m = s.size() == 4 ? 7 : 1, d = 1;                // of a year alone its middle
    if (s.empty()) return day = otherwise, true;
    if (std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d) < 1 || y < 1900 || y > 1950 || m < 1 || m > 12) return false;
    return day = calendar::dayOf(y, m, d), true;
}
template <class T> const T* named(const std::vector<T>& v, std::string_view nation, std::string_view id) { for (auto& x : v) if (x.id == id && (x.nation == nation || x.nation == "*")) return &x; return nullptr; }
template <size_t N> int among(const char* const (&names)[N], const std::string& s) { for (size_t i = 0; i < N; ++i) if (s == names[i]) return int(i); return -1; }
}  // namespace

const Hull* Data::hull(std::string_view n, std::string_view id) const { return named(hulls, n, id); }
const Gun* Data::gun(std::string_view n, std::string_view id) const { return named(guns, n, id); }
const Engine* Data::engine(std::string_view n, std::string_view id) const { return named(engines, n, id); }
const Frame* Data::frame(std::string_view n, std::string_view id) const { return named(frames, n, id); }
const AeroEngine* Data::aeroOf(std::string_view n, std::string_view id) const { return named(aero, n, id); }
const ShipGun* Data::turret(std::string_view n, std::string_view name) const { for (auto& g : turrets) if (g.nation == n && g.name == name) return &g; return nullptr; }
const NavyFacts& Data::navy(std::string_view n) const { static const NavyFacts none; for (auto& f : navies) if (f.nation == n) return f; return none; }
int Data::yard(std::string_view id) const { for (size_t i = 0; i < yards.size(); ++i) if (yards[i].id == id) return int(i); return -1; }
int Data::slips(int y, int size, int day) const {
    const Yard& q = yards[size_t(y)];
    if (size < 2) return q.slips[size];
    int most = q.slips[2];
    std::vector<std::pair<int, int>> turns;                     // day, one more or one fewer
    for (auto& l : laid) if (l.yard == q.id && slipOf(l.kind, l.tons) == 2 && l.laid <= day + 180) turns.push_back({l.laid, 1}), turns.push_back({l.launched, -1});
    std::sort(turns.begin(), turns.end());
    int n = 0;
    for (auto& t : turns) if (t.first <= day + 180) most = std::max(most, n += t.second);
    return most;
}
int shipKind(std::string_view k) {
    for (int i = 0; i < kShipKinds; ++i) if (k == kShipKind[i]) return i;
    return k == "battlecruiser" ? int(Battleship) : k == "cruiser" || k == "minelaying cruiser" ? int(LightCruiser) : k == "escort carrier" ? int(Carrier) : k == "escort destroyer" || k == "torpedo boat" ? int(Destroyer) : k == "sloop" || k == "corvette" || k == "escort ship" || k == "patrol vessel" ? int(Escort) : -1;
}
const PlaneArms* Data::armsOf(std::string_view n, std::string_view id) const { return named(arms, n, id); }

bool load(const std::string& folder, Data& d, std::string& error) {
    d = {};
    constexpr int always = -(1 << 20);
    Table t;
    auto fail = [&](size_t i, const std::string& why) { return error = t.where(i) + why, false; };
    static const char* const purposes[] = {"breakthrough", "infantry", "pursuit"};
    if (!t.read(folder + "/guns.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Gun g;
        g.nation = t.at(i, "nation"), g.id = t.at(i, "id"), g.name = t.at(i, "name"), g.needs = t.at(i, "needs"), g.calibre = t.number(i, "calibre"), g.barrel = t.real(i, "barrel");
        g.pierce[0] = t.number(i, "p100"), g.pierce[1] = t.number(i, "p500"), g.pierce[2] = t.number(i, "p1000"), g.shots = t.real(i, "shots"), g.hit = t.real(i, "hit500"), g.soft = t.real(i, "soft"), g.noise = t.real(i, "noise");
        g.range = t.number(i, "range"), g.minutes = t.number(i, "minutes"), g.smoke = t.number(i, "smoke") != 0, g.shell = t.real(i, "shell"), g.velocity = t.number(i, "velocity"), g.ring = t.number(i, "ring"), g.kg = t.number(i, "kg"), g.price = t.number(i, "price");
        if (!month(t.at(i, "from"), g.from, always) || g.calibre <= 0 || g.range <= 0 || g.kg <= 0 || named(d.guns, g.nation, g.id)) return fail(i, "calibre, range, kg, from, or twice");
        d.guns.push_back(std::move(g));
    }
    t = {};
    if (!t.read(folder + "/engines.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Engine e;
        e.nation = t.at(i, "nation"), e.id = t.at(i, "id"), e.name = t.at(i, "name"), e.needs = t.at(i, "needs"), e.hp = t.number(i, "hp"), e.kg = t.number(i, "kg");
        if (!month(t.at(i, "from"), e.from, always) || e.hp <= 0 || e.kg <= 0) return fail(i, "hp, kg or from");
        d.engines.push_back(std::move(e));
    }
    t = {};
    if (!t.read(folder + "/hulls.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Hull h;
        h.nation = t.at(i, "nation"), h.id = t.at(i, "id"), h.name = t.at(i, "name"), h.vehicle = t.at(i, "vehicle"), h.design = t.at(i, "design"), h.needs = t.at(i, "needs"), h.look = t.at(i, "look"), h.casemate = t.at(i, "casemate"), h.gun = t.at(i, "gun");
        h.kg = t.tonnes(i, "tonnes"), h.bears = t.tonnes(i, "bears"), h.length = t.real(i, "length"), h.width = t.real(i, "width"), h.height = t.real(i, "height");
        h.ring = t.number(i, "ring"), h.front = t.number(i, "front"), h.side = t.number(i, "side"), h.hp = t.number(i, "hp"), h.bay = t.number(i, "bay"), h.gear = t.number(i, "gear"), h.road = t.number(i, "road"), h.cross = t.number(i, "cross");
        h.crew = t.number(i, "crew"), h.turret = t.number(i, "turret"), h.frail = t.number(i, "frail"), h.litres = t.number(i, "litres"), h.price = t.number(i, "price"), h.steel = t.number(i, "steel"), h.slope = t.number(i, "slope") != 0;
        const int p = among(purposes, t.at(i, "purpose"));
        h.purpose = uint8_t(std::max(0, p));
        if (p < 0 || !month(t.at(i, "from"), h.from, always) || h.kg <= 0 || h.bears <= 0 || h.front <= 0 || h.side <= 0 || h.hp <= 0 || h.road <= 0 || h.cross <= 0 || h.price <= 0 || !d.gun(h.nation, h.gun)) return fail(i, "a number, the purpose or the gun");
        if (std::none_of(d.engines.begin(), d.engines.end(), [&](auto& e) { return e.nation == h.nation && e.hp == h.hp; })) return fail(i, "no engine of " + std::to_string(h.hp) + " hp");
        d.hulls.push_back(std::move(h));
    }
    // Aircraft.
    static const char* const duties[] = {"fights", "escorts", "strikes", "bombs"};
    t = {};
    if (!t.read(folder + "/aero.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) { AeroEngine e{t.at(i, "nation"), t.at(i, "id"), t.at(i, "name"), t.at(i, "needs"), t.number(i, "hp"), t.number(i, "kg"), 0}; if (!month(t.at(i, "from"), e.from, always) || e.hp <= 0 || e.kg <= 0) return fail(i, "hp, kg or from"); d.aero.push_back(std::move(e)); }
    t = {};
    if (!t.read(folder + "/planearms.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) { PlaneArms a{t.at(i, "nation"), t.at(i, "id"), t.at(i, "name"), t.at(i, "needs"), t.number(i, "kg"), t.number(i, "punch"), 0, t.number(i, "price")}; if (!month(t.at(i, "from"), a.from, always) || a.kg <= 0) return fail(i, "kg or from"); d.arms.push_back(std::move(a)); }
    t = {};
    if (!t.read(folder + "/frames.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Frame f;
        f.nation = t.at(i, "nation"), f.id = t.at(i, "id"), f.name = t.at(i, "name"), f.design = t.at(i, "design"), f.needs = t.at(i, "needs"), f.engine = t.at(i, "engine"), f.gun = t.at(i, "arms");
        f.kg = t.tonnes(i, "tonnes"), f.wing = int(std::lround(t.real(i, "wing") * 10)), f.hp = t.number(i, "hp"), f.engines = t.number(i, "engines"), f.bay = t.number(i, "bay"), f.speed = t.number(i, "speed"), f.climb = int(std::lround(t.real(i, "climb") * 10)), f.reach = t.number(i, "reach"), f.bombs = t.number(i, "bombs"), f.carries = t.number(i, "carries");
        f.crew = t.number(i, "crew"), f.price = t.number(i, "price"), f.steel = t.number(i, "steel"), f.aluminium = t.number(i, "aluminium"), f.duty = among(duties, t.at(i, "duty")), f.span = t.real(i, "span"), f.length = t.real(i, "length");
        if (!month(t.at(i, "from"), f.from, always) || f.duty < 0 || f.kg <= 0 || f.wing <= 0 || f.hp <= 0 || f.speed <= 0 || f.reach <= 0 || !d.aeroOf(f.nation, f.engine) || !d.armsOf(f.nation, f.gun)) return fail(i, "a number, its duty, its engine or its guns");
        d.frames.push_back(std::move(f));
    }
    // Ships.
    static const std::pair<const char*, const char*> lands[] = {{"Germany", "DE"}, {"United Kingdom", "GB"}, {"France", "FR"}, {"Soviet Union", "SU"}, {"Italy", "IT"}, {"Spain", "ES"}};
    auto land = [&](const std::string& n) { for (auto& l : lands) if (n == l.first) return std::string(l.second); return n; };
    t = {};
    if (!t.read(folder + "/turrets.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        ShipGun g{t.at(i, "nation"), t.at(i, "name"), t.number(i, "calibre"), t.number(i, "barrels"), t.number(i, "range"), t.number(i, "tonnes")};
        if (g.calibre <= 0 || g.barrels <= 0 || g.range <= 0 || g.tonnes <= 0) return fail(i, "a number");
        d.turrets.push_back(std::move(g));
    }
    t = {};
    if (!t.read(folder + "/navies.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) d.navies.push_back({t.at(i, "nation"), t.number(i, "pace"), t.number(i, "boats"), t.number(i, "crew"), t.number(i, "destroyer_range")});
    t = {};
    if (!t.read(folder + "/treaties.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Treaty q{t.at(i, "id"), t.at(i, "name"), t.at(i, "nation"), t.at(i, "of"), t.at(i, "kind").empty() ? -1 : shipKind(t.at(i, "kind")), t.number(i, "tons"), t.number(i, "calibre")};
        q.share = t.number(i, "share");
        if (!month(t.at(i, "from"), q.from, always) || !month(t.at(i, "until"), q.until, kNever)) return fail(i, "from or until");
        d.treaties.push_back(std::move(q));
    }
    t = {};
    if (!t.read(folder + "/yards.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) d.yards.push_back({t.at(i, "id"), land(t.at(i, "nation")), t.at(i, "name"), t.at(i, "town"), {t.number(i, "great"), t.number(i, "middle"), t.number(i, "small")}, std::strtod(t.at(i, "lon").c_str(), nullptr), std::strtod(t.at(i, "lat").c_str(), nullptr)});
    t = {};
    if (!t.read(folder + "/laid.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Laid l{t.at(i, "id"), land(t.at(i, "nation")), t.at(i, "name"), t.at(i, "class"), t.at(i, "yard"), t.at(i, "source"), shipKind(t.at(i, "kind")), t.number(i, "tons")};
        l.sure = t.at(i, "confidence") == "medium";
        if (l.kind < 0 || d.yard(l.yard) < 0 || !month(t.at(i, "laid"), l.laid, kNever) || !month(t.at(i, "launched"), l.launched, kNever) || !month(t.at(i, "commissioned"), l.done, kNever)) return fail(i, "kind, yard or a day");
        d.laid.push_back(std::move(l));
    }
    std::stable_sort(d.laid.begin(), d.laid.end(), [](auto& a, auto& b) { return a.laid < b.laid; });
    t = {};
    if (!t.read(folder + "/classes.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Meant m{t.at(i, "nation"), t.at(i, "name"), {}};
        Vessel& v = m.v;
        auto n = [&](const char* c) { return t.number(i, c); };
        v.kind = shipKind(t.at(i, "kind")), v.tons = n("tons"), v.length = n("length"), v.beam = n("beam"), v.draught = int(std::lround(t.real(i, "draught") * 10)), v.knots = n("knots"), v.cruise = n("cruise"), v.range = n("range"), v.belt = n("belt"), v.deck = n("deck");
        v.guns = n("guns"), v.calibre = n("calibre"), v.reach = n("reach"), v.second = n("second"), v.secondCalibre = n("second_calibre"), v.flak = n("flak"), v.tubes = v.torpedoes = n("tubes"), v.asw = n("asw"), v.men = n("men"), v.planes = n("planes");
        if (v.kind < 0 || v.tons <= 0 || v.length <= 0 || v.knots <= 0) return fail(i, "kind, tons, length or knots");
        v.price = price(v.kind, v.tons), v.days = usualDays(d, m.nation, v.kind, v.tons), v.slip = v.days / 2;
        d.meant.push_back(std::move(m));
    }
    t = {};
    if (!t.read(folder + "/smallcraft.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Small c{t.at(i, "id"), t.at(i, "name"), t.at(i, "many"), t.number(i, "men"), t.number(i, "tonnes"), t.number(i, "lift"), t.number(i, "price"), t.number(i, "days"), 0, t.real(i, "length"), t.real(i, "beam")};
        if (!month(t.at(i, "from"), c.from, always) || c.men + c.lift <= 0 || c.price <= 0 || c.days <= 0) return fail(i, "men or lift, price, days or from");
        d.small.push_back(std::move(c));
    }
    t = {};
    if (!t.read(folder + "/shipnames.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        ShipNames n{t.at(i, "nation"), shipKind(t.at(i, "kind")), {}};
        const std::string all = t.at(i, "names");
        for (size_t a = 0;;) { const size_t e = all.find(',', a); n.names.push_back(all.substr(a, e == std::string::npos ? e : e - a)); if (e == std::string::npos) break; a = e + 1; }
        if (n.kind < 0) return fail(i, "kind");
        d.names.push_back(std::move(n));
    }
    return true;
}
}  // namespace arsenal
