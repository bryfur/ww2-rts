// Weapons that a country has drawn up itself (src/arsenal, docs/arsenal.md) in this war. One drawing is four things at once, each behind those of the files and for this war alone:
//   a programme of its laboratories   invent()   src/research does the rest: teams, stages, trials, faults
//   a model of its economy            draft()    what can be ordered from the day it is ready, in the place of the one it was made from
//   a vehicle of the battle           invent()   sim::equip(); carries() says which companies have it
//   what it is worth at large         Programme::gives, felt as far as it has been built (lab.built)
// Nobody has any, unless he has signed one: then everything is as it was, to the byte. Nothing here asks who is the player.
#include "campaign.hpp"
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
constexpr int kArms = 12;                                       // of one country: ours; the economy has room for sixteen more models than the fullest table
std::string own(int i) { return "own:" + std::to_string(i + 1); }
nation::Kind kindOf(const nation::Data& d, const std::string& base) { const int i = d.design(base); return i < 0 ? nation::MediumTank : d.designs[size_t(i)].kind; }
}  // namespace

void Campaign::draft(uint8_t n, nation::Data& d) const {
    for (size_t i = 0; i < arms.size() && d.designs.size() < size_t(nation::kDesigns); ++i) if (const Drawing& a = arms[i]; a.nation == n && a.sort != Drawing::Ship) {
        nation::Design g;
        g.id = own(int(i)), g.name = a.name, g.own = true, g.from = arsenal::kNever, g.kind = kindOf(d, a.base), g.shop = a.sort == Drawing::Tank ? nation::TankShop : nation::PlaneShop, g.learn = 150;
        g.price = a.sort == Drawing::Tank ? a.is.price : a.flies.price, g.steel = a.sort == Drawing::Tank ? a.is.steel : a.flies.steel, g.aluminium = a.metal;
        if (const int b = d.design(a.base); b >= 0) g.rubber = d.designs[size_t(b)].rubber;
        d.designs.push_back(std::move(g));
    }
}
int Campaign::modelOf(int arm) const {
    const Country* k = arm < 0 || size_t(arm) >= arms.size() ? nullptr : books(arms[size_t(arm)].nation);
    return k ? k->files->data->design(own(arm)) : -1;
}
int Campaign::programmeOf(int arm) const { return lab ? lab.data->programme(own(arm)) : -1; }

