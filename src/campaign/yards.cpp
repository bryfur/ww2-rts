// The yards of a country in somebody's hand (docs/arsenal.md): what lies on each slip, what comes next, how fast it goes, and what he adds, stops, scraps or changes.
//
// Until he does, nothing here exists: ships are ready on the days on which history finished them, as data/oob has them (Navy::join), and shown() only says where they lie by data/arsenal/laid.tsv. From his first
// word on (take()) every ship of that navy is a Keel with her work and her time, and those that history never finished, or finished after 1941, are there too: they took slips and hands all the same.
//
// The hands. The yards do in a day as much work as history's did in that year, in Reichsmark of ship; the tenth more floor he builds them in the economy, and what bombs leave, moves it with them. Each keel asks for her
// price divided by her days. Two fifths of that everybody gets while there is any; the rest goes by their order. So one ship more makes the others later, one stopped hastens them, and nothing is had for nothing.
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <set>

namespace campaign {
using arsenal::Laid, arsenal::Vessel;
namespace {
constexpr int kKnown = calendar::dayOf(1941, 6, 1);             // until then the table of what was laid down is whole
constexpr int kLeast = 400, kUrgent = 1250, kMost = 1080;       // thousandths of the usual pace: what everybody gets, at most, before the others are served; one that goes first; and when there are hands to spare. Ours
constexpr int kRowDays = 30;                                    // until a pattern that has been built before is in the yards again. Ours
constexpr int kTrials = 60;                                     // days a new ship works up before she counts: data/navy/load.cpp has the same
navy::Kind kindOf(int k) { static const navy::Kind of[] = {navy::Kind::Battleship, navy::Kind::Carrier, navy::Kind::Cruiser, navy::Kind::Cruiser, navy::Kind::Destroyer, navy::Kind::Submarine, navy::Kind::Escort}; return of[std::clamp(k, 0, 6)]; }
int daysOf(const arsenal::Data& d, const Laid& l) { return l.done < arsenal::kNever ? std::max(60, l.done - l.laid) : arsenal::usualDays(d, l.nation, l.kind, l.tons); }
int slipOf(const Laid& l, int need) { return l.launched < arsenal::kNever ? std::clamp(l.launched - l.laid, 20, need) : need / 2; }
}  // namespace

std::string Campaign::landId(uint8_t n) const {                 // as data/arsenal names it
    static const std::pair<const char*, const char*> ids[] = {{"Germany", "DE"}, {"United Kingdom", "GB"}, {"France", "FR"}, {"Soviet Union", "SU"}, {"Italy", "IT"}, {"Spain", "ES"}};
    if (n < nations.size()) for (auto& i : ids) if (nations[n].name == i.first) return i.second;
    return "";
}
const Docks* Campaign::docksOf(uint8_t n) const { for (auto& d : docks) if (d.nation == n) return &d; return nullptr; }

// How much work its yards do in a day, thousands of Reichsmark: the most that history's ships asked for at any time from a year before to four months after.
int64_t Campaign::yardWork(uint8_t n, int day) const {
    const std::string id = landId(n);
    day = std::min(day, kKnown);
    int64_t most = 0;
    for (int u = day - 360; u <= day + 120; u += 60) {
        int64_t all = 0;
        for (auto& l : drafting->laid) if (l.nation == id && l.laid <= u) if (const int need = daysOf(*drafting, l); u < l.laid + need) all += arsenal::price(l.kind, l.tons) / need;
        most = std::max(most, all);
    }
    return std::max<int64_t>(most, 20);
}

// As history has it on this day: what lies on the slips, what lies at the quay, and what is still to come.
Docks Campaign::asItWas(uint8_t n) const {
    Docks d;
    d.nation = n;
    const std::string id = landId(n);
    const int today = hour / 24;
    if (!sea || !drafting || id.empty()) return d;
    std::map<std::string_view, int> of;
    for (size_t i = 0; i < sea.ships.size(); ++i) if (sea.ships[i].nation == n) of[sea.ships[i].id] = int(i);
    for (size_t i = 0; i < drafting->laid.size(); ++i) {
        const Laid& l = drafting->laid[i];
        if (l.nation != id) continue;
        const int need = daysOf(*drafting, l);
        if (l.laid + need <= today) { if (l.done < arsenal::kNever || l.laid + need < today - 400) continue; }       // one that was never finished: she lay there until somebody gave her up
        Keel k;
        if (!l.id.empty()) {
            const auto s = of.find(l.id);
            if (s == of.end() || sea.ships[size_t(s->second)].state != navy::State::Building) continue;
            k.ship = s->second;
        }
        k.row = int16_t(i), k.yard = int16_t(drafting->yard(l.yard)), k.size = uint8_t(arsenal::slipOf(l.kind, l.tons)), k.kind = uint8_t(l.kind), k.laid = l.laid, k.cost = arsenal::price(l.kind, l.tons), k.tons = l.tons;
        k.need = need * 1000ll, k.slip = slipOf(l, need) * 1000ll;
        if (l.laid <= today) k.work = std::min<int64_t>((today - l.laid) * 1000ll, k.need - 1000), k.state = k.work >= k.slip ? Keel::Afloat : Keel::OnSlip;
        d.keels.push_back(k);
    }
    return d;
}

void Campaign::layClasses() {                                 // the classes he has drawn up stand behind those of the files, for all copies of the sea
    if (!sea) return;
    if (!classes_) classes_ = int(sea.book->classes.size());
    auto book = std::make_shared<navy::Book>(*sea.book);
    book->classes.resize(size_t(classes_));
    for (auto& a : arms) if (a.sort == Drawing::Ship) {
        const Vessel& v = a.floats;
        navy::Class c;
        c.nation = nations[a.nation].name, c.name = a.name, c.length = v.length, c.beam = v.beam, c.draught = v.draught, c.knots = v.knots, c.cruise = std::max(1, v.cruise), c.range = v.range, c.belt = v.belt, c.deck = v.deck;
        c.guns = {int16_t(v.guns), int16_t(v.calibre), v.reach}, c.second = {int16_t(v.second), int16_t(v.secondCalibre), v.second ? 21500 : 0};
        c.flak = v.flak, c.tubes = v.tubes, c.torpedoes = v.torpedoes, c.mines = v.mines, c.asw = v.asw, c.men = v.men;
        book->classes.push_back(std::move(c));
    }
    sea.reread(std::move(book));
}
int Campaign::classOf(int arm) const {
    int n = classes_ ? classes_ : sea ? int(sea.book->classes.size()) : 0;
    for (int i = 0; i < arm; ++i) n += arms[size_t(i)].sort == Drawing::Ship;
    return n;
}

// What can be laid down: his own, and every class the navy has built or is building.
std::vector<ShipPlan> Campaign::shipPlans(uint8_t n) const {
    std::vector<ShipPlan> out;
    if (!sea || !drafting) return out;
    const std::string id = landId(n);
    const int today = hour / 24;
    for (size_t i = arms.size(); i-- > 0;) if (const Drawing& a = arms[i]; a.sort == Drawing::Ship && a.nation == n && a.floats.slip > 0) out.push_back({a.name, classOf(int(i)), a.floats.kind, a.floats.tons, a.floats.price, a.floats.days, a.floats.slip, int(i), a.floats});
    std::map<std::string, size_t> have;
    for (size_t i = drafting->laid.size(); i-- > 0;) {
        const Laid& l = drafting->laid[i];
        if (l.nation != id || l.laid > today || l.id.empty() || l.cls.empty() || have.count(l.cls)) continue;
        for (auto& s : sea.ships) if (s.nation == n && s.id == l.id) {
            const auto& c = sea.book->classes[size_t(s.type)];
            Vessel v;
            v.kind = l.kind, v.tons = l.tons, v.length = c.length, v.beam = c.beam, v.draught = c.draught, v.knots = c.knots, v.cruise = c.cruise, v.range = c.range, v.belt = c.belt, v.deck = c.deck, v.guns = c.guns.number, v.calibre = c.guns.calibre, v.reach = c.guns.range, v.flak = c.flak, v.tubes = c.tubes, v.torpedoes = c.torpedoes, v.asw = c.asw, v.men = c.men;
            const int need = std::min(daysOf(*drafting, l), arsenal::usualDays(*drafting, id, l.kind, l.tons) * 5 / 4);
            v.days = need, v.slip = std::min(slipOf(l, need), need * 7 / 10), v.price = arsenal::price(l.kind, l.tons);
            have[l.cls] = out.size(), out.push_back({l.cls, s.type, l.kind, l.tons, v.price, v.days, v.slip, -1, v});
            break;
        }
    }
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return (a.arm >= 0) != (b.arm >= 0) ? a.arm >= 0 : a.kind < b.kind; });
    return out;
}

