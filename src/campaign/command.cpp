// What each side knows, and what its headquarters make of it. Armies weigh a handful of plans against each other with a
// quick estimate of the forces they know about; corps spread them over their divisions; divisions follow drills.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace campaign {

// ---- Knowledge ------------------------------------------------------------------------------------------------
void Campaign::look() {
    const Ground& g = *ground;
    static thread_local std::vector<uint8_t> watch;
    for (int n : at_war_) {
        auto& mine = known[size_t(n)];
        mine.resize(units.size());
        // Within 16 km of its own troops a nation sees most things; squadrons see further by day.
        watch.assign(g.size(), 0);
        for (size_t k = 0; k < used_.size(); ++k) for (int i : piles_[k]) {
            const Unit& u = units[size_t(i)];
            if (!friends(uint8_t(n), u.nation) || u.state == State::Mobilising) continue;
            int far = types[size_t(u.type)].kind == Type::Cavalry || types[size_t(u.type)].motorised ? 3 : 2;
            for (int y = -far; y <= far; ++y) for (int x = -far; x <= far; ++x) {
                int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y;
                if (qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) watch[size_t(qy * g.w + qx)] = 1;
            }
        }
        std::vector<float> eyes(zones_.size());
        for (auto& w : wings) if (w.zone >= 0 && friends(uint8_t(n), w.nation)) eyes[size_t(w.zone)] += w.sortie == Sortie::Scout ? float(w.planes) / 60 : float(w.planes) / 600;
        for (size_t i = 0; i < units.size(); ++i) {
            const Unit& u = units[i];
            Report& r = mine[i];
            if (!enemies(uint8_t(n), u.nation)) continue;
            bool seen = false;
            if (u.inField()) {
                if (watch[size_t(u.cell)]) seen = g.land[size_t(u.cell)] == uint8_t(Land::Wood) ? unit(int(i), 50, n) < 0.7f : true;
                else if (!night()) seen = unit(int(i), 51, n) < std::min(0.45f, eyes[size_t(zoneOf(u.cell))] * (u.next >= 0 ? 0.35f : 0.15f));
            }
            if (seen) r = {u.cell, hour, int16_t(std::min(3000.0f, power(u, false) * (0.75f + 0.5f * unit(int(i), 52, n)) * 10))};
            else if (r.cell >= 0 && (hour - r.hour > 60 || watch[size_t(r.cell)])) r.cell = -1;       // looked, and it was not there; or old news
        }
    }
    believe();
}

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
        for (size_t i = 0; i < mine.size(); ++i) if (mine[i].cell >= 0 && mine[i].power > 0) {
            s.push_back({mine[i].cell, mine[i].power});
            f[size_t(mine[i].cell)] = int16_t(std::min(32000, f[size_t(mine[i].cell)] + mine[i].power));
            for (int d = 0; d < 8; ++d) if (int c = ground->step(mine[i].cell, d); c >= 0) near[size_t(c)] = 1;
        }
    }
}

float Campaign::expected(uint8_t n, int cell, int reach) const {
    float p = 0;
    for (auto& s : seen_[n]) if (ground->apart(s.first, cell) <= reach) p += float(s.second) / 10;
    return p;
}

// Strength on a square with what the ground gives it. Staffs have maps, so they know ground, works and towns.
float Campaign::worth(uint8_t n, int cell) const {
    const Ground& g = *ground;
    static const float land[] = {1, 1, 1.3f, 1.3f, 1.3f, 1.8f};
    float s = 1.2f * land[g.land[size_t(cell)]], more = 1.12f;
    if (!friends(n, g.home[size_t(cell)])) more += float(g.fort[size_t(cell)]) / 100 * 2.0f;
    if (int k = g.city[size_t(cell)]; k >= 0) { int p = g.cities[size_t(k)].people; more += p >= 1000 ? 3.0f : p >= 250 ? 0.7f : p >= 100 ? 0.4f : p >= 40 ? 0.2f : 0.0f; }
    return float(fear_[n][size_t(cell)]) / 10 * s * more;
}

void Campaign::send(Unit& u, Mission m, int cell, int delay) {
    if (cell < 0) return;
    if (u.mission == m && u.target == cell) return;
    // Small changes to a plan already running reach the troops quickly.
    if (u.mission == m && u.target >= 0 && ground->apart(u.target, cell) <= 2) delay = delay / 3;
    if (u.wait > 0) delay = std::min<int>(delay, u.wait);       // the new order overtakes the old one
    u.mission = m, u.target = cell, u.wait = int16_t(delay);
    if (delay == 0) u.path.clear();
}

