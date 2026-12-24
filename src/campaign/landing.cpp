// Landings on an enemy's shore, and men who are taken off one. docs/landings.md; the rules, held against history, are in shores.hpp; ships, their way and what they lose on it are voyages of
// src/navy/troops.cpp. Three parts: what a staff lays out (considerLanding(), considerAway(): they change nothing), what is ordered (orderLanding(), putOff(), callOff()), and what comes of it, hour by
// hour (overTheSea()). No country, sea or date is named here. Every man who has sailed is in the end ashore, drowned, fallen, taken or back.
#include "campaign.hpp"
#include "map/weather.hpp"
#include "map/world.hpp"
#include "shores.hpp"
#include <algorithm>
#include <functional>
#include <bit>
#include <cmath>

namespace campaign {
namespace {
// All ours.
constexpr int kFound = 6;                                       // squares about the place he points at: there the staff looks for beaches
constexpr int kTrade = 8;                                       // times the ships a country has for troops at any time: so many are taken out of trade in the weeks of preparation, a sixth of its merchant fleet
constexpr int kFirstDays = 12, kEach = 4, kLongest = 75;        // days of preparation: any landing, and more for each division
constexpr int kLoads = 36;                                      // hours on the quay before the ships cast off
constexpr double kKnots = 11.4 * 1852;                          // metres an hour: troops.cpp
constexpr double kBlows = 12;                                   // metres a second: more, and no landing craft goes in; those that need a smooth sea stay at seven
constexpr double kSmooth = 7;
constexpr int kDelays = 3;                                      // days in a row that weather puts it off; then the next days that suit
constexpr int kNear = 2, kDays3 = 14, kDays10 = 30;             // squares: at the beach; there within three days; and in ten
constexpr double kIn3 = 0.55, kIn10 = 0.25;                     // of those who are there within that time so many come
constexpr double kEver = 0.35;                                  // of the enemy's whole army that can walk there, within a month
constexpr int kJoined = 60;                                     // squares with a harbour of its own: no beachhead any more but a front
constexpr int kLift = 14 * 2;                                   // men a transport aircraft brings in a day of two flights
constexpr double kCargo = 2000;                                 // tonnes a steamer brings in one voyage
constexpr int kTail = 97;                                       // per cent of a division on board: the ships cast off

std::string many(int64_t n) { std::string s = std::to_string(n); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
std::string the(const std::string& n) { return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "The " + n : n; }
std::string some(int64_t n) { return many(n < 1000 ? (n + 5) / 10 * 10 : (n + 50) / 100 * 100); }      // as a staff would say it
shores::Kind over(uint8_t land) { return Land(land) == Land::Marsh ? shores::Marsh : Land(land) == Land::Hills ? shores::Hills : Land(land) == Land::Mountain ? shores::Cliff : shores::Open; }
}  // namespace

// ---- What there is to know -------------------------------------------------------------------------------------------------
int Campaign::craft(uint8_t n, bool* calm) const {
    if (!sea) return 0;
    const int table = sea.book->landing(n, hour / 24, calm);
    if (calm && craftBuilt[n] > table) *calm = false;           // what the yards build goes to sea
    return table + craftBuilt[n];
}

double Campaign::gale(int cell) const {
    if (!sea || !sea.book->weather) return 4;
    const map::Sky w = sea.book->weather->at(hour + 0.5, ground->mapX(cell), ground->mapY(cell));
    return std::hypot(double(w.windX), double(w.windY));
}
int Campaign::sizeOf(int cell) const {
    int best = 0;
    if (sea && cell >= 0) for (auto& p : sea.book->ports) if (!p.station && !p.lane.empty() && p.size > best) if (const int c = quayOf(p.at); c >= 0 && ground->apart(c, cell) <= 1) best = p.size;
    return best;
}

// What it knows, or thinks, of divisions that are no friend's: the player what his files say, a staff of the computer what supreme.cpp believes.
std::vector<Campaign::Seen> Campaign::suspected(uint8_t n) const {
    if (n != player || known.size() <= n || known[n].empty()) return believed(n);
    std::vector<Seen> out;
    for (size_t i = 0; i < units.size() && i < known[n].size(); ++i) if (const Report& r = known[n][i]; r.cell >= 0 && !friends(n, units[i].nation) && !units[i].gone_() && ((r.flags & Report::Peace) || hour - r.hour < 45 * 24)) {
        const Type& t = types[size_t(units[i].type)];
        Seen s;
        s.cell = r.cell, s.nation = units[i].nation, s.men = r.men ? r.men : int16_t(t.men / 100), s.strength = r.power ? r.power : int32_t(t.men / 70), s.whole = s.strength;
        out.push_back(s);
    }
    return out;
}

std::string Campaign::shoreName(int cell) const {
    std::string best = place(cell);
    if (best.find(" of ") == std::string::npos) return best;
    double far = 45e3;
    if (sea) for (auto& p : sea.book->ports) if (!p.station) if (const int c = quayOf(p.at); c >= 0) if (const double d = ground->metres(c, cell); d < far) far = d, best = english(p.name);
    return best;
}
std::vector<int> Campaign::strand(int cell, uint8_t n, int most) const {
    const Ground& g = *ground;
    std::vector<std::pair<double, int>> all;
    for (int y = -kFound; y <= kFound; ++y) for (int x = -kFound; x <= kFound; ++x) {
        const int qx = g.x(cell) + x, qy = g.y(cell) + y;
        if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
        const int c = qy * g.w + qx;
        if (!g.land[size_t(c)] || passes(n, owner[size_t(c)]) || !g.byLand(c, cell)) continue;
        bool wet = false;
        for (int d = 0; d < 8 && !wet; ++d) if (const int q = g.step(c, d); q >= 0) wet = !g.land[size_t(q)];
        if (!wet || sea.book->water.nearest({int32_t(g.mapX(c)), int32_t(g.mapY(c))}, 2) < 0) continue;
        all.push_back({g.metres(c, cell) / 8000 + 3 / shores::wide(over(g.land[size_t(c)])) + fort(c) / 25.0 + (sizeOf(c) ? 3 : 0), c});        // not into the harbour itself: that is guarded, and the quays are blown up
    }
    std::sort(all.begin(), all.end());
    std::vector<int> out;
    for (auto& [v, c] : all) if (int(out.size()) < most) out.push_back(c);
    return out;
}
int Campaign::harbourNear(int cell, uint8_t n, int far) const {
    int best = -1;
    double v = 1e9;
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && ground->apart(c, cell) <= far && !passes(n, owner[size_t(c)]) && ground->byLand(c, cell)) if (const double d = ground->metres(c, cell) - 12e3 * p.size; d < v) v = d, best = c;
    return best;
}

// The hour of the first men on the best day from `earliest` on: a day later counts a little less.
int Campaign::landingHour(int cell, int earliest, int most, bool unseen, double* fits) const {
    double lon, lat;
    map::unproject(ground->mapX(cell), ground->mapY(cell), lon, lat);
    const navy::Book::Tide* t = sea.book->tide({int32_t(ground->mapX(cell)), int32_t(ground->mapY(cell))});
    const shores::Tide tide = t ? shores::Tide{lon, lat, t->range, t->high} : shores::Tide{};
    double best = -1;
    int out = earliest;
    for (int d = 0; d <= most; ++d) {
        const int day = (earliest + 23) / 24 + d;
        const shores::Hour h = shores::hour(tide, day + 0.2, lat, calendar::dayOfYear(day), unseen);
        if (const double v = h.fits - 0.012 * d; v > best) best = v, out = day * 24 + std::clamp(int(std::lround(h.at - lon / 15 + 1)), 0, 23), fits ? *fits = h.fits : 0;           // the clock of the game is that of central Europe
    }
    return out;
}

Campaign::Sketch Campaign::considerLanding(uint8_t n, const std::vector<int>& list, int cell, int day, bool surprise) const {
    Sketch s;
    const Ground& g = *ground;
    auto no = [&](const std::string& why) { s.no = why; return s; };
    s.nation = n;
    if (!sea) return no("there are no ships");
    if (cell < 0 || size_t(cell) >= g.size() || !g.land[size_t(cell)]) return no("that is water");
    s.foe = owner[size_t(cell)];
    if (passes(n, s.foe)) return no("that shore is in friendly hands");
    if (!surprise && !enemies(n, s.foe)) return no("that is neutral territory");
    std::vector<int> all;
    for (int i : list) if (i >= 0 && size_t(i) < units.size()) if (const Unit& u = units[size_t(i)]; u.nation == n && !u.gone_() && u.state != State::Mobilising && u.state != State::OnShip && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && !landingOf(i)) (types[size_t(u.type)].name.find("airborne") != std::string::npos ? s.fly : all).push_back(i);
    if (all.empty() && s.fly.empty()) {
        int then = 1 << 30;
        for (int i : list) if (i >= 0 && size_t(i) < units.size()) if (const Unit& u = units[size_t(i)]; u.nation == n && u.state == State::Mobilising && u.ready > hour) then = std::min(then, u.ready);
        return no(then - hour < 400 * 24 ? "nobody of those can sail before " + dateOf((then + 23) / 24) : "nobody of those can sail");
    }
    s.kind = over(g.land[size_t(cell)]);
    std::vector<int> sand = surprise && sizeOf(cell) ? std::vector<int>{cell} : strand(cell, n, int(std::max<size_t>(1, all.size())));
    if (surprise && sizeOf(cell)) s.kind = shores::Harbour;
    if (sand.empty()) return no("no ship can put troops ashore there");
    s.place = sand[0], s.port = surprise && sizeOf(cell) ? cell : harbourNear(s.place, n, 20), s.portSize = s.port >= 0 ? sizeOf(s.port) : 0;
    if (s.kind != shores::Harbour) s.kind = over(g.land[size_t(s.place)]);

    // Ships: for each of the first echelon from the harbour nearest to it. Those for whom there are none sail when the first are back.
    double lost = 0, dead = 0, men = 0;
    std::vector<navy::Point> way;
    int tons = 0;
    const int has = std::max(sea.shipping(n), sea.book->lift[n] * (surprise ? 3 : kTrade)), room = std::max(1, int(sand.size()));
    withShore([&](navy::Shore& v) {
        navy::Navy::Passage_ last;
        for (int i : all) {
            const Unit& u = units[size_t(i)];
            navy::Lift l;
            l.nation = n, l.cargo = -2 - i, l.name = u.name, l.men = u.men, l.tanks = u.tanks, l.from = {int32_t(g.mapX(u.cell)), int32_t(g.mapY(u.cell))}, l.shore = true, l.storm = true;
            const int at_ = sand[std::min(sand.size() - 1, s.units.size())];
            l.to = {int32_t(g.mapX(at_)), int32_t(g.mapY(at_))};
            const navy::Navy::Passage_ r = sea.considerVoyage(l, v, last.way.empty() ? nullptr : &last);
            if (r.way.empty()) { s.no = r.no; continue; }
            last = r;
            if (tons + r.tons > has || int(s.units.size()) >= room) { s.follow.push_back(i); continue; }
            tons += r.tons, s.ships += r.ships, s.units.push_back(i), s.beaches.push_back(at_), s.from.push_back(r.from), lost += double(r.risk) * r.ships, dead += double(r.men) * u.men, men += u.men;
            double length = 0;
            for (size_t k = 0; k + 1 < r.way.size(); ++k) length += navy::apart(r.way[k], r.way[k + 1]);
            if (const int h = int(length / kKnots) + 1; h > s.atSea) s.atSea = h, way = r.way;
        }
    });
    if (s.units.empty() && s.fly.empty()) return no(s.no.empty() ? "there is not enough shipping" : s.no);
    s.no.clear();
    if (s.ships) s.risk = int(std::lround(lost / s.ships));
    if (men > 0) s.lost = int(std::lround(dead / men));

    // The day.
    const int divisions = int(all.size() + s.fly.size());
    s.days = surprise ? 6 : std::min(kLongest, kFirstDays + kEach * divisions - (divisions > 4 ? divisions - 4 : 0));
    double fits = 1;
    if (day >= 0 && !surprise) {
        const int from = std::max(day / 24, (hour + s.days * 24) / 24);
        s.hour = landingHour(s.place, from * 24, 0, false, &fits);
    } else s.hour = surprise ? std::max(day, hour + s.atSea + kLoads + 6) : landingHour(s.place, hour + s.days * 24, 40, false, &fits);
    if (!surprise) {
        for (int d = 1; d <= 34 && s.later < 0; ++d) { double f = 0; const int h = landingHour(s.place, (s.hour / 24 + d) * 24, 0, false, &f); if (f >= std::min(0.8, fits - 0.1)) s.later = h; }
        for (int d = 1; d <= 34 && s.sooner < 0; ++d) if ((s.hour / 24 - d) * 24 >= hour + s.days * 24 - 23) { double f = 0; const int h = landingHour(s.place, (s.hour / 24 - d) * 24, 0, false, &f); if (f >= std::min(0.8, fits - 0.1)) s.sooner = h; }
    }
    const navy::Book::Tide* tide = sea.book->tide({int32_t(g.mapX(s.place)), int32_t(g.mapY(s.place))});
    s.moon = shores::lit(s.hour / 24.0), s.tide = tide ? shores::range({0, 0, tide->range, tide->high}, s.hour / 24.0) : 0;

    // The first waves. What the craft hold is shared out among the beaches; a harbour that is entered by surprise takes warships at its quays.
    s.craft = craft(n, &s.calm);
    int used = 0;
    for (auto& l : landings) if (l.live() && !l.away && l.nation == n && l.phase < Landing::Ashore) used += s.craft / 2;
    s.craft = std::max(0, s.craft - used);
    double own3 = 0, own = 0, full = 0;
    for (size_t k = 0; k < s.units.size(); ++k) {
        const Unit& u = units[size_t(s.units[k])];
        const double rate = shores::rate(shores::Kind(s.kind), double(s.craft) / double(s.units.size()), std::max(1, s.ships / int(s.units.size())), s.kind == shores::Harbour ? s.portSize : 0, false);
        s.wave += int(std::min<double>(u.men, std::max(rate, double(s.craft) / double(s.units.size()))));
        s.ashoreDay += int(std::min<double>(u.men, rate * 16));
        own3 += 10 * potential(u) * std::min(1.0, rate * 40 / std::max(1, u.men)), own += 10 * potential(u);
    }
    double air3 = 0;
    int seats = 0;
    for (auto& w : wings) if (w.nation == n && w.role == Role::Transport && g.metres(w.cell, s.place) < w.reach * 1000.0) seats += w.ready * kLift;
    for (int i : s.fly) { const double part = std::min(1.0, double(seats) * 3 / std::max(1, units[size_t(i)].men)); air3 += 10 * potential(units[size_t(i)]) * part * 0.7, own += 10 * potential(units[size_t(i)]); }
    if (!s.fly.empty() && seats < 300 && s.units.empty()) return no("there are not enough transport aircraft within reach");
    full = own;
    for (int i : s.follow) full += 10 * potential(units[size_t(i)]);

    // Who is there, and who can be: as far as it is known.
    const auto files = suspected(n);
    double at_ = 0, three = 0, month = 0, whole = 0;
    std::vector<std::pair<int, double>> before;
    for (auto& q : files) if (q.nation == s.foe || friends(s.foe, q.nation)) {
        const bool byLand = g.byLand(q.cell, s.place);
        const double unarmed = surprise && !war(q.nation) ? 0.35 : 1;
        int near = 1 << 20;
        for (int c : sand) near = std::min(near, g.apart(c, q.cell));
        if (near <= kNear) at_ += q.strength * unarmed, ++s.divisions, s.men += q.men * 100;
        else if (near <= kDays3 && byLand) three += kIn3 * q.strength * unarmed, ++s.coming;
        else if (near <= kDays10 && byLand) three += kIn10 * 0.5 * q.strength * unarmed;
        if (byLand) month += kEver * q.whole, whole += q.whole;
    }
    int stands = 0;
    for (int c : sand) stands = std::max(stands, fort(c));
    s.works = stands;
    static const double kLand[] = {1, 1, 1.2, 1.2, 1.35, 1.8};
    const double holds = 1.2 * kLand[g.land[size_t(s.place)]] * (1.35 + 2.0 * stands / 100);
    // Sea and sky.
    withShore([&](navy::Shore& v) { if (!way.empty()) std::tie(s.seaOurs, s.seaTheirs) = sea.rules(n, way, v); });
    double sky[2] = {};
    for (auto& w : wings) if (w.role == Role::Fighter && w.ready > 0) for (int k = 0; k < 2; ++k) if (k ? w.nation == s.foe || friends(s.foe, w.nation) : friends(n, w.nation)) { const double d = g.metres(w.cell, s.place) / 1000; const int planes = d <= w.reach * 0.85 ? w.ready : d <= w.reach * 2.5 ? w.ready / 5 : 0; sky[k] += planes * w.quality / 100.0, (k ? s.skyTheirs : s.skyOurs) += planes; }
    // The second week.
    s.needs = int(shores::kNeeds * divisions), s.beachBrings = int(shores::overBeach(shores::Kind(s.kind), double(s.craft) / std::max<size_t>(1, s.units.size()), false)) * std::max(1, int(s.units.size()));
    s.portBrings = s.portSize ? int(shores::overQuay(s.portSize, 6, !surprise)) : 0;
    s.feeds = int(s.beachBrings / shores::kNeeds);
    const bool near = s.port >= 0 && g.apart(s.port, s.place) <= 6;

    // The sum, the same as for everybody.
    command::Coast& c = s.coast;
    c.aim = 500, c.ours = int32_t(own3 * (1 - s.lost / 1000.0) + air3), c.theirs = int32_t(std::max(5.0, at_ * holds + three));
    c.oursLater = int32_t(std::min(full, own / std::max(1, divisions) * (s.feeds + (near ? s.portBrings / shores::kNeeds : 0) + 0.5))), c.theirsLater = int32_t(std::max(5.0, std::min(whole, at_ + three + month * (surprise ? 0.5 : 1))));
    c.ships = int16_t(s.units.empty() ? 100 : 100 * s.units.size() / std::max<size_t>(1, std::min(all.size(), s.units.size() + s.follow.size()))), c.craft = int16_t(s.kind == shores::Harbour ? 100 : std::min(100, 30 + 70 * s.wave / std::max(1, 3000 * int(std::max<size_t>(1, s.units.size())))));
    c.sea = int16_t(way.empty() ? 0 : std::clamp(command::log2of(int64_t(s.seaOurs), int64_t(s.seaTheirs) + 5), -500, 500)), c.sky = int16_t(std::clamp(command::log2of(int64_t(sky[0]) + 10, int64_t(sky[1]) + 10), -500, 500));
    c.fed = int16_t(std::min(100, 100 * (s.beachBrings + (near ? s.portBrings : 0)) / std::max(1, s.needs)));
    c.air = int16_t(own3 + air3 > 0 ? 100 * air3 / (own3 + air3) : 0), c.hours = int16_t(s.atSea), c.lost = int16_t(s.lost), c.surprise = surprise;
    s.sum = command::shore(c), s.way = way;
    // How likely: ashore by the odds of the first days, there after a month by those of the month and by bread. The slopes are ours.
    auto likely = [](double x) { return int(std::lround(100 / (1 + std::exp2(-1.6 * x)))); };
    s.chance = std::clamp(likely(command::log2of(c.ours, c.theirs) / 100.0 + 0.8) * (1000 - s.risk) / 1000, 1, 97);
    s.stays = std::clamp(s.chance * likely(command::log2of(c.oursLater, c.theirsLater) / 100.0 + 0.9 + (c.fed < 80 ? (c.fed - 80) / 25.0 : 0) + std::min<int>(0, c.sea) / 200.0) / 100, 1, 95);
    s.ok = true;
    return s;
}

// Where they can come down to the sea: the harbour of ours nearest to them, or else a beach that is ours. -1: nowhere.
int Campaign::wayOut(uint8_t n, const std::vector<int>& all, int cell) const {
    const Ground& g = *ground;
    double best = 1e9;
    int out = -1;
    const std::vector<uint8_t> mine = landOf(n, {units[size_t(all[0])].cell});
    for (int c : g.landCells) if (mine[size_t(c)] && passes(n, owner[size_t(c)]) && g.apart(c, cell) <= 24 && !hostileNear(c, n)) {
        bool wet = false;
        for (int d = 0; d < 8 && !wet; ++d) if (const int q = g.step(c, d); q >= 0) wet = !g.land[size_t(q)];
        if (!wet || sea.book->water.nearest({int32_t(g.mapX(c)), int32_t(g.mapY(c))}, 2) < 0) continue;
        const int size = sizeOf(c);
        if (const double v = g.metres(c, cell) / 8000 + (size ? -5.0 * size : 2 / shores::wide(over(g.land[size_t(c)]))); v < best) best = v, out = c;
    }
    return out;
}

// Behind narrows that his enemy commands: a sea that is `closed` for whoever has no harbour in it (data/navy/basins.tsv: the Baltic), with a great harbour of the enemy's in it. Nobody's transports go in or out.
bool walled(const Campaign& c, uint8_t n, navy::Point at, const std::function<int(navy::Point)>& quay) {
    const auto& book = *c.sea.book;
    const int b = book.basin(at);
    if (b < 0 || book.basins[size_t(b)].closed != 1) return false;
    return std::any_of(book.ports.begin(), book.ports.end(), [&](auto& q) { const int k = !q.station && q.size >= 3 && book.basin(q.at) == b ? quay(q.at) : -1; return k >= 0 && c.enemies(n, c.owner[size_t(k)]); });
}
// Coming away: so many a day from the harbour, if it is still ours, and from the beaches; by the front, how long it can last.
Campaign::Sketch Campaign::considerAway(uint8_t n, const std::vector<int>& list, int cell) const {
    Sketch s;
    const Ground& g = *ground;
    auto no = [&](const std::string& why) { s.no = why; return s; };
    s.nation = n, s.away = true;
    if (!sea) return no("there are no ships");
    std::vector<int> all;
    double x = 0, y = 0;
    for (int i : list) if (i >= 0 && size_t(i) < units.size()) if (const Unit& u = units[size_t(i)]; u.nation == n && u.inField() && u.state != State::Mobilising && !landingOf(i)) all.push_back(i), x += g.x(u.cell), y += g.y(u.cell);
    if (all.empty()) return no("nobody of those stands on land");
    if (cell < 0) cell = std::clamp(int(y / double(all.size())), 0, g.h - 1) * g.w + std::clamp(int(x / double(all.size())), 0, g.w - 1);
    s.place = wayOut(n, all, cell);
    if (s.place < 0) return no("they cannot get to the sea");
    s.portSize = sizeOf(s.place), s.port = s.portSize ? s.place : -1, s.kind = s.portSize ? shores::Harbour : over(g.land[size_t(s.place)]);
    const std::vector<uint8_t> mine = landOf(n, {units[size_t(all[0])].cell});
    std::stable_sort(all.begin(), all.end(), [&](int a, int b) { return hostileNear(units[size_t(a)].cell, n) != hostileNear(units[size_t(b)].cell, n) ? !hostileNear(units[size_t(a)].cell, n) : g.apart(units[size_t(a)].cell, s.place) < g.apart(units[size_t(b)].cell, s.place); });        // who has no enemy before him goes first, the rear-guard last
    s.units = all;
    for (int i : all) { const Unit& u = units[size_t(i)]; s.men += u.men, s.guns += u.guns, s.tanks += u.tanks + u.broken; }
    s.ships = std::min(40, std::max(4, sea.shipping(n) * 2 / 3500));
    // To the nearest harbour of ours on other land. Out of a sea behind narrows (data/navy/basins.tsv: the Baltic) nobody comes while the enemy has a great harbour in it: from Gdynia to Leith the ships would go through the
    // Sound under German guns, and those who meet them would come in by the same way.
    const navy::Point here_{int32_t(g.mapX(s.place)), int32_t(g.mapY(s.place))};
    const auto quay_ = [this](navy::Point p) { return quayOf(p); };
    const bool walled_ = walled(*this, n, here_, quay_);
    double way = 1e18;
    int home_ = -1;
    for (size_t p = 0; p < sea.book->ports.size(); ++p) if (const auto& q = sea.book->ports[p]; !q.station && q.size >= 2 && !q.lane.empty() && (sea.book->basin(q.at) == sea.book->basin(here_) || (!walled_ && !walled(*this, n, q.at, quay_)))) if (const int c = quayOf(q.at); c >= 0 && passes(n, owner[size_t(c)]) && !mine[size_t(c)]) if (const double d = g.metres(c, s.place); d < way) way = d, home_ = int(p);
    if (home_ < 0) return no(walled_ ? "the enemy holds the way out of this sea" : "there is no harbour of ours to take them to");
    s.from = {home_}, s.atSea = int(way * 1.25 / kKnots) + 1, s.days = (s.atSea + 12) / 24;
    double sky[2] = {};
    for (auto& w : wings) if (w.role == Role::Fighter && w.ready > 0 && g.metres(w.cell, s.place) < w.reach * 850.0) { if (friends(n, w.nation)) sky[0] += w.ready, s.skyOurs += w.ready; else if (enemies(n, w.nation)) sky[1] += w.ready, s.skyTheirs += w.ready; }
    double lon, lat;
    map::unproject(g.mapX(s.place), g.mapY(s.place), lon, lat);
    const double dark = shores::night(lat, calendar::dayOfYear(hour / 24));
    const bool theirs = sky[1] > sky[0] * 1.3 + 10;
    s.perDay = int(dark * shores::away(s.portSize, 2, s.ships, false, theirs, false) + (24 - dark) * shores::away(s.portSize, 2, s.ships, true, theirs, false));
    const int takes = s.atSea + 8 + s.men * 24 / std::max(1, s.perDay);
    s.hour = hour + takes;
    // How long the line holds: by what is known to stand before it.
    double foe = 0, own = 0;
    for (auto& q : suspected(n)) if (enemies(n, q.nation)) { int d = 1 << 20; for (int i : all) d = std::min(d, g.apart(units[size_t(i)].cell, q.cell)); if (d <= 6) foe += q.strength; }
    for (int i : all) own += 10 * double(power(units[size_t(i)], false) * shield(units[size_t(i)]));
    const double holds = foe <= own * 0.4 ? 90 : std::clamp(8.0 * std::pow(own / std::max(1.0, foe), 1.3), 0.5, 60.0);
    s.leaves = std::max(0, s.men - int(std::max(0.0, holds * 24 - s.atSea - 8) / 24 * s.perDay)), s.stays = int(std::min(90.0, holds));
    withShore([&](navy::Shore& v) { s.way = {{int32_t(g.mapX(s.place)), int32_t(g.mapY(s.place))}, sea.book->ports[size_t(home_)].at}, std::tie(s.seaOurs, s.seaTheirs) = sea.rules(n, s.way, v); });
    s.ok = true;
    return s;
}

// ---- What is ordered ---------------------------------------------------------------------------------------------------------
int Campaign::orderLanding(const Sketch& s) {
    if (!s.ok) return -1;
    Landing l;
    l.id = ++landings_, l.nation = s.nation, l.foe = s.foe, l.place = s.place, l.port = s.port, l.away = s.away, l.surprise = s.coast.surprise, l.ordered = hour, l.hour = s.away ? hour + s.atSea + 8 : s.hour, l.name = shoreName(s.port >= 0 && ground->apart(s.port, s.place) <= 6 ? s.port : s.place);
    auto add = [&](int i, int beach, bool flies) { Landing::Part p; p.unit = i, p.beach = beach, p.was = units[size_t(i)].hq, p.flies = flies; l.parts.push_back(p); };
    for (size_t k = 0; k < s.units.size(); ++k) add(s.units[k], s.away ? s.place : s.beaches[k], false);
    for (size_t k = 0; k < s.follow.size(); ++k) add(s.follow[k], s.beaches.empty() ? s.place : s.beaches[k % s.beaches.size()], false);
    for (int i : s.fly) add(i, s.place, true);
    std::vector<int> list;
    for (auto& p : l.parts) list.push_back(p.unit);
    if (!s.away) {                                              // a staff of its own, from the first day of the work
        const int cell = units[size_t(list[0])].cell;
        if (s.nation == player) l.hq = found(list, unusedName("Landing Force " + l.name));
        else {
            Hq q;
            q.id = "landing:" + std::to_string(l.id), q.name = "Landing Force " + l.name, q.nation = s.nation, q.level = 2, q.stance = Stance::Stand, q.cell = cell, q.until = hour;
            for (int h = units[size_t(list[0])].hq; h >= 0; h = hqs[size_t(h)].parent) if (hqs[size_t(h)].level > 2) { q.parent = int16_t(h); break; }
            hqs.push_back(std::move(q)), l.hq = int(hqs.size()) - 1;
            for (int i : list) units[size_t(i)].hq = int16_t(l.hq);
            rebuild();
        }
        told(list, -1);
    }
    for (int i : list) {
        Unit& u = units[size_t(i)];
        stopVoyage(i);
        if (!s.away) u.nextTarget = -1, u.detached = std::max(u.detached, l.hour + 48), u.post = -1, u.spare = u.goes = false, u.stand = -1;
        else if (u.nation == player) u.held = true;
    }
    landings.push_back(std::move(l));
    if (landings.size() > 40) for (size_t k = 0; k < landings.size(); ++k) if (!landings[k].live()) { landings.erase(landings.begin() + long(k)); break; }
    return landings_;
}
bool Campaign::putOff(int id, int day) {
    for (Landing& l : landings) if (l.id == id && l.phase == Landing::Gathers && !l.away && std::none_of(l.parts.begin(), l.parts.end(), [](auto& p) { return p.is != Landing::Part::Waits; })) {
        const int from = std::max(day / 24, hour / 24 + 3);
        l.hour = landingHour(l.place, from * 24, 0, false);
        for (auto& p : l.parts) units[size_t(p.unit)].detached = l.hour + 48;
        return true;
    }
    return false;
}
bool Campaign::callOff(int id) {
    for (Landing& l : landings) if (l.id == id && l.live() && (l.phase < Landing::Storms || l.away)) {
        for (auto& p : l.parts) if (p.is == Landing::Part::Boards && !l.away) stopVoyage(p.unit);
        concludes(l, Landing::CalledOff);
        return true;
    }
    return false;
}

// ---- What comes of it ----------------------------------------------------------------------------------------------------------
float Campaign::overBeach(int i) const {
    for (auto& l : landings) if (l.phase >= Landing::Storms && l.live() && !l.away) for (auto& p : l.parts) if (p.unit == i) {
        if (p.is != Landing::Part::OnLand || !sea) return 1;
        const navy::Voyage* v = sea.voyage(i);
        return v && v->leg == navy::Voyage::Landing ? std::clamp(float(p.ashore) / float(std::max(1, units[size_t(i)].men)), 0.05f, 1.0f) : 1.0f;
    }
    return 1;
}
void Campaign::tonnage() {
    sea.gathered.fill(0);
    for (auto& l : landings) if (l.live() && sea) {
        const int32_t has = sea.book->lift[l.nation];
        sea.gathered[l.nation] = std::max(sea.gathered[l.nation], has * (l.surprise ? 2 : l.away ? 3 : l.phase > Landing::Gathers ? kTrade - 1 : std::clamp((hour - l.ordered) * (kTrade - 1) / std::max(1, (l.hour - l.ordered) * 2 / 3), 0, kTrade - 1)));
    }
}

bool Campaign::board(Landing& l, Landing::Part& p, bool storm_) {
    Unit& u = units[size_t(p.unit)];
    if (!storm_) {
        if (const auto r = orderVoyage(p.unit, p.beach); !r.ok) return false;
        p.is = Landing::Part::Boards, p.men = u.men;
        return true;
    }
    navy::Lift a;
    a.nation = u.nation, a.cargo = p.unit, a.name = u.name, a.men = u.men, a.tanks = u.tanks, a.from = {int32_t(ground->mapX(u.cell)), int32_t(ground->mapY(u.cell))}, a.to = {int32_t(ground->mapX(p.beach)), int32_t(ground->mapY(p.beach))}, a.shore = a.storm = true, a.swift = l.surprise;
    navy::Navy::Passage_ r;
    withShore([&](navy::Shore& v) {
        r = sea.considerVoyage(a, v);
        if (!r.ok) return;
        double length = 0;
        for (size_t k = 0; k + 1 < r.way.size(); ++k) length += navy::apart(r.way[k], r.way[k + 1]);
        a.leave = l.hour - int(length / kKnots) - 1, r = sea.orderVoyage(a, v);
    });
    if (!r.ok) return false;
    std::erase_if(voyageTo_, [&](auto& q) { return q.first == p.unit; }), std::erase_if(waits_, [&](auto& q) { return q.first == p.unit; }), voyageTo_.push_back({p.unit, p.beach});
    if (std::find(crossed_.begin(), crossed_.end(), p.unit) == crossed_.end()) crossed_.push_back(p.unit);
    p.is = Landing::Part::Boards, p.men = u.men, l.ships = int16_t(l.ships + r.ships);
    return true;
}

// Weeks of work in the harbours are seen by somebody: the more, the longer it lasts and the greater it is, and sooner by whoever has aircraft that reach those harbours.
void Campaign::noticed(Landing& l) {
    if (l.away) return;
    for (int o : at_war_) if (const auto foe = uint8_t(o); (enemies(l.nation, foe) || foe == l.foe) && !l.known.has(foe) && !nations[foe].fallen) {
        const double done = std::clamp(double(hour - l.ordered) / std::max(1, l.hour - l.ordered), 0.1, 1.0);
        double eyes = 0.4;
        for (auto& w : wings) if (w.role == Role::Recon && w.ready > 2 && friends(foe, w.nation) && !friends(l.nation, w.nation) && ground->metres(w.cell, units[size_t(l.parts[0].unit)].cell) < w.reach * 1300.0) { eyes = 1.4; break; }
        if (double(unit(l.id * 64 + foe, 210)) < (l.surprise ? 0.25 : 1) * eyes * done * (0.006 + 0.004 * double(l.parts.size()))) {
            l.known.add(foe);
            if (foe == player) say(Event::Shore, foe, units[size_t(l.parts[0].unit)].cell, 3, the(nations[l.nation].name) + " is gathering ships and landing craft: a landing is being prepared", true).other = l.nation;
            if (l.nation == player) say(Event::Shore, player, units[size_t(l.parts[0].unit)].cell, 2, "The enemy seems to have noticed what is being prepared for " + l.name, true).other = foe;
        }
    }
}

// From the order until the first men are ashore.
void Campaign::prepares(Landing& l) {
    using Part = Landing::Part;
    const uint8_t n = l.nation;
    for (auto& p : l.parts) if (p.is == Part::Waits && units[size_t(p.unit)].gone_()) p.is = Part::Gone;
    const bool foe = enemies(n, owner[size_t(l.place)]), waits_ = l.surprise && hour < l.hour + 48;
    if (nations[n].fallen || (!foe && !waits_) || std::all_of(l.parts.begin(), l.parts.end(), [](auto& p) { return p.is == Part::Gone; })) {
        for (auto& p : l.parts) if (p.is == Part::Boards) stopVoyage(p.unit);
        concludes(l, l.phase == Landing::Sails && foe ? Landing::Thrown : Landing::CalledOff);
        return;
    }
    if (hour % 24 == 9) noticed(l);
    int sails = l.hour;                                         // the hour in which the first ships cast off
    for (auto& p : l.parts) if (const navy::Voyage* v = p.is == Part::Boards ? sea.voyage(p.unit) : nullptr) sails = std::min(sails, v->sails);
    // To the harbours: whoever is far from them goes there by rail in the weeks before.
    if (hour % 12 == 8) for (auto& p : l.parts) if (Unit& u = units[size_t(p.unit)]; p.is == Part::Waits && !p.flies && hour < l.hour - 72 && u.inField() && u.train == Rail::None && u.assault < 0 && u.state != State::Away) {
        int quay = -1;
        double far = 1e18;
        for (auto& q : sea.book->ports) if (!q.station && q.size >= 2 && !q.lane.empty()) if (const int c = quayOf(q.at); c >= 0 && passes(n, owner[size_t(c)]) && ground->byLand(c, u.cell)) if (const double d = ground->metres(c, u.cell) + 0.5 * ground->metres(c, l.place) - 15e3 * q.size; d < far) far = d, quay = c;
        if (quay >= 0 && ground->apart(quay, u.cell) > 6 && u.target != quay && !entrain(p.unit, quay)) send(u, Mission::Withdraw, quay, 0);
    }
    // On board: as long before as loading and the way take.
    if (hour % 3 == 0) for (auto& p : l.parts) if (p.is == Part::Waits && !p.flies && p.beach >= 0) if (const Unit& u = units[size_t(p.unit)]; u.train == Rail::None && u.assault < 0 && u.state != State::Away) {
        const int way = int(ground->metres(u.cell, l.place) * 1.4 / kKnots);
        if (hour < l.hour - way - kLoads - 24) continue;
        if (hour > l.hour + 12) break;
        if (std::any_of(l.parts.begin(), l.parts.end(), [&](auto& q) { return q.beach == p.beach && q.is == Part::Boards; })) continue;          // one on each beach; the others follow
        if (!board(l, p, true)) continue;
    }
    // Wind: the ships do not cast off into a gale. Three days, and then the next that suit.
    bool calm = false;
    craft(n, &calm);
    if (!l.surprise && hour == sails - 1 && sails > hour && gale(l.place) > (calm ? kSmooth : kBlows)) {
        ++l.delays;
        const int then = l.delays % kDelays ? l.hour + 24 : landingHour(l.place, l.hour + 24, 30, false), more = then - l.hour;
        l.hour = then;
        for (auto& p : l.parts) if (navy::Voyage* v = sea.find(p.unit)) v->what.leave += more, v->sails += more, v->until = v->sails;
        for (auto& p : l.parts) if (Unit& u = units[size_t(p.unit)]; !u.gone_()) u.detached = l.hour + 48;
        say(Event::Shore, n, l.place, n == player ? 2 : 0, "Gale off " + l.name + ": the landing is put off to " + dateOf(l.hour / 24), true);
    }
    for (auto& p : l.parts) if (const navy::Voyage* v = p.is == Part::Boards ? sea.voyage(p.unit) : nullptr; v && v->leg == navy::Voyage::Sailing && l.phase == Landing::Gathers) {
        l.phase = Landing::Sails;
        say(Event::Shore, n, quayOf(sea.book->ports[size_t(v->from)].at), n == player ? 2 : 1, "The ships for " + l.name + " have sailed", true);
    }
    if (l.phase == Landing::Sails && hour >= l.hour - 3) drops(l);
    // Nobody sailed on the day: there were no ships, or no way.
    if (l.phase == Landing::Gathers && hour > l.hour + 6) {
        if (std::all_of(l.parts.begin(), l.parts.end(), [](auto& p) { return p.flies || p.is == Part::Gone; })) { l.phase = Landing::Sails; drops(l); }
        else if (l.surprise || ++l.delays > 40) { for (auto& p : l.parts) if (p.is == Part::Boards) stopVoyage(p.unit); concludes(l, Landing::CalledOff); }
        else l.hour += 24;
    }
}

// Whoever comes by air: some hours before the boats, behind the beach or on the harbour, where nobody stands; and into the enemy's fire where there is no such place.
void Campaign::drops(Landing& l) {
    using Part = Landing::Part;
    const Ground& g = *ground;
    for (auto& p : l.parts) if (p.flies && p.is == Part::Waits) {
        Unit& u = units[size_t(p.unit)];
        if (u.gone_() || !u.inField() || u.train != Rail::None || u.assault >= 0 || u.state == State::Away || !enemies(l.nation, owner[size_t(l.place)])) continue;
        int seats = 0;
        for (auto& w : wings) if (w.nation == l.nation && w.role == Role::Transport && g.metres(w.cell, l.place) < w.reach * 1000.0) seats += w.ready * kLift;
        if (seats < 300) { p.is = Part::Back; say(Event::Shore, l.nation, u.cell, 1, u.name + " stays on the ground: there are not enough transport aircraft within reach", true); continue; }
        int spot = -1;
        double best = 1e9;
        for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) if (const int qx = g.x(l.place) + x, qy = g.y(l.place) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) if (const int c = qy * g.w + qx; g.land[size_t(c)] && enemies(l.nation, owner[size_t(c)]) && g.byLand(c, l.place) && Land(g.land[size_t(c)]) != Land::Mountain) {
            bool foe = false;
            for (int j : at(c)) foe |= enemies(l.nation, units[size_t(j)].nation);
            if (const double v = g.metres(c, l.port >= 0 ? l.port : l.place) / 8000 + 1.5 * hostileNear(c, l.nation) + (foe ? 100 : 0); v < best && at(c).size() < 3) best = v, spot = c;
        }
        if (spot < 0 || best >= 100) { p.is = Part::Back; continue; }
        const int men = u.men, near = hostileNear(spot, l.nation), dead = std::min(men / 3, int(men * (0.02 + 0.05 * near) * (0.6 + 0.8 * unit(p.unit, 211))));
        put(p.unit, -1);
        u.state = State::Ready, u.men -= dead, u.lost += dead, nations[l.nation].dead += dead, p.men = men, p.fallen += dead, p.ashore = u.men, p.first = hour, p.is = Part::OnLand, p.beach = spot;
        put(p.unit, spot), take(spot, l.nation);
        u.cohesion = int16_t(std::max(300, u.cohesion - 180 - 60 * near)), u.dug = 0, u.path.clear(), u.next = -1, u.cut = 0, u.target = l.port >= 0 ? l.port : l.place, u.mission = Mission::Attack, u.told = l.nation == player, u.nextTarget = -1;
        if (l.phase < Landing::Storms) l.phase = Landing::Storms, l.begun = hour;
        say(Event::Shore, l.nation, spot, heed(l, 2), u.name + " lands from the air " + (place(spot).find(' ') == std::string::npos ? "at " : "") + place(spot) + (dead > 50 ? ": " + some(dead) + " men are killed or wounded in the drop" : "")).other = l.foe;
        for (int left = std::max(1, dead / 90); left > 0;) { Wing* w_ = nullptr; for (auto& w : wings) if (w.nation == l.nation && w.role == Role::Transport && w.ready > 2 && (!w_ || w.ready > w_->ready)) w_ = &w; if (!w_) break; --w_->planes, --w_->ready, ++nations[l.nation].planesLost, --left; }
    }
}