// The next name the navy has for a ship of that kind, that no ship of hers bears.
std::string Campaign::shipName(uint8_t n, int kind) const {
    std::set<std::string> taken;
    for (auto& s : sea.ships) if (s.nation == n) taken.insert(s.name);
    const std::string id = landId(n);
    for (auto& l : drafting->laid) if (l.nation == id) taken.insert(l.name);
    for (auto& q : drafting->names) if (q.nation == id && q.kind == kind) for (auto& name : q.names) {
        if (name[0] != '#') { if (!taken.count(name)) return name; continue; }
        const std::string head = name.substr(1);
        int most = 0;
        for (auto& t : taken) if (t.rfind(head, 0) == 0) most = std::max(most, std::atoi(t.c_str() + head.size()));
        return head + std::to_string(most + 1);
    }
    for (int i = 1;; ++i) if (const std::string name = std::string(1, char('A' + kind)) + " " + std::to_string(i); !taken.count(name)) return name;
}

int Campaign::newShip(uint8_t n, const std::string& name, int kind, int type, int tons, int yard) {
    navy::Ship s;
    const auto& c = sea.book->classes[size_t(type)];
    int serial = 0;
    for (auto& o : sea.ships) serial += o.id.rfind("own:", 0) == 0;
    s.id = "own:" + std::to_string(serial + 1), s.name = name, s.type = int16_t(type), s.nation = n, s.kind = kindOf(kind), s.state = navy::State::Building, s.tons = tons, s.due = -1, s.miles = c.range, s.torpedoes = int16_t(c.torpedoes), s.skill = 480;
    // Drawn as the ship of that kind that is nearest to her in length: her own navy's if there is one.
    double best = 1e9;
    for (auto& o : sea.ships) if (o.kind == s.kind && o.look >= 0) if (const double d = std::abs(sea.book->classes[size_t(o.type)].length - c.length) + (o.nation == n ? 0 : 25); d < best) best = d, s.look = o.look;
    // At home in the harbour nearest to her yard that is ours; a great one in one that takes her.
    const auto& y = drafting->yards[size_t(yard)];
    double x = 0, z = 0, far = 1e18;
    map::project(y.lon, y.lat, x, z);
    for (size_t i = 0; i < sea.book->ports.size(); ++i) if (const auto& p = sea.book->ports[i]; !p.station && p.power == n && p.size >= (tons > 8000 ? 2 : 1)) if (const double d = std::hypot(p.at.x - x, p.at.y - z); d < far) far = d, s.home = int16_t(i);
    if (s.home < 0) return -1;
    return sea.add(std::move(s));
}