void Campaign::command() {
    for (size_t i = 0; i < units.size(); ++i) {                 // orders on their way
        Unit& u = units[i];
        if (u.train != Rail::None || u.gone_() || u.wait <= 0) continue;
        if (--u.wait == 0) u.path.clear(), u.assault = u.mission == Mission::Attack ? u.assault : -1;
    }
    for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& q = hqs[h];
        if (!war(q.nation) || q.level > 2 || nations[q.nation].fallen) continue;
        if (q.level == 1) {                                     // a corps under an army is that army's business
            bool army = false;
            for (int p = q.parent; p >= 0; p = hqs[size_t(p)].parent) army |= hqs[size_t(p)].level == 2;
            if (army) continue;
        }
        if (hour < q.until || under_[h].empty()) continue;
        bool foe = false;                                       // nobody left to fight: stand down
        for (int n : at_war_) foe |= enemies(q.nation, uint8_t(n)) && !nations[size_t(n)].fallen;
        if (!foe) {
            if (q.plan != Hq::Line) for (int i : under_[h]) if (Unit& u = units[size_t(i)]; !u.held && u.inField()) u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(), u.wait = 0;
            q.plan = Hq::Line, q.objective = -1, q.until = hour + 24;
            continue;
        }
        if (q.stance == Stance::Attack || q.stance == Stance::Demonstrate) attack(int(h));
        else defend(int(h));
    }
    if (hour % 24 == 2) reserves();
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (war(u.nation) && u.inField() && u.train == Rail::None && u.state != State::Mobilising && u.state != State::Away && (hour + int(i)) % 3 == 0) drill(int(i));
    }
}

