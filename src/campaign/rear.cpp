#include "rear.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace deploy {
using namespace campaign;

// Sizes are ours, made to look right on a road.
const Dress folk[kFolk] = {
    {"supply wagons", "", "horse wagon:13", "supply", 26},
    {"supply lorries", "", "lorry:12", "supply", 24},
    {"ambulances", "", "ambulance:3", "medical", 9},
    {"wagons with wounded", "", "horse wagon:4", "medical", 12},
    {"walking wounded", "", "", "wounded", 20},
    {"prisoners", "", "", "prisoners", 100},
    {"guards", "rifles:6", "", "guards", 6},
    {"refugees", "", "horse wagon:7", "refugees", 36},
    {"ground crew", "", "", "airfield", 16},
    {"field hospital", "", "", "hospital", 24},
    {"ammunition point", "", "", "dump", 20},
    {"railhead", "", "", "railhead", 24},
    {"headquarters", "rifles:8", "", "staff", 24},
    {"barracks gate", "rifles:4", "", "gate", 5},
    {"squad on the square", "rifles:30", "", "drill", 31},
    {"stable hands", "", "", "stables", 14},
    {"motor pool", "", "", "garage", 9},
    {"rifle range", "rifles:12", "", "range", 14},
    {"staff in its house", "rifles:2", "", "office", 9},
    {"staff in its house by night", "rifles:2", "", "office", 2},
};