// He takes them in hand: from now on she is ready when her work is done, not because her day has come.
bool Campaign::takeYards(uint8_t n) {
    if (docksOf(n)) return true;
    if (!sea || !drafting || landId(n).empty()) return false;
    Docks d = asItWas(n);
    if (const Country* k = books(n)) d.floor = k->economy.shopFloor(nation::Shipyard);
    for (Keel& k : d.keels) {
        if (k.ship < 0) {                                       // one that no list has: she becomes a ship like the others
            const Laid& l = drafting->laid[size_t(k.row)];
            int type = -1, near = 1 << 30;
            if (const auto* m = drafting->meantBy(l.nation, l.cls)) {            // her class becomes one of its own, so that a file needs no table for it
                int arm = -1;
                for (size_t i = 0; i < arms.size(); ++i) if (arms[i].sort == Drawing::Ship && arms[i].nation == n && arms[i].name == l.cls) arm = int(i);
                if (arm < 0) { Drawing a; a.sort = Drawing::Ship, a.nation = n, a.name = l.cls, a.waits = a.instead = 0, a.floats = m->v, a.line = "Begun, and never finished in history.", arm = sign(std::move(a)); }
                if (arm >= 0) type = classOf(arm), near = -1;
            }
            for (auto& s : sea.ships) if (s.nation == n && s.kind == kindOf(l.kind)) if (const int off = std::abs(s.tons - l.tons) + (sea.book->classes[size_t(s.type)].name == l.cls ? 0 : 20000); off < near) near = off, type = s.type;
            if (type < 0) for (size_t i = 0; i < sea.book->classes.size() && type < 0; ++i) if (sea.book->classes[i].nation == "*" && sea.book->classes[i].name == arsenal::kShipKind[l.kind]) type = int(i);
            if (type >= 0) k.ship = newShip(n, l.name, l.kind, type, l.tons, k.yard);
        }
        k.row = -1;
        if (k.ship >= 0) sea.promise(k.ship, -1);
    }
    std::erase_if(d.keels, [](const Keel& k) { return k.ship < 0; });
    docks.push_back(std::move(d));
    return true;
}