// ---- The attack: an army picks a plan ------------------------------------------------------------------------
void Campaign::attack(int index) {
    Hq& q = hqs[size_t(index)];
    const Ground& g = *ground;
    const uint8_t me = q.nation;
    const Nation& nation = nations[me];
    std::vector<int> mine;
    double sx = 0, sy = 0;
    float strength = 0, fast = 0, supply = 0, cohesion = 0;
    for (int i : under_[size_t(index)]) {
        const Unit& u = units[size_t(i)];
        if (!u.inField() || u.held || hour < u.detached || u.state == State::Mobilising || u.state == State::Away || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress) continue;
        mine.push_back(i);
        float p = power(u, true);
        strength += p, sx += g.x(u.cell) * double(p), sy += g.y(u.cell) * double(p);
        if (types[size_t(u.type)].motorised) fast += p;
        supply += float(stores(u)), cohesion += float(u.cohesion);
    }
    q.until = hour + 9 + int(unit(index, 60) * 4);
    if (mine.empty()) return;
    q.cell = landing(int(sy / strength) * g.w + int(sx / strength), me);
    if (q.cell < 0) q.cell = units[size_t(mine[0])].cell;
    supply /= float(mine.size()), cohesion /= float(mine.size());

    // Places already taken are ticked off.
    auto done = [&](int cell) {
        if (!enemies(me, owner[size_t(cell)])) return true;
        return false;
    };
    for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& k = hqs[h];
        if (int(h) != index && k.parent != index) continue;
        while (size_t(k.leg) < k.legs.size() && done(k.legs[size_t(k.leg)].cell)) ++k.leg;
    }
    auto beyond = [&](int c) { return g.pact[size_t(c)] && soviet_ && me != soviet_ && (against_[side(soviet_) < 0 ? 0 : side(soviet_)] != 0) && nations[soviet_].foes; };

    // A demonstration: whoever stands near takes a step over the border and stops there; after two weeks they go home.
    if (q.stance == Stance::Demonstrate) {
        int to = -1;
        for (auto& l : q.legs) if (to < 0 && enemies(me, g.home[size_t(l.cell)])) to = l.cell;
        const bool now = to >= 0 && hour < nation.warSince + 14 * 24 && hour > nation.warSince + 72;
        q.plan = now ? Hq::Broad : Hq::Line, q.objective = to;
        for (int i : mine) {
            Unit& u = units[size_t(i)];
            if (now && g.apart(u.cell, to) <= 4) send(u, u.cell == to ? Mission::Hold : Mission::Attack, to, nation.planHours);
            else if (u.mission != Mission::Hold || enemies(me, g.home[size_t(u.cell)])) {
                int back = u.cell;
                for (int d = 0; d < 8 && enemies(me, g.home[size_t(back)]); ++d) if (int c = g.step(u.cell, d); c >= 0 && friends(me, g.home[size_t(c)]) && g.land[size_t(c)]) back = c;
                send(u, Mission::Withdraw, back, nation.planHours);
            }
        }
        return;
    }

    // The candidates.
    struct Option { Hq::Plan plan; int cell; float score; };
    std::vector<Option> options;
    auto chance = [&](int cell, float with) {                   // strength against what is known on the way and at the end
        float against = 0;
        for (int s = 1; s <= 4; ++s) {
            int c = (g.y(q.cell) + (g.y(cell) - g.y(q.cell)) * s / 4) * g.w + g.x(q.cell) + (g.x(cell) - g.x(q.cell)) * s / 4;
            float e = expected(me, c, 2);
            against = std::max(against, s == 4 ? e + 0.4f * worth(me, cell) : e);
        }
        return with / (with + 1.3f * against + 3);
    };
    const float pace = fast > strength * 0.3f ? 4.5f : 3.0f;    // squares a day, fighting included
    int goal = size_t(q.leg) < q.legs.size() && !beyond(q.legs[size_t(q.leg)].cell) ? q.legs[size_t(q.leg)].cell : -1;
    const bool planned = goal >= 0;                             // what the whole army prepared for all summer weighs more
    if (goal < 0) {          // the plan it started with is used up: the nearest great thing left
        float best = -1e9f;
        for (size_t k = 0; k < g.cities.size(); ++k) {
            const City& t = g.cities[k];
            if (t.people < 30 || !enemies(me, owner[size_t(t.cell)]) || beyond(t.cell)) continue;
            float v = std::min(70.0f, 10 + float(t.people) / 12) + (t.capital ? 25.0f : 0.0f) - 1.6f * float(g.apart(q.cell, t.cell));
            if (v > best) best = v, goal = t.cell;
        }
        if (best < -90) goal = -1;
    }
    if (goal >= 0) {
        int k = g.city[size_t(goal)];
        float value = 55 + (k >= 0 ? std::min(35.0f, float(g.cities[size_t(k)].people) / 25) + (g.cities[size_t(k)].capital ? 20.0f : 0.0f) : 0.0f);
        options.push_back({Hq::Drive, goal, (value + (planned ? 25.0f : 0.0f)) * chance(goal, strength) - 0.8f * float(g.apart(q.cell, goal)) / pace});
    }
    options.push_back({Hq::Broad, -1, 22 + 25 * strength / (strength + 1.5f * expected(me, q.cell, 6) + 3)});
    if (supply < 260 || cohesion < 560) options.push_back({Hq::Halt, q.cell, 70 - supply / 20 - cohesion / 40 + 12});
    else options.push_back({Hq::Halt, q.cell, 8});
    {
        // Pockets to close: for the strongest groups of enemies it knows of, the square on their way home.
        std::vector<std::pair<float, int>> groups;
        for (auto& s : seen_[me]) if (g.apart(s.first, q.cell) <= 20 && !beyond(s.first)) groups.push_back({-expected(me, s.first, 3), s.first});
        std::sort(groups.begin(), groups.end());
        std::vector<int> used;
        for (auto& [w, c] : groups) {
            bool same = false;
            for (int o : used) same |= g.apart(o, c) <= 4;
            if (same) continue;
            used.push_back(c);
            if (used.size() > 3) break;
            // Home is where their railways lead; from outside, the capital is a fair guess, or simply away from us.
            double ax = g.x(c) - g.x(q.cell), ay = g.y(c) - g.y(q.cell);
            for (auto& t : g.cities) if (t.capital && enemies(me, t.country) && enemies(me, owner[size_t(t.cell)])) {
                double cx = g.x(t.cell) - g.x(c), cy = g.y(t.cell) - g.y(c), l = std::hypot(cx, cy);
                if (l > 2) ax = ax / (std::hypot(ax, ay) + 0.1) + 1.4 * cx / l, ay = ay / (std::hypot(ax, ay) + 0.1) + 1.4 * cy / l;
            }
            double l = std::hypot(ax, ay);
            if (l < 0.1) continue;
            int bx = g.x(c) + int(std::lround(ax / l * 4)), by = g.y(c) + int(std::lround(ay / l * 4));
            if (bx < 0 || by < 0 || bx >= g.w || by >= g.h) continue;
            int back = landing(by * g.w + bx, me);
            if (back < 0 || beyond(back)) continue;
            int around = 0;                                     // already shut in: go for the troops themselves
            for (int d = 0; d < 8; ++d) { int e = std::clamp(g.y(c) + 3 * kDy[d], 0, g.h - 1) * g.w + std::clamp(g.x(c) + 3 * kDx[d], 0, g.w - 1); around += !enemies(me, owner[size_t(e)]); }
            if (around >= 6) back = c;
            float caught = -w, there = expected(me, back, 1);
            float p = strength / (strength + caught + 1.5f * there + 3), days = float(g.apart(q.cell, back)) / (fast > 0 ? 5.0f : 3.0f);
            options.push_back({Hq::Trap, back, std::min(110.0f, 18 + caught * 0.9f) * p * (0.55f + 0.45f * std::min(1.0f, fast / (0.25f * strength + 1))) - 4.0f * days});
        }
    }
    // The staff's judgement is not perfect, and it does not drop a running plan lightly.
    const Option* pick = nullptr;
    for (size_t k = 0; k < options.size(); ++k) {
        Option& o = options[k];
        o.score += 8 * (unit(index, 61, int(k)) - 0.5f);
        if (o.plan == q.plan && (o.cell < 0 || q.objective < 0 || g.apart(o.cell, q.objective) <= 3)) o.score += 12;
        if (!pick || o.score > pick->score) pick = &o;
    }
    if (pick->plan != q.plan || (pick->cell >= 0 && q.objective >= 0 && g.apart(pick->cell, q.objective) > 3)) q.hold = hour;
    q.plan = pick->plan, q.objective = pick->cell, q.score = int16_t(pick->score);
    const int delay = hour < nation.warSince + 8 ? 0 : nation.planHours;                    // the first day was planned for months

    // Share it out: corps by corps, side by side along the way. Loose divisions join the nearest corps.
    struct Group { int hq; std::vector<int> units; double x = 0, y = 0; float power = 0, fast = 0; };
    std::vector<Group> groups;
    auto group = [&](int hq) -> Group& { for (auto& k : groups) if (k.hq == hq) return k; groups.push_back({hq, {}}); return groups.back(); };
    std::vector<int> loose;
    for (int i : mine) {
        const Unit& u = units[size_t(i)];
        if (u.hq == index) { loose.push_back(i); continue; }
        Group& k = group(u.hq);
        float p = power(u, true);
        k.units.push_back(i), k.x += g.x(u.cell) * double(p), k.y += g.y(u.cell) * double(p), k.power += p;
        if (types[size_t(u.type)].motorised) k.fast += p;
    }
    for (auto& k : groups) k.x /= std::max(0.01f, k.power), k.y /= std::max(0.01f, k.power);
    if (groups.empty()) groups.push_back({index, loose, double(g.x(q.cell)), double(g.y(q.cell)), strength, fast});
    else for (int i : loose) {
        Group* to = &groups[0];
        double best = 1e18;
        for (auto& k : groups) if (double d = std::hypot(k.x - g.x(units[size_t(i)].cell), k.y - g.y(units[size_t(i)].cell)) + double(k.units.size()) * 2; d < best) best = d, to = &k;
        to->units.push_back(i);
    }
    for (auto& k : groups) if (k.hq >= 0) hqs[size_t(k.hq)].cell = landing(int(k.y) * g.w + int(k.x), me);

    if (q.plan == Hq::Halt) {
        for (int i : mine) send(units[size_t(i)], Mission::Hold, units[size_t(i)].cell, delay);
        return;
    }
    if (q.plan == Hq::Broad) {                                  // everybody against what is in front of him
        for (int i : mine) {
            Unit& u = units[size_t(i)];
            int to = -1;
            float best = 1e9f;
            for (auto& s : seen_[me]) if (!beyond(s.first)) if (float d = float(g.apart(u.cell, s.first)) + 0.2f * float(s.second) / 10; d < best && d < 24) best = d, to = s.first;
            if (to < 0) to = goal;
            if (to >= 0) send(u, Mission::Attack, to, delay);
        }
        return;
    }
    // Across the axis, from its left to its right.
    double ax = g.x(q.objective) - g.x(q.cell), ay = g.y(q.objective) - g.y(q.cell), l = std::max(0.5, std::hypot(ax, ay));
    std::sort(groups.begin(), groups.end(), [&](const Group& a, const Group& b) { double u = (a.x * ay - a.y * ax) / l, v = (b.x * ay - b.y * ax) / l; return u != v ? u < v : a.hq < b.hq; });
    size_t middle = 0;
    for (size_t k = 0; k < groups.size(); ++k) if (groups[k].fast + 0.2f * groups[k].power > groups[middle].fast + 0.2f * groups[middle].power) middle = k;
    int lane = 0;
    for (size_t k = 0; k < middle; ++k) lane -= int(groups[k].units.size());
    for (size_t k = 0; k < groups.size(); ++k) {
        Group& r = groups[k];
        int to = q.objective;
        bool own = false;
        if (r.hq >= 0 && r.hq != index) {
            Hq& c = hqs[size_t(r.hq)];
            if (size_t(c.leg) < c.legs.size() && !beyond(c.legs[size_t(c.leg)].cell)) {     // a task of its own in the intention
                int way = c.legs[size_t(c.leg)].cell;
                to = way, own = true;
            }
            c.plan = q.plan, c.objective = to, c.stance = q.stance;
        }
        if (q.plan == Hq::Trap && !own && r.fast < 0.4f * r.power) {      // infantry presses from the front while the others go round
            float best = 1e9f;
            for (auto& s : seen_[me]) if (g.apart(s.first, q.objective) <= 9) if (float d = float(std::hypot(r.x - g.x(s.first), r.y - g.y(s.first))); d < best) best = d, to = s.first;
        }
        corps(r.units, to, own ? 0 : lane, delay);
        lane += int(r.units.size());
    }
}

