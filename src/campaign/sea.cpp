// Between the war on land and the war at sea (src/navy): what the ships must know of the land, and what they do to it. The rules at sea are
// all over there; nothing here decides anything.
#include "campaign.hpp"
#include <cmath>

namespace campaign {
namespace {
constexpr double kCoast = 26000;                                // how far inland a need for ships' guns is still told them

struct View : navy::Shore {
    const Campaign& c;
    const std::vector<int32_t>& shore;                          // [square]: the nearest one with land
    View(const Campaign& war, const std::vector<int32_t>& near) : c(war), shore(near) {}
    mutable std::vector<int16_t> isle;                          // [square]: land in the hands of those who let `whose` through and that hangs together has one number; worked out when asked
    mutable uint8_t whose = 0;
    bool joined(uint8_t nation, navy::Point a, navy::Point b) const override {
        const Ground& g = *c.ground;
        if (isle.empty() || whose != nation) {
            isle.assign(g.size(), 0), whose = nation;
            int16_t next = 0;
            std::vector<int> queue;
            for (int first : g.landCells) if (!isle[size_t(first)] && c.passes(nation, c.owner[size_t(first)])) {
                next = int16_t(next < 32000 ? next + 1 : next), queue.assign(1, first), isle[size_t(first)] = next;
                for (size_t k = 0; k < queue.size(); ++k) for (int d = 0; d < 8; ++d) if (const int o = g.step(queue[k], d); o >= 0 && g.land[size_t(o)] && !isle[size_t(o)] && c.passes(nation, c.owner[size_t(o)])) isle[size_t(o)] = next, queue.push_back(o);
            }
        }
        const int p = square(a), q = square(b);
        return p >= 0 && q >= 0 && isle[size_t(p)] && isle[size_t(p)] == isle[size_t(q)];
    }
    Coast coast(uint8_t nation, navy::Point p, bool there) const override {
        const int cell = square(p);
        if (cell < 0) return Closed;
        const uint8_t holds = c.owner[size_t(cell)];
        if (c.passes(nation, holds)) return Free;
        if (!c.enemies(nation, holds)) return Closed;
        if (there) { for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? cell : c.ground->step(cell, d); q >= 0) for (int j : c.at(q)) if (c.enemies(nation, c.units[size_t(j)].nation)) return Held; }
        // From afar only what has been reported in the last days, or stood there in peace.
        else if (const auto& files = c.known[nation]; !files.empty()) for (size_t j = 0; j < files.size() && j < c.units.size(); ++j) if (const Report& r = files[j]; r.fresh() && c.enemies(nation, c.units[j].nation) && !c.units[j].gone_() && ((r.flags & Report::Peace) || c.hour - r.hour <= 72) && c.ground->apart(r.cell, cell) <= 1) return Held;
        return Free;
    }
    void bombers(std::vector<navy::Planes>& out) const override {
        for (size_t i = 0; i < c.wings.size(); ++i) if (const Wing& w = c.wings[i]; (w.role == Role::Dive || w.role == Role::Bomber) && foes[w.nation] && w.ready >= 8 && w.cell >= 0)
            out.push_back({int32_t(i), w.nation, {int32_t(c.ground->mapX(w.cell)), int32_t(c.ground->mapY(w.cell))}, w.role == Role::Bomber ? w.reach * 2 : w.reach, int16_t(w.ready / 2), w.quality, w.role == Role::Dive, false});
    }
    // Fighters of its own and its friends within reach of that water, against his: they are there for a part of the day, and turn some back.
    double cover(uint8_t nation, navy::Point p) const override {
        double own = 0, his = 0;
        for (auto& w : c.wings) if (w.role == Role::Fighter && w.ready > 2 && w.cell >= 0) if (const double d = std::hypot(c.ground->mapX(w.cell) - p.x, c.ground->mapY(w.cell) - p.y) / 1000; d < w.reach * 0.9) { if (c.friends(nation, w.nation)) own += w.ready * (1 - d / w.reach) * w.quality / 100; else if (c.enemies(nation, w.nation)) his += w.ready * (1 - d / w.reach) * w.quality / 100; }
        return own <= 0 ? 0 : 0.85 * own / (own + 0.6 * his + 40);
    }
    int square(navy::Point p) const { const int k = c.ground->cellAt(p.x, p.y); return k < 0 ? -1 : shore[size_t(k)]; }
    uint8_t owner(navy::Point p) const override { const int k = square(p); return k < 0 ? uint8_t(0) : c.owner[size_t(k)]; }
    bool stands(const std::string& unit, uint8_t nation, navy::Point p) const override {
        const int k = square(p);
        for (auto& u : c.units) if (u.id == unit) {
            if (u.gone_()) return false;
            return k < 0 || !c.enemies(nation, c.owner[size_t(k)]) || c.ground->apart(u.cell, k) <= 1;
        }
        return k >= 0 && (c.owner[size_t(k)] == nation || c.friends(nation, c.owner[size_t(k)]));
    }
};
}  // namespace