namespace {
uint32_t mix(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
uint32_t name(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return mix(h); }
int count(const std::string& list, const char* what) {
    size_t p = list.find(what);
    if (p == std::string::npos || (p = list.find(':', p)) == std::string::npos) return 0;
    return std::atoi(list.c_str() + p + 1);
}
// Of a thousand people within a hundred kilometres of the front, how many set out in a day. The totals are history's; that they are spread
// like this is ours.
// Poland: "hundreds of thousands of civilians" went east from the first days (A. Pyzewska, IPN, 1 September 2022, ipn.gov.pl; the
// US Holocaust Memorial Museum's encyclopedia, "German invasion of Poland: Jewish refugees, 1939", has the same). Some seven million lived in that belt.
// France: six to ten million in May and June 1940 (J. Jackson, The Fall of France, 2001). For Belgium, the Netherlands and Luxembourg the same is assumed.
double flight(const std::string& nation) {
    if (nation == "Poland") return 8;
    if (nation == "France" || nation == "Belgium" || nation == "Netherlands" || nation == "Luxembourg") return 30;
    return 4;
}
}  // namespace

void Losses::hear(const Campaign& c) {
    // The war clears Unit::lost within its hour; what stays is the sum, and that begins anew when the economy has counted it.
    const bool first = toll.size() != c.units.size();
    toll.resize(c.units.size(), 0), lately.resize(c.units.size(), 0.0f);
    for (size_t i = 0; i < toll.size(); ++i) {
        const int now = c.units[i].toll, more = first ? 0 : now >= toll[i] ? now - toll[i] : now;
        toll[i] = now, lately[i] = c.units[i].gone_() ? 0 : lately[i] * 0.85f + float(more) * 0.15f;
    }
}

Glimpse glimpse(const Campaign& c, const Losses& losses, double x, double y, const std::function<int(int)>& known, bool all, const battlefield::Layout* l) {
    Glimpse o;
    const Ground& g = *c.ground;
    const int here = g.cellAt(x, y);
    o.ground = c.ground, o.hour = c.hour, o.x = x, o.y = y;
    for (auto& n : c.nations) o.names.push_back(n.name);
    if (here < 0) return o;
    constexpr int W = Glimpse::kW;
    o.x0 = g.x(here) - Glimpse::kR, o.y0 = g.y(here) - Glimpse::kR;
    o.owner.assign(size_t(W * W), 0), o.flow.assign(size_t(W * W), 0), o.haul.assign(size_t(W * W), -1);
    uint64_t names = 0;                                         // nations met
    auto row = [&](auto f) {                                    // f(first square on the map, first in the window, how many)
        const int i0 = std::max(0, -o.x0), i1 = std::min(W, g.w - o.x0);
        for (int j = std::max(0, -o.y0); j < std::min(W, g.h - o.y0); ++j) if (i1 > i0) f(size_t((o.y0 + j) * g.w + o.x0 + i0), size_t(j * W + i0), size_t(i1 - i0));
    };
    row([&](size_t from, size_t to, size_t n) {
        std::copy_n(c.owner.begin() + long(from), n, o.owner.begin() + long(to)), std::copy_n(c.flow.begin() + long(from), n, o.flow.begin() + long(to)), std::copy_n(c.haul.begin() + long(from), n, o.haul.begin() + long(to));
        for (size_t k = 0; k < n; ++k) names |= uint64_t(1) << g.home[from + k] | uint64_t(1) << c.owner[from + k];
    });
    for (size_t i = 0; i < c.units.size(); ++i) {
        const Unit& u = c.units[i];
        Glimpse::Troops t{};
        const bool gone = u.gone_();
        t.cell = gone ? u.endCell : u.cell;
        if (t.cell < 0) continue;
        const double off = std::hypot(g.mapX(t.cell) - x, g.mapY(t.cell) - y);
        if (gone ? (u.state != State::Captured && u.state != State::Destroyed) || u.endHour < 0 || c.hour > u.endHour + 60 || off > 110e3
                 : !u.inField() || !c.war(u.nation) || u.cut || c.haul[size_t(u.cell)] < 0 || off > 160e3 || (known && known(int(i)) < 600)) continue;
        t.who = name(u.id), t.unit = int(i), t.nation = u.nation, t.type = c.types[size_t(u.type)], t.ammo = u.ammo, t.fuel = u.fuel, t.facing = u.facing, t.taken = gone, t.hour = u.endHour;
        t.men = !gone ? u.men : u.lost > 500 ? u.lost * 6 / 10 : u.start * 4 / 10;
        t.lost = i < losses.lately.size() ? losses.lately[i] : 0;
        t.line = !u.been.empty() && (u.been.back().kind == Post::Line || u.been.back().kind == Post::Assault || u.been.back().kind == Post::Battle);
        names |= uint64_t(1) << u.nation;
        o.troops.push_back(std::move(t));
    }
    auto open = [&](int cell, uint8_t nation) { return cell >= 0 && (all || !c.enemies(c.player, nation)) && std::hypot(g.mapX(cell) - x, g.mapY(cell) - y) < 24e3; };
    for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; !u.gone_() && !u.been.empty() && u.been.back().kind == Post::Garrison && std::hypot(g.mapX(u.cell) - x, g.mapY(u.cell) - y) < 220e3 && (all || !known || known(int(i)) >= 600)) {
        const Type& t = c.types[size_t(u.type)];
        o.homes.push_back({u.id, int(i), u.nation, u.men, std::max(1, t.men), u.experience, u.tanks, t.kind == Type::Cavalry, t.motorised || t.armoured, l && !l->quarters.count(u.id) ? battlefield::quartersOf(*l, c, int(i)) : std::vector<battlefield::Quarter>(), u.cell});
    }
    for (size_t i = 0; i < c.wings.size(); ++i) if (const Wing& w = c.wings[i]; w.planes > 0 && open(w.cell, w.nation)) o.flocks.push_back({int(i), w.cell, w.planes, w.ready, w.plane, w.nation, w.role, w.sortie});
    for (size_t i = 0; i < c.hqs.size(); ++i) if (const Hq& q = c.hqs[i]; open(q.cell, q.nation) && !c.nations[q.nation].fallen) o.staffs.push_back({int(i), q.cell, q.level, q.nation});
    for (size_t i = 0; i < c.troops.size(); ++i) if (const Troop& t = c.troops[i]; t.with < 0 && t.men > 0 && t.guns > 0 && c.war(t.nation) && c.hour >= t.ready && c.troopTypes[size_t(t.type)].arm == TroopType::Artillery && open(t.cell, t.nation)) {
        int facing = 0;                                         // as the divisions of its corps
        for (auto& u : c.units) if (u.hq == t.hq && u.inField()) { facing = u.facing; break; }
        o.heavies.push_back({int(i), t.cell, t.guns, c.troopTypes[size_t(t.type)].calibre, facing, t.nation});
    }
    for (int n = 1; n < kNations && size_t(n) < c.nations.size(); ++n) if (names >> n & 1 && c.war(uint8_t(n))) {
        Glimpse::Side s{uint8_t(n), flight(c.nations[size_t(n)].name), c.nations[size_t(n)].foes, c.nations[size_t(n)].friends, std::vector<uint8_t>(size_t(W * W), 0), std::vector<uint8_t>(size_t(W * W), 0)};
        row([&](size_t from, size_t to, size_t many) { for (size_t k = 0; k < many; ++k) s.threat[to + k] = uint8_t(std::min(255, c.hostileNear(int(from + k), uint8_t(n)))), s.harm[to + k] = uint8_t(std::clamp(c.harried(int(from + k), uint8_t(n)), 0, 100)); });
        o.sides.push_back(std::move(s));
    }
    return o;
}