// Divisions side by side, 8 to 16 km apart, closing in on the last stretch.
void Campaign::corps(const std::vector<int>& list, int objective, int lane, int delay) {
    const Ground& g = *ground;
    double cx = 0, cy = 0;
    for (int i : list) cx += g.x(units[size_t(i)].cell), cy += g.y(units[size_t(i)].cell);
    cx /= double(list.size()), cy /= double(list.size());
    double ax = g.x(objective) - cx, ay = g.y(objective) - cy, l = std::max(0.5, std::hypot(ax, ay));
    std::vector<std::pair<double, int>> across;
    for (int i : list) across.push_back({(g.x(units[size_t(i)].cell) * ay - g.y(units[size_t(i)].cell) * ax) / l, i});
    std::sort(across.begin(), across.end());
    const double close = std::clamp((l - 3) / 8, 0.0, 1.0);
    for (size_t k = 0; k < across.size(); ++k) {
        Unit& u = units[size_t(across[k].second)];
        if (u.cut > 24) continue;
        double off = (double(k) - double(across.size() - 1) / 2 + lane) * 1.3 * close;
        off = std::clamp(off, -6.0, 6.0);
        int x = std::clamp(int(std::lround(g.x(objective) + ay / l * off)), 0, g.w - 1), y = std::clamp(int(std::lround(g.y(objective) - ax / l * off)), 0, g.h - 1);
        int to = landing(y * g.w + x, u.nation);
        send(u, Mission::Attack, to >= 0 ? to : objective, delay);
    }
}