void Campaign::foothold(Landing& l, Landing::Part& p, int cell) {
    Unit& u = units[size_t(p.unit)];
    u.state = State::Ready, u.train = Rail::None, u.next = u.assault = -1, u.path.clear(), u.dug = 0, u.cut = 0, u.siege = 0;
    put(p.unit, cell), take(cell, l.nation);
    p.is = Landing::Part::OnLand;
    u.told = false, u.nextTarget = -1, u.detached = hour + 6;
    u.mission = Mission::Attack, u.target = l.port >= 0 && enemies(l.nation, owner[size_t(l.port)]) ? l.port : cell;
    if (l.hq >= 0) hqs[size_t(l.hq)].cell = cell;
}
// Back into the sea: of those on the beach some reach the boats, most do not.
void Campaign::thrown(Landing& l, Landing::Part& p) {
    Unit& u = units[size_t(p.unit)];
    if (!sea.voyage(p.unit)) {                                  // and there are no boats
        const int dead = u.men / 8, held = u.men - dead;
        p.fallen += dead, p.taken += held, p.is = Landing::Part::Gone;
        lostAtSea(p.unit, dead, held);
        return;
    }
    const int on = std::clamp(p.ashore, 0, u.men), dead = on / 8, back = on * 3 / 10, held = on - dead - back;
    u.men -= dead + held, u.lost += dead + held, p.fallen += dead, p.taken += held, nations[l.nation].dead += dead, nations[l.nation].prisoners += held;
    u.guns = int16_t(u.guns - u.guns * p.ashore / std::max(1, p.men) / 2), u.cohesion = int16_t(std::max(200, u.cohesion - 100));
    p.ashore = 0, p.is = Landing::Part::Back;
    say(Event::Shore, l.nation, p.beach, heed(l, 2), some(p.fallen) + " men of " + u.name + " are killed or wounded on the beach " + l.at() + " and " + some(held) + " taken prisoner. The rest are on the ships again").other = l.foe;
    bool ok = false;
    withShore([&](navy::Shore& v) { ok = sea.putBack(p.unit, u.men, v); });
}