std::vector<Stream> behind(const Glimpse& c, const battlefield::Layout& l, double reach) {
    std::vector<Stream> out;
    const Ground& g = *c.ground;
    const double x = c.x, y = c.y;
    const int here = c.owner.empty() ? -1 : g.cellAt(x, y);
    if (here < 0) return out;
    auto haul = [&](int cell) { const int k = c.at(cell); return k < 0 ? -1 : int(c.haul[size_t(k)]); };
    auto owner = [&](int cell) { const int k = c.at(cell); return k < 0 ? uint8_t(0) : c.owner[size_t(k)]; };
    auto threat = [&](int cell, const Glimpse::Side* s) { const int k = c.at(cell); return s && k >= 0 && s->threat[size_t(k)] > 0; };
    auto near = [&](const std::vector<int32_t>& v) { return std::any_of(v.begin(), v.end(), [&](int32_t k) { return std::hypot(g.mapX(k) - x, g.mapY(k) - y) < reach; }); };
    auto add = [&](Stream s) {
        if (s.cells.size() < 2 || !near(s.cells)) return;
        const Glimpse::Side* side = c.side(s.nation);
        for (int k : s.cells) s.harm.push_back(side && c.at(k) >= 0 ? side->harm[size_t(c.at(k))] : uint8_t(0));
        out.push_back(std::move(s));
    };
    // From a square to the railhead that feeds it: supply.cpp has reckoned the kilometres.
    auto home = [&](int cell, uint8_t nation, size_t most) {
        std::vector<int32_t> v{cell};
        while (v.size() < most && haul(v.back()) > 0) {
            int best = -1, km = haul(v.back());
            for (int d = 0; d < 8; ++d) if (const int q = g.step(v.back(), d); q >= 0 && g.land[size_t(q)] && haul(q) >= 0 && haul(q) < km && c.friends(nation, owner(q))) best = q, km = haul(q);
            if (best < 0) break;
            v.push_back(best);
        }
        return v;
    };
    for (const Glimpse::Troops& u : c.troops) {
        const Type& t = u.type;
        const uint32_t who = u.who;
        if (u.taken) {
            // Whoever laid down his arms goes to the victor's railhead on foot, for a day, under a small guard.
            const uint8_t by = owner(u.cell);
            if (!c.enemies(u.nation, by)) continue;
            Stream s;
            s.kind = Stream::Prisoners, s.id = mix(who ^ 0x51ed27u ^ uint32_t(u.hour)), s.cells = home(u.cell, by, 14), s.nation = u.nation, s.guards = by, s.folk = Captives, s.unit = u.unit;
            s.together = std::clamp(u.men / 700, 1, 5), s.length = 45, s.pace = 65;
            s.from = u.hour * 60 + 120, s.until = s.from + 24 * 60, s.every = std::max(20.0, 24.0 * 60 * 100 * s.together / std::max(100, u.men));
            add(std::move(s));
            continue;
        }
        std::vector<int32_t> way = home(u.cell, u.nation, 26);
        const bool line = u.line;
        // Trains are not unloaded in the line, even where one runs: railheads lay 10 to 50 miles behind it, usually 25 (TM-E 30-451, below).
        while (line && way.size() < 4 && haul(way.back()) == 0) {
            int best = -1;
            for (const int turn : {0, 1, 7}) if (const int q = g.step(way.back(), (u.facing + 4 + turn) & 7); best < 0 && q >= 0 && g.land[size_t(q)] && haul(q) == 0 && c.friends(u.nation, owner(q)) && !threat(q, c.side(u.nation))) best = q;
            if (best < 0) break;
            way.push_back(best);
        }
        const int km = std::max<int>(haul(u.cell), int(way.size() - 1) * 9);
        if (way.size() >= 2 && haul(way.back()) == 0) {
            // In a quiet day five kilograms a man: an infantry division needs 80 tonnes even when it does nothing, and as much as 1,100 in heavy
            // fighting (US War Department, TM-E 30-451, Handbook on German Military Forces, 1945, chapter VI). Besides, what the war says it lacks.
            const double tonnes = std::min(1100.0, u.men * 0.005 + (double(shellLoad(t)) * (1000 - u.ammo) + double(fuelLoad(t)) * (1000 - u.fuel)) / 1e6) * std::clamp(int(c.flow[size_t(c.at(u.cell))]), 10, 100) / 100;
            // Horses for short ways, lorries for long ones, both in between, as far as it has them: horses go 20 to 30 km a day, lorries 200
            // (same handbook). A small column of horses carried 17 t, with two-horse wagons some 39 of them; one of lorries 30 t.
            int wagons = 0, lorries = 0;
            for (auto& q : l.services) if (q.type == t.staffs() && l.kinds[size_t(q.kind)].service == "supply") wagons += q.count * count(l.kinds[size_t(q.kind)].vehicles, "horse wagon"), lorries += q.count * count(l.kinds[size_t(q.kind)].vehicles, "lorry");
            const bool horse = !t.motorised && (km <= 60 || !lorries), motor = t.motorised || (lorries && km > 25);
            std::vector<int32_t> to(way.rbegin(), way.rend());
            if (line && to.size() > 2) to.pop_back();           // they unload some kilometres behind the line
            for (const bool cars : {false, true}) if (cars ? motor : horse) {
                Stream s;
                s.kind = Stream::Supply, s.id = mix(who ^ (cars ? 0x9e3779b1u : 0x3c6ef372u)), s.cells = to, s.nation = u.nation, s.folk = cars ? Lorries : Wagons, s.unit = u.unit, s.rail = true, s.returns = true;
                s.every = std::clamp(24 * 60 * (cars ? 30 : 17) / std::max(1.0, tonnes * (horse && motor ? 0.5 : 1.0)), 12.0, 24.0 * 60), s.pace = cars ? 350 : 75;
                s.together = cars ? 1 : 3, s.length = cars ? 240 : 160;
                add(std::move(s));
            }
        }
        // Of those a division loses about three in four are wounded, and half of these can walk. Usual proportions, not of this war's records.
        if (way.size() >= 2) {
            way.resize(std::min<size_t>(way.size(), 3));
            const double lost = u.lost;
            Stream s;
            s.kind = Stream::Wounded, s.id = mix(who ^ 0x77073096u), s.cells = way, s.nation = u.nation, s.folk = Walking, s.unit = u.unit, s.pace = 50, s.length = 30;
            s.every = lost >= 3 ? std::max(6.0, 60 * 20 / (lost * 0.37)) : 0;
            Stream a = s;
            const bool cars = std::any_of(l.services.begin(), l.services.end(), [&](const battlefield::Support& q) { return q.type == t.staffs() && count(l.kinds[size_t(q.kind)].vehicles, "ambulance") > 0; });
            a.kind = Stream::Ambulance, a.id = mix(who ^ 0xee0e612cu), a.folk = cars ? Ambulances : Carts, a.pace = cars ? 300 : 75, a.length = 50, a.returns = true;
            a.every = lost >= 3 ? std::max(8.0, 60 * 14 / (lost * 0.37)) : 0;       // four to a car; two to a farm cart, so these are too few
            add(std::move(s)), add(std::move(a));
        }
    }

    // The people of an invaded country, away from the enemy, along whatever good road goes that way. A window of the map is enough.
    constexpr int R = 24, W = 2 * R + 1;
    std::vector<int16_t> far(size_t(W * W), -1), after(size_t(W * W), -1);
    std::vector<int32_t> queue;
    auto cellOf = [&](int k) { const int cx = g.x(here) + k % W - R, cy = g.y(here) + k / W - R; return cx < 0 || cy < 0 || cx >= g.w || cy >= g.h ? -1 : cy * g.w + cx; };
    auto step = [&](int k, int d) { const int i = k % W + kDx[d], j = k / W + kDy[d]; return i < 0 || j < 0 || i >= W || j >= W ? -1 : j * W + i; };
    std::vector<uint8_t> lands;
    for (int k = 0; k < W * W; ++k) if (const int q = cellOf(k); q >= 0 && g.home[size_t(q)] && c.side(g.home[size_t(q)]) && std::find(lands.begin(), lands.end(), g.home[size_t(q)]) == lands.end()) lands.push_back(g.home[size_t(q)]);
    for (const uint8_t n : lands) {
        const Glimpse::Side* const side = c.side(n);
        auto spread = [&](std::vector<int16_t>& v, auto source, auto through, int most) {
            std::fill(v.begin(), v.end(), int16_t(-1)), queue.clear();
            for (int k = 0; k < W * W; ++k) if (const int q = cellOf(k); q >= 0 && g.land[size_t(q)] && source(q)) v[size_t(k)] = 0, queue.push_back(k);
            for (size_t i = 0; i < queue.size(); ++i) if (v[size_t(queue[i])] < most) for (int d = 0; d < 8; ++d) {
                const int k = step(queue[i], d), q = k < 0 ? -1 : cellOf(k);
                if (q >= 0 && v[size_t(k)] < 0 && g.land[size_t(q)] && through(q)) v[size_t(k)] = int16_t(v[size_t(queue[i])] + 1), queue.push_back(k);
            }
            return !queue.empty();
        };
        auto held = [&](int q) { return g.home[size_t(q)] == n && owner(q) == n; };
        // Only the enemy's troops in the country itself, or at its border, send people away.
        if (!spread(far, [&](int q) { return threat(q, side) || (g.home[size_t(q)] == n && c.enemies(n, owner(q))); }, held, 22)) continue;
        if (std::none_of(queue.begin(), queue.end(), [&](int k) { return held(cellOf(k)); })) continue;
        // And whoever finds himself behind the enemy's front turns round and goes home.
        spread(after, [&](int q) { return held(q); }, [&](int q) { return g.home[size_t(q)] == n && c.enemies(n, owner(q)); }, 10);
        const double share = side->flight;
        for (int pass = 0; pass < 2; ++pass) {
            const auto& v = pass ? after : far;
            const int most = pass ? 4 : 18;
            auto lives = [&](int k) { const int q = v[size_t(k)] < pass || v[size_t(k)] > most ? -1 : cellOf(k); return q >= 0 && g.home[size_t(q)] == n && (pass ? c.enemies(n, owner(q)) : held(q)) ? q : -1; };
            auto people = [&](int q) { const int z = g.city[size_t(q)]; return 64 * 60 + (z >= 0 ? g.cities[size_t(z)].people * 1000.0 : 0.0); };       // villages: sixty to a square kilometre, about Poland's countryside
            // Where from each square: on by a good road, over no great river if it can be helped, and where the others go. For that they
            // are counted, and choose again.
            std::vector<int16_t> next(size_t(W * W), -1);
            std::vector<float> crowd(size_t(W * W), 0.0f), sum;
            for (int again = 0; again < 4; ++again) {
                for (int k = 0; k < W * W; ++k) {
                    const int f = v[size_t(k)] < 0 ? -1 : cellOf(k);
                    if (f < 0) continue;
                    double worth = -1e9;
                    for (int d = 0; d < 8; ++d) if (const int o = step(k, d); o >= 0 && v[size_t(o)] > v[size_t(k)] && g.home[size_t(cellOf(o))] == n) {
                        const int e = cellOf(o);
                        const double w = g.road[size_t(e)] / 10.0 + (g.rail[size_t(f)] >> d & 1 ? 6 : 0) + (g.city[size_t(e)] >= 0 ? 4 : 0) - (g.great[size_t(f)] >> d & 1 ? 9 : 0) - (d & 1 ? 2 : 0) + 5 * std::log10(1 + double(crowd[size_t(o)]) / 5000);
                        if (w > worth) worth = w, next[size_t(k)] = int16_t(o);
                    }
                }
                sum.assign(size_t(W * W), 0.0f);
                for (int far_ = 0; far_ <= most + 12; ++far_) for (int k = 0; k < W * W; ++k) if (v[size_t(k)] == far_) {
                    if (const int q = lives(k); q >= 0) sum[size_t(k)] += float(people(q));
                    if (next[size_t(k)] >= 0) sum[size_t(next[size_t(k)])] += sum[size_t(k)];
                }
                crowd = sum;
            }
            for (int k = 0; k < W * W; ++k) {
                const int q = lives(k);
                if (q < 0) continue;
                // More when the enemy is near (ours). From a town people leave by all the roads that lead away.
                const int d0 = v[size_t(k)];
                const double leave = people(q) * share / 1000 * (pass ? 0.3 : d0 <= 3 ? 3 : d0 <= 6 ? 2 : d0 <= 12 ? 1 : 0.4);
                std::vector<int> ways{next[size_t(k)]};
                if (people(q) > 60000) for (int d = 0; d < 8; ++d) if (const int o = step(k, d); o >= 0 && o != ways[0] && v[size_t(o)] > d0 && g.home[size_t(cellOf(o))] == n && g.road[size_t(cellOf(o))] >= 30) ways.push_back(o);
                for (size_t w = 0; w < ways.size(); ++w) {
                    Stream s;
                    s.cells = {q};
                    for (int at = ways[w]; at >= 0 && s.cells.size() < 13; at = next[size_t(at)]) s.cells.push_back(cellOf(at));
                    s.kind = Stream::Refugees, s.id = mix(uint32_t(s.cells.size() > 1 ? s.cells[1] : 0) * 0x9e3779b1u ^ (uint32_t(q) * 2 + uint32_t(pass))), s.nation = n, s.folk = People, s.pace = 50, s.length = 110;
                    s.every = 24 * 60 * folk[People].men * double(ways.size()) / leave;
                    add(std::move(s));
                }
            }
        }
    }
    return out;
}

