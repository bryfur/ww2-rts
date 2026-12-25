// A state splits in two, both fight, one is left: docs/civil-war.md. One rule for every country. Who goes with whom is in the tables of data/split where somebody has looked it up, and else decided here,
// division by division. Nothing in this file names a country, a day or a place.
#include "campaign.hpp"
#include "kin.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <type_traits>

namespace campaign {
namespace {
constexpr int kSides_ = 280, kCorps = 281, kShips = 282, kDoubts = 283;        // which throws are whose: Campaign::unit
constexpr double kNearTown = 60e3;                              // metres: so far a garrison counts for a town
std::string upper(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
}

// ---- Who goes with whom, where no table says it ----------------------------------------------------------------------------
// Each division throws once. The nearer it lies to the seat of the government the likelier it stays, the firmer the state the likelier too; three in four do as their corps does.
static std::vector<uint8_t> bySide(const Campaign& c, uint8_t a, const Schism* row, const std::function<float(int, int)>& luck) {
    std::vector<uint8_t> out(c.units.size());
    const int home = c.seat(a), p = c.cabinets ? c.cabinets.power[a] : -1;
    const double firm = p >= 0 ? c.cabinets.data->powers[size_t(p)].will : 25;
    std::map<int, uint8_t> corps;
    for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == a && !u.gone_()) {
        const double far = home >= 0 && u.cell >= 0 ? c.ground->metres(home, u.cell) / 1000 : 300;
        const double stays = std::clamp((row && row->stays ? row->stays / 100.0 : 0.45 + firm / 300) + 0.25 * std::exp(-far / 150), 0.3, 0.95);
        if (row && std::any_of(row->never.begin(), row->never.end(), [&](auto& w) { return u.name.starts_with(w); })) { out[i] = 1; continue; }
        const auto of = corps.find(u.hq);
        const uint8_t own = luck(int(i), kSides_) > stays;
        out[i] = of != corps.end() && luck(int(i), kCorps) < 0.75f ? of->second : own;
        corps.try_emplace(u.hq, out[i]);
    }
    return out;
}

int Campaign::formOf(const Split& s, int side, const std::string& id) const {
    const Schism* row = rowOf(s);
    if (row && s.kinds >= 0) for (size_t k = 0; k < row->kinds.size(); ++k) if (row->kinds[k].side == side && row->kinds[k].id == id) for (size_t t = 0; t < types.size(); ++t) if (types[t].own == s.kinds + int(k)) return int(t);
    return -1;
}

// A garrison that has gone over: its kind and its staff on that side.
void Schism::Force::turns(const Schism& row, const Ground& g) {
    side ^= 1;
    const bool walls = std::any_of(row.kinds.begin(), row.kinds.end(), [&](auto& k) { return k.id == kind && k.design.kind == Type::Fortress; });
    for (auto& k : row.kinds) if (k.side == side && (walls ? k.design.kind == Type::Fortress : k.from == 0)) kind = k.id;
    skill = 0, commander.clear();
    double far = 1e18;
    for (auto& t : row.staffs) if (t.side == side && t.id != "high" && t.cell >= 0) if (const double m = g.metres(t.cell, cell); m < far) far = m, staff = t.id;
}
int Campaign::leash(const Unit& u) const {
    if (splits.empty() || u.camp < 0) return 0;
    const Split* s = splitOf(u.nation);
    const Schism* row = s ? rowOf(*s) : nullptr;
    const int own = row && s->kinds >= 0 ? types[size_t(u.type)].own - s->kinds : -1;
    return own >= 0 && size_t(own) < row->kinds.size() ? row->kinds[size_t(own)].reach : 0;
}
// Where whoever lives on the town behind him goes when he is sent to `cell`: there, or, if his column has lorries, as near to it as he gets, from town to town. -1: he stays.
int Campaign::asFar(const Unit& u, int cell) const {
    const int far = leash(u), whole = ground->apart(cell, u.camp);
    if (!far || whole <= std::max(far, ground->apart(u.cell, u.camp))) return cell;
    const Type& t = types[size_t(u.type)];
    if (t.men >= Schism::kDivision) {                           // it goes on by the same way, as far as its carts bring bread and shells up from the railway; next week from there
        for (int k = far; k > 0; --k) {
            const int x = ground->x(u.camp) + (ground->x(cell) - ground->x(u.camp)) * k / whole, y = ground->y(u.camp) + (ground->y(cell) - ground->y(u.camp)) * k / whole, c = y * ground->w + x;
            if (ground->land[size_t(c)] && ground->byLand(c, u.cell) && ground->apart(c, cell) < ground->apart(u.cell, cell)) return c;
        }
        return -1;
    }
    if (t.speed < Schism::kLorries) return -1;                  // on foot nobody leaves his province
    int to = -1, best = ground->apart(u.cell, cell) - 2;
    for (auto& q : rowOf(*splitOf(u.nation))->towns) if (ground->apart(q.cell, u.camp) <= far && ground->byLand(q.cell, u.cell)) if (const int d = ground->apart(q.cell, cell); d < best) best = d, to = q.cell;
    return to;
}
void Campaign::sways(uint8_t n, const std::string& what, int size) {
    Split* s = nullptr;
    for (auto& k : splits) if (k.runs() && k.side(n) >= 0) s = &k;
    Split::Chest* q = s ? &s->chest[s->side(n)] : nullptr;
    auto add = [&](auto& v, int low, int high) { v = std::remove_reference_t<decltype(v)>(std::clamp<int>(int(v) + size, low, high)); };
    if (what == "loyal") add(eve.loyal, -60, 60);               // once they have chosen it is of no use any more
    else if (what == "men") { if (q) add(q->men, 0, 1 << 28); else add(eve.men, 0, 200000); }
    else if (what == "guns") { if (q) add(q->guns, 0, 100000); else add(eve.guns, 0, 5000); }
    else if (what == "militia") { if (q) add(q->militia, -20, 60); else add(eve.militia, -20, 60); }
    else if (what == "gold") { if (q) add(q->gold, 0, 100000); else add(eve.gold, -100000, 100000); }
    else if (what == "theirs") { if (s) add(s->chest[1 - s->side(n)].men, 0, 1 << 28); }
    else if (what == "hours") { if (q) nations[n].planHours = int8_t(std::clamp(nations[n].planHours + size, 6, 100)); else add(eve.hours, -20, 40); }
    else if (what == "skill") { if (q) nations[n].skill = int8_t(std::clamp(nations[n].skill + size, -60, 60)); else add(eve.skill, -30, 30); }
}

// ---- Its player, and how it speaks -----------------------------------------------------------------------------------------
// On the first days he may lead the others. From then on that is his country, with its staffs, its files and its government; the old one is led like everybody else.
void Campaign::choose(bool other) {
    for (Split& s : splits) if (choice() == &s) {
        s.asked = 1;
        if (!other) return;
        const bool waited = waits;
        setWaits(false);
        for (Hq& q : hqs) if (q.nation == player) q.held = q.asks = q.runs = false, q.orderIn = -1;
        for (Unit& u : units) if (u.nation == player) u.held = u.told = u.nextTold = false;
        player = s.half[1];
        if (cabinets) cabinets.states.player = cabinets.power[player];
        lab.led = science[player] - 1;
        setWaits(waited);
        rebuild();
        return;
    }
}
int Campaign::speechDay(uint8_t n, int day) const {
    if (schisms) for (auto& r : *schisms) if (r.likeFrom > 0 && start / 24 < r.likeFrom) {
        const Split* s = nullptr;
        for (auto& k : splits) if (k.id == r.id) s = &k;
        if (s ? s->half[0] != n && s->half[1] != n : nations[n].name != r.country) continue;
        const bool others = s && (n == s->half[1] || s->won == 1);
        return others ? std::max(day, int(r.likeFrom)) : std::min(day, int(r.likeFrom) - 1);
    }
    // And where a government comes only for a reason (leaders.tsv, needs): the words of its days if it is there, those of the days before it if it is not.
    if (const int p = cabinets ? cabinets.power[n] : -1; p >= 0) {
        const auto* now = cabinets.states.successor(p);
        for (auto& l : cabinets.data->leaders) if (l.power == p && !l.needs.empty() && l.from > 0) {
            int last = l.from - 1;                              // of the old one: a day or two may lie between them, in which half of the offices have changed hands
            for (auto& o : cabinets.data->leaders) if (o.power == p && o.needs.empty() && o.until < l.from && o.until > l.from - 10) last = std::min(last, int(o.until));
            day = &l == now ? std::max(day, l.from) : now && now->from >= l.from ? day : std::min(day, last);
        }
    }
    return day;
}
void Campaign::eras() const {
    kin::eras().clear();
    if (schisms) for (auto& r : *schisms) if (r.likeFrom > 0 && start / 24 < r.likeFrom) {
        bool won = false;
        for (auto& k : splits) won |= k.id == r.id && k.won == 1;
        kin::eras().push_back({r.country, won ? int(r.likeFrom) : -1, won ? 1 << 28 : int(r.likeFrom) - 1});
    }
}

// What follows from a split and is in no file.
void Campaign::renamed(const Split& s) {
    if (const Schism* row = rowOf(s); row && row->tabled()) planOfFiles[s.half[0]] = int8_t(row->hours[!s.runs() && s.won == 1]);        // what its laboratories make of its staffs begins there: lab.cpp
    if (sea) { auto book = std::make_shared<navy::Book>(*sea.book); const size_t a = s.half[0], b = s.half[1]; if (b < book->nations.size()) book->nations[b] = s.name; if (std::max(a, b) < book->conduct.size()) book->conduct[b] = book->conduct[a]; book->lift[b] = book->lift[a] / 3; sea.reread(std::move(book)); }
}

int Campaign::split(uint8_t a, const Schism* row, const std::string& text, std::string* why) {
    const Ground& g = *ground;
    auto no = [&](const char* t) { if (why) *why = t; return -1; };
    if (!a || nations[a].name.empty() || nations[a].fallen || splitOf(a)) return no("that country cannot split today");
    uint8_t b = 0;
    for (int i = kFar - 1; i > 0 && !b; --i) if (nations[size_t(i)].name.empty()) b = uint8_t(i);
    if (!b) return no("there is no number left for another country");
    if (cabinets && (cabinets.power[a] < 0 || !states::roomFor(*cabinets.data))) return no("there is no room for another government");
    const int today = hour / 24;
    const bool tabled = row && row->tabled();
    Split s;
    s.id = row ? row->id : "", s.half[0] = a, s.half[1] = b, s.since = today, s.before = planOfFiles[a];
    s.name = row ? row->other : "The other " + nations[a].name, s.adjective = row ? row->adjective : adjective(a);

    // A government of its own.
    if (cabinets) {
        states::Data::Rift r;
        const auto& old = cabinets.data->powers[size_t(cabinets.power[a])];
        r.id = row ? row->power : old.id + "2", r.name = s.name, r.leader = row ? row->leader : "", r.since = today, r.of = cabinets.power[a], r.will = row ? row->will[1] : std::max(40, old.will), r.stays = row ? row->will[0] : std::max(40, old.will), r.price = row ? row->price : 25, r.regime = row && row->regime;
        for (int n = 2; cabinets.data->power(r.id) >= 0; ++n) r.id = old.id + std::to_string(n);
        if ((s.power = int8_t(cabinets.states.divide(r))) < 0) return no("there is no room for another government");
        cabinets.data = cabinets.states.data, cabinets.nation.resize(cabinets.data->powers.size(), 0), cabinets.nation[size_t(s.power)] = b, cabinets.power[b] = s.power, cabinets.gives.resize(cabinets.data->questions.size());
    }
    Nation &A = nations[a], &B = nations[b];
    B = Nation{};
    B.name = s.name, B.skill = A.skill, B.planHours = A.planHours, B.boldness = A.boldness, B.replace = A.replace;
    if (tabled) A.planHours = int8_t(row->hours[0]), B.planHours = int8_t(row->hours[1]), A.boldness = int16_t(row->bold[0]), B.boldness = int16_t(row->bold[1]), A.skill = int8_t(row->skill[0]), B.skill = int8_t(row->skill[1]);
    for (Nation* n : {&A, &B}) n->replace = std::max<int16_t>(n->replace, 150);         // of what lies in the depots: levy.cpp

    // Whose each unit is, by the rule; by the tables they are dissolved below.
    std::vector<uint8_t> goes;
    if (!tabled) goes = bySide(*this, a, row, [&](int who, int what) { return unit(who, what); });
    // The land follows its towns: each square the nearest, over land, those that count for little from twice as far.
    struct Pull { int cell; uint8_t side; double reach; };
    std::vector<Pull> pulls;
    // A town that hung on some hours goes the other way in some wars, and with it all that shares its fate.
    std::map<std::string, bool> other_;
    if (row) for (size_t k = 0; k < row->towns.size(); ++k) if (const auto& t = row->towns[k]; t.doubt > 0) other_[t.name] = unit(int(k), kDoubts) * 100 < float(std::clamp(t.doubt + (t.side ? eve.loyal : -eve.loyal), 0, 90));
    auto turned = [&](const std::string& town) { if (const auto o = other_.find(town); o != other_.end()) return o->second; if (row) for (auto& t : row->towns) if (t.name == town && !t.with.empty()) if (const auto o = other_.find(t.with); o != other_.end()) return o->second; return false; };
    if (tabled) for (auto& t : row->towns) pulls.push_back({t.cell, uint8_t(t.side ^ int(turned(t.name))), double(t.reach)});
    else for (auto& t : g.cities) if (law[size_t(t.cell)] == a && !t.suburb && t.people >= 20) {
        double w[2] = {};
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == a && !u.gone_() && u.cell >= 0) if (const double m = g.metres(u.cell, t.cell); m < kNearTown) w[goes[i]] += u.men / (1 + m / 15e3);
        if (w[0] + w[1] <= 0 && !t.capital && t.people < 100) continue;           // a small one goes with the next that counts
        // Where no troops stand the offices and the police obey whoever sits in the capital, or do not: a throw for each town, by the same odds as for a division.
        const bool own = t.capital || (w[0] + w[1] > 0 ? w[0] >= w[1] : unit(int(&t - g.cities.data()), kDoubts) * 100 < float(row && row->stays ? row->stays : 70));
        pulls.push_back({t.cell, uint8_t(!own), 1});
    }
    if (parted.size() != g.size()) parted.assign(g.size(), 0);
    int have[2] = {};
    for (int c = 0; c < int(g.size()); ++c) if (owner[size_t(c)] == a || (g.land[size_t(c)] && law[size_t(c)] == a)) {        // the water off a coast has an owner too: whoever has the coast walks ashore from it otherwise
        double near = 1e18;
        int side = 0;
        for (auto& t : pulls) { const double m = (g.metres(c, t.cell) + 2000) / t.reach + (g.byLand(c, t.cell) ? 0 : 1e6); if (m < near) near = m, side = t.side; }
        if (g.land[size_t(c)] && (law[size_t(c)] == a || !law[size_t(c)])) parted[size_t(c)] = s.half[side], ++have[side];       // what it holds of others is not its own on either side
        if (owner[size_t(c)] == a) owner[size_t(c)] = s.half[side];
    }
    ++version, rights();