// An hour on the beaches.
void Campaign::storm(Landing& l) {
    using Part = Landing::Part;
    const Ground& g = *ground;
    std::vector<int> beaches;
    for (auto& p : l.parts) if (p.is != Part::Back && p.is != Part::Gone && units[size_t(p.unit)].gone_()) p.is = Part::Gone;
    for (auto& p : l.parts) if (p.is == Part::Boards) {
        navy::Voyage* v = sea.find(p.unit);
        if (!v || v->leg != navy::Voyage::Landing || !v->what.storm) continue;
        if (!enemies(l.nation, owner[size_t(p.beach)]) && !passes(l.nation, owner[size_t(p.beach)])) {          // the war has not begun: they lie off the coast
            v->until = std::max(v->until, hour + 6);
            if (hour > l.hour + 48) { p.is = Part::Back; withShore([&](navy::Shore& s) { sea.putBack(p.unit, units[size_t(p.unit)].men, s); }); }
            continue;
        }
        if (p.first < 0) {
            p.first = hour;
            if (l.begun < 0) l.begun = hour, say(Event::Shore, l.nation, p.beach, heed(l, 3), l.nation == player ? "Our first men are ashore " + l.at() : the(nations[l.nation].name) + " lands " + l.at() + ": the first men are ashore").other = l.foe;
        }
        l.phase = Landing::Storms, p.is = Part::Wades;
    }
    for (auto& p : l.parts) if (p.is == Part::Wades && std::find(beaches.begin(), beaches.end(), p.beach) == beaches.end()) beaches.push_back(p.beach);
    int crowd = 0;
    for (auto& p : l.parts) crowd += p.is == Part::Wades || p.is == Part::OnLand;
    const double boats = double(craft(l.nation)) / std::max(1, crowd), wind = gale(l.place);
    // Over the beach, in the fight for it and after.
    for (auto& p : l.parts) if (p.is == Part::Wades || p.is == Part::OnLand) if (navy::Voyage* v = sea.find(p.unit); v && v->leg == navy::Voyage::Landing) {
        const Unit& u = units[size_t(p.unit)];
        const int port = sizeOf(p.beach);
        const bool quay = port && (l.surprise || p.is == Part::OnLand);
        const double rate = shores::rate(quay ? shores::Harbour : over(g.land[size_t(p.beach)]), boats, v->ships - std::popcount(v->sunk), quay ? port : 0, wind > kBlows);
        p.ashore = std::min(u.men, p.ashore + int(rate * (0.8 + 0.4 * unit(p.unit, 212))));
        v->until = p.ashore < u.men ? std::max(v->until, hour + 3) : std::min(v->until, hour + 12);        // guns, lorries and stores take half a day more
    }
    for (int c : beaches) {
        std::vector<Part*> ours;
        for (auto& p : l.parts) if (p.is == Part::Wades && p.beach == c) ours.push_back(&p);
        std::vector<int> foes;
        for (int j : at(c)) if (const Unit& u = units[size_t(j)]; enemies(l.nation, u.nation) && u.state != State::Away) foes.push_back(j);
        if (foes.empty()) { for (Part* p : ours) if (at(c).size() < 3 && p->ashore > 0) foothold(l, *p, c); continue; }
        shores::Fight f;
        for (Part* p : ours) { const Unit& u = units[size_t(p->unit)]; f.ashore += double(power(u, true)) * p->ashore / std::max(1, u.men); }
        const Aid ships = fromSea(c, l.nation);
        f.guns = double(ships.guns), f.heavy = double(ships.heavy);
        if (!night() && !zones_.empty()) if (const int s = side(l.nation); s >= 0) f.sky = zones_[size_t(zoneOf(c))].support[s];
        double sum = 0;
        for (int j : foes) { const Unit& u = units[size_t(j)]; const double w = double(power(u, false)); f.stands += w, sum += w * double(shield(u)), f.ready += (double(u.dug) / 1000 * u.cohesion / 1000 - (j == foes[0] ? 0.5 : 0)) / double(j == foes[0] ? 1 : foes.size()); }
        f.shield = sum / std::max(0.01, f.stands), f.ready = std::clamp(f.ready, 0.05, 1.0);
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0) for (int j : at(q)) if (const Unit& u = units[size_t(j)]; enemies(l.nation, u.nation) && u.assault < 0 && u.state == State::Ready) f.help += double(power(u, false));
        f.hours = hour - ours[0]->first, f.shore = l.surprise && sizeOf(c) ? shores::Harbour : over(g.land[size_t(c)]), f.night = night(), f.surprise = l.surprise && hour - l.begun < 12;
        const shores::Round r = shores::round(f);
        int on = 0;
        for (Part* p : ours) on += p->ashore;
        int fell = 0;
        for (Part* p : ours) {
            Unit& u = units[size_t(p->unit)];
            const int dead = std::min(p->ashore, draw(float(r.fallen * p->ashore / std::max(1, on)), p->unit, 213));
            u.men -= dead, u.lost += dead, p->ashore -= dead, p->fallen += dead, nations[l.nation].dead += dead, u.cohesion = int16_t(std::max(0, u.cohesion - draw(float(r.shaken), p->unit, 214)));
            if (navy::Voyage* v = sea.find(p->unit)) v->what.men = std::max(1, v->what.men - dead);
            fell += dead;
        }
        if (craftBuilt[l.nation] > 0) craftLost(l.nation, int(int64_t(craftBuilt[l.nation]) * int(ours.size()) / std::max(1, crowd) * fell / std::max(1, on)));       // the boats before that beach fare as the men in them do
        for (int j : foes) {
            Unit& u = units[size_t(j)];
            const double part = double(power(u, false)) / std::max(0.01, f.stands);
            const int dead = std::min<int>(u.men, draw(float(r.lost * part), j, 215));
            u.men -= dead, u.lost += std::max(1, dead), nations[u.nation].dead += dead, u.cohesion = int16_t(std::max(0, u.cohesion - draw(float(r.shakes), j, 216))), u.dug = int16_t(std::max(0, u.dug - draw(float(3 * r.r), j, 217)));
        }
        for (int j : foes) if (Unit& u = units[size_t(j)]; !u.gone_()) { if (u.men * 100 < u.start * 15) leave(u, State::Destroyed, 50); else if (u.cohesion < 400) retreat(j, c); }
        bool left = false;
        for (int j : at(c)) left |= enemies(l.nation, units[size_t(j)].nation) && units[size_t(j)].state != State::Away;
        for (Part* p : ours) if (!left && at(c).size() < 3) foothold(l, *p, c); else if (left && (units[size_t(p->unit)].cohesion < 400 || (hour - p->first >= 6 && p->ashore < 200))) thrown(l, *p);
    }
    // Is it decided?
    bool wades = false, sails = false, stands = false;
    for (auto& p : l.parts) wades |= p.is == Part::Wades, sails |= p.is == Part::Boards, stands |= p.is == Part::OnLand && !units[size_t(p.unit)].gone_();
    if (l.phase != Landing::Storms || wades) return;
    if (!stands) { if (!sails) concludes(l, Landing::Thrown); return; }
    const int men = l.sum(&Part::ashore);
    int last = l.begun;
    for (auto& p : l.parts) if (p.is == Part::OnLand) last = std::max(last, p.first);
    if (hour < last + (sails ? 24 : 12)) return;                // the first day decides
    l.phase = Landing::Ashore;
    say(Event::Shore, l.nation, l.place, heed(l, 3), (l.surprise && sizeOf(l.place) ? l.name + (l.nation == player ? " is in our hands: " : " is in the hands of " + nations[l.nation].name + ": ") : "The beachhead " + l.at() + (men < 3000 ? " is no more than a strip of sand: " : " holds: ")) + some(men) + " men have landed" + (l.sum(&Landing::Part::fallen) ? ", " + some(l.sum(&Landing::Part::fallen)) + " are dead or wounded" : "") + (l.sum(&Landing::Part::drowned) ? ", " + some(l.sum(&Landing::Part::drowned)) + " have drowned or were killed in the ships" : "")).other = l.foe;
    if (l.hq < 0) return;
    Hq& q = hqs[size_t(l.hq)];
    q.cell = l.place;
    int goal = l.port >= 0 && enemies(l.nation, owner[size_t(l.port)]) ? l.port : -1;
    if (goal < 0) { double best = -1e9; for (auto& t : g.cities) if (t.people >= 20 && enemies(l.nation, owner[size_t(t.cell)]) && g.byLand(t.cell, l.place)) if (const double v = std::min(60.0, t.people / 12.0) + (t.capital ? 25 : 0) - 1.6 * g.apart(t.cell, l.place); v > best) best = v, goal = t.cell; }
    if (l.nation == player) {
        if (goal >= 0) { Directive d; d.stance = Stance::Attack, d.objective = goal, d.price = Directive::Any; direct(l.hq, d); }
    } else {
        q.stance = Stance::Attack, q.until = hour, q.plan = Hq::None, q.objective = -1, q.options.clear(), q.legs.clear(), q.leg = 0;
        if (goal >= 0) q.legs.push_back({place(goal), goal, -1});
        for (auto& t : g.cities) if (t.capital && country(t) == l.foe && t.cell != goal && enemies(l.nation, owner[size_t(t.cell)]) && g.byLand(t.cell, l.place)) q.legs.push_back({t.name, t.cell, -1});
    }
}