void Campaign::invent() {
    const bool any = std::any_of(arms.begin(), arms.end(), [](auto& a) { return a.sort != Drawing::Ship; });
    if (lab && (any || studied_)) {
        if (!studied_) studied_ = lab.data;
        auto d = std::make_shared<research::Data>(*studied_);
        std::vector<research::Programme> all;
        for (size_t i = 0; i < arms.size(); ++i) if (const Drawing& a = arms[i]; a.sort != Drawing::Ship) {
            research::Programme p;
            const bool tank = a.sort == Drawing::Tank;
            p.id = own(int(i)), p.name = a.name, p.line = a.line, p.sketch = a.sketch, p.own = science[a.nation] - 1, p.field = tank ? research::Tanks : research::Aircraft, p.designs = {p.id};
            p.days = std::max(30, tank ? a.is.days : a.flies.days), p.risk = tank ? a.is.risk : a.flies.risk, p.ripe = tank ? a.is.from : a.flies.from;
            for (auto& n : a.needs) if (const int q = d->programme(n); q >= 0) p.needs.push_back(q);
            if (tank) {
                const auto& t = a.is;
                p.shop = "tanks", p.takes = std::clamp(t.kg / 1200, 14, 44), p.wrong = t.load > 950 ? "{} of 100 stand still with torn springs and burnt brakes." : t.turret ? "{} of 100 turrets jam, or their gears give way." : "{} of 100 burn out their steering, for the whole vehicle has to turn to aim.";
                std::copy(t.pierce, t.pierce + 3, p.facts.pierce), p.facts.front = t.front, p.facts.road = t.road;
                const int w = a.worth;
                using namespace research;
                if (a.tank.purpose == arsenal::Breakthrough) p.gives = {{research::Tank, w}, {Together, w / 4}};
                else if (a.tank.purpose == arsenal::Infantry) p.gives = {{research::Tank, w * 4 / 5}, {Spread, w / 3}, {Foot, w / 12}};
                else if (a.tank.purpose == arsenal::Pursuit) p.gives = {{research::Tank, w * 4 / 5}, {Pursue, w / 2}};
                else p.gives = {{research::AntiTank, w * 3 / 4}, {research::Tank, w / 4}};
            } else {
                const auto& f = a.flies;
                p.shop = "planes", p.takes = std::clamp(f.kg / 250, 18, 60), p.wrong = "{} of 100 cannot fly: the engine overheats, or the wheels break.";
                p.facts.speed = f.speed, p.facts.reach = f.reach, p.facts.bombs = f.bombs;
                using namespace research;
                if (a.plane.duty == arsenal::Fights) p.gives = {{Fighter, a.worth}, {Warning, a.worth / 4}};
                else if (a.plane.duty == arsenal::Escorts) p.gives = {{Fighter, a.worth / 2}, {Sweep, a.worth / 2}, {research::Cover, a.worth / 2}};
                else if (a.plane.duty == arsenal::Strikes) p.gives = {{Bomber, a.worth / 2}, {Support, a.worth}};
                else p.gives = {{Bomber, a.worth}, {Rails, a.worth / 3}};
            }
            std::erase_if(p.gives, [](auto& g) { return !g.by; });
            all.push_back(std::move(p));
        }
        d->own(all), lab.data = std::move(d);
    }
    for (auto& a : arms) if (a.sort == Drawing::Tank) {
        const auto& t = a.is;
        sim::Weapon w{};
        const std::string gun = std::to_string(t.calibre) + " mm tank guns, " + a.name;
        w.name = gun.c_str(), w.range = a.range, w.soft = float(t.soft) / 10000, w.noise = float(a.noise) / 1000, w.shots = float(t.shots) / 100, w.hit500 = float(t.hit) / 1000;
        w.pierce100 = float(t.pierce[0]), w.pierce500 = float(t.pierce[1]), w.pierce1000 = float(t.pierce[2]), w.minutes = a.minutes, w.smoke = a.smoke != 0, w.shell = float(a.shell) / 1000, w.calibre = float(t.calibre), w.speed = float(a.velocity);
        const int mg = [] { for (int i = 0; i < sim::weaponCount(); ++i) if (std::string(sim::weapons[i].name) == "tank machine guns") return i; return 0; }();
        const sim::Vehicle v{a.name.c_str(), float(t.front), float(t.side), t.road, t.cross, t.crew, mg, t.pierce[0] > 0 ? 0 : -1, float(t.kg) / 1000, a.look.c_str()};
        sim::equip(v, w, nations[a.nation].name);
    }
    if (classes_ || std::any_of(arms.begin(), arms.end(), [](auto& a) { return a.sort == Drawing::Ship; })) layClasses();
    field();
}

