// What an army in the desert does about its bread: field depots laid forward by what the road has to spare, stores taken from the enemy, halting where no more can be fed, and going back while there is still time.
// Whoever has signed an attack "at any price" is held back by none of it. supply.cpp says what the roads bring; docs/campaign.md, "The desert".
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// All ours.
constexpr int kCarries = 600;                                   // of what the columns hold, thousandths: with that a division on wheels leaves the road. Ours
constexpr double kCart = 160e3;                                 // metres that the lorries of an army fetch from a depot; from half way on less and less
constexpr int kMostTons = 6000;                                 // in one depot. The two before Sidi Barrani held some five days of everything for two divisions
constexpr int kApart = 6;                                       // squares: nearer than that there is one already
constexpr float kSpare = 0.6f;                                  // of what the road has left over goes into the depots
constexpr int kOldStores = 10;                                  // days of its trade lie in a harbour when a war comes to it
constexpr float kLiving = 0.6f;                                 // of the need in a fight: with that a division lives, and holds
constexpr int kBlow = 10;                                       // days for which a depot has to last if one goes on by it
constexpr int kWarns = 5 * 24, kTurns = 24;                     // hours beside the way back: then they say so; then they go
constexpr int kThirst = 60;                                     // Ground::dry: supply.cpp
constexpr int kEmpty_ = 200;                                    // Unit::supply: as good as nothing
constexpr int kRests = 4 * 24;                                  // hours for which whoever has come back stays back
std::string at_(const std::string& p) { return p.find(" of ") == std::string::npos ? "at " + p : p; }        // "at Sollum", "east of Sollum"
std::string days(int hours) { const int d = std::max(1, (hours + 12) / 24); return d == 1 ? "a day" : std::to_string(d) + " days"; }
}  // namespace

// What everybody in the desert who lives by a road needs of it, square by square down to its harbour or railhead: tons a day in a fight.
const std::vector<float>& Campaign::roads() const {
    if (roadsAt_ == hour && roads_.size() == ground->size()) return roads_;
    roads_.assign(ground->size(), 0), roadsAt_ = hour;
    if (!haul.empty()) for (const Unit& u : units) if (u.inField() && war(u.nation) && ground->desert[size_t(u.cell)] && haul[size_t(u.cell)] >= 0) {
        const float w = tonsOf(u);
        for (int c = u.cell; c >= 0; c = comesBy(c)) roads_[size_t(c)] += w;
    }
    return roads_;
}
// How much of its need the road has room for.
float Campaign::fedShare(const Unit& u) const {
    const Ground& g = *ground;
    if (haul[size_t(u.cell)] < 0 || u.cut > 0) return 0;
    const auto& load = roads();
    float part = 1;
    for (int c = u.cell; c >= 0; c = comesBy(c)) if (haul[size_t(c)] > 0 && g.desert[size_t(c)]) part = std::min(part, float(g.lorries[size_t(c)]) * float(flow[size_t(c)]) / 100 / std::max(1.0f, load[size_t(c)]));
    return part;
}

// And how much of it the road would have room for if it all came from a depot close by.
float Campaign::roomShare(const Unit& u) const {
    const Ground& g = *ground;
    if (haul[size_t(u.cell)] < 0) return 0.5f;                  // cut off: what lies within reach, on its own lorries
    const auto& load = roads();
    float part = 1;
    for (int c = u.cell; c >= 0 && g.metres(c, u.cell) <= kCart; c = comesBy(c)) if (haul[size_t(c)] > 0 && g.desert[size_t(c)]) part = std::min(part, float(g.lorries[size_t(c)]) / std::max(1.0f, load[size_t(c)]));
    return part;
}

