// Seeing, shooting, suffering and moving, once a minute. Every phase reads the state as the minute began or as the
// phase before left it, and gathers its results before applying them, so the order of companies does not matter.
#include "sim.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace {
uint64_t mix(uint64_t v) { v ^= v >> 30, v *= 0xbf58476d1ce4e5b9ull, v ^= v >> 27, v *= 0x94d049bb133111ebull; return v ^ v >> 31; }
bool armoured(const Company& c) {
    Branch b = types[c.type].branch;
    return b == Branch::Tank || b == Branch::ArmouredCar || b == Branch::Tankette || b == Branch::Train;
}
bool guns(const Company& c) { Branch b = types[c.type].branch; return b == Branch::Artillery || b == Branch::AntiTank; }
enum Purpose { pMen = 1, pHits, pPierce, pResult, pKind, pOverrun, pAssault, pCrew };
}  // namespace

float Battle::unit(int company, int purpose, int k) const {
    return float(mix(mix(seed * 0x9e3779b97f4a7c15ull + uint64_t(tick)) ^ (uint64_t(company) << 32 | uint64_t(purpose) << 24 | uint64_t(k))) >> 40) / 16777216.0f;
}
int Battle::draw(float e, int company, int purpose, int k) const {      // Poisson
    if (e <= 0) return 0;
    if (e > 30) return int(e + 0.5f);
    float limit = std::exp(-e), p = 1;
    int n = -1;
    do p *= std::max(1e-7f, unit(company, purpose, k * 64 + ++n)); while (p > limit && n < 60);
    return n;
}
float Battle::light() const {
    float t = float(tick % 1440);                               // sunrise about 04:50, sunset 18:25
    return std::clamp(std::min((t - 270) / 50, (1130 - t) / 50), 0.0f, 1.0f);
}
float Battle::sight(int a, int b) {
    Seen& s = cache_[size_t(a) * companies.size() + size_t(b)];
    const Company &p = companies[size_t(a)], &q = companies[size_t(b)];
    if (s.ax != p.x || s.ay != p.y || s.bx != q.x || s.by != q.y)
        s = {p.x, p.y, q.x, q.y, ground.sight(p.x / 10, p.y / 10, q.x / 10, q.y / 10)};
    return s.share;
}

void Battle::look() {
    spotted_.assign(companies.size(), 0);
    const float day = 0.12f + 0.88f * light();
    for (size_t i = 0; i < companies.size(); ++i) {
        const Company& t = companies[i];
        if (t.gone()) continue;
        Cover c = ground.coverAt(t.x / 10, t.y / 10);
        float hide = t.moving ? 1.0f : 0.45f;                   // standing still, a company is hard to see
        if (c == Wood) hide *= 0.45f;
        if (c == Buildings) hide *= 0.55f;
        if (!t.moving) hide *= 1.0f - 0.45f * float(t.dug) / 1000;
        float reach = (armoured(t) ? 2600.0f : 1700.0f) * hide * (t.fired ? 1.9f : 1.0f) * day;
        float best = 0;
        for (size_t j = 0; j < companies.size(); ++j) {
            const Company& o = companies[j];
            if (o.side == t.side || o.gone() || o.state == State::Routed) continue;
            float dx = float(o.x - t.x) / 10, dy = float(o.y - t.y) / 10, d = std::sqrt(dx * dx + dy * dy);
            if (d > reach) continue;
            float s = sight(int(j), int(i));
            if (s > 0) best = std::max(best, s * (120 + 480 * (1 - d / reach)));
        }
        spotted_[i] = int16_t(best);
    }
    for (size_t i = 0; i < companies.size(); ++i) {
        Company& t = companies[i];
        t.seen = int16_t(std::clamp(int(t.seen) - 45 + int(spotted_[i]), 0, 1000));
    }
}