// Tonnes a day that come in: over the beaches they hold, through the harbour by the days since it was taken, and in a harbour they have brought along; no more than the ships carry, less what is sunk.
int32_t Campaign::brought(Landing& l) const {
    if (!sea) return 0;
    const bool rough = gale(l.place) > kBlows;
    std::vector<int> beaches;
    double all = 0;
    for (auto& p : l.parts) if (p.beach >= 0 && !p.flies && friends(l.nation, owner[size_t(p.beach)]) && std::find(beaches.begin(), beaches.end(), p.beach) == beaches.end()) beaches.push_back(p.beach);
    for (int c : beaches) all += shores::overBeach(over(ground->land[size_t(c)]), double(craft(l.nation)) / double(beaches.size()), rough);
    if (l.port >= 0 && l.portAt >= 0 && passes(l.nation, owner[size_t(l.port)])) all += shores::overQuay(sizeOf(l.port), (hour - l.portAt) / 24, !l.surprise);
    if (l.towed >= 0 && hour >= l.towed) all += shores::kTowed;
    const int way = l.parts.empty() ? 24 : std::max(24, int(ground->metres(seat(l.nation) >= 0 ? seat(l.nation) : l.place, l.place) * 1.3 / kKnots) * 2 + 48);
    all = std::min(all, double(sea.shipping(l.nation)) / 3500 * kCargo * 24 / way);
    double sinks = 0;
    withShore([&](navy::Shore& v) { const navy::Point p{int32_t(ground->mapX(l.place)), int32_t(ground->mapY(l.place))}; const auto [ours, theirs] = sea.rules(l.nation, {p, sea.book->water.middle(std::max(0, sea.book->water.nearest(p, 6)))}, v); sinks = std::clamp((theirs / (ours + theirs) - 0.35) * 1.4, 0.0, 0.9); });
    return int32_t(all * (1 - sinks));
}

