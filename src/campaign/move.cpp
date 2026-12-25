// Marching, finding the way, and trains.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <queue>

namespace campaign {

namespace {
// Working memory for searches. Marks are stamped, so nothing has to be cleared between them.
struct Search {
    std::vector<uint32_t> stamp;
    std::vector<float> g;
    std::vector<int8_t> from;
    uint32_t now = 0;
    std::vector<std::pair<float, int>> heap;
    void start(size_t n) {
        if (stamp.size() != n) stamp.assign(n, 0), g.resize(n), from.resize(n), now = 0;
        ++now, heap.clear();
    }
    bool better(int c, float v) const { return stamp[size_t(c)] != now || v < g[size_t(c)]; }
    void set(int c, float v, int d) { stamp[size_t(c)] = now, g[size_t(c)] = v, from[size_t(c)] = int8_t(d); }
    void push(float f, int c) { heap.push_back({-f, -c}), std::push_heap(heap.begin(), heap.end()); }       // smallest first, then lowest square
    std::pair<float, int> pop() { std::pop_heap(heap.begin(), heap.end()); auto v = heap.back(); heap.pop_back(); return {-v.first, -v.second}; }
};
thread_local Search search;
}  // namespace

// Hours to the next square on the ground of today, resting included, before night and fatigue.
float Campaign::cost(const Unit& u, int from, int d) const {
    const Ground& g = *ground;
    int to = g.step(from, d);
    if (to < 0 || !g.land[size_t(to)]) return -1;
    uint8_t o = owner[size_t(to)];
    bool hostile = against(u.nation, o);
    if (!hostile && !passes(u.nation, o)) return -1;                                    // neutral ground, and nobody has opened it
    if (!u.held && g.pact[size_t(to)] && !g.pact[size_t(from)] && soviet_ && u.nation != soviet_ && hostile && enemies(o, soviet_)) return -1;       // promised to the Soviet Union
    if (hostile && fort(to) > 20 && hostileNear(to, u.nation) > 1 && at(to).empty() && enemies(u.nation, law[size_t(to)])) return -1;         // between two divisions that stand in the works on either side nobody slips through: one of them has to be beaten
    const Type& t = types[size_t(u.type)];
    float h = 192.0f / float(std::max(5, t.speed)), road = float(std::max<int>(20, g.road[size_t(to)])) / 100;
    if (d & 1) h *= 1.41f;
    const bool wheels = t.motorised;
    const Soil& soil_ = soil(to);
    switch (Land(g.land[size_t(to)])) {
        case Land::Wood: h *= wheels ? 1.35f : 1.06f; break;
        case Land::Marsh: h *= season && soil_.frost >= season->marsh ? 1.1f : wheels ? 2.2f : 1.6f; break;        // frozen it carries
        case Land::Hills: h *= wheels ? 1.35f : 1.2f; break;
        case Land::Mountain: h *= wheels ? 2.8f : t.kind == Type::Mountain ? 1.35f : 1.9f; break;
        default: break;
    }
    h *= wheels ? 1 / road : 1 / std::sqrt(std::sqrt(road));           // men and horses mind bad roads less
    if (skies_) h *= 100 / float(pace(u, soil_));                       // mud and snow, sky.cpp
    if (hostile) h *= wheels ? 1.7f : 1.08f;                                                            // blown culverts, felled trees, caution
    if (hostile && enemies(u.nation, law[size_t(to)]) && fort(to) > 20) h += float(fort(to)) * 0.4f * (u.nose ? 1 - 0.5f * float(knows(u, to)) / 1000 : 1.0f);      // bunkers have crews of their own
    if (hostile && !earth.empty()) h += float(made(to, o)) * 0.025f * (1 - 0.5f * float(knows(u, to)) / 1000);         // quiet.cpp: wire, mines and barriers, manned or not; half of it for whoever has scouted the ways through
    const bool great = g.great[size_t(from)] >> d & 1;
    if ((great || (g.river[size_t(from)] >> d & 1)) && frozenOver(u, from, great)) h += 0.5f;                       // over the ice, in single file
    else if (great || (g.river[size_t(from)] >> d & 1)) {
        // A bridge to build, or one to queue at. Whoever is known to be there has blown the old one; where nobody is it often stands, or a ford is found: half of the time then. Ours
        bool there = hostile && !fear_[u.nation].empty() && fear_[u.nation][size_t(to)] > 0;
        if (hostile && !there && !fear_[u.nation].empty()) for (int e = 0; e < 8 && !there; ++e) if (const int q = g.step(to, e); q >= 0) there = fear_[u.nation][size_t(q)] > 0;
        h += !hostile ? (great ? 1.5f : 0.5f) : (great ? 9.0f : wheels ? 2.5f : 1.5f) * (there ? 1.0f : 0.5f);
    }
    return h;
}

// The quickest way, giving a wide berth to enemies it knows of when `avoid` is set. `slack`: near enough, in squares.
bool Campaign::route(Unit& u, int to, bool avoid, int slack) const {
    u.path.clear();
    if (to < 0 || to == u.cell) return to == u.cell;
    const Ground& g = *ground;
    const auto& fear = fear_[u.nation];
    const float least = 192.0f / float(std::max(5, types[size_t(u.type)].speed)), mine = std::max(4.0f, power(u, true));
    auto guess = [&](int c) { int dx = std::abs(g.x(c) - g.x(to)), dy = std::abs(g.y(c) - g.y(to)); return least * (float(std::max(dx, dy)) + 0.41f * float(std::min(dx, dy))); };
    search.start(g.size());
    search.set(u.cell, 0, -1), search.push(guess(u.cell), u.cell);
    int found = -1, looked = 0, nearest = u.cell;
    float close = 1e9f;
    while (!search.heap.empty() && ++looked < 12000) {
        auto [f, c] = search.pop();
        float at = search.g[size_t(c)];
        if (f > at + guess(c) + 0.01f) continue;                // an older, longer way here
        if (g.apart(c, to) <= slack) { found = c; break; }
        if (float q = guess(c); q < close) close = q, nearest = c;
        for (int d = 0; d < 8; ++d) {
            float h = cost(u, c, d);
            if (h < 0) continue;
            int n = g.step(c, d);
            if (!fear.empty()) {
                float there = float(fear[size_t(n)]) / 10;
                if (there > 0 && n != to) h += avoid ? 60 + 40 * there / mine : 24 + 14 * there / mine;     // hours it would take to fight through
                if (avoid && there <= 0 && dread_[u.nation][size_t(n)]) h *= 2.2f;
            }
            if (this->at(n).size() >= 3 && n != to) h *= 1.3f;              // crowded roads
            if (search.better(n, at + h)) search.set(n, at + h, d), search.push(at + h + guess(n), n);
        }
    }
    if (found < 0) {                                            // no way through: as near as it can get
        u.target = nearest;                                     // and no second search for the impossible
        if (nearest == u.cell) return false;
        found = nearest;
    }
    for (int c = found; c != u.cell; c = g.step(c, search.from[size_t(c)] ^ 4)) u.path.push_back(c);
    return true;
}

int Campaign::room(int cell, uint8_t n) const {
    const Ground& g = *ground;
    for (int r = 0; r < 10; ++r) for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
        if (std::max(std::abs(x), std::abs(y)) != r) continue;
        int qx = g.x(cell) + x, qy = g.y(cell) + y;
        if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
        if (int q = qy * g.w + qx; g.land[size_t(q)] && friends(n, owner[size_t(q)]) && at(q).size() < 3) return q;
    }
    return landing(cell, n);
}