int Campaign::laid(uint8_t n, int cell) const {
    int tons = 0;
    for (auto& d : dumps) if (friends(n, d.nation) && ground->metres(d.cell, cell) <= kCart) tons += d.tons;
    return tons;
}
// Out of the nearest depots what the road does not bring. want: tons in these six hours. What of it came.
float Campaign::fetch(const Unit& u, float want) {
    float got = 0;
    std::vector<std::pair<double, Dump*>> near;
    for (auto& d : dumps) if (d.tons > 0 && friends(u.nation, d.nation) && ground->byLand(d.cell, u.cell)) if (const double m = ground->metres(d.cell, u.cell); m <= kCart) near.push_back({m, &d});
    std::stable_sort(near.begin(), near.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (auto& [m, d] : near) if (got < want) {
        const float take = std::min({float(d->tons), (want - got) * float(std::clamp(1.5 - m / kCart, 0.0, 1.0))});
        got += take, d->tons -= std::min(d->tons, int32_t(std::ceil(take)));
    }
    return got;
}

// Every six hours, after everybody has been fed.
void Campaign::depots_() {
    const Ground& g = *ground;
    if (!g.south()) return;
    // Who holds the place has what lies there; half of it was burnt or poured into the sand before.
    for (auto& d : dumps) if (const uint8_t o = owner[size_t(d.cell)]; !friends(d.nation, o)) {
        uint8_t who = master(o);
        for (int i : at(d.cell)) if (enemies(d.nation, units[size_t(i)].nation)) { who = units[size_t(i)].nation; break; }
        const uint8_t was = d.nation;
        d.tons /= 2, d.nation = who, d.since = hour;
        if (enemies(was, who) && d.tons >= 100) say(Event::Note, who, d.cell, 1, nations[who].name + " takes the depot " + at_(place(d.cell)) + ": " + std::to_string(d.tons / 100 * 100) + " tons, as much was burnt", true).other = was;
    }
    if (hour % 24 < 6) {                                        // each army lays its own behind its foremost men, where they stand still
        for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.level == 2 && war(q.nation) && !nations[q.nation].fallen) {
            int best = -1;
            for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state == State::Ready && g.desert[size_t(u.cell)] && u.path.empty() && u.next < 0 && u.men >= 1500 && haul[size_t(u.cell)] > 40 && friends(q.nation, owner[size_t(u.cell)]) && !hostileNear(u.cell, u.nation))
                if (best < 0 || haul[size_t(u.cell)] > haul[size_t(best)]) best = u.cell;
            if (best >= 0 && std::none_of(dumps.begin(), dumps.end(), [&](auto& d) { return friends(q.nation, d.nation) && g.apart(d.cell, best) <= kApart; })) dumps.push_back({best, q.nation, 0, hour});
        }
        std::erase_if(dumps, [&](auto& d) { return d.tons < 20 && hour > d.since + 72 && std::none_of(units.begin(), units.end(), [&](auto& u) { return u.inField() && friends(u.nation, d.nation) && g.apart(u.cell, d.cell) <= kApart; }); });
    }
    // What the roads have to spare, the foremost first.
    std::vector<Dump*> all;
    for (auto& d : dumps) if (war(d.nation) && haul[size_t(d.cell)] >= 0 && d.tons < kMostTons) all.push_back(&d);
    std::stable_sort(all.begin(), all.end(), [&](auto* a, auto* b) { return haul[size_t(a->cell)] > haul[size_t(b->cell)]; });
    std::vector<float> load = roads();
    for (Dump* d : all) {
        float spare = 1e6f;
        for (int c = d->cell, last = -1; c >= 0 || last >= 0; last = c, c = comesBy(c)) {
            if (c < 0) {                                        // at the harbour: no more than it lands
                for (auto& q : g.harbours) if (q.cell == last) spare = std::min(spare, float(q.tons) * float(convoys(master(owner[size_t(last)]))) / 1000 - load[size_t(last)] * kLiving);
                break;
            }
            if (haul[size_t(c)] > 0 && g.desert[size_t(c)]) spare = std::min(spare, float(g.lorries[size_t(c)]) * float(flow[size_t(c)]) / 100 - load[size_t(c)] * kLiving);
        }
        if (spare > 1e5f) spare = 1500;                         // by a railway
        const int tons = int(std::max(0.0f, spare) * kSpare / 4);
        if (tons <= 0) continue;
        d->tons = std::min(kMostTons, d->tons + tons);
        for (int c = d->cell; c >= 0; c = comesBy(c)) load[size_t(c)] += float(tons) * 4 / kLiving;
    }
}
// The war comes to a land: what lies in its harbours.
void Campaign::stocked(uint8_t land) {
    for (auto& q : ground->harbours) if (q.tons >= 100 && master(owner[size_t(q.cell)]) == master(land) && std::none_of(dumps.begin(), dumps.end(), [&](auto& d) { return d.cell == q.cell; })) dumps.push_back({q.cell, master(land), std::min(kMostTons, q.tons * kOldStores), hour});
}