// ---- The defence ----------------------------------------------------------------------------------------------
void Campaign::line(int index, const Leg& l, Mission m, int delay) {
    const Ground& g = *ground;
    std::vector<std::pair<double, int>> list;
    const int a = l.cell, b = l.end >= 0 ? l.end : l.cell;
    double dx = g.x(b) - g.x(a), dy = g.y(b) - g.y(a), len = std::max(0.5, std::hypot(dx, dy));
    for (int i : under_[size_t(index)]) {
        const Unit& u = units[size_t(i)];
        if (!u.inField() || u.held || u.state == State::Mobilising || u.state == State::Away || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress) continue;
        list.push_back({((g.x(u.cell) - g.x(a)) * dx + (g.y(u.cell) - g.y(a)) * dy) / len, i});
    }
    std::sort(list.begin(), list.end());
    for (size_t k = 0; k < list.size(); ++k) {
        double f = (double(k) + 0.5) / double(list.size());
        int c = landing(int(std::lround(g.y(a) + dy * f)) * g.w + int(std::lround(g.x(a) + dx * f)), units[size_t(list[k].second)].nation);
        send(units[size_t(list[k].second)], m, c, delay);
    }
}

void Campaign::defend(int index) {
    Hq& q = hqs[size_t(index)];
    const Ground& g = *ground;
    const uint8_t me = q.nation;
    const Nation& nation = nations[me];
    std::vector<int> mine;
    for (int i : under_[size_t(index)]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && u.state != State::Away && u.train == Rail::None && !u.held) mine.push_back(i);
    q.until = hour + 6;
    if (mine.empty()) return;
    // The staff follows its troops.
    double sx = 0, sy = 0;
    float strength = 0;
    int shaken = 0, turned = 0, beaten = 0, field = 0;
    const int rear = size_t(q.leg) < q.legs.size() ? q.legs[size_t(q.leg)].cell : -1;
    int capital = -1;
    for (auto& t : g.cities) if (t.capital && t.country == me) capital = t.cell;
    const int home = rear >= 0 ? q.legs.back().cell : capital;
    for (int i : mine) {
        const Unit& u = units[size_t(i)];
        sx += g.x(u.cell), sy += g.y(u.cell), strength += power(u, false);
        if (types[size_t(u.type)].kind == Type::Fortress) continue;
        ++field;
        shaken += u.cohesion < 560 || u.state == State::Withdrawing || u.state == State::Routed;
        beaten += u.men * 10 < u.start * 6;
        // Turned: enemies nearer to where it would have to go back to than it is itself, and not far off.
        if (home >= 0) for (auto& s : seen_[me])
            if (int d = g.apart(s.first, u.cell); d <= 13 && g.metres(s.first, home) + (d <= 6 ? 9000 : 28000) < g.metres(u.cell, home) && s.second > 60) { ++turned; break; }
    }
    q.cell = landing(int(sy / double(mine.size())) * g.w + int(sx / double(mine.size())), me);
    if (!field) return;

    // The enemy at its back as well, or an army half gone: save what can be saved over a neutral border.
    int fronts = 0;
    uint64_t sides = 0;
    for (int n : at_war_) if (enemies(me, uint8_t(n)) && side(uint8_t(n)) >= 0) sides |= 1ull << side(uint8_t(n));
    for (; sides; sides &= sides - 1) ++fronts;
    int64_t left = 0;
    for (auto& u : units) if (u.nation == me && !u.gone_()) left += u.men;
    if (fronts > 1 && left * 100 < int64_t(nation.start) * 90) {
        if (q.plan != Hq::Flee) q.plan = Hq::Flee, q.hold = hour;
        for (int i : mine) {
            Unit& u = units[size_t(i)];
            if (types[size_t(u.type)].kind == Type::Fortress) continue;
            if (u.cut > 24 && breakout(u) >= 0) continue;       // shut in: to the capital, or hold out in a town. See drill()
            if (u.mission == Mission::Refuge) continue;
            int to = refuge(u);
            if (to >= 0) send(u, Mission::Refuge, to, nation.planHours);
            else if (u.mission != Mission::Hold) send(u, Mission::Hold, u.cell, nation.planHours);
        }
        return;
    }
    // A blow at a neighbour who has gone too far: the strongest enemy group it can outmatch locally.
    if (q.plan == Hq::Strike && hour < q.hold + 72 && q.objective >= 0) {
        bool worthwhile = expected(me, q.objective, 2) > 0 && !enemies(me, g.home[size_t(q.objective)]) && turned * 2 < field && shaken * 2 < field;
        if (worthwhile) {
            float near = 0; int at_ = q.objective;
            for (auto& s : seen_[me]) if (g.apart(s.first, q.objective) <= 2 && float(s.second) > near && !enemies(me, g.home[size_t(s.first)])) near = float(s.second), at_ = s.first;
            q.objective = at_;
            for (int i : mine) if (units[size_t(i)].mission == Mission::Attack) send(units[size_t(i)], Mission::Attack, at_, 3);
            return;
        }
    }
    // A nation attacking elsewhere holds its other fronts with as little as it can: no blows there.
    bool elsewhere = false;
    for (auto& h : hqs) elsewhere |= h.nation == me && h.level == 2 && h.stance == Stance::Attack;
    const float bold = float(nation.boldness) / 100;
    float best = 0;
    int at_ = -1;
    if (q.stance == Stance::Hold && fronts == 1 && hour > 20 && !elsewhere) for (auto& s : seen_[me]) {
        if (enemies(me, g.home[size_t(s.first)]) || g.fort[size_t(s.first)] > 30) continue;             // not into the enemy's own land
        float gather = 0;
        int count = 0;
        for (int i : mine) if (const Unit& u = units[size_t(i)]; types[size_t(u.type)].kind != Type::Fortress && u.cohesion > 650 && stores(u) > 250 && g.apart(u.cell, s.first) <= 5) gather += power(u, true), ++count;
        float there = expected(me, s.first, 1) * 1.35f + 0.35f * (expected(me, s.first, 4) - expected(me, s.first, 1));
        if (count >= 2 && gather > bold * there && gather - bold * there > best) best = gather - bold * there, at_ = s.first;
    }
    if (at_ >= 0) {
        const bool fresh = q.plan != Hq::Strike || q.objective < 0 || g.apart(q.objective, at_) > 4;
        q.plan = Hq::Strike, q.objective = at_, q.hold = hour;
        for (int i : mine) if (Unit& u = units[size_t(i)]; types[size_t(u.type)].kind != Type::Fortress && u.cohesion > 650 && stores(u) > 250 && g.apart(u.cell, at_) <= 5) send(u, Mission::Attack, at_, nation.planHours / 2);
        if (fresh) say(at_, q.name + " strikes back");
        return;
    }
    // Back to the next line when too many are shaken or turned.
    if (size_t(q.leg) < q.legs.size() && (turned * 100 > field * 40 || (shaken + turned) * 100 > field * 65 || beaten * 2 > field) && hour > q.hold + 40) {
        const Leg& l = q.legs[size_t(q.leg)];
        ++q.leg, q.plan = Hq::FallBack, q.objective = l.cell, q.hold = hour;
        line(index, l, Mission::Withdraw, nation.planHours);
        say(q.cell, q.name + " falls back to " + l.name);
        return;
    }
    if (q.plan == Hq::None || q.plan == Hq::Strike) {
        q.plan = Hq::Line;
        for (int i : mine) if (Unit& u = units[size_t(i)]; u.mission == Mission::Attack || u.mission == Mission::Stand) send(u, Mission::Hold, u.cell, 3);
    }
    // A new arrival joins the line the others hold.
    if (q.leg > 0 && q.plan == Hq::FallBack && hour > q.hold + 48 && (hour - q.hold) % 24 < 6) line(index, q.legs[size_t(q.leg - 1)], Mission::Withdraw, 6);
}