void Campaign::beachhead(Landing& l) {
    using Part = Landing::Part;
    const Ground& g = *ground;
    int there = 0, coming = 0;
    for (auto& p : l.parts) {
        const Unit& u = units[size_t(p.unit)];
        if (u.gone_()) { if (p.is != Part::Back) p.is = Part::Gone; continue; }
        there += p.is == Part::OnLand && u.inField(), coming += p.is == Part::Boards;
        if (p.is == Part::Boards && !sea.voyage(p.unit) && u.inField()) p.is = Part::Waits;         // turned back
    }
    if (!there && !coming) { concludes(l, Landing::Lost); return; }
    if (l.port >= 0 && l.portAt < 0 && passes(l.nation, owner[size_t(l.port)])) {
        l.portAt = hour;
        say(Event::Shore, l.nation, l.port, 2, "The harbour of " + shoreName(l.port) + (l.nation == player ? " is ours. " : " is in the hands of " + nations[l.nation].name + ". ") + (l.surprise ? "Its quays are whole" : "It is blown up and blocked with wrecks; in the first week hardly a ship can unload"), true);
    }
    if (l.port >= 0 && l.portAt >= 0 && !passes(l.nation, owner[size_t(l.port)])) l.portAt = -1;
    bool can = false;
    sea.book->landing(l.nation, hour / 24, nullptr, &can);
    if (l.towed < 0 && can && l.parts.size() >= 3) l.towed = hour + 12 * 24, say(Event::Shore, l.nation, l.place, 1, "The parts of a harbour are towed across to " + l.name, true);
    if (hour % 6 == 0) l.brings = brought(l);
    // A staff of the computer's goes on as long as it is the stronger one there, and no farther from its ships than bread and shells reach.
    if (l.nation != player && l.hq >= 0 && hour % 12 == 3) {
        Hq& q = hqs[size_t(l.hq)];
        double own = 0;
        for (int i : under_[size_t(l.hq)]) if (const Unit& u = units[size_t(i)]; u.inField()) own += double(power(u, true));
        const int cell = q.cell >= 0 ? q.cell : l.place;
        const bool on = double(expected(l.nation, cell, 6)) < own && (l.brings >= l.needs * 0.7 || (l.port >= 0 && l.portAt < 0)) && g.apart(cell, l.portAt >= 0 ? l.port : l.place) <= (l.portAt >= 0 ? 30 : 10);
        if (on != (q.stance == Stance::Attack) && !q.held && !q.runs) q.stance = on ? Stance::Attack : Stance::Hold, q.until = hour, q.plan = on ? Hq::None : Hq::Line, q.objective = -1, q.options.clear();
    }
    // Those who wait sail when there are ships and bread for them.
    if (hour % 12 == 4) for (auto& p : l.parts) if (p.is == Part::Waits && !p.flies && (l.brings >= (there + coming + 1) * shores::kNeeds * 0.8 || l.portAt >= 0)) if (const Unit& u = units[size_t(p.unit)]; u.train == Rail::None && u.assault < 0 && u.state == State::Ready) { if (board(l, p, false)) ++coming; }
    // No longer a beachhead: joined with land of ours, or large enough, with a harbour.
    if (hour % 24 == 7) {
        std::vector<int> land{l.portAt >= 0 ? l.port : l.place};
        std::vector<uint8_t> in(g.size());
        if (passes(l.nation, owner[size_t(land[0])])) in[size_t(land[0])] = 1; else land.clear();
        bool home_ = false;
        for (size_t k = 0; k < land.size() && k < 1200; ++k) for (int d = 0; d < 8; ++d) if (const int q = g.step(land[k], d); q >= 0 && g.land[size_t(q)] && !in[size_t(q)] && passes(l.nation, owner[size_t(q)])) in[size_t(q)] = 1, land.push_back(q), home_ |= g.city[size_t(q)] >= 0 && g.cities[size_t(g.city[size_t(q)])].capital && friends(l.nation, law[size_t(q)]);
        bool foe = false;
        for (int c : at_war_) foe |= enemies(l.nation, uint8_t(c)) && !nations[size_t(c)].fallen && std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.nation == c && u.inField() && g.byLand(u.cell, l.place); });
        if (home_ || (!foe && !coming && std::none_of(l.parts.begin(), l.parts.end(), [](auto& p) { return p.is == Part::Waits; })) || (int(land.size()) > kJoined * 8 && l.portAt >= 0)) concludes(l, Landing::Joined);
    }
}