bool Campaign::yardHeld(uint8_t n, int yard) const {
    const auto& y = drafting->yards[size_t(yard)];
    double x = 0, z = 0;
    map::project(y.lon, y.lat, x, z);
    const int c = ground->cellAt(x, z);
    if (c < 0) return true;                                     // beyond the map
    for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? c : ground->step(c, d); q >= 0 && owner[size_t(q)]) return friends(n, owner[size_t(q)]);
    return true;
}

// A day in the yards. told: what happened to whom, for whoever wants to know; nothing here looks at anything but its arguments, so that it can also be run ahead.
void Campaign::yardDay(Docks& d, int day, int64_t pot, const std::function<int(int, int)>& slips, const std::function<void(Keel&, Keel::Told)>& told) const {
    std::map<std::pair<int, int>, int> taken;
    for (auto& k : d.keels) if (k.state == Keel::OnSlip) ++taken[{k.yard, k.size}];
    std::vector<Keel*> row;
    for (auto& k : d.keels) row.push_back(&k);
    std::stable_sort(row.begin(), row.end(), [](auto* a, auto* b) { return a->first != b->first ? a->first > b->first : a->laid < b->laid; });
    for (Keel* k : row) if (k->state == Keel::Waits && !k->stopped && k->laid <= day) if (auto& t = taken[{k->yard, k->size}]; t < slips(k->yard, k->size)) ++t, k->state = Keel::OnSlip, k->laid = day, told(*k, Keel::Laid);
    if (d.repairs) pot = pot * 85 / 100;                        // hands for the wounded
    int64_t ask = 0, rest = pot;
    auto asks = [](const Keel& k) { return k.cost * 1000ll / std::max<int64_t>(1, k.need / 1000); };       // Reichsmark a day
    for (Keel* k : row) if (k->state != Keel::Waits && !k->stopped) ask += asks(*k);
    pot *= 1000, rest = pot;
    // What is built in rows takes its share first; the works fill up in the time that one of them takes, so what is ready has been paid for. The first ones come together when that time is over.
    for (Row& r : d.rows) {
        r.given = 0;
        if (!r.left || r.stopped || day < r.begins) continue;
        const auto& c = drafting->small[r.kind];
        const int64_t give = std::min<int64_t>({pot * r.share / 100 * std::min(c.days, day - r.begins + 1) / c.days, rest, r.left * c.price * 1000ll - r.paid});
        r.given = int32_t(give / 1000), r.paid += give, rest -= give;
        const int64_t made = !r.built && day < r.begins + c.days ? 0 : r.paid / (c.price * 1000ll);
        r.left -= int32_t(made), r.built += int32_t(made), r.paid -= made * c.price * 1000ll;
    }
    pot = rest;
    const int64_t least = ask > 0 ? std::min<int64_t>(kLeast, pot * 1000 / ask) : 0;
    for (Keel* k : row) if (k->state != Keel::Waits && !k->stopped) k->given = int32_t(least), rest -= asks(*k) * least / 1000; else k->given = 0;
    const bool spare = pot >= ask * 1050 / 1000;
    for (Keel* k : row) if (k->state != Keel::Waits && !k->stopped && rest > 0) {
        const int64_t most = k->first ? kUrgent : spare ? kMost : 1000, more = std::min<int64_t>(most - k->given, rest * 1000 / std::max<int64_t>(1, asks(*k)));
        if (more > 0) k->given += int32_t(more), rest -= asks(*k) * more / 1000;
    }
    for (size_t i = 0; i < d.keels.size(); ++i) {
        Keel& k = d.keels[i];
        if (k.state == Keel::Waits || k.stopped) continue;
        k.work += k.given;
        if (k.state == Keel::OnSlip && k.work >= k.slip) k.state = Keel::Afloat, told(k, Keel::Launched);
        if (k.state == Keel::Afloat && k.work >= k.need) { told(k, Keel::Finished); d.keels.erase(d.keels.begin() + long(i--)); }
    }
}
int64_t Campaign::yardPot(const Docks& d, int day) const {
    int64_t pot = yardWork(d.nation, day);
    if (const Country* k = books(d.nation); k && d.floor > 0) pot = pot * std::clamp<int64_t>(k->economy.shopFloor(nation::Shipyard) * 1000 / d.floor, 300, 2500) / 1000 * (1000 - k->economy.bombed(nation::Shipyard)) / 1000;
    return pot;
}
// When each of them will be ready, if nothing else is decided: [as in d.keels], days; and when she leaves the slip, or is laid down.
std::vector<Campaign::Forecast> Campaign::yardsAhead(const Docks& now, std::vector<std::pair<int, int>>* rows) const {
    Docks d = now;
    std::vector<Forecast> out(d.keels.size());
    for (size_t i = 0; i < d.keels.size(); ++i) d.keels[i].mark = int32_t(i);
    const int today = hour / 24;
    std::map<std::pair<int, int>, int> open;
    int64_t pot = 0;
    auto going = [](const Row& r) { return r.left && !r.stopped; };
    if (rows) rows->assign(d.rows.size(), {-1, -1});
    for (int day = today + 1; day < today + 3600 && (!d.keels.empty() || std::any_of(d.rows.begin(), d.rows.end(), going)); ++day) {
        if (day == today + 1 || day % 60 == 0) open.clear(), pot = yardPot(d, day);
        yardDay(d, day, pot, [&](int y, int s) { auto [i, fresh] = open.try_emplace({y, s}, 0); if (fresh) i->second = drafting->slips(y, s, day); return i->second; },
            [&](Keel& k, Keel::Told t) { auto& f = out[size_t(k.mark)]; (t == Keel::Laid ? f.laid : t == Keel::Launched ? f.launched : f.done) = day; });
        if (rows) for (size_t i = 0; i < d.rows.size(); ++i) { const Row &r = d.rows[i], &was = now.rows[i]; auto& f = (*rows)[i]; if (was.left && r.built > was.built && f.first < 0) f.first = day; if (was.left && !r.left && f.second < 0) f.second = day; }
        if (std::none_of(d.keels.begin(), d.keels.end(), [](auto& k) { return !k.stopped; }) && std::none_of(d.rows.begin(), d.rows.end(), going)) break;
    }
    return out;
}