    // The army.
    const auto staff = [&](uint8_t n, const std::string& id, const std::string& name, const std::string& leader, int level, int parent, int cell) { Hq q; q.id = "split:" + s.id + ":" + id, q.name = name, q.commander = leader, q.nation = n, q.level = uint8_t(level), q.parent = int16_t(parent), q.stance = Stance::Hold, q.cell = cell, q.until = hour, q.hold = hour; hqs.push_back(std::move(q)); return int(hqs.size()) - 1; };
    int top[2] = {-1, -1};
    for (size_t h = 0; h < hqs.size() && top[0] < 0; ++h) if (hqs[h].nation == a && hqs[h].parent < 0 && hqs[h].level >= 3) top[0] = int(h);
    std::erase_if(resolves, [&](auto& r) { return r.nation == a; }), std::erase_if(deployments, [&](auto& d) { return d.nation == a; }), std::erase_if(exercises, [&](auto& e) { return !e.units.empty() && units[size_t(e.units[0])].nation == a; });
    std::erase_if(ledger, [&](auto& k) { return k.nation == a; });
    if (tabled) {
        s.kinds = int16_t(designs.size());
        for (auto& k : row->kinds) { Design d = k.design; d.nation = s.half[k.side], d.base = "split:" + k.id; designs.push_back(std::move(d)); }
        learn();
        int64_t had = 0;
        for (Unit& u : units) if (u.nation == a && !u.gone_() && u.state != State::Away) had += u.men;
        const double scale = std::clamp(row->army ? double(had) / double(row->army) : 1.0, 0.3, 2.0);
        for (Unit& u : units) if (u.nation == a && !u.gone_() && u.state != State::Away) { A.start -= u.start; disband(u); }
        for (Hq& q : hqs) if (q.nation == a && q.level < 3) q.stance = Stance::Stand, q.legs.clear(), q.plan = Hq::None, q.objective = -1, q.options.clear(), q.level = 0, q.cell = -1;       // nobody is under it any more, and nobody will be
        std::map<std::pair<int, std::string>, int> at_;
        for (auto& t : row->staffs) {
            int& k = at_[{t.side, t.id}];
            if (top[t.side] >= 0 && t.id == "high") { k = top[t.side]; continue; }
            k = staff(s.half[t.side], std::to_string(t.side) + "." + t.id, t.name, t.leader, top[t.side] < 0 ? 3 : 2, top[t.side], t.cell);
            if (top[t.side] < 0) top[t.side] = k;
        }
        rebuild();                                              // whoever is gone holds no place any more
        for (size_t k = 0; k < row->forces.size(); ++k) {
            Schism::Force f = row->forces[k];
            if (turned(f.place)) {                              // the same men, under the other flag and the nearest of its staffs
                f.turns(*row, g);
            }
            const uint8_t n = s.half[f.side];
            const int type = formOf(s, f.side, f.kind);
            int cell = -1;
            for (int r = 0; r < 12 && cell < 0; ++r) for (int y = -r; y <= r && cell < 0; ++y) for (int x = -r; x <= r && cell < 0; ++x) if (std::max(std::abs(x), std::abs(y)) == r) if (const int qx = g.x(f.cell) + x, qy = g.y(f.cell) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) if (const int q = qy * g.w + qx; g.land[size_t(q)] && owner[size_t(q)] == n && at(q).size() < 3) cell = q;
            if (type < 0 || cell < 0) continue;
            const Type& t = types[size_t(type)];
            Unit u;
            u.id = "split:" + s.id + ":" + std::to_string(k), u.name = f.name, u.nation = n, u.type = int16_t(type), u.hq = int16_t(at_[{f.side, f.staff}]);
            u.men = int32_t(std::lround(f.men * scale)) + f.volunteers, u.start = std::max(t.men, u.men), u.guns = f.guns, u.tanks = f.tanks;
            for (auto& kd : row->kinds) if (kd.side == f.side && kd.id == f.kind) u.experience = f.skill ? f.skill : kd.skill;
            u.cell = u.target = cell, u.state = State::Ready, u.mission = Mission::Hold, u.ready = hour, u.dug = t.kind == Type::Fortress ? 700 : 100, u.cohesion = 900;
            u.camp = cell;
            if (f.holds || t.kind == Type::Fortress) u.detached = hour + (f.holds ? f.holds : 3650) * 24;
            nations[n].start += u.start;
            units.push_back(std::move(u)), put(int(units.size()) - 1, cell);
        }
        // Who led there, by the tables of the commanders (people.cpp), where men lead at all in this war.
        if (persons) {
            for (auto& t : row->staffs) if (const auto k = at_.find({t.side, t.id}); !t.commander.empty() && k != at_.end()) installs(t.commander, k->second);
            for (size_t k = 0; k < row->forces.size(); ++k) if (const auto& f = row->forces[k]; !f.commander.empty() && !turned(f.place)) for (size_t i = units.size(); i--;) if (units[i].id == "split:" + s.id + ":" + std::to_string(k)) { installs(f.commander, -1, int(i)); break; }
        }
        s.chest[0].militia = eve.militia;
        A.planHours = int8_t(std::clamp(A.planHours + eve.hours, 6, 100)), A.skill = int8_t(std::clamp(A.skill + eve.skill, -60, 60));
        for (int k : {0, 1}) s.chest[k].men = row->men[k], s.chest[k].guns = row->guns[k], s.chest[k].gold = row->gold[k];
        s.chest[0].men += eve.men, s.chest[0].guns += eve.guns, s.chest[0].gold = std::max(0, s.chest[0].gold + eve.gold);
        s.aided.assign(row->aid.size(), -1), s.foreign.assign(row->aid.size(), -1);
        // What its general staff would have raised in history came out of this war: here the war decides what there is.
        grown.resize(growth.size(), -1);
        for (size_t k = 0; k < growth.size(); ++k) if (growth[k].unit.nation == a && growth[k].wave < 0) grown[k] = -2;
    } else {
        top[1] = staff(b, "1.high", "Provisional High Command", "", 3, -1, seat(b));
        if (row) for (int k : {0, 1}) s.chest[k].men = row->men[k], s.chest[k].guns = row->guns[k], s.chest[k].gold = row->gold[k];
        std::map<int, int> twin;                                // for each staff that has lost somebody one like it on the other side
        for (size_t i = 0; i < goes.size(); ++i) if (Unit& u = units[i]; goes[i] && u.nation == a && !u.gone_()) {
            const int h = u.hq;
            if (h >= 0 && !twin.count(h)) { const Hq was_ = hqs[size_t(h)]; twin[h] = staff(b, "1." + std::to_string(h), was_.name, "", std::max<int>(2, was_.level) == 3 ? 2 : std::max<int>(1, was_.level), top[1], u.cell); if (hqs[size_t(twin[h])].level == 1) hqs[size_t(twin[h])].level = 2; }
            A.start -= u.start, B.start += u.start;
            u.nation = b, u.hq = int16_t(h >= 0 ? twin[h] : top[1]), u.origin = -1, u.held = u.told = u.nextTold = false, u.post = -1, u.spare = u.goes = false, u.mission = Mission::Hold, u.target = u.cell, u.assault = u.nextTarget = -1, u.path.clear();
        }
        for (Unit& u : units) if ((u.nation == a || u.nation == b) && !u.gone_() && u.inField() && owner[size_t(u.cell)] != u.nation && splitOf(a) == nullptr) goHome(u);
    }
    A.fallen = B.fallen = false;
    for (int k : {0, 1}) nations[s.half[k]].start = std::max(nations[s.half[k]].start, 1);
    splits.push_back(s);
    Split& S = splits.back();
    divideAir(S, row), divideShips(S, row), renamed(S);