// The nearest neutral border by road, for troops who will not surrender.
int Campaign::refuge(const Unit& u) const {
    const Ground& g = *ground;
    int best = -1;
    float far = 23;                                             // squares; further is hopeless, and they fight on where they are
    for (auto [c, o] : edge_) {
        if (g.home[size_t(c)] != u.nation || war(g.home[size_t(o)])) continue;
        if (float(g.apart(c, u.cell)) >= far) continue;
        float v = float(g.metres(c, u.cell)) / 8000 + (friends(u.nation, owner[size_t(c)]) ? 0.0f : 12.0f) + 0.5f * expected(u.nation, c, 3);
        if (v < far) far = v, best = c;
    }
    return best;
}

// Where a cut-off division tries to go: the capital while it holds, or the nearest land still joined to the country.
int Campaign::breakout(const Unit& u) const {
    const Ground& g = *ground;
    int best = -1;
    float far = 45;
    for (auto& t : g.cities) if (t.country == u.nation && t.people >= 80 && friends(u.nation, owner[size_t(t.cell)]) && t.cell != u.cell)
        if (float v = float(g.apart(u.cell, t.cell)) - (t.capital ? 10.0f : 0.0f) + 0.15f * expected(u.nation, t.cell, 2); v < far) far = v, best = t.cell;
    return best;
}