// How many of its tanks are of its own drawing, by what its economy has given out.
void Campaign::field() {
    fielded_.clear();
    for (size_t i = 0; i < arms.size(); ++i) if (const Drawing& a = arms[i]; a.sort == Drawing::Tank) if (const Country* k = books(a.nation)) {
        const auto& d = *k->files->data;
        const int me = d.design(own(int(i)));
        int64_t all = 0;
        for (size_t j = 0; j < d.designs.size(); ++j) if (d.designs[j].kind >= nation::LightTank && d.designs[j].kind <= nation::TankHunter) all += k->economy.fielded(int(j));
        if (me >= 0 && all > 0) if (const int share = int(k->economy.fielded(me) * 1000 / all)) fielded_.push_back({a.nation, int16_t(i), share});
    }
}
// The groups get an aircraft of its own one after the other, as many as the works have sent machines for: it is theirs from then on, and they fly as far as it does.
void Campaign::rearm() {
    for (size_t i = 0; i < arms.size(); ++i) if (const Drawing& a = arms[i]; a.sort == Drawing::Plane) if (const Country* k = books(a.nation)) {
        const auto& d = *k->files->data;
        const int me = d.design(own(int(i)));
        if (me < 0 || !k->economy.fielded(me)) continue;
        auto roleOf = [](int kind) { return kind == nation::Bomber ? Role::Bomber : kind == nation::DiveBomber ? Role::Dive : Role::Fighter; };
        const Role role = roleOf(d.designs[size_t(me)].kind);
        int64_t all = 0;
        for (size_t j = 0; j < d.designs.size(); ++j) if (const int q = d.designs[j].kind; (q == nation::Fighter || q == nation::Heavyfighter || q == nation::Bomber || q == nation::DiveBomber) && roleOf(q) == role) all += k->economy.fielded(int(j));
        int many = 0, have = 0;
        for (auto& w : wings) if (w.nation == a.nation && w.role == role) ++many, have += w.plane == a.name;
        for (auto& w : wings) if (have < int(k->economy.fielded(me) * many / std::max<int64_t>(1, all)) && w.nation == a.nation && w.role == role && w.plane != a.name && std::none_of(arms.begin() + long(i) + 1, arms.end(), [&](auto& o) { return o.name == w.plane; }))
            w.plane = a.name, w.reach = int16_t(arsenal::reachOf(a.flies, role == Role::Bomber)), ++have;
    }
}
int Campaign::carries(uint8_t n, int type, const std::string& unit, int company) const {
    if (fielded_.empty() || type < 0) return type;
    uint32_t h = 2166136261u;
    for (unsigned char c : unit) h = (h ^ c) * 16777619u;
    h = (h ^ uint32_t(company + 1)) * 16777619u, h ^= h >> 15;
    int lot = int(h % 1000);                                    // always the same company, so that no more change than the works send tanks for
    for (size_t i = fielded_.size(); i-- > 0;) if (fielded_[i].nation == n) { if (lot < fielded_[i].share) { const int t = sim::typeWith(type, arms[size_t(fielded_[i].arm)].name); return t < 0 ? type : t; } lot -= fielded_[i].share; }
    return type;
}
int Campaign::armOf(uint8_t n, int type) const {
    if (arms.empty() || type < 0) return -1;
    const std::string_view name = sim::types[type].name;
    for (size_t i = 0; i < arms.size(); ++i) if (const Drawing& a = arms[i]; a.sort == Drawing::Tank && a.nation == n && name.size() > a.name.size() + 2 && name.ends_with(a.name) && name.substr(name.size() - a.name.size() - 2, 2) == ", ") return int(i);
    return -1;
}
// Those that never reached the line: of a hundred that march, more or fewer than of what it replaces; and what its trials had shown and nobody waited for, until it is mended.
std::pair<int, int> Campaign::failing(uint8_t n, int type) const {
    const int i = armOf(n, type);
    if (i < 0) return {-1, 0};
    const Drawing& a = arms[size_t(i)];
    int part = std::max(0, a.is.stands - a.usual) * 5, kind = 0;           // half of them are mended by the evening
    if (const int p = programmeOf(i); p >= 0) if (const auto* h = lab.has(science[n] - 1, p)) part += h->faults * std::max(0, research::kMends - (hour / 24 - h->day)) / research::kMends * 2 / 3;
    for (int k = 0; k < sim::kKinds; ++k) if (const int v = sim::types[type].vehicles[k].vehicle; v >= 0 && a.name == sim::vehicles[v].name) kind = k;
    return {kind, std::min(part, 700)};
}
void Campaign::proved(uint8_t n, const sim::Battle& b, int side, int cell, const std::string& where) {
    if (std::none_of(arms.begin(), arms.end(), [&](auto& a) { return a.nation == n && a.sort == Drawing::Tank && a.met < 0; })) return;
    std::map<int, std::array<int, 3>> of;                       // [arm]: there, out of action, of these before it began
    int theirs = 0;
    for (auto& m : b.companies) {
        if (int(m.side) != side) { for (int k = 0; k < sim::kKinds; ++k) theirs += m.broken[k] + m.wrecked[k]; continue; }
        const int i = armOf(n, m.type);
        if (i < 0 || arms[size_t(i)].met >= 0) continue;
        const auto [k, part] = failing(n, m.type);
        const int all = m.running[k] + m.broken[k] + m.wrecked[k], out = m.broken[k] + m.wrecked[k], fell = std::min(out, int(std::lround(float(all) * float(part) / 1000)));
        auto& q = of[i];
        q[0] += all, q[1] += out - fell, q[2] += fell;
    }
    for (auto& [i, q] : of) if (q[0] >= 5) {                    // fewer are no trial
        Drawing& a = arms[size_t(i)];
        a.met = hour, a.there = q[0], a.lost = q[1], a.failed = q[2], a.theirs = theirs, a.where = where;
        auto many = [](int v) { static const char* const w[] = {"none", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return v < 13 ? std::string(w[v]) : std::to_string(v); };
        std::string t = "The " + a.name + " in its first battle, " + where + ": " + std::to_string(q[0]) + " were there, " + many(q[1]) + (q[1] == 1 ? " was" : " were") + " lost. The enemy lost " + (theirs ? many(theirs) + (theirs == 1 ? " tank" : " tanks") : std::string("no tank")) + ".";
        if (q[2]) t += std::string(" ") + (q[2] == 1 ? "One" : q[2] < 13 ? std::string(1, char(many(q[2])[0] - 32)) + many(q[2]).substr(1) : std::to_string(q[2])) + " had broken down on the way.";
        say(Event::Note, n, cell, 2, t, true);
    }
}

// Every night, after the laboratories have done their day (study).
void Campaign::armoury() {
    if (arms.empty()) return;
    for (size_t i = 0; i < arms.size(); ++i) if (Drawing& a = arms[i]; a.sort != Drawing::Ship && science[a.nation]) {
        const int p = programmeOf(int(i)), c = science[a.nation] - 1;
        if (p < 0) continue;
        if (a.waits && c == lab.led && lab.can(c, p) == research::Can::Begin && lab.start(p)) a.waits = 0;
        if (a.waits && (lab.has(c, p) || lab.run(c, p) || lab.dropped(c, p))) a.waits = 0;
        // The troops hand in old ones for it: all of them would have it in half a year, if there were as many.
        if (lab.has(c, p)) if (Country* k = books(a.nation)) if (const int me = modelOf(int(i)); me >= 0 && k->economy.depot(me) > 0) {
            const auto& d = k->files->data->designs;
            int64_t all = 0;
            for (size_t j = 0; j < d.size(); ++j) if (d[j].kind == d[size_t(me)].kind) all += k->economy.fielded(int(j));
            k->economy.exchange(me, std::max<int64_t>(1000, all / 180));
        }
        // In the place of the one it was made from, with its halls and its steel, whatever history gives those from month to month; a third of the branch if that is little. Until he says otherwise on the page Equipment.
        if (a.instead && lab.has(c, p)) if (Country* k = books(a.nation)) {
            const auto& d = *k->files->data;
            const std::string me = "mix." + own(int(i));
            const int at = modelOf(int(i));
            if (at < 0) continue;
            if (a.instead == 2 && !k->economy.leaning(me)) { a.instead = 0; continue; }
            if (a.instead == 2 && calendar::dateOf(hour / 24).day != 1) continue;
            int64_t was = 0, all = 0;
            for (auto& o : d.designs) if (!o.own && o.shop == d.designs[size_t(at)].shop) { const int64_t v = k->economy.dial("mix." + o.id).second; all += v; if (o.id == a.base) was = v; }
            const int64_t mix = std::max<int64_t>(1, std::max(was, all / 3));
            if (a.instead == 1 && d.design(a.base) >= 0) k->economy.lean("mix." + a.base, 1, 0, 0);
            if (a.instead == 1 || k->economy.dial(me).first != mix) k->economy.lean(me, 5, 0, mix);
            a.instead = 2;
        }
    }
    field(), rearm();
}

// The best tank that others have, as far as its laboratories have heard: friends' do not count. What they know of its sides is what most tanks have.
int Campaign::known_of(uint8_t n, arsenal::Foe& f, int* whose) const {
    if (!lab || !science[n]) return -1;
    const int c = science[n] - 1;
    int best = -1, most = 0, by = -1;
    for (int o = 0; o < int(lab.data->countries.size()); ++o) if (o != c && !lab.friends(c, o)) for (auto& h : lab.haves(o)) if (c != lab.led || lab.knows(o, h.programme)) if (const auto& P = lab.data->programmes[size_t(h.programme)]; P.field == research::Tanks) {
        const auto& q = lab.facts(o, h.programme);
        if (const int v = q.front + q.pierce[1]; q.front && q.pierce[1] && v > most) most = v, best = h.programme, by = o;
    }
    if (best < 0) return -1;
    const auto& q = lab.facts(by, best);
    f = {lab.title(by, best), {q.pierce[0], q.pierce[1], q.pierce[2]}, q.front, q.front * 6 / 10};
    if (whose) *whose = by;
    return best;
}
std::string Campaign::named(uint8_t n, const std::string& wish) const {
    const Country* k = books(n);
    auto taken = [&](const std::string& s) {
        if (std::any_of(arms.begin(), arms.end(), [&](auto& a) { return a.name == s; })) return true;
        for (int i = 0; i < sim::weaponCount(); ++i) if (s == sim::weapons[i].name) return true;
        return k && std::any_of(k->files->data->designs.begin(), k->files->data->designs.end(), [&](auto& d) { return d.name == s; });
    };
    if (!taken(wish)) return wish;
    for (int i = 2;; ++i) if (const std::string s = wish + " " + std::string(1, char('A' + (i - 1) % 26)); !taken(s) || i > 27) return s;
}
int Campaign::sign(Drawing a) {
    const Country* k = books(a.nation);
    if (a.name.empty() || a.name.size() > 40 || !a.nation || size_t(a.nation) >= nations.size()) return -1;
    if (std::count_if(arms.begin(), arms.end(), [&](auto& o) { return o.nation == a.nation && o.sort != Drawing::Ship; }) >= kArms) return -1;
    if (k && k->files->data->designs.size() >= size_t(nation::kDesigns)) return -1;
    a.name = named(a.nation, a.name), a.signedOn = hour / 24;
    arms.push_back(std::move(a)), learn(), armoury(), outfit();
    return int(arms.size()) - 1;
}
}  // namespace campaign