void Battle::shoot() {
    harm_.assign(companies.size(), {});
    const float day = 0.25f + 0.75f * light();
    std::vector<int8_t> fired(companies.size(), 0);
    std::vector<int> targets(companies.size(), -1);
    for (size_t i = 0; i < companies.size(); ++i) {
        Company& a = companies[i];
        if (a.gone() || a.state == State::Routed) continue;
        const CompanyType& ty = types[a.type];
        float skill = (0.6f + 0.8f * float(a.experience) / 1000) * (1 - 0.85f * float(a.suppression) / 1000);
        if (a.moving) skill *= a.order == Order::Assault ? 0.55f : 0.2f;
        if (a.state == State::Withdrawing) skill *= 0.4f;

        struct Arm { int weapon; float n; int ammo; };          // ammo: which group's store, -1 for vehicles
        Arm arms[kGroups + 2 * kKinds];
        int n = 0;
        for (int g = 0; g < kGroups; ++g) if (ty.group[g].weapon >= 0 && a.arms[g] > 0 && a.ammo[g] > 0) arms[n++] = {ty.group[g].weapon, float(a.arms[g]), g};
        for (int k = 0; k < kKinds; ++k) if (a.running[k] > 0) {
            const Vehicle& v = vehicles[ty.vehicles[k].vehicle];
            arms[n++] = {v.weapon, float(a.running[k]) * (ty.branch == Branch::Train ? 4.0f : 1.0f), -1};
            if (v.gun >= 0) arms[n++] = {v.gun, float(a.running[k]), -1};
        }
        float bestOverall = 0;
        if (ty.branch == Branch::Artillery && a.ammo[0] > 0 && !a.moving && a.suppression < 500) {
            // Nothing located? Then the fire plan: shell what one of our attacks is about to go for.
            bool located = false;
            for (const Company& t : companies) located |= t.side != a.side && !t.gone() && t.seen >= 600;
            int32_t px, py;
            if (!located && planned(a.side, int(i), px, py)) {
                const Weapon& wp = weapons[ty.group[0].weapon];
                for (size_t j = 0; j < companies.size(); ++j) {
                    const Company& t = companies[j];
                    if (t.gone() || armoured(t) || std::abs(t.x / 10 - px) > 350 || std::abs(t.y / 10 - py) > 350) continue;
                    float open = t.moving ? 1.1f : 0.85f - 0.68f * float(t.dug) / 1000, fire = float(a.arms[0]) * wp.soft * 0.30f * skill;
                    harm_[j].men += fire * open, harm_[j].noise += fire * wp.noise * 1.3f;
                    tally[ty.group[0].weapon].men[int(t.side)] += double(fire * open);
                }
                a.ammo[0] = int16_t(a.ammo[0] - 10), fired[i] = 1;
                continue;
            }
        }
        for (int w = 0; w < n; ++w) {
            const Weapon& wp = weapons[arms[w].weapon];
            int best = -1;
            float bestValue = 0, bestD = 0, bestSight = 0;
            bool bestIndirect = false;
            for (size_t j = 0; j < companies.size(); ++j) {
                const Company& t = companies[j];
                if (t.side == a.side || t.gone() || t.seen < 300) continue;
                float dx = float(t.x - a.x) / 10, dy = float(t.y - a.y) / 10, d = std::sqrt(dx * dx + dy * dy);
                if (d > float(wp.range)) continue;
                bool hard = armoured(t);
                if (hard && wp.pierce100 < 9 && !wp.indirect) continue;
                // Hidden anti-tank guns wait until they cannot miss.
                if (hard && ty.branch == Branch::AntiTank && d > 750 && a.dug > 300 && !a.fired) continue;
                float s = sight(int(i), int(j));
                bool indirect = s <= 0;
                if (indirect && (!wp.indirect || t.seen < 600 || d < 700)) continue;
                if (indirect) {                                 // not onto our own
                    bool danger = false;
                    for (const Company& f : companies)
                        if (f.side == a.side && !f.gone() && std::abs(f.x - t.x) < 2200 && std::abs(f.y - t.y) < 2200) { danger = true; break; }
                    if (danger) continue;
                    s = t.moving ? 0.25f : 0.6f;
                }
                // Batteries save their shells for shots worth taking.
                if (ty.branch == Branch::Artillery) {
                    float hope = hard ? arms[w].n * wp.shots * wp.hit500 * std::exp(-(d - 500) / 480) * s * (indirect ? 0.15f : 1.0f) : arms[w].n * wp.soft * s * (1.0f - 0.7f * float(t.dug) / 1000);
                    if (hope < (hard ? 0.30f : indirect ? 0.35f : 0.15f)) continue;
                }
                float value = hard ? arms[w].n * wp.shots * wp.hit500 * std::exp(-(d - 500) / 480) * s * (indirect ? 0.15f : 1.0f) * (ty.branch == Branch::Artillery ? 9 : 5)
                                   : arms[w].n * wp.soft * std::clamp(1.25f - 1.1f * d / float(wp.range), 0.12f, 1.2f) * s;
                value *= 1 + 500 / (d + 200);
                if (value > bestValue) bestValue = value, best = int(j), bestD = d, bestSight = s, bestIndirect = indirect;
            }
            if (best < 0) continue;
            const Company& t = companies[size_t(best)];
            Harm& h = harm_[size_t(best)];
            float force = arms[w].n * skill * day * bestSight, d = bestD;
            Cover c = ground.coverAt(t.x / 10, t.y / 10);
            if (armoured(t)) {
                float hit = std::min(0.85f, wp.hit500 * std::exp(-(d - 500) / 480)) * (bestIndirect ? 0.15f : 1.0f);
                h.noise += force * wp.soft * (wp.indirect ? 4.0f : 0.5f);       // shells bursting around make drivers stop
                float open = c == Wood || c == Buildings ? 0.25f : t.moving ? 0.55f : 0.50f;     // folds in the ground hide the rest
                int hits = draw(force * wp.shots * hit * open, int(i), pHits, w);
                float p = d < 100 ? wp.pierce100 : d < 500 ? wp.pierce100 + (wp.pierce500 - wp.pierce100) * (d - 100) / 400
                                                           : std::max(0.0f, wp.pierce500 + (wp.pierce1000 - wp.pierce500) * (d - 500) / 500);
                // From the flank if the shot comes more than about 50 degrees off its front.
                float fx = float(a.x - t.x), fy = float(a.y - t.y), l = std::sqrt(fx * fx + fy * fy) + 1;
                bool flank = (fx * float(t.faceX) + fy * float(t.faceY)) / (l * 1000) < 0.64f;
                int total = t.vehiclesRunning();
                for (int k = 0; k < hits && total > 0; ++k) {
                    int pick = int(unit(int(i), pKind, w * 64 + k) * float(total)), kind = 0;
                    while (kind < kKinds - 1 && pick >= t.running[kind]) pick -= t.running[kind++];
                    const Vehicle& v = vehicles[types[t.type].vehicles[kind].vehicle];
                    float plate = flank ? v.side : v.front;
                    float through = std::clamp(0.5f + (p - plate * 1.25f) / (plate * 0.9f), 0.0f, 0.95f);
                    if (unit(int(i), pPierce, w * 64 + k) > through) { h.noise += 0.8f; continue; }
                    h.noise += 2.5f;                            // a hit tank stops the ones around it
                    float r = unit(int(i), pResult, w * 64 + k);
                    if (r < 0.62f) continue;                    // through, and still going
                    if (v.crew >= 20 && unit(int(i), pCrew, 32 + w * 64 + k) > 0.2f) continue;        // a wagon takes a lot of holes
                    (r < 0.89f ? h.broken : h.wrecked)[kind]++;
                    ++tally[arms[w].weapon].machines[int(t.side)];
                    h.crew += r < 0.89f ? unit(int(i), pCrew, w * 64 + k) < 0.5f : 2;
                }
            } else {
                float fall = std::clamp(1.25f - 1.1f * d / float(wp.range), 0.12f, 1.2f) * (d < 120 ? 1.5f : 1.0f);
                float open = t.moving ? 1.25f : 0.85f - 0.68f * float(t.dug) / 1000;
                if (c == Wood) open *= 0.6f;
                if (c == Buildings) open *= 0.5f;
                float crowd = std::min(1.0f, float(t.men) / 120);
                float fire = force * wp.soft * fall;
                h.men += fire * open * crowd, tally[arms[w].weapon].men[int(t.side)] += double(fire * open * crowd);
                h.noise += fire * wp.noise * (0.35f + 0.65f * std::min(1.0f, open));
            }
            if (arms[w].ammo >= 0) a.ammo[arms[w].ammo] = int16_t(a.ammo[arms[w].ammo] - 10);
            fired[i] = 1;
            if (bestValue > bestOverall) bestOverall = bestValue, targets[i] = best;
        }
    }

    // At arm's length: tanks run over men and guns in the open; men in cover climb onto tanks.
    for (size_t i = 0; i < companies.size(); ++i) {
        const Company& a = companies[i];
        if (types[a.type].branch != Branch::Tank && types[a.type].branch != Branch::Tankette) continue;
        if (a.gone() || a.state == State::Routed || a.state == State::Withdrawing) continue;
        for (size_t j = 0; j < companies.size(); ++j) {
            const Company& t = companies[j];
            if (t.side == a.side || t.gone() || armoured(t)) continue;
            int64_t dx = a.x - t.x, dy = a.y - t.y;
            if (dx * dx + dy * dy > 1300 * 1300) continue;
            Cover c = ground.coverAt(t.x / 10, t.y / 10);
            float tanks = float(a.vehiclesRunning()) / 20, close = c == Open ? 0.25f : 1.0f;
            if (c == Open || guns(t)) {
                Harm& h = harm_[j];
                h.men += 7 * tanks * (1 - 0.5f * float(t.dug) / 1000), h.noise += 6 * tanks;
                if (unit(int(i), pOverrun, int(j)) < 0.30f * tanks) h.overrun = true;
            }
            int lost = draw(0.45f * close * float(t.men) / 130 * (1 - float(t.suppression) / 1200), int(j), pAssault, int(i));
            for (int k = 0; k < lost; ++k) {
                int kind = 0, pick = int(unit(int(j), pKind, 900 + k) * float(std::max(1, a.vehiclesRunning())));
                while (kind < kKinds - 1 && pick >= a.running[kind]) pick -= a.running[kind++];
                harm_[i].broken[kind]++;
            }
        }
    }
    for (size_t i = 0; i < companies.size(); ++i) {
        companies[i].fired = fired[i], companies[i].target = targets[i];
        if (targets[i] >= 0 && !companies[i].moving) {
            float dx = float(companies[size_t(targets[i])].x - companies[i].x), dy = float(companies[size_t(targets[i])].y - companies[i].y), l = std::sqrt(dx * dx + dy * dy) + 1;
            companies[i].faceX = int32_t(dx / l * 1000), companies[i].faceY = int32_t(dy / l * 1000);
        }
    }
}