double Rear::leg(const Stream& s, size_t i) const { return ground_->metres(s.cells[i], s.cells[i + 1]) * 1.25; }

// Ten minutes in every hour are for resting, except on wheels. Prisoners march by day. Of the people on the roads most go by day; the
// others have learned to go by night and to hide while it is light (ours: that some did so is told, how many is not).
bool Rear::walks(const Stream& s, uint32_t id, int minute) {
    if (s.pace > 200) return true;
    if ((minute + int(id % 60)) % 60 < 10) return false;
    const int hour = minute / 60 % 24;
    const bool light = hour >= 5 && hour < 20;
    return s.kind == Stream::Prisoners ? light : s.kind == Stream::Refugees ? (id / 64 % 4 == 0 ? !light : hour >= 4 && hour < 21) : true;
}
double Rear::length(const Stream& s) const { double all = 0; for (size_t i = 0; i + 1 < s.cells.size(); ++i) all += leg(s, i); return all; }
// Between which two of its squares somebody is, and how far from the one to the other.
size_t Rear::where(const Party& p, double& t) const {
    const Stream& s = *p.stream;
    double at = std::max(0.0, p.back ? length(s) + p.gone : p.gone);
    size_t i = 0;
    for (; i + 2 < s.cells.size() && at > leg(s, i); ++i) at -= leg(s, i);
    return t = std::clamp(at / leg(s, i), 0.0, 1.0), i;
}
// An attack on a road: within an hour and a square, at a minute of its own, as often as the enemy's aircraft are busy there.
bool Rear::attacked(const Party& p, int minute) const {
    double t;
    const size_t i = where(p, t);
    const uint32_t h = mix(uint32_t(p.stream->cells[i]) * 0x9e3779b1u ^ uint32_t(minute / 60));
    const int at = int(h >> 8) % 48;
    return i < p.stream->harm.size() && int(h % 100) < p.stream->harm[i] / 2 && minute % 60 >= at && minute % 60 < at + 12;
}