    // Both at war with each other, and with nobody else for it: those who had given the old state their word are not bound by what it does to itself.
    known.resize(kNations);
    for (int k : {0, 1}) {
        Nation& n = nations[s.half[k]];
        if (!n.foes) n.warSince = hour;
        n.foes.add(s.half[1 - k]), n.friends.drop(s.half[1 - k]);
    }
    // Whoever was at war with the government that has been overthrown is at war with what is left of it.
    if (row && row->regime) {
        B.warSince = A.warSince;
        for (int o : A.foes) if (o != b && !nations[size_t(o)].fallen) B.foes.add(o), nations[size_t(o)].foes.add(b);
        S.asked = 1;
    }
    for (auto& k : known) if (!k.empty()) { k.resize(units.size()); if (tabled) for (size_t i = 0; i < units.size(); ++i) if (units[i].nation == a && units[i].state == State::Disbanded && units[i].endHour == hour) k[i] = {}; }       // the army of peace that stood in everybody's files is no more
    for (int k : {0, 1}) if (auto& f = known[s.half[k]]; f.size() != units.size()) f.assign(units.size(), {});
    rebuild();
    peacetime(a, b), peacetime(b, a);                           // they were one army last week
    const std::string head = text.empty() ? upper(nations[b].name) + " rises against its government" : text;
    say(Event::War, b, seat(b), 3, head).other = a;
    outbreak(b, a, true);
    outbreak(a, b, true);                                       // both begin to move: nobody had a plan for this
    rebuild();
    return int(splits.size()) - 1;
}