// Where a planned concentration should fall now: on the objective of an attack under way, until our men are close.
bool Battle::planned(Side side, int battery, int32_t& x, int32_t& y) const {
    int n = 0, pick = -1;
    for (size_t k = 0; k < battalions.size(); ++k) {
        const Battalion& b = battalions[k];
        if (b.side != side || b.task < 0) continue;
        const Task& t = b.plan[size_t(b.task)];
        if (t.mission != Mission::Attack || b.phase > 1 || (b.phase == 0 && tick < t.start - 12)) continue;
        bool close = false;
        for (const Company& c : companies) close |= c.side == side && !c.gone() && std::abs(c.x / 10 - t.x) < 550 && std::abs(c.y / 10 - t.y) < 550;
        if (close) continue;
        if (++n && battery % n == 0) pick = int(k);
    }
    if (pick < 0) return false;
    const Battalion& b = battalions[size_t(pick)];
    x = b.plan[size_t(b.task)].x, y = b.plan[size_t(b.task)].y;
    return true;
}

void Battle::suffer() {
    for (size_t i = 0; i < companies.size(); ++i) {
        Company& c = companies[i];
        if (c.gone()) continue;
        const Harm& h = harm_[i];
        const CompanyType& ty = types[c.type];
        int lost = std::min<int>(c.men, draw(h.men, int(i), pMen, 0) + h.crew), machines = 0, had = c.vehiclesRunning();
        c.men = int16_t(c.men - lost), c.lost = lost;
        for (int k = 0; k < kKinds; ++k) {
            int w = std::min<int>(c.running[k], h.wrecked[k]);
            c.running[k] = int16_t(c.running[k] - w), c.wrecked[k] = int16_t(c.wrecked[k] + w);
            int b = std::min<int>(c.running[k], h.broken[k]);
            c.running[k] = int16_t(c.running[k] - b), c.broken[k] = int16_t(c.broken[k] + b);
            machines += w + b;
        }
        // Weapons need crews. A company keeps its machine guns going longer than its rifles.
        for (int g = 0; g < kGroups; ++g) if (ty.group[g].weapon >= 0) {
            int can = (ty.group[g].count * c.men * 5 / 4 + ty.men - 1) / ty.men;
            c.arms[g] = std::min(c.arms[g], int16_t(can));
        }
        if (h.overrun && guns(c)) { c.arms[ty.branch == Branch::Artillery ? 0 : 1] /= 2; c.cohesion = int16_t(std::max(0, c.cohesion - 250)); }

        float noise = h.noise / std::max(2.0f, float(armoured(c) ? 400 : c.men) / 26);
        float s = float(c.suppression) * 0.74f - 8;
        s = std::max(0.0f, s) + (1000 - std::max(0.0f, s)) * (1 - std::exp(-noise));
        c.suppression = int16_t(std::clamp(s, 0.0f, 1000.0f));

        float drop = 1300.0f * float(lost) / float(std::max<int>(c.start, 1));
        if (had) drop += 2300.0f * float(machines) / float(ty.vehicles[0].count + ty.vehicles[1].count + ty.vehicles[2].count);
        if (c.suppression > 650) drop += 7; else if (c.suppression > 400) drop += 3;
        drop *= 1.35f - 0.7f * float(c.experience) / 1000;
        float strength = had || armoured(c) ? float(c.vehiclesRunning()) / float(ty.vehicles[0].count + ty.vehicles[1].count + ty.vehicles[2].count) : float(c.men) / float(std::max<int>(c.start, 1));
        int cap = int(300 + 700 * strength), gain = !lost && !machines && c.suppression < 120 ? (c.moving ? 3 : 7) : 0;
        c.cohesion = int16_t(std::clamp(int(float(c.cohesion) - drop) + (c.cohesion < cap ? gain : 0), 0, 1000));
        if (c.moving) c.dug = int16_t(std::max(0, c.dug - 200));
        else if (c.suppression < 300 && !armoured(c) && c.order == Order::Hold) c.dug = int16_t(std::min(850, c.dug + 5));

        const int slack = (500 - c.experience) / 5;             // good troops bear more
        const int stall = 600 + slack, leave = 400 + slack, rout = 190 + slack / 2;
        State was = c.state;
        if (c.men < c.start / 8 || (armoured(c) && !c.vehiclesRunning())) c.state = State::Gone;
        else if (c.cohesion < rout) c.state = State::Routed;
        else if (c.state == State::Routed) { if (c.cohesion > leave + 80) c.state = State::Withdrawing; }
        else if (c.cohesion < (c.order == Order::Hold && c.dug > 400 ? leave - 90 : leave)) c.state = State::Withdrawing;
        else if (c.state == State::Withdrawing) { if (c.cohesion > stall + 20 && c.path.empty()) c.state = State::Ready; }
        else if (c.order == Order::Assault && (c.cohesion < stall || c.suppression > 700)) c.state = State::Stalled;
        else if (c.state == State::Stalled) { if (c.cohesion > stall + 40 && c.suppression < 350) c.state = State::Ready; }
        else c.state = State::Ready;
        if (c.state != was && (c.state == State::Routed || c.state == State::Gone))
            say(c.name + (c.state == State::Gone ? " is finished as a unit" : " breaks and runs"), c.battalion, int(i));
        if (c.state != was && (c.state == State::Withdrawing || c.state == State::Routed) && was != State::Routed && c.battalion >= 0) {
            Battalion& b = battalions[size_t(c.battalion)];
            order(int(i), Order::FallBack, b.rallyX, b.rallyY, 0);
        }
    }
}