// What the navies may know at this hour. `coast_`: for every square the nearest land within 40 km, itself if it is land.
template <class F> void Campaign::ashore(F f) {
    const Ground& g = *ground;
    if (coast_.size() != g.size()) {
        coast_.assign(g.size(), -1);
        std::vector<int> queue;
        for (int c : g.landCells) coast_[size_t(c)] = c, queue.push_back(c);
        size_t k = 0;
        for (int round = 0; round < 5; ++round) for (const size_t end = queue.size(); k < end; ++k) for (int d : {0, 2, 4, 6, 1, 3, 5, 7}) if (const int o = g.step(queue[k], d); o >= 0 && coast_[size_t(o)] < 0) coast_[size_t(o)] = coast_[size_t(queue[k])], queue.push_back(o);
        beach_.assign(g.size(), 0);
        const int far = int(kCoast / kCell) + 1;
        for (int c : g.landCells) for (int y = -far; y <= far && !beach_[size_t(c)]; ++y) for (int x = -far; x <= far; ++x) {
            const int nx = g.x(c) + x, ny = g.y(c) + y;
            if (nx >= 0 && ny >= 0 && nx < g.w && ny < g.h && !g.land[size_t(ny * g.w + nx)]) { beach_[size_t(c)] = 1; break; }
        }
    }
    View v(*this, coast_);
    v.hour = hour, v.seed = seed, v.player = player, v.start = start * 60 + 45;
    for (int n = 1; n < here(); ++n) {
        v.foes[size_t(n)] = nations[size_t(n)].foes | (size_t(n) < eve_.size() ? eve_[size_t(n)] : Nations{}), v.friends[size_t(n)] = nations[size_t(n)].friends, v.fallen[size_t(n)] = nations[size_t(n)].fallen;
        for (int m = 1; m < here() && size_t(m) < eve_.size(); ++m) if (eve_[size_t(m)].has(n)) v.threats[size_t(n)].add(m), v.foes[size_t(n)].add(m);
    }
    for (auto& a : answers) if (a.war) v.pledged[a.nation].add(a.victim);
    // Where the armies on the coast would like ships' guns: enemies they know of, by whom their own divisions stand.
    for (int n = 1; n < here(); ++n) if (v.foes[size_t(n)] && !known[size_t(n)].empty()) {
    std::vector<navy::Need> wanted;
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        const Report& r = known[size_t(n)][i];
        if (!r.fresh() || !beach_[size_t(r.cell)] || u.gone_() || !against(uint8_t(n), u.nation) || (hour - r.hour > 24 && !(r.flags & Report::Peace))) continue;
        int worth = 0;
        for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? r.cell : ground->step(r.cell, d); q >= 0) for (int j : at(q)) if (friends(uint8_t(n), units[size_t(j)].nation)) worth += units[size_t(j)].assault == r.cell ? 600 : 150;
        if (worth) wanted.push_back({uint8_t(n), {int32_t(ground->mapX(r.cell)), int32_t(ground->mapY(r.cell))}, worth});
    }
    std::stable_sort(wanted.begin(), wanted.end(), [](auto& a, auto& b) { return a.worth > b.worth; });
    for (auto& w : wanted) if (v.needs.empty() || std::none_of(v.needs.begin(), v.needs.end(), [&](auto& o) { return o.nation == w.nation && o.at == w.at; })) { v.needs.push_back(w); if (std::count_if(v.needs.begin(), v.needs.end(), [&](auto& o) { return o.nation == n; }) >= 10) break; }
    }
    auto seaDay = [&](int i) { uint64_t h = (seed * 0x9e3779b97f4a7c15ull) ^ uint64_t(hour / 24) << 20 ^ uint64_t(i) * 0xbf58476d1ce4e5b9ull; h ^= h >> 31, h *= 0x94d049bb133111ebull, h ^= h >> 29; return float(h >> 40) / 16777216.0f; };
    // Bombers by day. Those the armies have work for spare a third of their aircraft.
    if (!night()) for (size_t i = 0; i < wings.size(); ++i) {
        const Wing& w = wings[i];
        if ((w.role != Role::Dive && w.role != Role::Bomber) || !v.foes[w.nation] || w.ready < 5 || w.cell < 0 || airOrder(w)) continue;       // one with an order does that
        // One group in eight is given to the sea on a day; more, and the armies would miss them [ours].
        if (seaDay(int(i)) > 0.125f) continue;
        const int spare = w.sortie == Sortie::Rest ? w.ready : w.ready / 2;
        if (spare >= 4) v.planes.push_back({int32_t(i), w.nation, {int32_t(ground->mapX(w.cell)), int32_t(ground->mapY(w.cell))}, w.role == Role::Bomber ? w.reach * 2 : w.reach, int16_t(spare), w.quality, w.role == Role::Dive, false});
    }
    // Those that are ordered against harbours and ships in a stretch of land or sea: with all they do not keep back, by day or by night.
    for (size_t i = 0; i < wings.size(); ++i) if (const Wing& w = wings[i]; w.sortie == Sortie::Ports && (w.role == Role::Dive || w.role == Role::Bomber) && v.foes[w.nation] && w.ready >= 4) if (const AirHq* told = airOrder(w); told && told->order.what == Sortie::Ports && told->order.cell >= 0) {
        const int16_t go = int16_t(w.ready * (100 - told->order.keep) / 100);
        navy::Planes p{int32_t(i), w.nation, {int32_t(ground->mapX(w.cell)), int32_t(ground->mapY(w.cell))}, w.role == Role::Bomber ? w.reach * 2 : w.reach, go, w.quality, w.role == Role::Dive, false};
        p.about = {int32_t(ground->mapX(told->order.cell)), int32_t(ground->mapY(told->order.cell))}, p.within = std::max<int>(60, told->order.reach) * 1000, p.night = told->order.night;
        v.planes.push_back(p);
    }
    if (hour % 24 == 6 || hour == start) {
        v.weighed = true;
        for (int n : at_war_) for (int o : at_war_) if (enemies(uint8_t(n), uint8_t(o)) && spares(uint8_t(n), uint8_t(o))) v.shy[size_t(n)].add(o);
    }
    afarAtSea(v);
    f(v);
}
// Beyond the chart: who is at war there, whose the harbours are, what governments have resolved, where armies go ashore. By the account of the wars afield; once a day.
void Campaign::afarAtSea(navy::Shore& v) {
    if (!farLand || asleep || !cabinets || farHolds.size() != farLand->pieces.size() || !sea.book || !sea.book->net) return;
    for (int n = kFar; n < kNations; ++n) if (nations[size_t(n)].foes || nations[size_t(n)].friends) v.foes[size_t(n)] = nations[size_t(n)].foes, v.friends[size_t(n)] = nations[size_t(n)].friends, v.fallen[size_t(n)] = nations[size_t(n)].fallen;
    if (afarDay_ != hour / 24 || afar_.holds.size() != sea.book->ports.size()) {
        afarDay_ = hour / 24, afar_ = {};
        const auto& book = *sea.book;
        std::vector<int16_t> quay(farLand->pieces.size(), -1);  // a harbour of each piece, the greatest
        for (size_t p = 0; p < book.ports.size(); ++p) {
            uint8_t who = 0;
            if (const auto at = book.ports[p].station ? farLand->quays.find(book.ports[p].name) : farLand->quays.end(); at != farLand->quays.end()) {
                const auto& piece = farLand->pieces[size_t(at->second)];
                const uint8_t now = farHolds[size_t(at->second)];
                if (now != piece.first) who = now;              // as on the first day: whose fleet used it then
                if (int16_t& q = quay[size_t(at->second)]; q < 0 || book.ports[p].size > book.ports[size_t(q)].size) q = int16_t(p);
            }
            afar_.holds.push_back(who);
        }
        for (size_t p = 0; p < cabinets.nation.size(); ++p) if (const uint8_t n = cabinets.nation[p]) for (auto& w : cabinets.states.prepares(int(p))) for (int q : cabinets.data->acts[size_t(w.row)].about) if (const auto& on = cabinets.data->questions[size_t(q)]; on.form == states::Question::Attack && on.target >= 0) if (const uint8_t him = cabinets.nation[size_t(on.target)]) afar_.dues.push_back({n, him, w.due * 24 + 6});
        for (auto& p : farPushes) if (!p.over()) {
            const campaign::Piece& k = farLand->pieces[size_t(p.piece)];
            if (std::any_of(k.beside.begin(), k.beside.end(), [&](int16_t o) { const uint8_t h = farHolds[size_t(o)]; return h == p.by || (h && friends(p.by, h)); })) continue;       // by land
            const int point = quay[size_t(p.piece)] >= 0 ? book.ports[size_t(quay[size_t(p.piece)])].point : book.net.nearest(map::ball::at(double(k.lon), double(k.lat)), true);
            afar_.lifts.push_back({p.by, farHolds[size_t(p.piece)], int16_t(point)});
        }
        afar_.alarm = [this](uint8_t a, uint8_t b) { const int p = cabinets.power[a], q = cabinets.power[b]; return p >= 0 && q >= 0 ? cabinets.states.alarm(p, q) : 0; };
    }
    v.afar = &afar_;
}
// What the hour brought out there: oil that is gone, landings whose cover was beaten.
void Campaign::oceans() {
    if (!farLand) return;
    constexpr int kTank = 22000;                                // tons a day that a country burns whose fleet is of such a size: Japan's eight million a year
    if (hour % 24 == 12) for (size_t n = 1; n < sea.ocean.burnt.size(); ++n) if (int32_t& b = sea.ocean.burnt[n]; b >= kTank) farTold(uint8_t(n), "oil", -b / kTank, 0), b %= kTank;
    for (auto& w : std::exchange(sea.ocean.failed, {})) for (auto& p : farPushes) if (p.by == w.by && !p.over()) {
        bool there = false;
        for (auto& l : afar_.lifts) there |= l.by == w.by && l.point == w.point;
        const auto at = std::find_if(farLand->quays.begin(), farLand->quays.end(), [&](auto& q) { return q.first == sea.book->net.points[size_t(w.point)].name; });
        if (!there || at == farLand->quays.end() || at->second != p.piece) continue;
        const campaign::Piece& k = farLand->pieces[size_t(p.piece)];
        int men = 0;
        for (auto& h : farHosts) if (h.nation == w.by) men = std::min(h.men / 20, 6000), h.men -= men, h.lost += men, h.owed += men;
        say(Event::Sea, w.by, -1, 2, nations[w.by].name + "'s landing at " + (k.town.empty() ? k.name : k.town) + " is given up: the ships that covered it are beaten, and " + std::to_string(men / 100 * 100) + " men are lost with the transports").other = farHolds[size_t(p.piece)];
        p.done = FarPush::kOver, p.since = hour / 24;
        break;
    }
}