void Campaign::divideAir(Split& s, const Schism* row) {
    const uint8_t a = s.half[0], b = s.half[1];
    int command = -1;
    for (Wing& w : wings) if (w.nation == a && w.planes > 0) {
        const uint8_t field = w.cell >= 0 ? owner[size_t(w.cell)] : a;
        int side = field == b, share = 80;
        if (row) if (const auto t = row->wings.find(w.name); t != row->wings.end()) side = t->second.first, share = t->second.second;
        w.ready = int16_t(w.ready * share / 100), w.planes = int16_t(std::max<int>(w.ready, w.planes * share / 100)), w.zone = -1, w.sortie = Sortie::Rest;
        if (side) {
            if (command < 0) command = raiseAir(b, "Air Force of " + nations[b].name);
            w.nation = b, w.air = int16_t(command);
        }
        if (w.cell < 0 || owner[size_t(w.cell)] != w.nation) if (const int to = safeField(w.nation, w.cell, false); to >= 0) w.cell = to;
    }
}

void Campaign::divideShips(const Split& s, const Schism* row) {
    if (!sea) return;
    const uint8_t a = s.half[0], b = s.half[1];
    std::vector<uint8_t> go(sea.ships.size());
    for (size_t i = 0; i < sea.ships.size(); ++i) if (const navy::Ship& q = sea.ships[i]; q.nation == a && !q.gone()) {
        bool other = false;
        if (q.home >= 0) if (const auto& p = sea.book->ports[size_t(q.home)]; !p.station) if (const int c = ground->cellAt(p.at.x, p.at.y); c >= 0) for (int d = -1; d < 8 && !other; ++d) if (const int o = d < 0 ? c : ground->step(c, d); o >= 0) other = owner[size_t(o)] == b;
        if (row && row->tabled()) { if (const auto t = row->ships.find(q.name); t != row->ships.end()) other = t->second.first; }
        else if (unit(int(i), kShips) < 0.25f) other = !other;
        go[i] = other;
    }
    sea.secede(go, b);
    if (row) for (size_t i = 0; i < sea.ships.size(); ++i) if (const navy::Ship& q = sea.ships[i]; (q.nation == a || q.nation == b) && !q.gone() && q.state != navy::State::Building) if (const auto t = row->ships.find(q.name); t != row->ships.end() && t->second.second > 0) sea.layUp(int(i), hour + t->second.second * 24);
}