// ---- Drills of a division ------------------------------------------------------------------------------------
void Campaign::drill(int i) {
    Unit& u = units[size_t(i)];
    const Ground& g = *ground;
    const Nation& nation = nations[u.nation];
    const Type& t = types[size_t(u.type)];
    if (u.state == State::Withdrawing || u.state == State::Routed) { u.assault = -1; if (u.path.empty() && u.next < 0 && hostileNear(u.cell, u.nation)) { if (int c = breakout(u); c >= 0 && u.cut == 0) route(u, c, true), u.path.resize(std::min<size_t>(u.path.size(), u.path.size())); } return; }
    if (t.kind == Type::Fortress) return;

    // Cut off: hold a town with stores in it, or try to get out.
    const int town = g.city[size_t(u.cell)] >= 0 ? g.cities[size_t(g.city[size_t(u.cell)])].people : 0;
    if (u.cut >= 24 && !u.held && u.mission != Mission::Refuge && u.nation == g.home[size_t(u.cell)]) {
        if (town >= 80) { u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(); return; }
        int c = breakout(u);
        if (c >= 0 && u.mission != Mission::Attack) u.mission = Mission::Attack, u.target = c, u.path.clear();
        if (c < 0) if (int r = refuge(u); r >= 0) { u.mission = Mission::Refuge, u.target = r, u.path.clear(); return; }
    }
    if (u.wait > 0 && u.assault < 0 && u.path.empty() && u.next < 0) { if (!hostileNear(u.cell, u.nation)) return; }

    const bool attacking = u.mission == Mission::Attack, leaving = u.mission == Mission::Withdraw || u.mission == Mission::Refuge;
    if (attacking || leaving || (u.mission == Mission::Hold && hostileNear(u.cell, u.nation))) {
        // Too worn out: rest where it stands. It takes up the order again above 720.
        const bool spent = u.cohesion < 560 || u.fatigue > 880 || (stores(u) < 90 && !u.cut);
        const bool resting = u.assault < 0 && u.path.empty() && u.next < 0 && (u.cohesion < 700 || u.fatigue > 650);
        if (!leaving && (spent || resting)) { u.assault = -1, u.path.clear(); return; }
        // Enemies next to it: attack one if the odds are right, counting every neighbour under the same orders.
        int best = -1;
        float reason = 0;
        const int ahead = u.next >= 0 ? u.next : !u.path.empty() ? u.path.back() : -1;
        for (int d = 0; d < 8 && !leaving; ++d) {
            int c = g.step(u.cell, d);
            if (c < 0 || fear_[u.nation][size_t(c)] <= 0 || cost(u, u.cell, d) < 0) continue;
            if (!attacking && enemies(u.nation, g.home[size_t(c)])) continue;                 // holding does not mean crossing the border
            if (attacking && u.target >= 0 && g.apart(c, u.target) > g.apart(u.cell, u.target) + 1 && c != u.assault) continue;       // behind it: somebody else's
            float with = 0;
            for (int e = 0; e < 8; ++e) if (int q = g.step(c, e); q >= 0) for (int j : at(q)) {
                const Unit& o = units[size_t(j)];
                if (friends(u.nation, o.nation) && o.state == State::Ready && o.cohesion > 600 && (o.mission == Mission::Attack || j == i) && types[size_t(o.type)].kind != Type::Fortress) {
                    float p = power(o, true);
                    with += g.great[size_t(c)] >> e & 1 ? 0.5f * p : g.river[size_t(c)] >> e & 1 ? 0.75f * p : p;
                }
            }
            float odds = with / std::max(1.0f, worth(u.nation, c));
            // Supporting aircraft count, and a town is not stormed when it can be starved.
            if (int s = side(u.nation); s >= 0) odds *= 1 + float(zones_[size_t(zoneOf(c))].support[s]) / 150;
            float need = float(nation.boldness) / 100;
            if (!attacking) need *= u.hq >= 0 && hqs[size_t(u.hq)].plan == Hq::Line ? 2.6f : 1.8f;
            if (u.cut) need *= 0.6f;
            if (int k = g.city[size_t(c)]; k >= 0 && g.cities[size_t(k)].people >= 400) need *= u.cut == 0 && c == u.assault ? 1.2f : hour > 24 * 22 ? 0.9f : 2.0f;
            if (c == u.assault) need *= 0.7f;                   // do not break off what is going well
            if (odds < need) continue;
            float v = odds / need + (c == ahead ? 1.0f : 0.0f) + (attacking && u.target >= 0 ? 0.4f * float(g.apart(u.cell, u.target) - g.apart(c, u.target)) : 0.0f) + (c == u.assault ? 0.5f : 0.0f);
            if (v > reason) reason = v, best = c;
        }
        if (best >= 0 && u.next >= 0 && u.gone > 500) best = -1;                // finish the step first
        if (best >= 0) {
            bool really = false;                                // an old report may name an empty square: then it is just the next step
            for (int j : at(best)) really |= enemies(u.nation, units[size_t(j)].nation);
            if (really) { u.assault = best, u.next = -1, u.gone = 0; return; }
        }
        u.assault = -1;
    }
    if (!(attacking || leaving) && u.mission != Mission::Hold && u.mission != Mission::Reserve) return;
    // There already, and nobody in the way: a good division goes on to its corps' next task without being told.
    if (attacking && nation.planHours <= 8 && !u.held && u.target >= 0 && g.apart(u.cell, u.target) <= 1 && !hostileNear(u.cell, u.nation))
        for (int h = u.hq; h >= 0; h = hqs[size_t(h)].parent) {
            const Hq& q = hqs[size_t(h)];
            int next = -1;
            for (size_t k = size_t(q.leg); k < q.legs.size() && next < 0; ++k) if (enemies(u.nation, owner[size_t(q.legs[k].cell)])) next = q.legs[k].cell;
            if (next < 0) continue;
            if (next != u.target) u.target = next, u.path.clear();
            break;
        }
    if (u.target < 0 || u.target == u.cell) {
        if (u.mission == Mission::Withdraw) u.mission = Mission::Hold;
        return;
    }
    // Infantry facing an enemy it cannot beat waits for its neighbours instead of filing past him, for a day at most.
    if (attacking && !t.motorised && hostileNear(u.cell, u.nation) && u.dug < 110 && !u.cut) { u.path.clear(); return; }
    if (!u.path.empty() && hour % 12 != i % 12) return;
    if (!route(u, u.target, attacking ? t.motorised || u.cut > 0 : true, attacking ? 0 : 0) && u.next < 0 && leaving) u.mission = Mission::Hold, u.target = u.cell;
}