void Campaign::withShore(const std::function<void(navy::Shore&)>& f) const { const_cast<Campaign*>(this)->ashore([&](navy::Shore& v) { f(v); }); }       // it fills in what is worked out from the ground, once

void Campaign::sail(bool first) {                               // lays out the hour that begins
    if (sea) ashore([&](navy::Shore& v) { if (first) sea.begin(v); sea.plan(v); });
}

navy::Navy::Reply Campaign::considerSea(int k, const navy::Task& t) const {
    navy::Navy::Reply r;
    if (!sea || k < 0 || size_t(k) >= sea.squadrons.size()) return r;
    const_cast<Campaign*>(this)->ashore([&](navy::Shore& v) { r = sea.consider(k, t, v); });       // it fills in what is worked out from the ground, once
    return r;
}
navy::Navy::Reply Campaign::orderSea(int k, const navy::Task& t) {
    navy::Navy::Reply r;
    if (sea && k >= 0 && size_t(k) < sea.squadrons.size() && sea.squadrons[size_t(k)].nation == player) ashore([&](navy::Shore& v) { r = sea.order(k, t, v); });
    return r;
}
// Fleets, src/navy/fleets.cpp. The player's own only; a staff of the computer gives its fleets their tasks with chargeFleet().
navy::Navy::Estimate Campaign::considerFleet(int f, const navy::Standing& o) const {
    navy::Navy::Estimate e;
    if (sea) const_cast<Campaign*>(this)->ashore([&](navy::Shore& v) { e = sea.consider(f, o, v); });
    return e;
}
navy::Navy::Estimate Campaign::orderFleet(int f, const navy::Standing& o) {
    navy::Navy::Estimate e = considerFleet(f, o);
    if (!sea || f < 0 || size_t(f) >= sea.fleets.size() || sea.fleets[size_t(f)].nation != player) e.ok = false;
    if (e.ok) sea.assign(f, o, true);
    return e;
}
bool Campaign::chargeFleet(int f, const navy::Standing& o) {
    if (!sea || f < 0 || size_t(f) >= sea.fleets.size() || sea.fleets[size_t(f)].held || sea.fleets[size_t(f)].nation == player) return false;
    if (o.what == navy::Charge::None) return sea.leave(f), true;
    if (!considerFleet(f, o).ok) return false;
    return sea.assign(f, o, false), true;
}
std::vector<navy::Navy::Advice> Campaign::adviceAtSea(uint8_t nation) const {
    std::vector<navy::Navy::Advice> a;
    if (!sea) return a;
    withShore([&](navy::Shore& v) { a = sea.counsel(nation, v); });
    // First of all: a landing of ours, or men who are being taken off, that nobody covers.
    for (auto& l : landings) if (l.live() && l.nation == nation && (l.away || hour > l.hour - 12 * 24) && (l.phase < Landing::Ashore || l.away || l.brings < l.needs) && std::none_of(sea.fleets.begin(), sea.fleets.end(), [&](auto& f) { return f.nation == nation && f.order.what == navy::Charge::Landing; })) {
        navy::Navy::Advice best;
        best.order.what = navy::Charge::Landing, best.order.where = aboutLanding(l, 90);
        double most = 0;
        for (size_t f = 0; f < sea.fleets.size(); ++f) if (sea.fleets[f].nation == nation && sea.fleets[f].order.what == navy::Charge::None) if (const auto e = considerFleet(int(f), best.order); e.ok && e.ours > most) most = e.ours, best.fleet = int(f);
        if (best.fleet < 0) break;
        std::erase_if(a, [&](auto& o) { return o.fleet == best.fleet; }), a.insert(a.begin(), best);
        break;
    }
    return a;
}
int Campaign::tradeAt(const navy::Waters& w, uint8_t nation, bool his) const {
    int n = 0;
    if (sea) const_cast<Campaign*>(this)->ashore([&](navy::Shore& v) { n = sea.trade(w, nation, his, v); });
    return n;
}
bool Campaign::decideSea(int k, int second, bool away) {
    bool ok = false;
    if (sea && k >= 0 && size_t(k) < sea.squadrons.size() && sea.squadrons[size_t(k)].nation == player) ashore([&](navy::Shore& v) { ok = sea.decide(k, second, away, v); });
    return ok;
}
void Campaign::releaseSea(int k) { if (sea && k >= 0 && size_t(k) < sea.squadrons.size()) sea.release(k); }