// Men come off by night and day, whoever has nobody before him first. What they cannot carry stays.
void Campaign::takeOff(Landing& l) {
    using Part = Landing::Part;
    const Ground& g = *ground;
    const uint8_t n = l.nation;
    for (auto& p : l.parts) {
        const Unit& u = units[size_t(p.unit)];
        if (u.gone_() && p.is != Part::Back) p.is = Part::Gone;
        if (p.is == Part::Boards && u.state != State::OnShip && !sea.voyage(p.unit)) p.is = Part::Back;
    }
    if (hour >= l.hour && l.phase == Landing::Gathers) l.phase = Landing::Ashore, l.begun = hour, say(Event::Shore, n, l.place, std::any_of(landings.begin(), landings.end(), [&](auto& o) { return &o != &l && o.away && o.nation == n && o.begun >= 0 && hour - o.begun < 10 * 24 && ground->apart(o.place, l.place) < 6; }) ? 0 : 2, n == player ? "The first ships lie off " + l.name + " to take our men away" : the(nations[n].name) + " begins to take its troops off " + l.at(), true);
    bool lost = !passes(n, owner[size_t(l.place)]);
    if (lost || hostileNear(l.place, n)) {                      // from another place, if there is one
        std::vector<int> left;
        for (auto& p : l.parts) if (p.is == Part::Waits && !units[size_t(p.unit)].gone_() && units[size_t(p.unit)].inField()) left.push_back(p.unit);
        if (!left.empty()) if (const int c = wayOut(n, left, units[size_t(left[0])].cell); c >= 0) { l.place = c, lost = false; for (auto& p : l.parts) if (p.is == Part::Waits) p.beach = c; }
    }
    if (l.phase == Landing::Ashore && !lost) {
        int ships = std::min(40, std::max(4, sea.shipping(n) * 2 / 3500));
        const int port = sizeOf(l.place);
        const Zone* z = zones_.empty() ? nullptr : &zones_[size_t(zoneOf(l.place))];
        const int own = side(n);
        const bool theirs = z && z->control >= 0 && z->control != own && against_[z->control].has(n);
        double left = shores::away(port, 2, ships, !night(), theirs, gale(l.place) > kBlows);
        // Bombers over the ships by day: of those that lie there so many are hit, with the men on board.
        double bombs_ = 0;
        if (!night() && sea.clearly({int32_t(g.mapX(l.place)), int32_t(g.mapY(l.place))}) > 6000) for (auto& w : wings) if ((w.role == Role::Dive || w.role == Role::Bomber) && w.ready > 4 && enemies(n, w.nation) && g.metres(w.cell, l.place) < w.reach * 1000.0) bombs_ += std::min<int>(w.ready, 24) * (w.role == Role::Dive ? 1.6 : 0.8) * w.quality / 100;
        const int hit = draw(float(bombs_ / 3500 * (theirs ? 1 : 0.35)), l.id, 218);           // two or three large ships a day under five hundred bombers, as off Dunkirk [from memory, to be checked]
        l.sunk = int16_t(std::min(30000, l.sunk + hit)), l.ships = int16_t(ships);
        int called = 0;
        for (auto& p : l.parts) {
            if (p.is == Part::Gone || p.is == Part::Back || p.is == Part::Boards) continue;
            Unit& u = units[size_t(p.unit)];
            if (u.state == State::Away || !u.inField() || u.train != Rail::None) continue;
            if (g.apart(u.cell, l.place) > 1) {                 // called down to the sea in its turn, two at a time
                if (called++ < 2 && u.assault < 0 && (u.target != l.place || u.mission != Mission::Withdraw)) u.path.clear(), send(u, Mission::Withdraw, l.place, 0);
                continue;
            }
            if (!p.men) p.men = u.men;
            ++called;
            const int go = std::min(u.men, int(left * (0.8 + 0.4 * unit(p.unit, 219))));
            left -= go, u.men -= go, p.ashore += go;
            if (hit && go) {
                const int drowned = std::min(p.ashore, int(hit * std::min(900, go) * (0.3 + 0.4 * unit(p.unit, 220))));
                p.ashore -= drowned, p.drowned += drowned, nations[n].dead += drowned;
                if (drowned > 40) say(Event::Shore, n, l.place, 2, some(drowned) + " men are killed when " + (hit > 1 ? std::to_string(hit) + " ships are" : std::string("a ship is")) + " bombed off " + l.name).other = l.foe;
            }
            if (u.men * 100 <= p.men * (100 - kTail)) rearGuard(u, 0);
            if (left < 1) break;
        }
    }
    bool more = false;
    for (auto& p : l.parts) more |= p.is == Part::Waits || p.is == Part::Boards || p.is == Part::OnLand;
    if (lost && l.phase == Landing::Ashore) for (auto& p : l.parts) if (Unit& u = units[size_t(p.unit)]; p.is == Part::Waits && p.ashore > 0 && !u.gone_()) rearGuard(u, 100);
    if (!more || (lost && std::none_of(l.parts.begin(), l.parts.end(), [](auto& p) { return p.is == Part::Boards; }))) concludes(l, Landing::Done);
}

