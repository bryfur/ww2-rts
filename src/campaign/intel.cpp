// What each nation knows of the others: what its troops and aircraft see, what grows old, and the files kept in peace. What it makes of that: belief.cpp. Who else tells it something: service.cpp.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {

namespace {
constexpr int kForget = 120 * 24;                               // hours after which a card says nothing any more
// Eyes count men badly and staffs guess: within a quarter either way.
int16_t about(float v, float chance) { return int16_t(std::min(30000.0f, v * (0.75f + 0.5f * chance))); }
}  // namespace

// Files from before the war. Garrisons are known, more or less; where the divisions went when they mobilised is a guess,
// better near the border, where there are patrols and people who talk. Nobody has the whole of a foreign army.
void Campaign::peacetime(uint8_t by, uint8_t of) {
    const Ground& g = *ground;
    auto& mine = known[by];
    mine.resize(units.size());
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (u.nation != of || !u.inField() || (mine[i].cell >= 0 && !(mine[i].flags & Report::Peace))) continue;
        int border = 13;                                        // squares to its own land, if near
        for (int r = 1; r <= 12 && border > 12; ++r) for (int d = 0; d < 8; ++d) {
            int x = g.x(u.cell) + kDx[d] * r, y = g.y(u.cell) + kDy[d] * r;
            if (x >= 0 && y >= 0 && x < g.w && y < g.h) if (uint8_t o = owner[size_t(y * g.w + x)]; o && friends(by, o)) { border = r; break; }
        }
        const bool close = border <= 12, works = types[size_t(u.type)].kind == Type::Fortress;         // who lives in concrete is where the concrete is
        if (!works && unit(int(i), 1, by) > (close ? 0.60f : 0.40f)) { mine[i] = {}; continue; }
        const int off = close ? 1 : 4;                          // squares it may be wrong
        int cell = u.cell;
        if (!works && unit(int(i), 3, by) < 0.8f) {
            int x = std::clamp(g.x(cell) + int(unit(int(i), 4, by) * float(2 * off + 1)) - off, 0, g.w - 1), y = std::clamp(g.y(cell) + int(unit(int(i), 5, by) * float(2 * off + 1)) - off, 0, g.h - 1);
            int c = y * g.w + x;
            if (g.land[size_t(c)] && law[size_t(c)] == law[size_t(u.cell)]) cell = c;
        }
        Report r;
        r.cell = cell, r.hour = hour, r.power = about(power(u, false) * 10, unit(int(i), 2, by)), r.men = about(float(u.start) / 100, unit(int(i), 6, by));
        r.flags = uint8_t(Report::Peace | Report::Kind | (unit(int(i), 7, by) < 0.7f ? Report::Named : 0));
        mine[i] = r.from(Report::Attache);
    }
}

void Campaign::look() {
    const Ground& g = *ground;
    static thread_local std::vector<uint8_t> watch;
    static thread_local Span seen;                              // outside of it there is nothing in it
    std::vector<int> who = at_war_;                             // the player's country looks over its borders in peace too
    if (player && !war(player)) who.push_back(player);
    for (int n : who) {
        auto& mine = known[size_t(n)];
        mine.resize(units.size());
        // Within 16 km of its own troops a nation sees most things; squadrons see further by day.
        if (watch.size() != g.size()) watch.assign(g.size(), 0), seen = {}; else if (seen.lo < seen.hi) std::fill(watch.begin() + std::max(0, seen.lo), watch.begin() + std::min(int32_t(g.size()), seen.hi), uint8_t(0));
        seen = {};
        for (size_t k = 0; k < used_.size(); ++k) for (int i : piles_[k]) {
            const Unit& u = units[size_t(i)];
            if (!friends(uint8_t(n), u.nation) || (u.state == State::Mobilising && war(uint8_t(n)))) continue;
            int far = !war(uint8_t(n)) ? 1 : types[size_t(u.type)].kind == Type::Cavalry || types[size_t(u.type)].motorised ? 3 : 2;
            seen.add(u.cell, far * (g.w + 1));
            for (int y = -far; y <= far; ++y) for (int x = -far; x <= far; ++x) {
                int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y;
                if (qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) watch[size_t(qy * g.w + qx)] = uint8_t(std::max(std::abs(x), std::abs(y)) <= 1 ? 2 : std::max<int>(1, watch[size_t(qy * g.w + qx)]));
            }
        }
        std::vector<float> eyes(zones_.size());
        for (auto& w : wings) if (w.zone >= 0 && friends(uint8_t(n), w.nation)) eyes[size_t(w.zone)] += w.sortie == Sortie::Scout ? float(w.ready) / 12 : float(w.ready) / 120;
        std::vector<int16_t> nose;                              // quiet.cpp: [square]: the best patrols of ours that reach it
        if (calms && war(uint8_t(n))) {
            nose.assign(g.size(), -1);
            for (const Unit& u : units) if (friends(uint8_t(n), u.nation) && u.inField() && u.state != State::Mobilising) for (int y = -3; y <= 3; ++y) for (int x = -3; x <= 3; ++x) {
                const int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y;
                if (qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) nose[size_t(qy * g.w + qx)] = std::max(nose[size_t(qy * g.w + qx)], still(u) ? int16_t(knows(u, u.cell)) : int16_t(2000));       // whoever marches or fights sees what he meets
            }
        }
        for (size_t i = 0; i < units.size(); ++i) {
            const Unit& u = units[i];
            Report& r = mine[i];
            const bool foe = enemies(uint8_t(n), u.nation);
            if (friends(uint8_t(n), u.nation) || (!foe && n != player)) continue;
            if (foe && !nose.empty() && dim(n, u, r.cell >= 0 && r.cell != u.cell ? watch[size_t(r.cell)] : watch[size_t(u.cell)], r, nose, int(i))) continue;
            bool ground_ = false, air = false;
            if (u.inField()) {
                if (watch[size_t(u.cell)]) ground_ = g.land[size_t(u.cell)] == uint8_t(Land::Wood) ? unit(int(i), 50, n) < 0.7f : true;
                else if (foe && !night()) air = unit(int(i), 51, n) < std::min(0.45f, eyes[size_t(zoneOf(u.cell))] * (u.next >= 0 ? 0.35f : 0.15f)) * craft(uint8_t(n), research::Read);
            }
            if (ground_ || air) {
                if (r.flags & Report::Lie) unmasked(uint8_t(n), int(i), ground_);
                uint8_t flags = uint8_t(r.flags & (Report::Named | Report::Kind));
                // Prisoners, dead and wireless give a unit its name when it is next door; from the air a column is a column.
                if (ground_) flags |= Report::Kind;
                if (watch[size_t(u.cell)] == 2 && unit(int(i), 53, n) < 0.35f * craft(uint8_t(n), research::Read)) flags |= Report::Named;
                r = {u.cell, hour, about(power(u, false) * 10, unit(int(i), 52, n)), about(float(u.men) / 100, unit(int(i), 54, n)), int8_t(u.next >= 0 ? g.direction(u.cell, u.next) : -1), flags};
                if (!ground_) r.from(Report::Aircraft);
            } else if (r.cell >= 0 && (watch[size_t(r.cell)] == 2 || (watch[size_t(r.cell)] && !(r.flags & Report::Peace)))) {
                if (r.flags & Report::Lie) unmasked(uint8_t(n), int(i), true);
                r = {};                                         // looked, and it was not there
            } else if (r.cell >= 0 && foe && hour - r.hour > 60) {
                r.flags |= Report::Old;                         // old news: it stays on its card, and no army marches by it
                if (hour - r.hour > kForget) r = {};
            }
        }
    }
    believe();
}