void Campaign::broadside() {                                    // the hour that ends: shells on the land, and what is told
    fromSea_.clear();
    if (!sea) return;
    for (auto& f : sea.falls) {
        const int k = coast_.empty() ? -1 : [&] { const int q = ground->cellAt(f.at.x, f.at.y); return q < 0 ? -1 : coast_[size_t(q)]; }();
        if (k < 0) continue;
        const double kg = f.shells * 45.3 * std::pow(f.calibre / 150.0, 3);
        fromSea_.push_back({k, f.nation, int32_t(kg), f.calibre});
        // Who lies under it without being attacked loses some sleep and some men. As much as the company battle's shells do, about.
        for (int j : std::vector<int>(at(k))) if (Unit& u = units[size_t(j)]; enemies(f.nation, u.nation) && u.state != State::Away) {
            const int dead = std::min<int>(u.men / 20, draw(float(kg / 900), j, 91, f.calibre));
            u.men -= dead, u.lost += dead, nations[u.nation].dead += dead, u.cohesion = int16_t(std::max(150, u.cohesion - draw(float(std::min(12.0, kg / 700)), j, 92, f.calibre)));
        }
    }
    ashore([&](navy::Shore& v) {
        const auto shot = sea.shot;
        sea.settle(v);
        for (auto& [i, n] : shot) if (size_t(i) < wings.size()) {
            Wing& w = wings[size_t(i)];
            const int lost = std::min<int>(n, w.ready);
            w.planes = int16_t(w.planes - lost), w.ready = int16_t(w.ready - lost), w.today.lost += lost, nations[w.nation].planesLost += lost;
        }
    });
    for (auto& n : sea.news) {
        // What is small is known to the two it concerns and their friends; what is large, to everybody who reads a newspaper.
        const bool small = n.weight < 2;
        {
            auto& e = say(Event::Sea, n.nation, ground->cellAt(n.at.x, n.at.y), n.weight, n.text, n.secret || small);
            e.other = n.other, e.minute = int8_t(n.second / 60), e.squadron = n.squadron;
        }
        if (small && !n.secret && n.other && n.other != n.nation && !friends(n.nation, n.other)) {
            auto& e = say(Event::Sea, n.other, ground->cellAt(n.at.x, n.at.y), n.weight, n.text, true);
            e.other = n.nation, e.minute = int8_t(n.second / 60), e.squadron = -1;
        }
    }
    sea.news.clear();
    for (auto& g : std::exchange(sea.guests, {})) visited(g.squadron, g.port);
    oceans();
    shipping();
    // Once a day an economy hears how much of what is to come by sea does come.
    auto trade = [&](Country& k) {
        if (k && k.files) for (size_t i = 0; i < k.files->data->routes.size(); ++i) if (const auto& r = k.files->data->routes[i]; !r.sea.empty()) if (const int f = sea.flow(r.sea); f >= 0) k.economy.flow(int(i), f);
    };
    if (hour % 24 == 1) { trade(home); for (Country& k : lands) trade(k); }
}
// ---- Troops by sea --------------------------------------------------------------------------------------------
bool Campaign::lift(int i, int cell, navy::Lift& l, std::string& no) const {
    auto say = [&](const char* w) { no = w; return false; };
    if (i < 0 || size_t(i) >= units.size() || units[size_t(i)].gone_()) return say("there is no such division");
    if (cell < 0 || size_t(cell) >= ground->size() || !ground->land[size_t(cell)]) return say("that is water");
    const Unit& u = units[size_t(i)];
    if (u.state == State::OnShip) return say("it is at sea already");
    if (u.state == State::Mobilising) return say("it is not ready yet");
    if (u.state == State::Away || u.assault >= 0) return say("it is in a battle");
    if (u.train != Rail::None) return say("it is on a train");
    const uint8_t there = owner[size_t(cell)];
    l.nation = u.nation, l.cargo = i, l.name = u.name, l.men = u.men, l.tanks = u.tanks, l.from = {int32_t(ground->mapX(u.cell)), int32_t(ground->mapY(u.cell))}, l.to = {int32_t(ground->mapX(cell)), int32_t(ground->mapY(cell))};
    if (passes(u.nation, there)) {                              // to a beachhead that has no harbour yet: over the beach
        if (std::any_of(landings.begin(), landings.end(), [&](const Landing& b) { return b.phase == Landing::Ashore && !b.away && friends(u.nation, b.nation) && ground->apart(b.place, cell) <= 24; }) && std::none_of(sea.book->ports.begin(), sea.book->ports.end(), [&](const navy::Port& p) { const int c = p.station || p.size < 2 || p.lane.empty() ? -1 : quayOf(p.at); return c >= 0 && ground->apart(c, cell) <= 24 && passes(u.nation, owner[size_t(c)]) && ground->byLand(c, cell); })) l.shore = true;
        return true;
    }
    if (!enemies(u.nation, there)) return say("that is neutral territory");
    l.shore = true;                                             // whether somebody holds it he asks when the navies are asked: by what is known of it
    return true;
}
namespace {
int toQuay(const Ground& g, int from, navy::Point quay) {       // hours to the harbour: on foot if it is near, else by rail, with loading and unloading
    const double km = std::hypot(g.mapX(from) - quay.x, g.mapY(from) - quay.y) / 1000;
    return km < 24 ? 0 : km < 60 ? int(km / 2.5) : 36 + int(km * 1.3 / 25);
}
}  // namespace
navy::Navy::Passage_ Campaign::askVoyage(int i, int cell, navy::Shore& v, const navy::Navy::Passage_* like, bool careful) const {
    navy::Navy::Passage_ r;
    navy::Lift l;
    if (!lift(i, cell, l, r.no)) return r;
    l.careful = careful;
    // Not where an enemy is known to stand; for a held shore there is no rule yet. Whoever stands there unseen is met there.
    if (l.shore && v.coast(l.nation, l.to, false) == navy::Shore::Held) return r.no = "the enemy holds the shore", r;
    r = sea.considerVoyage(l, v, like);
    if (r.ok) { const int more = toQuay(*ground, units[size_t(i)].cell, sea.book->ports[size_t(r.from)].at); r.sails += more, r.lands += more; }
    return r;
}
navy::Navy::Passage_ Campaign::considerVoyage(int i, int cell, bool careful) const {
    navy::Navy::Passage_ r;
    if (!sea) return r.no = "there are no ships", r;
    const_cast<Campaign*>(this)->ashore([&](navy::Shore& v) { r = askVoyage(i, cell, v, nullptr, careful); });
    return r;
}
navy::Navy::Passage_ Campaign::orderVoyage(int i, int cell, bool careful) {
    navy::Navy::Passage_ r = considerVoyage(i, cell, careful);
    if (!r.ok) return r;
    navy::Lift l;
    std::string no;
    lift(i, cell, l, no);
    l.careful = careful;
    navy::Navy::Passage_ done;
    ashore([&](navy::Shore& v) { done = sea.orderVoyage(l, v); });
    if (!done.ok) return done;
    std::erase_if(voyageTo_, [&](auto& p) { return p.first == i; }), std::erase_if(waits_, [&](auto& p) { return p.first == i; });
    voyageTo_.push_back({i, cell});
    if (std::find(crossed_.begin(), crossed_.end(), i) == crossed_.end()) crossed_.push_back(i);
    return r;
}
namespace {
const char* const kNoShips = "the ships are on other voyages";      // as src/navy/troops.cpp says it: the one reason that passes
}
Campaign::Convoyage Campaign::considerVoyages(const std::vector<int>& list, int cell) const {
    Convoyage all;
    if (!sea) return all.no = "there are no ships", all.refused = int(list.size()), all;
    double lost = 0, dead = 0, men = 0;
    navy::Navy::Passage_ last;
    const_cast<Campaign*>(this)->ashore([&](navy::Shore& v) {
    int tons = 0, round = 0;
    for (int i : list) if (i >= 0 && size_t(i) < units.size()) {
        const navy::Navy::Passage_ r = askVoyage(i, cell, v, last.way.empty() ? nullptr : &last);
        if (r.ok) last = r;
        const bool later = !r.ok && r.no == kNoShips;
        if (!r.ok && !later) { ++all.refused, all.no = r.no; continue; }
        const uint8_t n = units[size_t(i)].nation;
        int used = 0;
        for (auto& o : sea.voyages) if (o.what.nation == n && !(o.leg == navy::Voyage::Gathering && std::find(list.begin(), list.end(), o.what.cargo) != list.end())) used += o.ships * 3500;       // whoever is told another harbour gives his ships back first
        if (later || used + tons + r.tons > sea.shipping(n)) {
            // The next round begins when the first ships are home: there and back again, once more for each round.
            if (!all.go && !all.wait) round = 1;
            if (tons + r.tons > sea.shipping(n) || !round) ++round, tons = 0;
            ++all.wait;
        } else ++all.go;
        tons += r.tons, all.ships += r.ships;
        const int lands = r.lands + round * (2 * std::max(24, r.lands - 36));
        all.first = all.first ? std::min(all.first, lands) : lands, all.last = std::max(all.last, lands);
        lost += double(r.risk) * r.ships, dead += double(r.men) * units[size_t(i)].men, men += units[size_t(i)].men;
        all.from = r.from, all.to = r.to;
    }
    });
    if (all.ships) all.risk = int(std::lround(lost / all.ships));
    if (men > 0) all.men = int(std::lround(dead / men));
    return all;
}
Campaign::Convoyage Campaign::orderVoyages(const std::vector<int>& list, int cell) {
    Convoyage all = considerVoyages(list, cell);
    all.go = all.wait = 0;
    for (int i : list) if (i >= 0 && size_t(i) < units.size()) {
        const navy::Navy::Passage_ r = orderVoyage(i, cell);
        if (r.ok) { ++all.go; continue; }
        if (r.no != kNoShips) continue;
        std::erase_if(waits_, [&](auto& p) { return p.first == i; }), waits_.push_back({i, cell}), ++all.wait;
    }
    return all;
}
navy::Navy::Halt Campaign::stopVoyage(int i) {
    const bool waited = std::erase_if(waits_, [&](auto& p) { return p.first == i; }) > 0;
    navy::Navy::Halt h = sea.stopVoyage(i);
    if (h == navy::Navy::Halt::Ended && (i < 0 || size_t(i) >= units.size() || units[size_t(i)].state != State::OnShip)) std::erase_if(voyageTo_, [&](auto& p) { return p.first == i; });
    return h == navy::Navy::Halt::None && waited ? navy::Navy::Halt::Ended : h;
}
// The nearest square to a quay that can be walked to from there through friends' land and has room for one more. -1: none, or the quay itself is not theirs.
int Campaign::offQuay(int quay, uint8_t nation) const {
    if (quay < 0 || !ground->land[size_t(quay)] || !passes(nation, owner[size_t(quay)])) return -1;
    std::vector<int> queue{quay};
    for (size_t k = 0; k < queue.size() && k < 400; ++k) {
        if (at(queue[k]).size() < 3 && std::none_of(at(queue[k]).begin(), at(queue[k]).end(), [&](int j) { return enemies(nation, units[size_t(j)].nation); })) return queue[k];
        for (int d = 0; d < 8; ++d) if (const int q = ground->step(queue[k], d); q >= 0 && ground->land[size_t(q)] && passes(nation, owner[size_t(q)]) && std::find(queue.begin(), queue.end(), q) == queue.end()) queue.push_back(q);
    }
    return quay;
}
// The end of a division whose ships are gone, or that finds the enemy on the beach. What stands behind it, corps troops and services, never went on board. Whoever was picked up comes home, to other divisions or to his village.
void Campaign::lostAtSea(int i, int dead, int taken) {
    Unit& u = units[size_t(i)];
    Nation& n = nations[u.nation];
    dead = std::min(dead, u.men), taken = std::min(taken, u.men - dead);
    const int saved = u.men - dead - taken, on = rally(u, saved);
    n.dead += dead, n.prisoners += taken, n.scattered += saved - on, n.tanksLost += u.tanks + u.broken;
    say(Event::Lost, u.nation, -1, types[size_t(u.type)].men >= 9000 ? 2 : 1, [&] {
        auto n_ = [](int v) { v = v < 100 ? v : (v + 50) / 100 * 100; std::string s = std::to_string(v); if (s.size() > 3) s.insert(s.size() - 3, ","); return s; };
        return n_(dead) + " men of " + u.name + " have drowned or were killed" + (taken ? ", " + n_(taken) + " are taken prisoner" : "") + (saved ? ". " + n_(saved) + " were picked up" : ""); }()).unit = i;
    u.toll += u.lost + u.men;
    u.lost = u.men, u.men = 0, u.tanks = u.broken = u.guns = 0, u.endCell = u.cell, u.endHour = hour;
    put(i, -1), u.state = State::Destroyed, u.next = u.assault = -1, u.path.clear(), u.train = Rail::None;
}
void Campaign::shipping() {
    if (!sea) return;
    // Who waits for ships asks for them twice a day.
    if (hour % 12 == 5) for (auto& [i, cell] : std::vector<std::pair<int32_t, int32_t>>(waits_)) {
        const navy::Navy::Passage_ r = units[size_t(i)].gone_() ? navy::Navy::Passage_{} : orderVoyage(i, cell);
        if (r.ok || (r.no != kNoShips && r.no != "it is on a train" && r.no != "it is in a battle")) std::erase_if(waits_, [&](auto& p) { return p.first == i; });
        if (!r.ok && r.no != kNoShips && units[size_t(i)].nation == player && !units[size_t(i)].gone_()) if (waitsFor(i) < 0) say(Event::Sea, player, units[size_t(i)].cell, 1, units[size_t(i)].name + " stays: " + r.no, true);
    }
    // To the harbour.
    for (auto& v : std::vector<navy::Voyage>(sea.voyages)) if (v.leg == navy::Voyage::Gathering) {
        const int i = v.what.cargo;
        Unit& u = units[size_t(i)];
        if (u.gone_() || u.state == State::Mobilising) { stopVoyage(i); continue; }
        if (u.train != Rail::None || u.state == State::Away || u.assault >= 0) continue;
        const navy::Point quay = sea.book->ports[size_t(v.from)].at;
        const int c = ground->cellAt(quay.x, quay.y), port = c >= 0 && ground->land[size_t(c)] ? c : c >= 0 && !coast_.empty() ? coast_[size_t(c)] : -1;
        if (port < 0) { stopVoyage(i); continue; }
        if (ground->apart(u.cell, port) <= 3) { put(i, -1), u.state = State::OnShip, u.next = -1, u.path.clear(), u.target = u.cell = port, u.mission = Mission::Reserve, sea.aboard(i); continue; }
        if (hour % 6 == 0 && (ground->apart(u.cell, port) <= 7 || !entrain(i, port)) && u.target != port) send(u, Mission::Withdraw, port, 0);
    }
    // Whose voyage the navy has given up is not bound for anywhere any more.
    std::erase_if(voyageTo_, [&](auto& p) { return !sea.voyage(p.first) && units[size_t(p.first)].state != State::OnShip; });
    // Ashore.
    for (auto& l : sea.landed) {
        const int i = l.cargo;
        if (i < 0 || size_t(i) >= units.size()) continue;
        Unit& u = units[size_t(i)];
        int cell = -1;
        for (auto& p : voyageTo_) if (p.first == i) cell = p.second;
        std::erase_if(voyageTo_, [&](auto& p) { return p.first == i; });
        if (!landings.empty() && disembarked(l)) continue;
        if (u.state != State::OnShip) continue;
        const int dead = std::min(l.lostMen, u.men), taken = std::min(l.taken, u.men - dead), tanks = std::min<int>(l.lostTanks, u.tanks), men = dead + taken;
        const int c = ground->cellAt(l.at.x, l.at.y), quay = c >= 0 && ground->land[size_t(c)] ? c : c >= 0 && !coast_.empty() ? coast_[size_t(c)] : -1;
        // On a beach on that square or, if somebody has come there in this very hour, on one beside it that is free; else nowhere.
        int spot = l.shore ? -1 : offQuay(quay, u.nation);
        if (l.shore) for (int d = -1; d < 8 && spot < 0; ++d) if (const int q = d < 0 ? quay : quay < 0 ? -1 : ground->step(quay, d); q >= 0 && ground->land[size_t(q)] && (passes(u.nation, owner[size_t(q)]) || enemies(u.nation, owner[size_t(q)])) && std::none_of(at(q).begin(), at(q).end(), [&](int j) { return enemies(u.nation, units[size_t(j)].nation); }) && at(q).size() < 3) spot = q;
        if (l.all || u.men - men < u.start / 20) { lostAtSea(i, dead, taken); continue; }
        if (spot < 0) { lostAtSea(i, dead, u.men - dead); continue; }     // into the enemy's hands with all they have
        u.men -= men, u.lost += men, u.tanks = int16_t(u.tanks - tanks), nations[u.nation].dead += dead, nations[u.nation].prisoners += taken, nations[u.nation].tanksLost += tanks;
        u.state = State::Ready, u.train = Rail::None, u.dug = 0, u.next = -1, u.path.clear(), u.cut = 0;
        u.cohesion = int16_t(std::max(200, u.cohesion - 60 - 700 * men / std::max(1, u.men + men)));
        put(i, spot), u.target = spot;
        if (l.shore) { u.mission = Mission::Hold; continue; }   // the square is his by the rule for whoever stands there alone
        u.mission = Mission::Reserve;
        if (!l.home && cell >= 0 && ground->apart(u.cell, cell) > 3 && !entrain(i, cell)) send(u, Mission::Withdraw, cell, 0);
    }
    sea.landed.clear();
}

// Guns of ships beside a side's own on a square, as many field guns as would throw that weight in an hour; and the heavy ones among them.
Aid Campaign::fromSea(int cell, uint8_t nation) const {
    Aid a;
    for (auto& f : fromSea_) if (f.cell == cell && friends(nation, f.nation)) { a.guns += float(f.kilograms) / 300; if (f.calibre >= 145) a.heavy += float(f.kilograms) / 300; }
    return a;
}
}  // namespace campaign