void Battle::order(int i, Order o, int32_t x, int32_t y, int delay) {
    Company& c = companies[size_t(i)];
    c.order = o, c.wait = int16_t(delay), c.goalX = x * 10, c.goalY = y * 10;
    c.path.clear();
    if (std::abs(c.goalX - c.x) + std::abs(c.goalY - c.y) < 400) return;
    if (!ground.path(c.x / 10, c.y / 10, x, y, armoured(c), c.path)) c.path.clear();
}

// A gap in a railway bank is one vehicle wide. Nobody drives through while the other side covers it.
bool Battle::contested(const Company& c, int32_t x, int32_t y) const {
    bool gap = false;
    for (int j = -2; j <= 2 && !gap; ++j) for (int i = -2; i <= 2; ++i) {
        int u = x / ground.cell + i, v = y / ground.cell + j;
        if (ground.inside(u, v) && ground.edge[ground.at(u, v)] == Crossing) { gap = true; break; }
    }
    if (!gap) return false;
    for (const Company& e : companies)
        if (e.side != c.side && effective(e) && e.suppression < 700 && !armoured(e) && std::abs(e.x / 10 - x) < 380 && std::abs(e.y / 10 - y) < 380) return true;
    return false;
}

void Battle::move() {
    for (Company& c : companies) {
        c.moving = false;
        if (c.gone() || c.path.empty() || types[c.type].branch == Branch::Train) continue;
        if (c.wait > 0) { --c.wait; continue; }
        if (c.state == State::Stalled) continue;
        const CompanyType& ty = types[c.type];
        bool close = false;                                     // near a known enemy, everybody goes carefully
        for (const Company& e : companies)
            if (e.side != c.side && !e.gone() && e.seen >= 300 && std::abs(e.x - c.x) < 14000 && std::abs(e.y - c.y) < 14000) { close = true; break; }
        float v = float(c.order == Order::Assault || close ? ty.assault : ty.march);
        if (c.state == State::Withdrawing || c.state == State::Routed) v = float(ty.assault) * 1.5f;
        v *= 1 - 0.8f * float(c.suppression) / 1000;
        Cover k = ground.coverAt(c.x / 10, c.y / 10);
        if (k == Wood) v *= armoured(c) ? 0.4f : 0.7f;
        if (k == Buildings) v *= 0.8f;
        v *= 0.5f + 0.5f * light();
        float left = v * 10;
        while (left > 0 && !c.path.empty()) {
            size_t n = c.path.size();
            float dx = float(c.path[n - 2] * 10 - c.x), dy = float(c.path[n - 1] * 10 - c.y), d = std::sqrt(dx * dx + dy * dy);
            if (armoured(c) && contested(c, c.path[n - 2], c.path[n - 1])) break;
            if (d <= left) { c.x = c.path[n - 2] * 10, c.y = c.path[n - 1] * 10, left -= d, c.path.resize(n - 2); }
            else c.x += int32_t(dx / d * left), c.y += int32_t(dy / d * left), left = 0;
            if (d > 1) c.faceX = int32_t(dx / d * 1000), c.faceY = int32_t(dy / d * 1000);
        }
        c.moving = v > 3;
    }
}