// A field of that country: the nearest to `from`, or with `front` one that the enemy is near, but not too near.
int32_t Campaign::safeField(uint8_t n, int from, bool front) const {
    int best = -1;
    double v = 1e18;
    for (auto& f : ground->fields) if (f.cell >= 0 && owner[size_t(f.cell)] == n && !hostileNear(f.cell, n)) {
        double m = from >= 0 ? ground->metres(f.cell, from) : 0;
        if (front) { m = 1e9; for (auto& u : units) if (!u.gone_() && u.inField() && enemies(n, u.nation)) m = std::min(m, std::fabs(ground->metres(u.cell, f.cell) - 80e3)); }
        if (m < v) v = m, best = f.cell;
    }
    return best;
}

std::string Campaign::formation(uint8_t n) const {
    if (splits.empty() || !splitOf(n)) return "division";
    int small = 0, all = 0;
    for (auto& u : units) if (u.nation == n && !u.gone_() && types[size_t(u.type)].kind != Type::Fortress) ++all, small += types[size_t(u.type)].men < 7000;
    return small * 2 > all ? "column" : "division";
}

int64_t Campaign::peopleOf(uint8_t n) const {
    const Split* s = splitOf(n);
    const uint8_t a = s ? s->half[0] : n, b = s ? s->half[1] : n;
    int64_t all = 0, towns = 0, mine = 0, land = 0, own = 0;
    for (size_t k = 1; k < affairs.land.size(); ++k) if (affairs.land[k] >= 0 && affairs.data) for (int c : ground->landCells) if (ground->area[size_t(c)] == k) { if (const uint8_t o = ground->home[size_t(c)]; o == a || o == b) all += affairs.data->lands[size_t(affairs.land[k])].people; break; }
    auto his = [&](int c) { const uint8_t o = law[size_t(c)]; return o == a || o == b; };
    for (auto& q : ground->cities) if (his(q.cell)) towns += q.people, mine += owner[size_t(q.cell)] == n ? q.people : 0;
    for (int c : ground->landCells) if (his(c) && !(ground->south() && ground->desert[size_t(c)])) ++land, own += owner[size_t(c)] == n;      // the Sahara has no recruits
    if (!all) all = towns * 3;
    return all * (mine * 1000 / std::max<int64_t>(1, towns) + own * 1000 / std::max<int64_t>(1, land)) / 2;       // the tables count in thousands
}