void Campaign::shipyards() {
    const int day = hour / 24;
    for (Docks& d : docks) {
        // A ship that a treaty has given to somebody else is finished by him, in the time she still needs.
        for (size_t i = 0; i < d.keels.size(); ++i) if (const Keel& k = d.keels[i]; sea.ships[size_t(k.ship)].nation != d.nation || sea.ships[size_t(k.ship)].gone()) {
            if (!sea.ships[size_t(k.ship)].gone()) sea.promise(k.ship, hour + int((k.need - k.work) / 1000 + kTrials) * 24);
            d.keels.erase(d.keels.begin() + long(i--));
        }
        // A yard in the enemy's hands is lost with all that lies in it.
        for (size_t i = 0; i < d.keels.size(); ++i) if (Keel& k = d.keels[i]; !yardHeld(d.nation, k.yard)) {
            if (k.state != Keel::Waits) sea.drop(k.ship, navy::State::Taken, "taken in the yard");
            d.keels.erase(d.keels.begin() + long(i--));
        }
        const std::vector<Row> rows = d.rows;
        yardDay(d, day, yardPot(d, day), [&](int y, int s) { return drafting->slips(y, s, day); }, [&](Keel& k, Keel::Told t) {
            const navy::Ship& s = sea.ships[size_t(k.ship)];
            const auto& y = drafting->yards[size_t(k.yard)];
            double x = 0, z = 0;
            map::project(y.lon, y.lat, x, z);
            const int cell = ground->cellAt(x, z), weight = k.size == 0 ? 2 : k.size == 1 ? 1 : 0;
            if (t == Keel::Launched) say(Event::Sea, d.nation, cell, weight, "The " + s.name + " is launched at " + y.town + ".", weight < 2);
            if (t == Keel::Finished) sea.promise(k.ship, hour + kTrials * 24), say(Event::Sea, d.nation, cell, weight, "The " + s.name + " leaves her yard at " + y.town + ". After two months of trials she joins the fleet.", true);
            if (t == Keel::Laid && k.size == 0) say(Event::Sea, d.nation, cell, 1, "The keel of the " + s.name + " is laid at " + y.town + ".", true);
        });
        for (size_t i = 0; i < rows.size(); ++i) if (const Row &r = d.rows[i], &was = rows[i]; r.built != was.built) {
            const auto& c = drafting->small[r.kind];
            if (!was.built) say(Event::Sea, d.nation, -1, 1, r.built == 1 ? "The first " + c.name + " is ready." : "The first " + std::to_string(r.built) + " " + c.many + " are ready.", true);
            else if (!r.left) say(Event::Sea, d.nation, -1, 1, "The last of the " + c.many + " that were ordered is ready. We have built " + std::to_string(r.built) + ".", true);
        }
        moored();
    }
}