int Campaign::landing(int cell, uint8_t n) const {
    const Ground& g = *ground;
    if (cell < 0) return -1;
    for (int r = 0; r < 8; ++r) for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
        if (std::max(std::abs(x), std::abs(y)) != r) continue;
        int qx = g.x(cell) + x, qy = g.y(cell) + y;
        if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
        int q = qy * g.w + qx;
        if (g.land[size_t(q)] && (friends(n, owner[size_t(q)]) || enemies(n, owner[size_t(q)]))) return q;
    }
    return -1;
}

bool Campaign::crowded(int cell, const Unit& u, int most) const {
    int half = 0;
    for (int j : at(cell)) if (const Unit& o = units[size_t(j)]; &o != &u && friends(u.nation, o.nation)) half += o.start >= 9000 ? 2 : 1;
    return half + (u.start >= 9000 ? 2 : 1) > most * 2;
}

void Campaign::move() {
    const Ground& g = *ground;
    // In peace a full town keeps nobody of his from its station: he will not stay there.
    auto boards = [&](const Unit& u) { return u.train == Rail::Marching && u.nation == player && !war(u.nation); };
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (u.gone_() || u.state == State::Mobilising || u.state == State::Away) continue;
        if (u.train != Rail::None && u.train != Rail::Marching) { ride(u); continue; }
        if (u.assault >= 0) continue;                           // it attacks from where it stands
        if (u.next < 0) {
            if (u.path.empty()) { if (u.train == Rail::Marching) ride(u); continue; }
            int to = u.path.back();
            bool blocked = g.apart(to, u.cell) != 1;
            if (!blocked) for (int j : at(to)) blocked |= enemies(u.nation, units[size_t(j)].nation);
            if (blocked) { u.path.clear(); continue; }          // the way has changed; its staff will find another
            // Three divisions fill a square; a fourth stops short of it, unless it only passes through.
            if (u.path.size() == 1 && crowded(to, u) && u.mission != Mission::Refuge && !boards(u)) { u.path.clear(), u.target = u.cell; continue; }
            u.next = to, u.gone = 0, u.path.pop_back();
        }
        int d = g.direction(u.cell, u.next);
        float h = cost(u, u.cell, d);
        bool blocked = h < 0;
        for (int j : at(u.next)) blocked |= enemies(u.nation, units[size_t(j)].nation);
        if (blocked) { u.next = -1, u.gone = 0, u.path.clear(); continue; }
        const Type& t = types[size_t(u.type)];
        if (hostileNear(u.next, u.nation) > 0) h *= hostileNear(u.cell, u.nation) > 0 ? 1.7f : 1.35f;       // deployed, not in column
        // A day's march is made in fifteen hours of light. At night only those march who have to.
        const bool must = u.state == State::Withdrawing || u.mission == Mission::Withdraw || u.mission == Mission::Refuge || u.cut > 0;
        if (night() && !must) continue;
        if (u.mission == Mission::Attack && driesOut(u)) { u.path.clear(); u.next = -1, u.gone = 0; continue; }      // it stands where its tanks have run dry
        h *= (night() ? 1.3f : must ? 0.8f : 0.65f) * (1 + float(std::max(0, u.fatigue - 400)) / 1500);
        if (const int go = t.motorised ? u.fuel : u.supply; go < 200) h *= t.motorised ? 2.6f - float(go) * 0.008f : 1.25f;                      // out of fuel; horses can graze
        h *= 1 + float(harried(u.cell, u.nation)) / 100;        // columns scatter when aircraft come over
        if (u.state == State::Withdrawing) h *= 0.8f;
        u.gone += int32_t(1000.0f / std::max(0.2f, h));         // thousandths of the step
        if (u.gone >= 1000) {
            // Roads and bridges take so many: behind five divisions the next one waits its turn, now and then one finds a gap.
            if (!must && crowded(u.next, u, 5) && unit(int(i), 9) > 0.1f) { u.gone = 999; continue; }
            if (u.path.empty() && crowded(u.next, u) && u.mission != Mission::Refuge && !boards(u)) { u.next = -1, u.gone = 0, u.target = u.cell; continue; }        // others were quicker
            arrive(u, int(i));
        }
    }
    // Too many on one square: those with nothing to do there make room.
    if (hour % 6 == 3) for (size_t k = 0; k < used_.size(); ++k) if (piles_[k].size() > 4) {
        const std::vector<int> here = piles_[k];
        int stay = 0;
        for (int i : here) {
            Unit& u = units[size_t(i)];
            if (!war(u.nation) || u.state != State::Ready || u.held || u.next >= 0 || !u.path.empty() || u.assault >= 0 || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress || ++stay <= 4) continue;
            int to = -1;
            size_t least = 3;
            for (int d = 0; d < 8; ++d) if (int c = g.step(u.cell, d); c >= 0 && cost(u, u.cell, d) >= 0 && friends(u.nation, owner[size_t(c)]) && at(c).size() < least) least = at(c).size(), to = c;
            if (to >= 0) { u.path = {to}; if (u.target == u.cell) u.target = to; }
        }
    }
    // Trains clear the line: two an hour on every square.
    for (int c : g.landCells) if (trains[size_t(c)] > 0) trains[size_t(c)] = int16_t(std::max(0, trains[size_t(c)] - 3));
}