int Battle::add(const char* type, std::string name, int battalion, int32_t x, int32_t y, int experience, int dug) {
    Company c;
    c.type = typeByName(type);
    if (c.type < 0) return -1;
    const CompanyType& t = types[c.type];
    c.name = std::move(name), c.battalion = battalion, c.side = battalions[size_t(battalion)].side;
    c.x = x * 10, c.y = y * 10, c.goalX = c.x, c.goalY = c.y;
    c.men = c.start = int16_t(t.men), c.experience = int16_t(experience), c.dug = int16_t(dug);
    for (int g = 0; g < kGroups; ++g) if (t.group[g].weapon >= 0) c.arms[g] = int16_t(t.group[g].count), c.ammo[g] = int16_t(weapons[t.group[g].weapon].minutes * 10);
    for (int k = 0; k < kKinds; ++k) if (t.vehicles[k].vehicle >= 0) c.running[k] = int16_t(t.vehicles[k].count);
    c.faceX = c.side == Side::Germany ? 1000 : -1000;
    companies.push_back(std::move(c));
    battalions[size_t(battalion)].companies.push_back(int(companies.size()) - 1);
    return int(companies.size()) - 1;
}

void Battle::step() {
    if (cache_.size() != companies.size() * companies.size()) cache_.assign(companies.size() * companies.size(), {});
    look();
    command();
    shoot();
    suffer();
    move();
    ++tick;
}

uint64_t Battle::hash() const {
    uint64_t h = uint64_t(tick);
    auto in = [&](int64_t v) { h = mix(h ^ uint64_t(v)) + 0x9e3779b97f4a7c15ull; };
    for (const Company& c : companies) {
        in(c.x), in(c.y), in(c.men), in(c.suppression), in(c.cohesion), in(c.seen), in(int(c.state)), in(int(c.order)), in(c.dug), in(int64_t(c.path.size()));
        for (int k = 0; k < kKinds; ++k) in(c.running[k]), in(c.broken[k]), in(c.wrecked[k]);
        for (int g = 0; g < kGroups; ++g) in(c.arms[g]), in(c.ammo[g]);
    }
    return h;
}
}  // namespace sim