// ---- What he can do -------------------------------------------------------------------------------------------
Docks* Campaign::docksOf(uint8_t n, int ship, Keel** k) {
    for (Docks& d : docks) if (d.nation == n) { for (Keel& q : d.keels) if (q.ship == ship) { *k = &q; return &d; } return nullptr; }
    return nullptr;
}
int Campaign::layDown(uint8_t n, const ShipPlan& p, const std::string& name, int yard) {
    if (!takeYards(n) || p.type < 0 || size_t(p.type) >= sea.book->classes.size() || name.empty()) return -1;
    const std::string id = landId(n);
    const int size = arsenal::slipOf(p.kind, p.tons), day = hour / 24;
    Docks* d = nullptr;
    for (Docks& q : docks) if (q.nation == n) d = &q;
    // The slip that is free soonest: one with the fewest ships before her.
    std::map<int, int> busy;
    for (auto& k : d->keels) if (k.size == size && k.state != Keel::Afloat) ++busy[k.yard];
    double least = 1e9;
    int at = -1;
    for (size_t i = 0; i < drafting->yards.size(); ++i) if (const auto& y = drafting->yards[i]; y.nation == id && (yard < 0 || yard == int(i)) && yardHeld(n, int(i))) if (const int slips = drafting->slips(int(i), size, day)) {
        const double v = double(busy[int(i)] + 1) / slips;
        if (v < least) least = v, at = int(i);
    }
    if (at < 0) return -1;
    Keel k;
    k.ship = newShip(n, name, p.kind, p.type, p.tons, at);
    if (k.ship < 0) return -1;
    k.yard = int16_t(at), k.size = uint8_t(size), k.kind = uint8_t(p.kind), k.own = 1, k.laid = day, k.cost = p.cost, k.tons = p.tons, k.need = p.days * 1000ll, k.slip = p.slip * 1000ll;
    int taken = 0;                                              // a slip that is free takes her today
    for (auto& o : d->keels) taken += o.yard == k.yard && o.size == k.size && o.state == Keel::OnSlip;
    if (taken < drafting->slips(at, size, day)) k.state = Keel::OnSlip;
    d->keels.push_back(k);
    // What he had signed. A slip is hard to hide.
    Vessel v = p.floats;
    v.kind = p.kind, v.tons = p.tons;
    for (auto* t : arsenal::breaks(*drafting, id, v, day)) if (std::find(d->broke.begin(), d->broke.end(), t->id) == d->broke.end()) {
        d->broke.push_back(t->id);
        breaks(n, t->id, t->name + (t->tons && p.tons > t->tons ? " allows ships of this kind " + std::to_string(t->tons / 100 * 100) + " tonnes." : " allows guns of " + std::to_string(t->calibre) + " mm."), name);
    }
    return k.ship;
}
void Campaign::breaks(uint8_t n, const std::string& treaty, const std::string& text, const std::string& ship) {
    std::vector<std::string> parties;
    for (auto& t : drafting->treaties) if (t.id == treaty || (treaty.rfind("anglo", 0) == 0 && t.nation == "GB")) if (t.nation != landId(n) && std::find(parties.begin(), parties.end(), t.nation) == parties.end()) parties.push_back(t.nation);
    std::string who;
    for (size_t o = 1; o < nations.size(); ++o) if (std::find(parties.begin(), parties.end(), landId(uint8_t(o))) != parties.end()) {
        who += (who.empty() ? "" : " and ") + nations[o].name;
        if (cabinets && cabinets.power[o] >= 0 && cabinets.power[n] >= 0) cabinets.states.startle(cabinets.power[o], cabinets.power[n], 6);
    }
    say(Event::Note, n, -1, 2, nations[n].name + " lays down the " + ship + ". " + text + (who.empty() ? "" : " " + who + (who.find(" and ") != std::string::npos ? " have" : " has") + " noticed."), false);
}
bool Campaign::stopShip(uint8_t n, int ship, bool stop) { if (!takeYards(n)) return false; Keel* k = nullptr; if (!docksOf(n, ship, &k)) return false; k->stopped = stop; return true; }
bool Campaign::hastenShip(uint8_t n, int ship, bool first) { if (!takeYards(n)) return false; Keel* k = nullptr; Docks* d = docksOf(n, ship, &k); if (!d) return false; for (Keel& q : d->keels) if (first && q.first) q.first = 0; k->first = first; return true; }
bool Campaign::scrapShip(uint8_t n, int ship) {
    if (!takeYards(n)) return false;
    Keel* k = nullptr;
    Docks* d = docksOf(n, ship, &k);
    if (!d) return false;
    const auto& y = drafting->yards[size_t(k->yard)];
    if (k->state != Keel::Waits && k->size == 0) say(Event::Sea, n, -1, 1, "The " + sea.ships[size_t(ship)].name + " is broken up at " + y.town + ".", true);
    sea.drop(ship, navy::State::Scuttled, k->state == Keel::Waits ? "never laid down" : "broken up in the yard");
    d->keels.erase(d->keels.begin() + (k - d->keels.data()));
    return true;
}
bool Campaign::repairsFirst(uint8_t n, bool yes) { if (!takeYards(n)) return false; for (Docks& d : docks) if (d.nation == n) d.repairs = yes; mendFast(); return true; }
const Row* Campaign::rowOf(uint8_t n, int kind) const { if (const Docks* d = docksOf(n)) for (auto& r : d->rows) if (r.kind == kind) return &r; return nullptr; }
int Campaign::rowTrials(uint8_t n, int kind) const {
    const Row* r = rowOf(n, kind);
    return r && r->built ? kRowDays : std::clamp((drafting->small[size_t(kind)].from - hour / 24) / 2, kRowDays, 300);
}
bool Campaign::setRow(uint8_t n, int kind, int left, int share, bool stopped) {
    if (!drafting || kind < 0 || size_t(kind) >= drafting->small.size() || left < 0 || !takeYards(n)) return false;
    const int trials = rowTrials(n, kind);
    for (Docks& d : docks) if (d.nation == n) {
        auto r = std::find_if(d.rows.begin(), d.rows.end(), [&](const Row& q) { return q.kind == kind; });
        if (r == d.rows.end()) { if (!left) return true; Row q; q.kind = uint8_t(kind), d.rows.push_back(q), r = d.rows.end() - 1; }
        if (!r->left && left) r->begins = hour / 24 + trials;
        if (!left) r->paid = 0;
        r->left = left, r->share = uint8_t(std::clamp(share, 1, 90)), r->stopped = stopped;
    }
    return true;
}
void Campaign::craftLost(uint8_t n, int men) {
    for (Docks& d : docks) if (d.nation == n) for (Row& r : d.rows) if (const int each = drafting->small[r.kind].men) r.lost = std::min(r.built * each, r.lost + std::max(0, men));
    moored();
}
void Campaign::moored() {
    craftBuilt.fill(0);
    if (sea) sea.launched.fill(0);
    if (drafting) for (const Docks& d : docks) for (const Row& r : d.rows) { const auto& c = drafting->small[r.kind]; craftBuilt[d.nation] += r.built * c.men - r.lost; if (sea) sea.launched[d.nation] += r.built * c.lift; }
}
void Campaign::mendFast() { if (sea) for (Docks& d : docks) sea.hasty[d.nation] = d.repairs; }