// A division of which part is on board: its last men go too, or they are what stays behind, `percent` of them in the enemy's hands. The ships sail with the others. False: it is not one of those.
bool Campaign::rearGuard(Unit& u, int percent) {
    const int i = int(&u - units.data());
    for (auto& l : landings) if (l.away && l.live()) for (auto& p : l.parts) if (p.unit == i && p.is == Landing::Part::Waits && p.ashore > 0) {
        Nation& n = nations[u.nation];
        if (p.ashore <= 300) { if (percent > 0) n.scattered += p.ashore, p.is = Landing::Part::Gone; return false; }        // too few to be that division
        const int left = percent > 0 ? u.men : 0, held = left * percent / 100, dead = (left - held) / 5, home_ = left - held - dead;
        if (percent <= 0) p.ashore += u.men;
        n.prisoners += held, n.dead += dead, n.scattered += home_, p.taken += held + home_, p.fallen += dead;
        l.guns = int16_t(std::min(30000, l.guns + u.guns)), l.tanks = int16_t(std::min(30000, l.tanks + u.tanks + u.broken)), n.tanksLost += u.tanks + u.broken;
        if (left > 200) say(Event::Shore, u.nation, u.cell, 2, some(left) + " men of " + u.name + " stay behind " + l.at() + ": " + some(held) + " are taken prisoner. " + some(p.ashore) + " are on board").other = l.foe;
        u.lost += left, u.men = p.ashore, u.guns = u.tanks = u.broken = 0, u.ammo = int16_t(u.ammo / 5), u.cohesion = int16_t(std::max(250, u.cohesion - 150));
        put(i, -1), u.state = State::OnShip, u.train = Rail::None, u.next = u.assault = -1, u.path.clear(), u.cut = u.siege = 0, u.held = false;
        navy::Lift a;
        a.nation = u.nation, a.cargo = i, a.name = u.name, a.men = u.men, a.light = true;
        bool ok = false;
        withShore([&](navy::Shore& v) { ok = sea.takeOff(a, {int32_t(ground->mapX(l.place)), int32_t(ground->mapY(l.place))}, v); });
        p.is = Landing::Part::Boards;
        if (!ok) { sea.landed.push_back({i, sea.book->ports[0].at, 0, 0, 0, false, true, false}); const int h = seat(u.nation); if (h >= 0) sea.landed.back().at = {int32_t(ground->mapX(h)), int32_t(ground->mapY(h))}; }      // there is always somebody who takes them in
        if (std::find(crossed_.begin(), crossed_.end(), i) == crossed_.end()) crossed_.push_back(i);
        return true;
    }
    return false;
}

