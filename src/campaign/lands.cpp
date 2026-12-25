// Books for everybody else: the countries that have no folder of their own get them by the rule of src/nation/lands.cpp, whoever leads them. The player's from the first day, the others' when they are at war or have called up
// their men for a crisis. A small minister looks after them once a week. And weapons ordered abroad, for whoever keeps such books. docs/accounts.md, "Everybody".
#include "campaign.hpp"
#include "nation/lands.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>

namespace campaign {
namespace {
constexpr int kReplace = 40;                                    // men a day a resting division of the player takes in at least: what Poland's files say, none, is of an army that had no time for it
constexpr int kDown = 330;                                      // thousandths of an order that are paid on the day it is signed
constexpr int kWait = 30;                                       // days from one delivery to the next
std::string manyOf(int n, const std::string& design, const std::string& name) { return std::to_string(n) + (design == "shells" ? " tonnes of shells" : " " + name); }
}  // namespace

bool Campaign::mayKeep(uint8_t n) const {
    if (!n || n >= kFar || countries.empty() || nations[n].name.empty() || nations[n].fallen || books(n)) return false;
    for (auto& s : splits) if (s.runs() && s.side(n) >= 0) return false;       // both halves of a country at war with itself live out of their depots: levy.cpp
    return nation::hasLand(countries, nations[n].name);
}

// The tables for a country as it stands today on the chart.
static nation::LandForces forcesOf(const Campaign& c, uint8_t n) {
    nation::LandForces f;
    for (auto& t : c.types) if (t.own < 0) {
        nation::LandKind k;
        if (t.nation == n) k = {t.id, t.name, t.men, t.horses, t.trucks, t.tanks, t.guns, t.antiTank, t.battalions, int(t.kind), t.local, 0};
        f.kinds.push_back(std::move(k));
    }
    for (auto& u : c.units) if (u.nation == n && !u.gone_() && u.type >= 0 && size_t(u.type) < f.kinds.size()) ++f.kinds[size_t(u.type)].there, f.men += u.men;
    for (auto& w : c.wings) if (w.nation == n) f.planes[size_t(w.role)] += w.planes;
    f.war = bool(c.nations[n].foes);
    for (size_t i = 1; i < size_t(kFar) && i < c.nations.size(); ++i) if (i != n && !c.nations[i].name.empty() && std::none_of(c.ground->cities.begin(), c.ground->cities.end(), [&](auto& q) { return q.capital && (c.law.empty() ? q.country : c.law[size_t(q.cell)]) == i; })) f.gone.push_back(c.nations[i].name);
    return f;
}

// Files and the ways they lie on this map, out of the tables; the economy itself begins in muster(), or comes out of a saved war.
bool Campaign::shelve(Country& k, uint8_t n, std::shared_ptr<const nation::Shelf> shelf, int day, const std::vector<int>& kinds, std::string& why) const {
    auto files = std::make_shared<nation::Files>();
    const nation::Date d = nation::dateOf(day);
    char text[16];
    std::snprintf(text, sizeof text, "%04d-%02d-%02d", d.year, d.month, d.day);
    if (!nation::load(countries + "/../nation", *files, why, text, shelf.get())) return false;
    nation::hasLand(countries, nations[n].name, &k.id);
    // The record of a country that has one, for the account at the end: what the state did itself, and beside it what others did there. record.tsv has month, by, text, source.
    if (std::ifstream in(countries + "/" + k.id + "/record.tsv"); in) {
        files->data->record = countries + "/" + k.id;
        for (std::string line; std::getline(in, line);) {
            std::vector<std::string> f(1);
            for (char c : line) if (c == '\t') f.emplace_back(); else f.back() += c;
            int first = 0;
            if (line.empty() || line[0] == '#' || f.size() < 3 || !calendar::read((f[0] + "-01").c_str(), first)) continue;
            nation::Fact x{calendar::monthOf(first), f[2], f.size() > 3 ? f[3] : "", ""};
            x.by = f[1], x.own = f[1].find(nations[n].name) != std::string::npos;
            files->data->facts.push_back(std::move(x));
        }
    }
    k.nation = n, k.rule = std::move(shelf), k.ruled = day, k.raises = false, k.planHours = 0;         // its staffs are what they are: nobody counts its officers
    k.kinds.assign(types.size(), {});
    for (size_t i = 0; i < kinds.size() && i < k.kinds.size(); ++i) if (kinds[i] >= 0 && types[i].nation == n) k.kinds[i].push_back(int16_t(kinds[i]));
    k.typed = kinds;
    k.regions.assign(files->data->regions.size(), {});
    std::map<std::string, std::vector<int32_t>> towns;
    for (size_t i = 0; i < files->data->regions.size(); ++i) {
        const auto at = k.rule->find("towns:" + files->data->regions[i].id);
        std::istringstream in(at == k.rule->end() ? "" : at->second);
        for (double lon, lat; in >> lon >> lat;) { double x, y; map::project(lon, lat, x, y); if (const int c = ground->cellAt(x, y); c >= 0 && ground->land[size_t(c)]) k.regions[i].push_back(c); }
        if (k.regions[i].empty()) for (auto& q : ground->cities) if (q.capital && q.country == n) k.regions[i].push_back(q.cell);
    }
    k.files = std::move(files);
    return true;
}

bool Campaign::keepBooks(uint8_t n, std::string* why) {
    std::string no;
    if (!mayKeep(n)) return false;
    nation::LandBook b;
    const int day = hour / 24 + (hour % 24 == 23 && hour > start);             // made in the evening they begin on the next morning
    if (!nation::makeLand(countries, nations[n].name, day, forcesOf(*this, n), b, no)) { if (why) *why = no; return false; }
    for (auto& r : b.regions) { std::string s; for (auto& t : r.towns) s += std::to_string(t.first) + " " + std::to_string(t.second) + " "; b.shelf["towns:" + r.id] = s; }
    Country k;
    if (!shelve(k, n, std::make_shared<const nation::Shelf>(std::move(b.shelf)), day, b.kind, no)) { if (why) *why = no; return false; }
    if (n == player) nations[n].replace = std::max<int16_t>(nations[n].replace, kReplace);
    lands.push_back(std::move(k));
    if (std::any_of(designs.begin(), designs.end(), [&](auto& q) { return q.nation == n; }) || std::any_of(arms.begin(), arms.end(), [&](auto& q) { return q.nation == n; })) learn();
    return true;
}

// Once a day, when the books of the day are closed: whoever has gone to war, or calls up his men for a crisis, needs some.
void Campaign::moreBooks() {
    if (countries.empty() || plainBooks) return;
    for (int n = 1; n < kFar; ++n) if ((nations[size_t(n)].foes || n == player) && mayKeep(uint8_t(n)) && keepBooks(uint8_t(n))) muster(lands.back());
    // And who could be the next: a government that has called up its men. Asked of a seventh of them each day.
    if (cabinets) for (int n = 1 + hour / 24 % 7; n < kFar; n += 7) if (mayKeep(uint8_t(n)) && engaged(uint8_t(n)) && keepBooks(uint8_t(n))) muster(lands.back());
    for (auto& k : lands) if (k.rule && !nations[k.nation].fallen && (hour / 24 + k.nation) % 7 == 0) { reach(k); if (k.nation != player) minister(k); }
}

// Whether what it buys and sells can still get there: a partner who is an enemy, has fallen or trades no more with it is none, and what goes by sea goes as safely as the seas are for it.
void Campaign::reach(Country& k) {
    const auto& routes = k.files->data->routes;
    auto of = [&](const std::string& name) { for (size_t i = 1; i < nations.size(); ++i) if (nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    int64_t all = 0, open = 0;
    if (sea.book) for (size_t r = 0; r < sea.book->routes.size() && r < sea.traffic.size(); ++r) if (const auto& q = sea.book->routes[r]; q.nations[0] == k.nation || q.nations[1] == k.nation) {
        const auto& t = sea.traffic[r];
        all += q.ships, open += int64_t(q.ships) * (t.why == uint8_t(navy::Stop::Ice) ? 1000 : t.open) / 1000 * (t.passed + t.sunk > 20 ? t.passed * 1000 / (t.passed + t.sunk) : 1000) / 1000;
    }
    const int safe = all ? int(open * 1000 / all) : 1000;
    std::map<uint8_t, int> known_;                              // the player is told the way as it is; for the others it is enough whether somebody trades with them at all
    for (size_t i = 0; i < routes.size(); ++i) if (const auto& r = routes[i]; !r.who.empty()) {
        int part = 0, whole = 0, w = 1000;
        for (auto& name : r.who) {                              // the first has the greatest share of it: each half as much as the one before
            const uint8_t n = of(name);
            int has = 1000;
            if (!n) has = r.ship ? safe : 1000;                 // a land that is no country of ours
            else if (nations[n].fallen || enemies(n, k.nation) || embargoed(n, k.nation) || embargoed(k.nation, n)) has = 0;
            else if (k.nation == player) { auto [at, fresh] = known_.try_emplace(n, 0); if (fresh) { const Lane l = laneTo(n, k.nation); at->second = l.days ? l.sea ? l.safe : 1000 : 0; } has = at->second; }
            else if (r.ship) has = safe;
            part += has * w / 1000, whole += w, w /= 2;
        }
        // Whom one of them fails the others sell a part of what he did, dearer to bring: half of it. Ours.
        const int got = whole ? part * 1000 / whole : 1000;
        k.economy.flow(int(i), got >= 990 ? 1000 : got ? std::min(1000, got + (1000 - got) / 3) : 0);
    }
}

// What a minister does for a country that the computer leads: once a week he looks what the troops lack, gives floor and steel to that, calls up men for the dead, and buys what nobody at home makes.
void Campaign::minister(Country& k) {
    nation::Economy& e = k.economy;
    const auto& d = *k.files->data;
    const int until = e.today() + 21;
    int64_t need[nation::kKinds] = {}, have[nation::kKinds] = {}, store[nation::kKinds] = {};
    const int64_t men = e.establishment(need);
    for (size_t i = 0; i < d.designs.size(); ++i) have[d.designs[i].kind] += e.fielded(int(i)), store[d.designs[i].kind] += e.depot(int(i));
    // Tanks of whatever weight stand in for each other here.
    for (int i = nation::MediumTank; i <= nation::HeavyTank; ++i) have[nation::LightTank] += have[i], store[nation::LightTank] += store[i], have[i] = store[i] = 0;
    need[nation::Fighter] = d.get("squadrons_fighters") * 1000, need[nation::Bomber] = d.get("squadrons_bombers") * 1000, need[nation::DiveBomber] = d.get("squadrons_dive_bombers") * 1000;
    int64_t lack[nation::kShops] = {}, floor = 0, most = 0;     // thousands of Reichsmark
    int worst = -1;
    for (int i = 0; i < nation::kKinds; ++i) if (need[i] > have[i] + store[i]) {
        int64_t price = 0;
        int shop = -1;
        for (auto& g : d.designs) if (g.kind == i && (shop < 0 || !g.abroad)) price = g.price / 1000, shop = g.shop;
        if (shop < 0) continue;
        const int64_t v = (need[i] - have[i] - store[i]) / 1000 * std::max<int64_t>(price, 1);
        lack[shop] += v;
        if (v > most) most = v, worst = i;
    }
    int64_t shells = 0, asked = 0;
    for (int c = 0; c < nation::kShells; ++c) shells += e.shells(nation::Shell(c));
    for (auto& f : k.asked.front) for (int64_t s : f.shells) asked += s;
    if (asked > 0 && shells < asked * 180) lack[nation::AmmoShop] += (asked * 180 - shells) / 1000 * 33 / 10;          // half a year of what the guns ask for
    for (int s = 0; s < nation::CivilShop; ++s) floor += e.shopFloor(nation::Shop(s));
    static const char* const shop[] = {"ammo", "guns", "tanks", "trucks", "planes"};
    for (int s = 0; s < 5; ++s) {
        // A shop that could make in half a year what is lacking is as large as it should be; a tenth of that and it is told to be half as large again.
        const int64_t year = std::max<int64_t>(1, e.shopFloor(nation::Shop(s)) * 6), want = lack[s] * 100 / year;
        const int per = lack[s] ? int(std::clamp<int64_t>(90 + want / 2, 100, 220)) : 85;
        nation::tilt(e, std::string("floor.") + shop[s], per, until), nation::tilt(e, std::string("steel.") + shop[s], per, until);
    }
    if (nations[k.nation].foes) {
        const int64_t missing = std::max<int64_t>(0, men - e.field());
        nation::tilt(e, "callup.army", missing * 10 > men ? 250 : missing * 40 > men ? 150 : 100, until);
        nation::tilt(e, "fuel.petrol.army", 200, until), nation::tilt(e, "fuel.diesel.army", 200, until);
    }
    // Abroad one order for shells at a time when they will not last four months, and one for what is lacking most; no more than a fifth of what may be spent.
    if (!affairs || !cabinets || cabinets.power[k.nation] < 0) return;
    const auto& all = nation::sellers(countries);
    const int64_t purse = std::max<int64_t>(0, e.gold() - d.get("exchange_kept"));
    auto buys = [&](auto&& what, double pieces) {
        for (auto& o : orders) if (o.to == k.nation && !o.over && size_t(o.seller) < all.size() && what(all[o.seller])) return;
        int best = -1, sum = 0;
        for (size_t i = 0; i < all.size(); ++i) if (what(all[i]) && mayOrder(int(i), k.nation, 1)) {
            int s = 0;
            for (auto& q : wouldArm(sellerOf(int(i)), k.nation)) s += q.weight;
            if (s >= 0 && (best < 0 || s > sum)) best = int(i), sum = s;
        }
        if (best < 0) return;
        const nation::Seller& s = all[size_t(best)];
        if (const int n = int(std::min<double>({double(purse) / 5 / s.price, pieces, s.month * 6.0})); n >= std::max(1, s.month / 2)) order(best, k.nation, n);
    };
    if (asked > 0 && shells < asked * 120) buys([](const nation::Seller& s) { return s.shells; }, double(asked * 120 - shells) / 1000);
    if (worst >= 0) buys([&](const nation::Seller& s) { return !s.shells && (s.kind == worst || (worst == nation::LightTank && s.kind == nation::MediumTank)); }, double(need[worst] - have[worst] - store[worst]) / 1000);
}

// ---- Weapons ordered abroad ------------------------------------------------------------------------------------
uint8_t Campaign::sellerOf(int seller) const {
    const auto& all = nation::sellers(countries);
    if (seller < 0 || size_t(seller) >= all.size()) return 0;
    for (size_t i = 1; i < nations.size(); ++i) if (nations[i].name == all[size_t(seller)].nation) return uint8_t(i);
    return 0;
}
bool Campaign::mayOrder(int seller, uint8_t to, int n, std::string* why) const {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    const auto& all = nation::sellers(countries);
    const uint8_t from = sellerOf(seller);
    const Country* k = books(to);
    if (!from || !k || !k->rule || from == to) return no("That is not possible today");
    const nation::Seller& s = all[size_t(seller)];
    const int today = hour / 24;
    if (today < s.from || today >= s.until || (!s.shells && k->files->data->design(s.design) < 0)) return no("It is not on sale any more");
    if (nations[from].fallen || enemies(from, to) || embargoed(from, to) || embargoed(to, from)) return no("There is no trade between us");
    for (auto& o : orders) if (!o.over && o.to == to && o.seller == uint16_t(seller)) return no("They are still at work on our last order");
    if (k->economy.gold() < int64_t(double(n) * s.price * kDown / 1000)) return no("We have not the gold for the first payment");
    return true;
}
// What speaks for it in the eyes of the seller's government, tenths of points; from 0 on it lets them go.
std::vector<states::Cause> Campaign::wouldArm(uint8_t from, uint8_t to) const {
    std::vector<states::Cause> l;
    const int p = cabinets ? cabinets.power[from] : -1, o = cabinets ? cabinets.power[to] : -1;
    auto add = [&](int weight, std::string text) { if (weight) l.push_back({weight, std::move(text), false}); };
    add(140, "Its works live by such orders, and they are paid for");
    if (p < 0 || o < 0) return l;
    states::States s = cabinets.states;
    s.show(view());
    const std::string him = s.us(o);
    // Whoever wants something of a country, or is about to march into it, sells it no guns.
    bool quarrel = s.tie(p, o).bond == states::Bond::Hostile || s.tie(p, o).bond == states::Bond::War;
    for (size_t q = 0; q < cabinets.data->questions.size() && !quarrel; ++q) if (const auto& x = cabinets.data->questions[q]; x.target == p || x.target == o)
        if (const auto& g = s.crisis(int(q)); g.stage >= states::States::Asked && g.stage <= states::States::Fighting) quarrel = (x.claimant >= 0 ? x.claimant : g.claimant) == (x.target == p ? o : p);
    if (quarrel) add(-900, "The two are on bad terms");
    add(-s.alarm(p, o) / 2, "It is wary of " + him);
    if (nations[from].foes) add(nations[from].foes & nations[to].foes ? -40 : -260, "Its own army needs all that its works make");
    else if (engaged(from)) add(-90, "Its own army waits for the same guns");
    if (nations[from].foes & nations[to].foes) add(120, "The two fight the same war");
    if (s.trusts(p, o) < 0) add(s.trusts(p, o) / 3, "It does not rely on " + him);
    for (size_t n = 1; n < nations.size(); ++n) if (const int q = cabinets.power[n]; q >= 0 && q != p && q != o && !nations[n].fallen) {
        const auto us = s.tie(o, q).bond;
        if ((enemies(to, uint8_t(n)) || us == states::Bond::Hostile) && s.word(p, q, o) >= 12) { add(-300, "It has given " + s.the(q) + " its word"); break; }
    }
    // Nobody arms the friend of his enemy.
    for (size_t n = 1; n < nations.size(); ++n) if (enemies(from, uint8_t(n)) && friends(to, uint8_t(n))) { add(-300, "We stand beside " + (cabinets.power[n] >= 0 ? s.the(cabinets.power[n]) : nations[n].name)); break; }
    if (const Trade t = armsLaw(from, to); t == Trade::Never) add(-900, "Its law forbids it to sell arms to whoever is at war");
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return std::abs(a.weight) > std::abs(b.weight); });
    return l;
}
bool Campaign::order(int seller, uint8_t to, int n) {
    if (n <= 0 || !mayOrder(seller, to, n)) return false;
    const nation::Seller& s = nation::sellers(countries)[size_t(seller)];
    ArmsOrder o;
    o.from = sellerOf(seller), o.to = to, o.seller = uint16_t(seller), o.design = s.design, o.name = s.name, o.since = hour / 24, o.pieces = n, o.month = std::max(1, s.month), o.price = int32_t(s.price * 1000), o.next = o.since + s.first * 30;
    books(to)->economy.gain(-int64_t(double(n) * s.price * kDown / 1000));
    if (Country* b = books(o.from)) b->economy.gain(int64_t(double(n) * s.price * kDown / 1000));
    if (to == player || o.from == player) say(Event::Note, to, -1, 1, manyOf(n, s.design, s.name) + " ordered in " + cabinets.states.the(cabinets.power[o.from]) + ". The first come in " + std::to_string(s.first) + " months, " + std::to_string(o.month) + " a month", true).other = o.from;
    orders.push_back(std::move(o));
    return true;
}
// Once a day: what the works have ready leaves, what has left arrives.
void Campaign::deliver() {
    const int today = hour / 24;
    for (auto& o : orders) {
        Country* k = books(o.to);
        if (!k) { o.over = true; continue; }
        for (auto& w : o.way) if (w.day <= today && w.n > 0) {
            if (o.design == "shells") k->economy.stockpile(int64_t(w.n) * 1000, kParts);
            else if (const int d = k->files->data->design(o.design); d >= 0) k->economy.seize(d, w.n);
            o.came += w.n;
            if (o.to == player) say(Event::Note, o.to, -1, 1, manyOf(w.n, o.design, o.name) + " have come from " + cabinets.states.the(cabinets.power[o.from]) + (o.came + o.lost >= o.pieces ? ", the last of our order" : ""), true).other = o.from;
            w.n = 0;
        }
        std::erase_if(o.way, [](auto& w) { return !w.n; });
        if (o.over || o.sent >= o.pieces) { o.over = o.over || o.way.empty(); continue; }
        // It is over when the seller cannot or will not: at war for himself he keeps them, whatever has been paid.
        const bool gone = nations[o.from].fallen || enemies(o.from, o.to) || embargoed(o.from, o.to) || embargoed(o.to, o.from), own = nations[o.from].foes && !(nations[o.from].foes & nations[o.to].foes);
        if (gone || own) {
            o.pieces = o.sent, o.over = o.way.empty();
            if (o.to == player) say(Event::Note, o.to, -1, 2, cabinets.states.The(cabinets.power[o.from]) + (gone ? " sends us nothing more: the rest of our order for " : " keeps what is left of our order for ") + o.name + (gone ? " is lost, and what we have paid for it" : ": its own army needs them"), true).other = o.from;
            continue;
        }
        if (today < o.next) continue;
        const Lane l = laneTo(o.from, o.to);
        if (!l.days) { o.next = today + 10; continue; }         // they lie in the works until there is a way
        const int64_t rest = o.price / 1000.0 * (1000 - kDown) / 1000 > 0 ? int64_t(double(o.price) / 1000 * (1000 - kDown) / 1000 * o.month) : 0;
        int n = std::min(o.month, o.pieces - o.sent);
        if (const int64_t gold = k->economy.gold(); rest > 0 && gold < rest * n / o.month) n = int(gold * o.month / rest);        // no money, no goods
        if (n <= 0) { o.next = today + kWait; continue; }
        k->economy.gain(-rest * n / o.month);
        if (Country* b = books(o.from)) b->economy.gain(rest * n / o.month);
        const int through = int((int64_t(n) * l.safe + 999) / 1000);
        o.sent += n, o.lost += n - through, o.next = today + kWait;
        if (through) o.way.push_back({today + l.days, through});
    }
    std::erase_if(orders, [&](auto& o) { return o.over && o.way.empty() && today > o.next + 90; });
}
}  // namespace campaign