void Campaign::arrive(Unit& u, int i) {
    int to = u.next;
    u.next = -1, u.gone = 0;
    put(i, to);
    if (enemies(u.nation, owner[size_t(to)])) {
        take(to, u.nation);
        // A ring just closed shows in the reports at once; the rest is for supplies() to find out.
    }
    if (u.mission == Mission::Refuge)                           // over the border, if this is one
        for (int d = 0; d < 8; ++d) if (int c = ground->step(to, d); c >= 0 && ground->land[size_t(c)] && !war(owner[size_t(c)]) && owner[size_t(c)]) { leave(u, State::Interned, 0); return; }
}

// ---- Railways -------------------------------------------------------------------------------------------------
bool Campaign::lineTo(int from, int to, uint8_t n, std::vector<int32_t>& path) const {
    const Ground& g = *ground;
    path.clear();
    auto open = [&](int c) { return track[size_t(c)] >= 100 && passes(n, owner[size_t(c)]) && (!war(n) || threat_[n].empty() || !threat_[n][size_t(c)]); };
    if (!g.rail[size_t(from)] || !open(from)) return false;
    search.start(g.size());
    search.set(from, 0, -1), search.push(0, from);
    while (!search.heap.empty()) {
        auto [f, c] = search.pop();
        if (f > search.g[size_t(c)] + 0.001f) continue;
        if (c == to) {
            for (int q = to; q != from; q = g.step(q, search.from[size_t(q)] ^ 4)) path.push_back(q);
            return true;
        }
        for (int d = 0; d < 8; ++d) {
            if (!(g.rail[size_t(c)] >> d & 1)) continue;
            int q = g.step(c, d);
            if (q < 0 || !open(q)) continue;
            float v = f + (d & 1 ? 1.41f : 1.0f) * (1 + float(trains[size_t(q)]) / 40);         // round the busy junctions
            if (search.better(q, v)) search.set(q, v, d), search.push(v, q);
        }
    }
    return false;
}