// Whether there is bread, water and petrol for one more on a square ahead of it, beside those who are there already.
bool Campaign::feedsOn(int i, int cell) const {
    const Ground& g = *ground;
    const Unit& u = units[size_t(i)];
    const int from = haul[size_t(u.cell)];
    if (!g.south() || !g.desert[size_t(cell)] || !g.desert[size_t(u.cell)] || from < 0 || u.cut > 0) return true;       // ground just taken: at the next reckoning
    float tons = 1e6f;
    for (int c = u.cell; c >= 0; c = comesBy(c)) if (haul[size_t(c)] > 0 && g.desert[size_t(c)]) tons = std::min(tons, float(g.lorries[size_t(c)]) * float(flow[size_t(c)]) / 100);
    int road_ = g.lorries[size_t(cell)], quick = g.road[size_t(cell)];         // the road may lie a square beside it
    for (int d = 0; d < 8; ++d) if (const int q = g.step(cell, d); q >= 0 && g.land[size_t(q)] && g.lorries[size_t(q)] > road_) road_ = g.lorries[size_t(q)], quick = g.road[size_t(q)];
    const int then = from + int(g.metres(u.cell, cell) / 10 / std::max(8, quick));
    tons = std::min(tons, float(road_) * float(std::clamp(135 - then * 100 / 340, 0, 100)) / 100);
    float need = tonsOf(u);
    for (size_t k = 0; k < units.size(); ++k) if (const Unit& o = units[k]; int(k) != i && o.inField() && friends(u.nation, o.nation) && g.desert[size_t(o.cell)] && g.apart(o.cell, cell) <= 20)
        if (const int h = haul[size_t(o.cell)]; h < 0 || h > from + 4 || (h >= from - 4 && int(k) < i)) need += tonsOf(o);
    return need * kLiving <= std::max(tons, std::min(float(laid(u.nation, cell)) / kBlow, float(road_)));
}

// How long its bread lasts where it stands, hours; and how far back the next place is where there is enough for it.
Campaign::Bread Campaign::bread(int i) const {
    const Ground& g = *ground;
    const Unit& u = units[size_t(i)];
    Bread b;
    if (!g.south() || !g.desert[size_t(u.cell)] || haul.empty()) return b;
    const float part = fedShare(u), usual = 130 * part / 0.6f * (u.assault >= 0 || u.ammo < 700 ? 0.5f : 1.0f);         // supply.cpp, loads(): shells ride with it
    const int thirst = g.dry[size_t(u.cell)] > kThirst ? (g.dry[size_t(u.cell)] - kThirst) / 4 : 0;
    const float net = 36 + float(thirst) - std::min(36.0f, usual);
    if (net > 1) {
        b.hours = int(float(std::max(0, u.supply - kEmpty_)) * 6 / net);
        if (const int tons = laid(u.nation, u.cell); tons > 0) {
            float lack = 1;
            for (auto& o : units) if (o.inField() && friends(u.nation, o.nation) && g.desert[size_t(o.cell)] && g.metres(o.cell, u.cell) <= kCart) lack += tonsOf(o) * kLiving * (1 - std::min(1.0f, fedShare(o)));
            b.hours += int(24 * float(tons) / lack);
        }
        b.hours = std::min(b.hours, Bread::kEver);
    }
    // Back along the road by which it lives, or if that is cut, to the nearest harbour or depot of ours.
    const auto& load = roads();
    double metres = 0;
    if (haul[size_t(u.cell)] >= 0) {
        for (int c = u.cell, q; (q = comesBy(c)) >= 0; c = q) {
            metres += g.metres(c, q), b.back = q;
            if (float(g.lorries[size_t(q)]) * float(flow[size_t(q)]) / 100 >= load[size_t(q)] * kLiving && g.dry[size_t(q)] <= kThirst) break;
        }
    } else for (auto& q : g.harbours) if (friends(u.nation, owner[size_t(q.cell)]) && g.byLand(q.cell, u.cell)) if (const double m = g.metres(q.cell, u.cell); b.back < 0 || m < metres) metres = m, b.back = q.cell;
    b.way = int(metres * 1.3 / 1000 * 24 / std::max(15, types[size_t(u.type)].speed));
    return b;
}