// What the staffs plan with: strength per square, from reports on enemies only.
void Campaign::believe() {
    for (int n : at_war_) {
        auto& f = fear_[size_t(n)];
        auto& s = seen_[size_t(n)];
        auto& near = dread_[size_t(n)];
        if (f.size() != ground->size()) f.assign(ground->size(), 0), near.assign(ground->size(), 0);
        else for (auto& p : s) {
            f[size_t(p.first)] = 0;
            for (int d = 0; d < 8; ++d) if (int c = ground->step(p.first, d); c >= 0) near[size_t(c)] = 0;
        }
        // After loading, seen_ is empty but so is fear_: both are made anew.
        s.clear();
        const auto& mine = known[size_t(n)];
        for (size_t i = 0; i < mine.size(); ++i) if (mine[i].fresh() && mine[i].power > 0 && enemies(uint8_t(n), units[i].nation)) {
            s.push_back({mine[i].cell, mine[i].power});
            f[size_t(mine[i].cell)] = int16_t(std::min(32000, f[size_t(mine[i].cell)] + mine[i].power));
            for (int d = 0; d < 8; ++d) if (int c = ground->step(mine[i].cell, d); c >= 0) near[size_t(c)] = 1;
        }
    }
}

std::vector<Sighting> Campaign::sightings(uint8_t by) const {
    std::vector<Sighting> out;
    if (by >= known.size()) return out;
    const auto& mine = known[by];
    for (size_t i = 0; i < mine.size() && i < units.size(); ++i) {
        const Report& r = mine[i];
        const Unit& u = units[i];                               // read only for what never changes: its country, name and kind
        if (r.cell < 0 || friends(by, u.nation)) continue;
        const Type& t = types[size_t(u.type)];
        Sighting s;
        s.unit = int32_t(i), s.nation = u.nation, s.cell = r.cell, s.hour = r.hour, s.peacetime = r.flags & Report::Peace, s.heading = r.heading, s.old = r.flags & Report::Old, s.by = r.by();
        s.known = r.flags & Report::Kind;
        if (s.known) s.kind = t.kind;
        s.men = r.men > 0 ? std::max(1, (r.men + 5) / 10) * 1000 : 0;
        s.brigade = r.men > 0 && r.men < 85;                    // by the numbers seen, as a scout would judge
        if (r.flags & Report::Named) s.name = u.name, s.hq = u.hq;
        out.push_back(std::move(s));
    }
    return out;
}

float Campaign::expected(uint8_t n, int cell, int reach) const {
    float p = 0;
    if (n < seen_.size()) for (auto& s : seen_[n]) if (ground->apart(s.first, cell) <= reach) p += float(s.second) / 10;
    return p;
}

// Strength on a square with what the ground gives it. Staffs have maps, so they know ground, works and towns.
float Campaign::worth(uint8_t n, int cell) const {
    const Ground& g = *ground;
    if (n >= fear_.size() || fear_[n].empty()) return 0;
    static const float land[] = {1, 1, 1.3f, 1.3f, 1.3f, 1.8f};
    float s = 1.2f * land[g.land[size_t(cell)]], more = 1.12f;
    if (!friends(n, law[size_t(cell)])) more += float(fort(cell)) / 100 * 2.0f;
    if (!earth.empty() && !friends(n, owner[size_t(cell)])) more += kField * float(made(cell, owner[size_t(cell)])) / 1000;
    if (int k = g.city[size_t(cell)]; k >= 0) { int p = g.cities[size_t(k)].people; more += p >= 1000 ? 3.0f : p >= 250 ? 0.7f : p >= 100 ? 0.4f : p >= 40 ? 0.2f : 0.0f; }
    return float(fear_[n][size_t(cell)]) / 10 * s * more;
}
}  // namespace campaign