std::vector<int32_t> Campaign::lines(uint8_t n) const {
    const Ground& g = *ground;
    std::vector<int32_t> part(g.size(), 0), queue;
    auto open = [&](int c) { return g.rail[size_t(c)] && track[size_t(c)] >= 100 && passes(n, owner[size_t(c)]) && (!war(n) || threat_[n].empty() || !threat_[n][size_t(c)]); };      // as lineTo()
    int32_t id = 0;
    for (int c0 : g.landCells) if (!part[size_t(c0)] && open(c0)) {
        part[size_t(c0)] = ++id, queue.assign(1, c0);
        for (size_t i = 0; i < queue.size(); ++i) for (int d = 0; d < 8; ++d) if (g.rail[size_t(queue[i])] >> d & 1) if (const int q = g.step(queue[i], d); q >= 0 && !part[size_t(q)] && open(q)) part[size_t(q)] = id, queue.push_back(q);
    }
    return part;
}

Answer Campaign::train(const Unit& u, int cell, const std::vector<int32_t>* lines, int& a, int& b, std::vector<int32_t>& p) const {
    const Ground& g = *ground;
    // The nearest station that can load it, and the nearest to where it is going; or the next one, where that lies on a line of its own.
    auto stations = [&](int c, size_t most) {
        std::vector<int> all;
        for (int r = 0; r < 7; ++r) for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
            int qx = g.x(c) + x, qy = g.y(c) + y;
            if (std::max(std::abs(x), std::abs(y)) != r || qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            int q = qy * g.w + qx;
            if (g.rail[size_t(q)] && track[size_t(q)] >= 100 && passes(u.nation, owner[size_t(q)]) && !hostileNear(q, u.nation)) { all.push_back(q); if (all.size() >= most) return all; }
        }
        return all;
    };
    const std::vector<int> from = stations(u.cell, 3), to = stations(cell, 6);
    a = b = -1;
    for (size_t k = 0; k < from.size() && b < 0; ++k) for (size_t m = 0; m < to.size() && b < 0; ++m) if (from[k] != to[m] && (!lines || ((*lines)[size_t(from[k])] && (*lines)[size_t(from[k])] == (*lines)[size_t(to[m])])) && lineTo(from[k], to[m], u.nation, p)) a = from[k], b = to[m];
    return b < 0 ? Answer::NoRail : Answer::Yes;
}
Reply Campaign::entrain(int i, int cell, const std::vector<int32_t>* lines) {
    Reply r;
    auto no = [&](Answer a) { r.answer = a; return r; };
    if (i < 0 || size_t(i) >= units.size() || units[size_t(i)].gone_()) return no(Answer::Gone);
    if (cell < 0 || size_t(cell) >= ground->size() || !ground->land[size_t(cell)]) return no(Answer::Water);
    Unit& u = units[size_t(i)];
    if (u.state == State::Mobilising) return no(Answer::Mobilising);
    if (u.state == State::Away) return no(Answer::InBattle);
    if (u.train != Rail::None) return no(Answer::OnTrain);
    int a = -1, b = -1;
    std::vector<int32_t> p;
    if (const Answer no_ = train(u, cell, lines, a, b, p); no_ != Answer::Yes) return no(no_);
    const Unit was = u;
    u.nextTarget = -1, u.target = b, u.assault = -1, u.next = -1, u.gone = 0, u.mission = Mission::Reserve, u.train = Rail::Marching;
    if (a != u.cell && !route(u, a, true)) { u = was; return no(Answer::NoWay); }
    if (a == u.cell) u.path.clear();
    r.march = int(p.size()) * 8 / 25 + 30, r.way = std::move(p);              // loading and unloading take a day and more
    return r;
}