// Before anything else its staff thinks of. True: it goes back, or stays where it is.
bool Campaign::mindsBread(int i) {
    Unit& u = units[size_t(i)];
    const Ground& g = *ground;
    const Type& t = types[size_t(u.type)];
    if (!g.south() || !g.desert[size_t(u.cell)] || haul.empty() || t.local || t.kind == Type::Fortress || !u.inField() || u.state != State::Ready || u.train != Rail::None || u.next >= 0 || u.mission == Mission::Withdraw || u.mission == Mission::Refuge) return false;
    if (u.men < 3500 && g.oasis(u.cell)) return false;
    const int a = ends(u.hq);
    if (a >= 0 && hqs[size_t(a)].runs && u.goes && hqs[size_t(a)].running.price == Directive::Any) return false;          // he has signed for it
    const Bread b = bread(i);
    const bool besieged_ = haul[size_t(u.cell)] < 0 && g.apart(u.cell, b.back) <= 1;
    if (b.hours < Bread::kEver && b.back >= 0 && b.back != u.cell && !besieged_) {
        const std::string back = place(b.back);
        if (b.hours < b.way + kTurns) {
            // Once: whoever goes back by stages does not say it at each of them.
            const bool said = std::any_of(warned.begin(), warned.end(), [&](auto& w) { return w.first == -1 - i && w.second > hour - 2 * kWarns; });
            if (!said) std::erase_if(warned, [&](auto& w) { return w.first == -1 - i || w.second <= hour - 2 * kWarns; }), warned.push_back({-1 - i, hour});
            if (!said) say(Event::FallsBack, u.nation, u.cell, u.nation == player ? 2 : 1, u.name + " goes back to " + back + ": " + (b.hours < 24 ? "it has no supplies left" : "its supplies last for " + days(b.hours)) + ", and the way takes " + days(b.way), true).unit = i;
            u.assault = -1, u.path.clear(), u.told = false, u.detached = std::max(u.detached, hour + kRests), u.reason = Reason::NoSupply;
            send(u, Mission::Withdraw, b.back, 0);
            return true;
        }
        if (b.hours < b.way + kWarns && u.nation == player && std::none_of(warned.begin(), warned.end(), [&](auto& w) { return w.second > hour - kWarns && (w.first == i || (w.first >= 0 && units[size_t(w.first)].hq == u.hq && g.apart(units[size_t(w.first)].cell, u.cell) <= 10)); })) {
            std::erase_if(warned, [&](auto& w) { return w.first == i || w.second <= hour - kWarns; }), warned.push_back({i, hour});
            const auto stay = calendar::words((hour + std::max(0, b.hours - b.way)) / 24);
            say(Event::Stuck, u.nation, u.cell, 2, u.name + " can stay " + at_(place(u.cell)) + " until " + stay.substr(0, stay.rfind(' ')) + ". Then it must be on the way to " + back + ", or it is lost", true).unit = i;
        }
    }
    // No farther than one more can live.
    if (u.mission != Mission::Attack || u.assault >= 0) return false;
    const int ahead = !u.path.empty() ? u.path.back() : u.target >= 0 && u.target != u.cell ? g.step(u.cell, g.direction(u.cell, u.target)) : -1;
    if (ahead < 0 || !g.land[size_t(ahead)] || haul[size_t(ahead)] < 0 ? false : haul[size_t(ahead)] <= haul[size_t(u.cell)]) return false;         // towards the harbour there is always more
    // On wheels and with full columns it may go where no road feeds it, for as long as it carries its own: two days and a hundred kilometres. After that it has to be somewhere.
    if (t.motorised && std::min({u.supply, u.ammo, u.fuel}) >= kCarries) return false;
    if (ahead < 0 || !g.land[size_t(ahead)] || feedsOn(i, ahead)) return false;
    if (u.reason != Reason::NoSupply && u.told && !u.goes) say(Event::Stuck, u.nation, u.cell, 2, u.name + " halts " + at_(place(u.cell)) + ": beyond it there is not bread, water and petrol for one more division", true).unit = i;
    u.reason = Reason::NoSupply, u.path.clear();
    return true;
}
}  // namespace campaign