void Rear::set(const std::shared_ptr<const Stream>& s, int minute, int64_t number, int now) {
    const double all = length(*s);
    // One behind the other; with prisoners a guard goes after every second group.
    for (int k = 0; k < s->together; ++k) for (int guard = 0; guard < (s->guards ? 2 : 1); ++guard) {
        Party p;
        const uint32_t id = mix(s->id ^ uint32_t(number) * 0x85ebca77u);
        p.id = uint64_t(id) << 32 | uint32_t(k * 2 + guard), p.stream = s, p.folk = guard ? Guards : s->folk, p.nation = guard ? s->guards : s->nation;
        p.gone = -k * s->length - (guard ? s->length / 2 : 0);
        double way = p.gone;
        for (int m = minute; m < now; ++m) if (walks(*s, id, m)) way += s->pace;
        if (way >= all) {                                       // the hour of unloading is forgotten: nobody has seen them before
            if (!s->returns || way >= 2 * all) continue;
            p.back = true, way = all - way;
        }
        p.gone = way;
        parties_.push_back(std::move(p));
    }
}

void Rear::hear(std::vector<Stream> streams, int minute) {
    std::unordered_map<uint32_t, Known> next;
    const bool first = minute_ < 0 || minute < minute_ || minute > minute_ + 30;
    if (first) parties_.clear(), known_.clear(), minute_ = minute;
    for (Stream& q : streams) {
        auto s = std::make_shared<const Stream>(std::move(q));
        Known k;
        if (auto it = known_.find(s->id); it != known_.end()) {
            k = std::move(it->second);
            if (s->every > 0) k.next = k.next < 0 ? minute + double(s->id % 997) / 997 * s->every : std::min(k.next, minute + s->every);
            else k.next = -1;
        } else if (s->every > 0) {
            // Those who are under way already, the last to set out first.
            const double all = length(*s);
            const double longest = std::min(2.0 * 24 * 60, all / s->pace * (s->pace > 200 ? 1 : 2.2) * (s->returns ? 2 : 1));
            const double phase = double(s->id % 997) / 997 * s->every;
            k.number = int64_t(1) << 20;
            int64_t n = k.number;
            for (double t = minute - phase; t > minute - longest; t -= s->every) if (t >= s->from && t <= s->until) set(s, int(t), --n, minute);
            k.next = minute - phase + s->every;
        } else k.next = -1;
        k.stream = s, next[s->id] = std::move(k);
    }
    known_ = std::move(next);
    // Whoever belongs to a stream that is out of reach now is forgotten; the harm done to the others is that of the new hour.
    std::erase_if(parties_, [&](Party& p) {
        auto it = known_.find(p.stream->id);
        if (it == known_.end()) return true;
        if (it->second.stream->cells == p.stream->cells) p.stream = it->second.stream;
        return false;
    });
    if (first) for (int i = 0; i < 8; ++i) queue(minute, true);     // a push may bring somebody in front of others
}