// Ships that are empty, or gone. True: it has been dealt with here.
bool Campaign::disembarked(const navy::Landed& d) {
    for (auto& l : landings) if (l.live()) for (auto& p : l.parts) if (p.unit == d.cargo && (p.is == Landing::Part::OnLand || p.is == Landing::Part::Boards || p.is == Landing::Part::Back || p.is == Landing::Part::Wades)) {
        Unit& u = units[size_t(d.cargo)];
        const int dead = std::min(d.lostMen, u.men), taken = std::min(d.taken, u.men - dead);
        p.drowned += dead, p.taken += taken;
        if (d.lostMen || d.lostTanks) l.sunk = int16_t(l.sunk + 1);
        if (p.is == Landing::Part::OnLand) {                    // the rest of a division that has the beach
            if (!u.gone_()) u.men -= dead + taken, u.lost += dead + taken, u.tanks = int16_t(std::max(0, u.tanks - d.lostTanks));
            nations[u.nation].dead += dead, nations[u.nation].prisoners += taken, nations[u.nation].tanksLost += d.lostTanks;
            return true;
        }
        if (p.is == Landing::Part::Wades) {                     // no ship is left, and the beach is not theirs: whoever was picked up or swims stands with the others under fire
            u.men -= dead + taken, u.lost += dead + taken, u.tanks = 0, u.guns = int16_t(u.guns * p.ashore / std::max(1, u.men + dead + taken)), u.cohesion = int16_t(std::max(150, u.cohesion - 250));
            nations[u.nation].dead += dead, nations[u.nation].prisoners += taken, nations[u.nation].tanksLost += d.lostTanks, p.ashore = u.men;
            return true;
        }
        if (d.all) p.is = Landing::Part::Gone;
        else if (d.home || l.away) p.is = Landing::Part::Back;
        else if (l.phase == Landing::Ashore) p.is = Landing::Part::OnLand, p.ashore = u.men - dead - taken;
        return false;                                           // as with any other voyage: sea.cpp
    }
    return false;
}

void Campaign::concludes(Landing& l, Landing::End how) {
    using Part = Landing::Part;
    l.phase = Landing::Over, l.end = how;
    const int fallen = l.sum(&Part::fallen), drowned = l.sum(&Part::drowned), taken = l.sum(&Part::taken);
    const bool ours = l.nation == player;
    auto loss = [&] { std::string t; if (fallen) t += some(fallen) + " men are dead or wounded"; if (drowned) t += (t.empty() ? "" : ", ") + some(drowned) + " lost at sea"; if (taken) t += (t.empty() ? "" : ", ") + some(taken) + " taken prisoner"; return t.empty() ? std::string("Hardly anybody was lost") : t; };
    if (how == Landing::Thrown) say(Event::Shore, l.nation, l.place, heed(l, 3), "The landing " + l.at() + " has failed. " + loss()).other = l.foe;
    else if (how == Landing::Lost) {
        int sailed = 0, left = 0;
        for (auto& p : l.parts) { sailed += p.men; if (const Unit& u = units[size_t(p.unit)]; !u.gone_()) left += std::min(u.men, p.men); }
        say(Event::Shore, l.nation, l.place, heed(l, 3), "The beachhead " + l.at() + " is lost. Of the " + some(sailed) + " men who sailed " + (left > 100 ? some(sailed - left) + " do not come back" : "nobody comes back") + (drowned ? ": " + some(drowned) + " drowned or were killed in the ships, the others fell or were taken prisoner on land" : "; they fell or were taken prisoner")).other = l.foe;
    }
    else if (how == Landing::CalledOff && ours) say(Event::Shore, l.nation, l.place, 1, (l.away ? "Nobody else is taken off " : "There will be no landing ") + l.at(), true);
    else if (how == Landing::Done) {
        int home_ = 0;
        for (auto& p : l.parts) if (p.is == Part::Back) home_ += units[size_t(p.unit)].men;
        int stayed = 0, fights_ = 0;
        for (auto& p : l.parts) if (p.is == Part::Waits && !units[size_t(p.unit)].gone_()) fights_ += units[size_t(p.unit)].men;
        for (auto& p : l.parts) if (p.is == Part::Gone) stayed += p.men;
        say(Event::Shore, l.nation, l.place, heed(l, home_ + taken + stayed > 20000 ? 3 : 2), (drowned || fallen ? some(drowned + fallen) + " men died on the beaches and in the ships " + l.at() + ", and " : "") + (taken ? some(taken) + " stayed behind there. " : drowned || fallen ? "nobody stayed behind. " : "") + (home_ < 50 ? std::string("Nobody has") : some(home_) + " have") + " been brought away from " + l.name + (l.guns ? ". " + some(l.guns) + " guns" + (l.tanks > 4 ? " and " + some(l.tanks) + " tanks" : "") + " are left on the beach" : "") + (fights_ > 100 ? ". " + some(fights_) + " are still there and cannot get to the ships" : "")).other = l.foe;
    }
    for (auto& p : l.parts) if (Unit& u = units[size_t(p.unit)]; !u.gone_()) {
        if (l.away) { if (p.is == Part::Waits) { if (u.nation == player) u.held = false; if (p.ashore > 0 && u.inField()) rearGuard(u, 0); } continue; }
        u.detached = std::min(u.detached, hour + 24);
        if (how != Landing::Joined && how != Landing::Lost && p.was >= 0 && l.nation != player && u.hq == l.hq) u.hq = int16_t(p.was);
    }
    if (!l.away && how != Landing::Joined && how != Landing::Lost) { if (ours && l.hq >= 0 && hqs[size_t(l.hq)].own && !empty(l.hq)) dissolve(l.hq); rebuild(); }
}

void Campaign::overTheSea() {
    tonnage();
    for (auto& l : landings) if (l.live()) for (auto& p : l.parts) if (Unit& u = units[size_t(p.unit)]; u.state == State::OnShip) u.supply = std::max<int16_t>(u.supply, 950);         // the ships feed them
    if (hour % 6 == 0) for (auto& l : landings) if (!l.live() && l.end == Landing::Joined && l.needs > 0) l.brings = brought(l);       // an island that is ours lives on its harbour for as long as the war lasts
    for (size_t k = 0; k < landings.size(); ++k) if (landings[k].live()) {
        Landing& l = landings[k];
        if (l.away) { takeOff(l); continue; }
        if (l.phase < Landing::Storms) prepares(l);
        if (l.phase == Landing::Sails || l.phase == Landing::Storms) {
            storm(l);
            if (l.phase == Landing::Sails && std::none_of(l.parts.begin(), l.parts.end(), [](auto& p) { return p.is == Landing::Part::Boards || p.is == Landing::Part::Wades || p.is == Landing::Part::OnLand; }) && hour > l.hour) concludes(l, Landing::Thrown);       // nobody of them has come so far
        }
        if (l.phase == Landing::Ashore) beachhead(l);
    }
}
}  // namespace campaign