// A full infantry division filled 60 to 70 trains; one with the men of peace so many fewer.
int Campaign::trainsFor(const Unit& u) const {
    const Type& t = types[size_t(u.type)];
    const int all = std::max(6, (t.men + t.horses) / 330 + t.trucks / 40 + t.tanks / 10);
    return cadre(u) ? std::max(6, all * u.men / std::max(1, u.start)) : all;
}
void Campaign::ride(Unit& u) {
    const int i = int(&u - units.data());
    const int load = trainsFor(u);                              // one ramp loads about two an hour
    switch (u.train) {
        case Rail::Marching:
            if (!ground->rail[size_t(u.cell)] || track[size_t(u.cell)] < 100) { u.train = Rail::None; return; }
            u.train = Rail::Loading, u.wait = int16_t(load / 2);
            break;
        case Rail::Loading:
            if (--u.wait > 0) return;
            if (!lineTo(u.cell, u.target, u.nation, u.path)) { u.train = Rail::None, u.wait = 0; return; }
            put(i, -1), u.state = State::OnTrain, u.train = Rail::Riding, u.gone = 0;
            break;
        case Rail::Riding: {
            u.gone += 25000 + (night() ? 5000 : 0);             // metres; military trains ran at about 30 km/h with their stops
            while (u.gone >= kCell && !u.path.empty()) {
                int c = u.path.back();
                bool open = track[size_t(c)] >= 100 && passes(u.nation, owner[size_t(c)]) && !hostileNear(c, u.nation);
                if (!open || trains[size_t(c)] > 110) {         // cut ahead: get off here. Full: wait
                    u.gone = std::min(u.gone, kCell);
                    if (!open) u.train = Rail::Unloading, u.wait = int16_t(load / 2);
                    return;
                }
                trains[size_t(c)] = int16_t(trains[size_t(c)] + load);
                u.cell = c, u.path.pop_back(), u.gone -= kCell;
            }
            if (u.path.empty()) u.train = Rail::Unloading, u.wait = int16_t(load / 2), u.gone = 0;
            break;
        }
        case Rail::Unloading:
            if (--u.wait > 0) return;
            u.train = Rail::None, u.state = State::Ready, u.wait = 0, u.path.clear();
            underWay(u);                                        // its general staff has sent it, and it is there
            if (int c = room(u.cell, u.nation); c >= 0) u.cell = c;
            put(i, u.cell);
            u.mission = Mission::Reserve, u.target = u.cell;
            break;
        case Rail::None: break;
    }
}
}  // namespace campaign