void Rear::to(int minute) {
    if (minute_ < 0) minute_ = minute;
    for (; minute_ < minute; ++minute_) {
        queue(minute_, false);
        for (Party& p : parties_) {
            const Stream& s = *p.stream;
            if (p.wait > 0) { if (!--p.wait) { if (s.returns && !p.back) p.back = true, p.gone = 0; else p.over = true; } continue; }
            if (!walks(s, uint32_t(p.id >> 32), minute_) || attacked(p, minute_)) continue;
            const double all = length(s);
            p.gone += (p.back ? -s.pace : s.pace) * (p.slow ? 0.6 : 1);
            if (std::fabs(p.gone) >= all && (p.back || p.gone > 0)) p.gone = p.back ? -all : all, p.wait = p.back ? 1 : s.returns ? 70 : 150;     // unloading; or a rest under trees
        }
        std::erase_if(parties_, [](const Party& p) { return p.over; });
        for (auto& [id, k] : known_) while (k.next >= 0 && k.next <= minute_) {
            if (k.next >= k.stream->from && k.next <= k.stream->until) set(k.stream, minute_, k.number, minute_);
            ++k.number, k.next = k.stream->every > 0 ? k.next + k.stream->every : -1;
        }
    }
}

std::shared_ptr<const Way> Rear::way(const Stream& s, size_t i) {
    auto place = [&](size_t k) { const Point p{ground_->mapX(s.cells[k]), ground_->mapY(s.cells[k])}; if (!s.rail || k) return chart_.crossroads(p.x, p.y); const Point q = chart_.station(p.x, p.y); return chart_.street(q.x, q.y, 2500); };      // loaded on the road next to the line
    return chart_.way(place(i), place(i + 1));
}