// A hull that was begun as something else becomes a carrier: what is under the waterline stays, what was above it does not.
bool Campaign::canCarry(const Keel& k) const { return k.state != Keel::Waits && k.kind != arsenal::Carrier && k.tons >= 9000 && k.work < k.need * 85 / 100; }
bool Campaign::toCarrier(uint8_t n, int ship) {
    if (!takeYards(n)) return false;
    Keel* k = nullptr;
    if (!docksOf(n, ship, &k) || !canCarry(*k)) return false;
    const navy::Ship s = sea.ships[size_t(ship)];
    const auto& was = sea.book->classes[size_t(s.type)];
    Drawing a;
    a.sort = Drawing::Ship, a.nation = n, a.name = named(n, s.name + " as a carrier"), a.line = "The hull of the " + s.name + " with a flight deck.", a.waits = a.instead = 0;
    Vessel& v = a.floats;
    v.kind = arsenal::Carrier, v.tons = s.tons, v.length = was.length, v.beam = was.beam, v.draught = was.draught, v.knots = was.knots, v.cruise = was.cruise, v.range = was.range, v.belt = was.belt, v.deck = was.deck / 2, v.guns = 10, v.calibre = 105, v.reach = 15000;
    v.flak = 50, v.men = was.men * 11 / 10, v.planes = std::clamp(s.tons / 750, 12, 60), v.price = k->cost * 3 / 4, v.days = int(k->need / 1000), v.slip = 0;      // 0: no second one is built like her
    const int arm = sign(std::move(a));
    if (arm < 0 || !docksOf(n, ship, &k)) return false;
    k->kind = arsenal::Carrier, k->need = std::max<int64_t>(k->need, k->work + 1000ll * arsenal::usualDays(*drafting, landId(n), arsenal::Carrier, s.tons) * 55 / 100);
    if (k->state == Keel::OnSlip) k->slip = std::max<int64_t>(k->slip, k->work + 60000);
    sea.recast(ship, classOf(arm), navy::Kind::Carrier);
    return true;
}
// Its fleet against another's, by the ton, of ships in service; per cent.
int Campaign::shareOf(uint8_t n, uint8_t other) const {
    int64_t a = 0, b = 0;
    if (sea) for (auto& s : sea.ships) if (!s.gone() && s.kind <= navy::Kind::Submarine && s.kind != navy::Kind::TorpedoBoat && s.state != navy::State::Building) { if (s.nation == n) a += s.tons; if (s.nation == other) b += s.tons; }
    return b > 0 ? int(a * 100 / b) : 0;
}
}  // namespace campaign