// ---- The nation: where the reserves go ----------------------------------------------------------------------
void Campaign::reserves() {
    const Ground& g = *ground;
    for (int n : at_war_) {
        const auto me = uint8_t(n);
        if (nations[me].fallen) continue;
        // Divisions under an army group, or nobody, join the army that most needs them.
        std::vector<int> armies;
        for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == me && hqs[h].level == 2 && hqs[h].cell >= 0 && hqs[h].stance != Stance::Stand) armies.push_back(int(h));
        if (armies.empty()) continue;
        int moved = 0;
        for (size_t i = 0; i < units.size(); ++i) {
            Unit& u = units[i];
            if (u.nation != me || !u.inField() || u.state != State::Ready || u.held || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress) continue;
            if (u.hq >= 0 && hqs[size_t(u.hq)].level < 3) continue;
            if (hour < 26) continue;
            int best = -1;
            float need = -1e9f;
            for (int h : armies) {
                if (hqs[size_t(h)].stance == Stance::Hold && u.hq >= 0 && hqs[size_t(u.hq)].stance == Stance::Attack) continue;
                float own = 1, there = expected(me, hqs[size_t(h)].cell, 12);
                for (int j : under_[size_t(h)]) own += power(units[size_t(j)], false);
                float v = there / own * 30 - float(g.apart(u.cell, hqs[size_t(h)].cell));
                if (v > need) need = v, best = h;
            }
            if (best >= 0) {
                u.hq = int16_t(best);
                int to = hqs[size_t(best)].cell;
                if (g.apart(u.cell, to) > 14 && moved < 4 && entrain(int(i), to)) ++moved;
            }
        }
        // Groups the armies have left behind them: the nearest free divisions are told off to deal with each.
        bool attacks = false;
        for (int h : armies) attacks |= hqs[size_t(h)].stance == Stance::Attack;
        if (attacks && hour > 24 * 6) {
            std::vector<std::pair<int, int>> dealt;             // square, strength already sent
            for (auto& u : units) if (u.nation == me && u.inField() && hour < u.detached && u.target >= 0) dealt.push_back({u.target, int(power(u, true) * 10)});
            for (auto [c, p] : std::vector<std::pair<int, int>>(seen_[me])) {
                if (enemies(me, soviet_) || (g.pact[size_t(c)] && soviet_ && nations[soviet_].foes)) continue;
                int around = 0, sent = 0;
                for (int d = 0; d < 8; ++d) { int e = std::clamp(g.y(c) + 5 * kDy[d], 0, g.h - 1) * g.w + std::clamp(g.x(c) + 5 * kDx[d], 0, g.w - 1); around += !g.land[size_t(e)] || !enemies(me, owner[size_t(e)]); }
                if (around < 6) continue;
                for (auto& q : dealt) if (g.apart(q.first, c) <= 4) sent += q.second;
                const float need = 13.0f * worth(me, c) + 5 * expected(me, c, 3) + 60;
                for (int k = 0; k < 4 && float(sent) < need; ++k) {
                    int best = -1;
                    float near = 26;
                    for (size_t i = 0; i < units.size(); ++i) {
                        const Unit& u = units[i];
                        if (u.nation != me || !u.inField() || u.state != State::Ready || u.held || hour < u.detached || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress || u.cohesion < 700) continue;
                        if (u.hq >= 0 && hqs[size_t(u.hq)].stance == Stance::Hold) continue;
                        float v = float(g.apart(u.cell, c)) + (types[size_t(u.type)].motorised ? 8.0f : 0.0f) + (hostileNear(u.cell, me) && g.apart(u.cell, c) > 2 ? 9.0f : 0.0f);
                        if (v < near) near = v, best = int(i);
                    }
                    if (best < 0) break;
                    Unit& u = units[size_t(best)];
                    u.detached = hour + 96, sent += int(power(u, true) * 10);
                    send(u, Mission::Attack, c, 4);
                    dealt.push_back({c, 0});
                }
            }
        }
        // When one front is as good as won, infantry goes to the other by rail: at most three divisions a day.
        std::vector<int> quiet, needy;
        float beaten = 0;
        for (int h : armies) (hqs[size_t(h)].stance == Stance::Attack ? quiet : needy).push_back(h);
        if (quiet.empty() || needy.empty() || hour < 24 * 12) continue;
        for (int h : quiet) beaten = std::max(beaten, expected(me, hqs[size_t(h)].cell, 15));
        float own = 0;
        for (int h : quiet) for (int j : under_[size_t(h)]) own += power(units[size_t(j)], true);
        if (own < 4 * beaten || own < 60) continue;
        int sent = 0;
        for (int h : quiet) for (int j : under_[size_t(h)]) {
            Unit& u = units[size_t(j)];
            if (sent >= 3) break;
            if (!u.inField() || u.state != State::Ready || u.held || hour < u.detached || u.train != Rail::None || hostileNear(u.cell, me) || expected(me, u.cell, 5) > 5 || haul[size_t(u.cell)] < 0 || haul[size_t(u.cell)] > 60) continue;
            int to = -1;
            size_t least = 1000;
            for (int k : needy) if (under_[size_t(k)].size() < least) least = under_[size_t(k)].size(), to = k;
            if (to < 0 || !entrain(j, hqs[size_t(to)].cell)) continue;
            u.hq = int16_t(to), ++sent;
            say(u.cell, u.name + " leaves by rail for " + hqs[size_t(to)].name);
        }
    }
}
}  // namespace campaign