// Streams that come together do not walk through one another: whoever is second keeps his distance and goes slower for a while. Of
// those who are met on their way at once, `now`, each is where he would have come to.
void Rear::queue(int minute, bool now) {
    struct Place { Party* p; double at; };
    std::map<std::array<int64_t, 3>, std::vector<Place>> roads; // [from, to, pace and direction]
    for (Party& p : parties_) {
        p.slow = false;
        const Stream& s = *p.stream;
        if (p.wait > 0 || (!p.back && p.gone < 0) || !walks(s, uint32_t(p.id >> 32), minute)) continue;
        double t;
        const size_t i = where(p, t);
        roads[{s.cells[i], s.cells[i + 1], int64_t(s.pace) * 2 + p.back}].push_back({&p, (p.back ? 1 - t : t) * leg(s, i)});
    }
    for (auto& [road, q] : roads) {
        std::sort(q.begin(), q.end(), [](const Place& a, const Place& b) { return a.at != b.at ? a.at > b.at : a.p->id < b.p->id; });
        double end = 1e18;                                      // of the group in front
        for (auto& e : q) {
            const double half = e.p->stream->length * (e.p->folk == Guards ? 0.1 : 0.5) + 4, late = e.at + half - end;
            if (late > 0) { if (now) e.p->gone += e.p->back ? late : -late, e.at -= late; else e.p->slow = true; }
            end = e.at - half;
        }
    }
}