// ---- One is left -----------------------------------------------------------------------------------------------------------
// The state that was there keeps its number, its name and its debts, whoever has won; if it was the other, that one's army, land, chest and government take its place.
void Campaign::unite(size_t k, bool won) {
    Split& s = splits[k];
    const uint8_t a = s.half[0], b = s.half[1], winner = won ? b : a, loser = won ? a : b;
    const std::string victor = nations[winner].name;
    if (affairs && !exileOf(loser)) goAbroad(loser, true);
    for (Unit& u : units) if (u.nation == loser && !u.gone_() && u.state != State::Away) nations[loser].prisoners += u.men, disband(u), u.state = State::Captured;
    for (Wing& w : wings) if (w.nation == loser) w.planes = w.ready = 0;
    if (won) {
        for (Unit& u : units) if (u.nation == b) u.nation = a;
        for (Hq& q : hqs) if (q.nation == b) q.nation = a;
        for (Troop& t : troops) if (t.nation == b) t.nation = a;
        for (Wing& w : wings) if (w.nation == b) w.nation = a;
        for (AirHq& q : airHqs) if (q.nation == b) q.nation = a;
        for (Design& d : designs) if (d.nation == b) d.nation = a;
        const std::string name = nations[a].name;
        nations[a] = nations[b], nations[a].name = name;
        const auto passes_ = [&](Nations& m) { const bool his = m.has(b); m.drop(a), m.drop(b); if (his) m.add(a); };        // whoever stood with the other half or against it, or let it pass, now does so with the one that is left
        for (Nation& n : nations) passes_(n.friends), passes_(n.foes), passes_(n.opens);
        nations[a].foes.drop(a), nations[a].friends.drop(a);
        if (size_t(b) < known.size()) known[a] = std::move(known[b]);
        if (size_t(b) < estimates.size()) estimates[a] = estimates[b];
        for (auto& h : affairs.help) if (h.from == b) h.from = a; else if (h.to == b) h.to = a;
        for (auto& f : overseas) if (f.nation == b) f.nation = a; else if (f.host == b) f.host = a;
        if (s.runs() && player == b) player = a;
        learn();
    }
    if (sea) { std::vector<uint8_t> all(sea.ships.size()); for (size_t i = 0; i < all.size(); ++i) all[i] = sea.ships[i].nation == b; sea.secede(all, a); }
    nations[b] = Nation{}, nations[b].name = s.name, nations[b].fallen = true;
    for (Nation& n : nations) n.foes.drop(b), n.friends.drop(b), n.opens.drop(b);
    nations[a].foes.drop(b), nations[a].fallen = false;
    if (!nations[a].foes) nations[a].warSince = -1;
    for (int c : ground->landCells) {
        if (!parted.empty() && (parted[size_t(c)] == a || parted[size_t(c)] == b)) parted[size_t(c)] = 0;
        if (owner[size_t(c)] == b || (won && owner[size_t(c)] == a)) owner[size_t(c)] = a;
    }
    for (uint8_t& o : owner) if (o == b) o = a;                 // the water too
    if (std::all_of(parted.begin(), parted.end(), [](uint8_t o) { return !o; })) parted.clear();
    ++version, rights();
    for (uint8_t n : {a, b}) {
        std::erase_if(ledger, [&](auto& q) { return q.nation == n; }), std::erase_if(resolves, [&](auto& r) { return r.nation == n || r.foe == b; }), std::erase_if(deployments, [&](auto& d) { return d.nation == n; }), std::erase_if(covers, [&](auto& q) { return q.nation == n; });
        std::erase_if(massings, [&](auto& q) { return q.by == n || q.of == n; });
    }
    if (size_t(b) < known.size()) known[b].clear();
    if (cabinets) {
        // Whoever helped the winner has something to its credit; what was given on the other side counts for nothing.
        std::vector<int> helpers;
        if (const Schism* row = rowOf(s)) for (size_t i = 0; i < row->aid.size() && i < s.aided.size(); ++i) if (row->aid[i].side == won && s.aided[i] != -1) for (size_t p = 0; p < cabinets.nation.size(); ++p) if (cabinets.nation[p] && nations[cabinets.nation[p]].name == row->aid[i].giver && std::find(helpers.begin(), helpers.end(), int(p)) == helpers.end()) helpers.push_back(int(p));
        cabinets.states.unite(size_t(&s - splits.data()), won, helpers), cabinets.data = cabinets.states.data;
        cabinets.nation[size_t(s.power)] = 0, cabinets.power[b] = -1;
    }
    // Whoever came from abroad goes home; the aircraft without their crews are of no use to anybody for long.
    if (const Schism* row = rowOf(s)) for (size_t i = 0; i < row->aid.size() && i < s.foreign.size(); ++i) if (const int k = s.foreign[i]; k >= 0) {
        s.foreign[i] = -1, s.aided[i] = -2;
        if (row->aid[i].wing) wings[size_t(k)].planes = wings[size_t(k)].ready = 0; else if (Unit& u = units[size_t(k)]; u.nation == a && !u.gone_() && u.state != State::Away) nations[a].start -= u.start, disband(u);
    }
    s.over = hour / 24, s.won = won, renamed(s), eras();
    std::erase_if(lifts, [&](auto& l) { return units[size_t(l.unit)].nation == a || units[size_t(l.unit)].nation == b; });
    for (Hq& q : hqs) if (q.nation == a && !q.held) q.stance = Stance::Hold, q.legs.clear(), q.plan = Hq::None, q.objective = -1, q.options.clear(), q.until = hour;
    if (!nations[a].foes) for (Unit& u : units) if (u.nation == a && !u.gone_()) u.assault = -1, u.path.clear(), u.nextTarget = -1, u.mission = Mission::Hold, u.target = u.cell;
    rebuild();
    const Schism* row_ = rowOf(s);
    auto& e = say(Event::Fallen, a, seat(a), 3, "The war in " + nations[a].name + " is over after " + (s.over - s.since < 60 ? std::to_string(std::max(1, (s.over - s.since) / 7)) + (s.over - s.since < 14 ? " week: " : " weeks: ") : std::to_string((s.over - s.since) / 30) + " months: ") + (won ? victor + " has won" : row_ && row_->regime ? s.name + " is beaten" : "the rising is beaten"));
    e.other = 0;
}
}  // namespace campaign