void Rear::place(double x, double y, double reach) {
    for (Party& p : parties_) {
        const Stream& s = *p.stream;
        p.here = false;
        if (!p.back && p.gone < 0) continue;                    // has not come out on the road yet
        double t;
        const size_t i = where(p, t);
        const double gx = ground_->mapX(s.cells[i]) * (1 - t) + ground_->mapX(s.cells[i + 1]) * t, gy = ground_->mapY(s.cells[i]) * (1 - t) + ground_->mapY(s.cells[i + 1]) * t;
        if (std::hypot(gx - x, gy - y) > reach + 6000) continue;        // the road may go some way round
        const auto w = way(s, i);
        p.at = w->point(w->length() * t, &p.face), p.here = std::hypot(p.at.x - x, p.at.y - y) < reach;
        if (p.back) p.face = {-p.face.x, -p.face.y};
        p.down = p.wait <= 0 && attacked(p, minute_), p.moving = p.wait <= 0 && !p.down && walks(s, uint32_t(p.id >> 32), minute_);
    }
}

void Rear::ahead(const Party& p, double metres, std::vector<Point>& out) {
    out.clear();
    const Stream& s = *p.stream;
    double from;
    size_t i = where(p, from);
    Point last = p.at;
    for (;;) {
        const auto w = way(s, i);
        const double here = from * w->length();
        auto put = [&](Point q) { metres -= std::hypot(q.x - last.x, q.y - last.y), last = q, out.push_back(q); };
        if (!p.back) { for (size_t k = 0; k < w->p.size() && metres > 0; ++k) if (w->at[k] > here + 1) put(w->p[k]); }
        else for (size_t k = w->p.size(); k-- > 0 && metres > 0;) if (w->at[k] < here - 1) put(w->p[k]);
        if (metres <= 0 || (p.back ? i == 0 : i + 2 >= s.cells.size())) return;
        i += p.back ? -1 : 1, from = p.back ? 1 : 0;
    }
}
}  // namespace deploy
