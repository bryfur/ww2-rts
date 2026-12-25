// What the headquarters make of what they know. Armies weigh a handful of plans against each other with a quick estimate of
// the forces they know about; corps spread them over their divisions; divisions follow drills. What a player lays down
// for a headquarters (Directive), or picks from its options, runs through the same code as its staff's own plans.
#include "campaign.hpp"
#include "states/phrase.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {

// An order goes out. It is done when it arrives, not before; until then the troops go on with the old one.
void Campaign::send(Unit& u, Mission m, int cell, int delay, bool his) {
    if (cell < 0) return;
    if (!his && !splits.empty() && (m == Mission::Attack || m == Mission::Reserve) && (cell = asFar(u, cell)) < 0) return;       // a column of volunteers has no train
    if (u.nextTarget >= 0 && u.nextMission == m && u.nextTarget == cell) { u.nextTold = his; return; }        // on its way already
    if (u.mission == m && u.target == cell && (u.told || !his)) { u.told = his, u.nextTarget = -1; return; }  // as you were. By the player's word it counts only when that has arrived
    // Small changes reach the troops quickly: to the plan running now, or to the order that is still on its way.
    if (u.nextTarget < 0 && u.mission == m && u.target >= 0 && ground->apart(u.target, cell) <= 2) delay = delay / 3;
    if (u.nextTarget >= 0 && u.nextMission == m && ground->apart(u.nextTarget, cell) <= 3) delay = std::min<int>(delay, u.nextIn);
    u.nextMission = m, u.nextTarget = cell, u.nextIn = int16_t(std::max(0, delay)), u.nextTold = his;
}

void Campaign::command() {
    roadsAt_ = -1;
    auto deliver = [&] {
        for (Unit& u : units) if (u.nextTarget >= 0 && u.nextIn <= 0 && !u.gone_() && u.train == Rail::None && (companies || u.state != State::Away)) {
            if (u.mission != u.nextMission || u.target != u.nextTarget) u.path.clear(), u.assault = u.nextMission == Mission::Attack ? u.assault : -1;
            // Whoever is sent elsewhere by the player ends the attack he is in. If that enemy bars his way there, he will meet him again.
            if ((u.told || u.nextTold) && u.assault >= 0 && u.target != u.nextTarget && ground->apart(u.assault, u.nextTarget) > 1) u.assault = -1;
            if ((u.target != u.nextTarget && !u.goes) || !u.told) u.waited = 0;             // one who goes with an attack is given another place every few hours: it is the same wait
            u.told = u.nextTold;
            u.mission = u.nextMission, u.target = u.nextTarget, u.nextTarget = -1, u.reason = Reason::None;
        }
    };
    for (Unit& u : units) if (u.nextTarget >= 0 && u.nextIn > 0) --u.nextIn;
    deliver();
    if (player) astray();
    for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& q = hqs[h];
        if (q.orderIn > 0) --q.orderIn;
        if (q.orderIn == 0) arriveOrder(int(h));
        if (painted(q)) continue;                               // a front the player has given it: front.cpp, also in peace
        if (striking(q)) {                                      // its attack: strikes(). While it does not go the army holds what it has
            if (q.phase != Hq::Gathers && q.phase != Hq::Goes && hour >= q.until && size_t(h) < under_.size() && !under_[h].empty() && !nations[q.nation].fallen) await(int(h));
            continue;
        }
        if (!war(q.nation) || q.level > 2 || nations[q.nation].fallen) continue;
        if (q.level == 1 && !apart(int(h))) {                          // a corps under an army is that army's business, unless the player took it
            bool army = false;
            for (int p = q.parent; p >= 0; p = hqs[size_t(p)].parent) army |= hqs[size_t(p)].level == 2;
            if (army) continue;
        }
        if (hour < q.until || under_[h].empty()) continue;
        bool foe = false;                                       // nobody left to fight: stand down
        for (int n : at_war_) foe |= enemies(q.nation, uint8_t(n)) && !nations[size_t(n)].fallen;
        if (!foe) {
            if (q.plan != Hq::Line) for (int i : under_[h]) if (Unit& u = units[size_t(i)]; !u.held && u.inField()) u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(), u.nextTarget = -1;
            q.plan = Hq::Line, q.objective = -1, q.until = hour + 24, q.options.clear();
            if (waits && q.nation == player) q.leave = Hq::Unsaid, q.wants = Hq::Nothing, q.asked = q.since = -1, q.chosen = {};
            continue;
        }
        const bool course = waits && q.nation == player && !q.runs && q.leave == Hq::ByCourse;
        if (idles(int(h))) await(int(h));                       // waits.cpp: his armies wait for his orders
        else if (course ? q.chosen.plan == Hq::Drive || q.chosen.plan == Hq::Trap || q.chosen.plan == Hq::Broad || q.chosen.plan == Hq::Halt : q.stance == Stance::Attack || q.stance == Stance::Demonstrate) attack(int(h));
        else defend(int(h));
    }
    fronts(), strikes();
    if (hour % 24 == 2) reserves();
    if (hour % 6 == 5) guards();
    deliver();                                                  // orders without delay, on the first morning
    // In peace there is nothing to weigh: whoever has been sent somewhere looks for the road and goes.
    for (Unit& u : units) if (!war(u.nation) && u.inField() && u.train == Rail::None && u.state != State::Mobilising && u.mission != Mission::Stand && u.target >= 0) {
        if (u.target == u.cell) { if (u.mission != Mission::Reserve) u.mission = Mission::Hold; continue; }
        if (u.path.empty() && u.next < 0 && !route(u, u.target, false)) u.target = u.path.empty() ? u.cell : u.path.front();
    }
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (war(u.nation) && u.inField() && u.train == Rail::None && u.state != State::Mobilising && (companies || u.state != State::Away) && ((hour + int(i)) % 3 == 0 || (u.goes && u.mission == Mission::Attack && u.reason != Reason::Neighbours && u.path.empty() && u.next < 0 && u.assault < 0 && u.target != u.cell))) drill(int(i));       // who goes with an attack is given his next place every few hours, and does not stand about before he looks for the road
    }
}

// ---- The attack: an army picks a plan ------------------------------------------------------------------------
bool Campaign::beyond(uint8_t n, int c) const { return ground->pact[size_t(c)] && soviet_ && n != soviet_ && nations[soviet_].foes && !enemies(n, soviet_); }

// Between the boundaries, or none are given. They are lines in the direction of the attack: ours is right of `left` and left of `right`.
bool Campaign::within(const Directive& d, int cell) const {
    const Ground& g = *ground;
    auto side = [&](const std::vector<int32_t>& l) {            // > 0: left of it
        double best = 1e18, s = 0;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            double ax = g.x(l[i]), ay = g.y(l[i]), dx = g.x(l[i + 1]) - ax, dy = g.y(l[i + 1]) - ay, px = g.x(cell) - ax, py = g.y(cell) - ay;
            double t = std::clamp((px * dx + py * dy) / std::max(0.01, dx * dx + dy * dy), 0.0, 1.0), ex = px - t * dx, ey = py - t * dy;
            if (double e = ex * ex + ey * ey; e < best) best = e, s = dx * py - dy * px;
        }
        return s;
    };
    return (d.left.size() < 2 || side(d.left) <= 0) && (d.right.size() < 2 || side(d.right) >= 0);
}

// Where the army is: the middle of its divisions, not their mean, which a few still marching up from home would drag far
// behind the front. Its strength for a plan is what stands within two or three days of that; what is told off to clear up
// behind the front still counts, since it comes back, but gets no orders here.
Campaign::Force Campaign::gather(int index) const {
    const Ground& g = *ground;
    Force f;
    const Hq& q = hqs[size_t(index)];
    std::vector<int> all;
    for (int i : under_[size_t(index)]) {
        const Unit& u = units[size_t(i)];
        if (!u.inField() || u.held || u.state == State::Mobilising || (u.state == State::Away && !companies) || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress || types[size_t(u.type)].local) continue;
        if (u.hq != index && u.hq >= 0 && apart(u.hq)) continue;                        // the player leads that corps himself
        if (toldOff(q) && !u.goes) continue;                    // holds the front they have come from
        all.push_back(i);
        if (hour >= u.detached) f.units.push_back(i);
    }
    f.cell = q.cell;
    if (all.empty()) return f;
    auto middle = [&](auto at) {
        std::vector<std::pair<int, float>> v;
        float sum = 0, half = 0;
        for (int i : all) { float p = power(units[size_t(i)], true) + 0.1f; v.push_back({at(units[size_t(i)].cell), p}), sum += p; }
        std::sort(v.begin(), v.end());
        for (auto& [x, p] : v) if ((half += p) * 2 >= sum) return x;
        return v.back().first;
    };
    f.cell = landing(middle([&](int c) { return g.y(c); }) * g.w + middle([&](int c) { return g.x(c); }), q.nation);
    if (f.cell < 0) f.cell = units[size_t(all[0])].cell;
    int n = 0;
    for (int i : all) {
        const Unit& u = units[size_t(i)];
        if (g.apart(u.cell, f.cell) > 14) continue;
        const float p = power(u, true);
        f.strength += p, f.supply += float(stores(u)), f.cohesion += float(u.cohesion), ++n;
        if (types[size_t(u.type)].motorised) f.fast += p;
    }
    f.supply /= float(std::max(1, n)), f.cohesion /= float(std::max(1, n)), f.strength = std::max(f.strength, 1.0f);
    return f;
}

// The courses open to it, scored, best first.
constexpr float kSticks = 58;                                   // per cent of its dry pace below which an army that attacks thinks of waiting. Ours
constexpr int kWaits = 45;                                      // days for which it would. Ours
constexpr int kFront = 12;                                      // squares, 96 km: what a division sent at an enemy reaches in some days

// Staffs of a country know what the others are about. A place is provided for when armies nearer to it, or on their way to it for
// longer, bring three times what is known to stand there: a fourth army in the same streets would only be in the way.
bool Campaign::provided(int index, int cell) const {
    const Hq& q = hqs[size_t(index)];
    const int mine = q.cell >= 0 ? ground->apart(q.cell, cell) : 99;
    float there = 0;
    for (size_t h = 0; h < hqs.size(); ++h) {
        const Hq& o = hqs[h];
        if (int(h) == index || o.level != 2 || o.nation != q.nation || o.objective < 0 || o.cell < 0 || ground->apart(o.objective, cell) > 2 || (o.stance != Stance::Attack)) continue;
        const int far = ground->apart(o.cell, cell);
        if (far > mine || (far == mine && int(h) > index)) continue;
        for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && u.target >= 0 && ground->apart(u.target, cell) <= 4) there += power(u, true);
    }
    return there > 3 * (expected(q.nation, cell, 2) + 0.4f * worth(q.nation, cell)) + 20;
}

std::vector<Hq::Option> Campaign::options(int index, const Force& f) const {
    const Ground& g = *ground;
    const Hq& q = hqs[size_t(index)];
    const uint8_t me = q.nation;
    std::vector<Hq::Option> out;
    std::vector<float> score;
    auto add = [&](Hq::Plan p, int cell, float s, float chance, float days, std::string name) {
        Hq::Option o;
        o.name = std::move(name), o.plan = p, o.objective = cell, o.chance = int16_t(std::clamp(int(chance * 100), 0, 99)), o.days = int16_t(std::ceil(days));
        out.push_back(std::move(o)), score.push_back(s);
    };
    auto chance = [&](int cell) {                               // strength against what is known on the way and at the end
        float against = 0;
        for (int s = 1; s <= 4; ++s) {
            int c = (g.y(f.cell) + (g.y(cell) - g.y(f.cell)) * s / 4) * g.w + g.x(f.cell) + (g.x(cell) - g.x(f.cell)) * s / 4;
            float e = expected(me, c, 2);
            against = std::max(against, s == 4 ? e + 0.4f * worth(me, cell) : e);
        }
        return f.strength / (f.strength + 1.3f * against + 3);
    };
    float gets = 0, all_ = 0;                                   // per cent of its usual pace, on the ground of today
    for (int i : f.units) { const Unit& u = units[size_t(i)]; const float k = power(u, true) + 0.1f; gets += k * float(pace(u, u.cell)), all_ += k; }
    gets = all_ > 0 ? gets / all_ : 100;
    const float daily = (f.fast > f.strength * 0.3f ? 4.5f : 3.0f) * std::max(0.15f, gets / 100);        // squares a day, fighting included
    int leg = q.leg;
    while (size_t(leg) < q.legs.size() && (!enemies(me, owner[size_t(q.legs[size_t(leg)].cell)]) || (!q.runs && provided(index, q.legs[size_t(leg)].cell)))) ++leg;
    int goal = size_t(leg) < q.legs.size() && (q.runs || !beyond(me, q.legs[size_t(leg)].cell)) ? q.legs[size_t(leg)].cell : -1;
    const bool planned = goal >= 0;                             // what the whole army prepared for all summer weighs more
    if (goal < 0 && !(q.runs && q.running.objective >= 0)) {      // the plan it started with is used up: the nearest great thing left
        float best = -1e9f;
        for (size_t k = 0; k < g.cities.size(); ++k) {
            const City& t = g.cities[k];
            if (t.people < 30 || !meant(q, t.cell) || !enemies(me, owner[size_t(t.cell)]) || beyond(me, t.cell) || !g.byLand(f.cell, t.cell) || provided(index, t.cell)) continue;      // over the sea nobody marches: whole army groups stood at Calais on their way to London
            float v = std::min(70.0f, 10 + float(t.people) / 12) + (t.capital ? 25.0f : 0.0f) - 1.6f * float(g.apart(f.cell, t.cell));
            if (v > best) best = v, goal = t.cell;
        }
        if (best < -90) goal = -1;
    }
    if (goal >= 0) {
        int k = g.city[size_t(goal)];
        float value = 55 + (k >= 0 ? std::min(35.0f, float(g.cities[size_t(k)].people) / 25) + (g.cities[size_t(k)].capital ? 20.0f : 0.0f) : 0.0f), p = chance(goal), days = float(g.apart(f.cell, goal)) / daily;
        add(Hq::Drive, goal, (value + (planned ? 25.0f : 0.0f)) * p - 0.8f * days, p, days, phrase::towards(place(goal)));
    }
    const float facing = f.strength / (f.strength + 1.5f * expected(me, f.cell, 6) + 3);
    // With no enemy known within a day or two there is no front to press on along: then it rests, and leaves the roads to others.
    if (expected(me, f.cell, kFront) > 0) add(Hq::Broad, -1, 22 + 25 * facing, facing, 0, "Attack along the whole front");
    // Where its columns stick it waits, if frost or dry roads can be expected within weeks: every day in deep mud costs supplies and horses, and gains a few kilometres.
    const int carries = gets < kSticks && !f.units.empty() ? ready(f.cell, units[size_t(f.units[0])], 75, kWaits) : 0;
    const float most = persons ? 1 - 0.1f * float(dial(index, Dial::Risk)) : 1.0f;         // a careful man rests sooner: people.cpp
    const float rest = f.supply < 260 * most || f.cohesion < 560 * most ? 82 - f.supply / 20 - f.cohesion / 40 : 8, waits_ = carries > 0 ? 20 + 1.3f * (kSticks - gets) : 0;
    add(Hq::Halt, f.cell, std::max(rest, waits_), 0.99f, waits_ > rest ? float(carries) : 1.0f, waits_ > rest ? "Wait until the ground carries" : "Rest and bring up supplies");
    // Pockets to close: for the strongest groups of enemies it knows of, the square on their way home.
    std::vector<std::pair<float, int>> groups;
    for (auto& s : seen_[me]) if (g.apart(s.first, f.cell) <= 20 && meant(q, s.first) && !beyond(me, s.first) && g.byLand(s.first, f.cell) && within(q.runs ? q.running : Directive{}, s.first)) groups.push_back({-expected(me, s.first, 3), s.first});
    std::sort(groups.begin(), groups.end());
    std::vector<int> used;
    if (!(q.runs && q.running.objective >= 0)) for (auto& [w, c] : groups) {              // the player named an objective: no detours
        bool same = false;
        for (int o : used) same |= g.apart(o, c) <= 4;
        if (same) continue;
        used.push_back(c);
        if (used.size() > 3) break;
        // Home is where their railways lead; from outside, the capital is a fair guess, or simply away from us.
        double ax = g.x(c) - g.x(f.cell), ay = g.y(c) - g.y(f.cell);
        for (auto& t : g.cities) if (t.capital && enemies(me, country(t)) && enemies(me, owner[size_t(t.cell)])) {
            double cx = g.x(t.cell) - g.x(c), cy = g.y(t.cell) - g.y(c), l = std::hypot(cx, cy);
            if (l > 2) ax = ax / (std::hypot(ax, ay) + 0.1) + 1.4 * cx / l, ay = ay / (std::hypot(ax, ay) + 0.1) + 1.4 * cy / l;
        }
        double l = std::hypot(ax, ay);
        if (l < 0.1) continue;
        int bx = g.x(c) + int(std::lround(ax / l * 4)), by = g.y(c) + int(std::lround(ay / l * 4));
        if (bx < 0 || by < 0 || bx >= g.w || by >= g.h) continue;
        int back = landing(by * g.w + bx, me);
        if (back < 0 || beyond(me, back)) continue;
        int around = 0;                                         // already shut in: go for the troops themselves
        for (int d = 0; d < 8; ++d) { int e = std::clamp(g.y(c) + 3 * kDy[d], 0, g.h - 1) * g.w + std::clamp(g.x(c) + 3 * kDx[d], 0, g.w - 1); around += !enemies(me, owner[size_t(e)]); }
        if (around >= 6) back = c;
        float caught = -w, there = expected(me, back, 1);
        float p = f.strength / (f.strength + caught + 1.5f * there + 3), days = float(g.apart(f.cell, back)) / ((f.fast > 0 ? 5.0f : 3.0f) * std::max(0.15f, gets / 100));
        add(Hq::Trap, back, std::min(110.0f, 18 + caught * 0.9f) * p * (0.55f + 0.45f * std::min(1.0f, f.fast / (0.25f * f.strength + 1))) - 4.0f * days, p, days,
            (around >= 6 ? "Destroy the pocket " : "Cut off the enemy ") + std::string(place(c).find(' ') == std::string::npos ? "at " : "") + place(c));
    }
    // The staff's judgement is not perfect, and it does not drop a running plan lightly.
    std::vector<size_t> rank;
    for (size_t k = 0; k < out.size(); ++k) {
        score[k] += 8 * (unit(index, 61, int(k)) - 0.5f);
        if (persons) score[k] += leaning(index, out[k].plan, f.fast > f.strength * 0.3f);
        if (out[k].plan == q.plan && (out[k].objective < 0 || q.objective < 0 || g.apart(out[k].objective, q.objective) <= 3)) score[k] += 12;
        out[k].score = int16_t(std::clamp(score[k], -999.0f, 999.0f)), rank.push_back(k);
    }
    std::stable_sort(rank.begin(), rank.end(), [&](size_t a, size_t b) { return score[a] > score[b]; });
    std::vector<Hq::Option> best;
    for (size_t k : rank) best.push_back(std::move(out[k])), share(index, f, best.back(), false, best.size() > 1);       // of those that are not the first only the arrows
    return best;
}

// Shares a course out: corps by corps, side by side along the way. Loose divisions join the nearest corps. The arrows say
// where each corps goes; when they are given, by a player who has changed them, they are kept.
std::vector<Campaign::Task> Campaign::share(int index, const Force& f, Hq::Option& o, bool given, bool drawn) const {
    const Ground& g = *ground;
    const Hq& q = hqs[size_t(index)];
    const uint8_t me = q.nation;
    const Directive bounds = q.runs ? q.running : Directive{};
    std::vector<Task> tasks;
    struct Group { int hq; std::vector<int> units; double x = 0, y = 0; float power = 0, fast = 0; };
    std::vector<Group> groups;
    auto group = [&](int hq) -> Group& { for (auto& k : groups) if (k.hq == hq) return k; groups.push_back({hq, {}}); return groups.back(); };
    std::vector<int> loose;
    for (int i : f.units) {
        const Unit& u = units[size_t(i)];
        if (u.hq == index || u.hq < 0) { loose.push_back(i); continue; }
        Group& k = group(u.hq);
        float p = power(u, true);
        k.units.push_back(i), k.x += g.x(u.cell) * double(p), k.y += g.y(u.cell) * double(p), k.power += p;
        if (types[size_t(u.type)].motorised) k.fast += p;
    }
    for (auto& k : groups) k.x /= std::max(0.01f, k.power), k.y /= std::max(0.01f, k.power);
    if (groups.empty()) groups.push_back({index, loose, double(g.x(f.cell)), double(g.y(f.cell)), f.strength, f.fast});
    else for (int i : loose) {
        Group* to = &groups[0];
        double best = 1e18;
        for (auto& k : groups) if (double d = std::hypot(k.x - g.x(units[size_t(i)].cell), k.y - g.y(units[size_t(i)].cell)) + double(k.units.size()) * 2; d < best) best = d, to = &k;
        to->units.push_back(i);
    }
    std::vector<Hq::Arrow> old = std::move(o.arrows);
    o.arrows.clear();
    auto from = [&](const Group& k) { return std::clamp(int(k.y), 0, g.h - 1) * g.w + std::clamp(int(k.x), 0, g.w - 1); };
    if (o.plan == Hq::Halt) {
        for (int i : f.units) tasks.push_back({i, Mission::Hold, units[size_t(i)].cell});
        for (auto& k : groups) o.arrows.push_back({k.hq, from(k), from(k)});
        return tasks;
    }
    // What has been sent against each enemy square it knows of, by other armies too: three times his strength is enough.
    std::vector<uint8_t> ours(units.size());
    for (int i : f.units) ours[size_t(i)] = 1;
    std::vector<float> sent(seen_[me].size());
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; !ours[i] && friends(me, u.nation) && u.inField() && u.mission == Mission::Attack && u.target >= 0)
        for (size_t k = 0; k < sent.size(); ++k) if (g.apart(u.target, seen_[me][k].first) <= 1) sent[k] += power(u, true);
    auto free = [&](size_t j) { const auto& s = seen_[me][j]; return !beyond(me, s.first) && meant(q, s.first) && g.byLand(s.first, f.cell) && within(bounds, s.first) && sent[j] < 3 * worth(me, s.first) + 10; };
    if (o.plan == Hq::Broad) {                                  // everybody against what is in front of him
        for (auto& k : groups) {
            double tx = 0, ty = 0; int n = 0;
            for (int i : k.units) {
                const Unit& u = units[size_t(i)];
                int to = -1;
                float best = 1e9f;
                size_t whom = 0;
                for (size_t j = 0; j < sent.size(); ++j) if (auto& s = seen_[me][j]; free(j) || (given && !beyond(me, s.first) && within(bounds, s.first))) if (float d = float(g.apart(u.cell, s.first)) + 0.2f * float(s.second) / 10; d < best && d < kFront) best = d, to = s.first, whom = j;
                if (to >= 0) sent[whom] += power(u, true);
                if (given) for (auto& a : old) if (a.hq == k.hq && a.to >= 0) to = a.to;
                if (to < 0) for (auto& l : q.legs) if (to < 0 && enemies(me, owner[size_t(l.cell)]) && !beyond(me, l.cell) && !provided(index, l.cell)) to = l.cell;
                if (to < 0) { tasks.push_back({i, Mission::Hold, u.cell}); continue; }                // nobody before him: he rests where he is
                if (to >= 0) tasks.push_back({i, Mission::Attack, to}), tx += g.x(to), ty += g.y(to), ++n;
            }
            if (n) o.arrows.push_back({k.hq, from(k), landing(int(ty / n) * g.w + int(tx / n), me)});
        }
        return tasks;
    }
    // Across the axis, from its left to its right.
    double ax = g.x(o.objective) - g.x(f.cell), ay = g.y(o.objective) - g.y(f.cell), l = std::max(0.5, std::hypot(ax, ay));
    std::sort(groups.begin(), groups.end(), [&](const Group& a, const Group& b) { double u = (a.x * ay - a.y * ax) / l, v = (b.x * ay - b.y * ax) / l; return u != v ? u < v : a.hq < b.hq; });
    size_t middle = 0;
    for (size_t k = 0; k < groups.size(); ++k) if (groups[k].fast + 0.2f * groups[k].power > groups[middle].fast + 0.2f * groups[middle].power) middle = k;
    int lane = 0;
    for (size_t k = 0; k < middle; ++k) lane -= int(groups[k].units.size());
    for (size_t k = 0; k < groups.size(); ++k) {
        Group& r = groups[k];
        int to = o.objective;
        bool own = false;
        if (r.hq >= 0 && r.hq != index && !q.runs) {            // a task of its own in the intention
            const Hq& c = hqs[size_t(r.hq)];
            for (size_t j = size_t(c.leg); j < c.legs.size() && !own; ++j) if (enemies(me, owner[size_t(c.legs[j].cell)])) { if (beyond(me, c.legs[j].cell)) break; to = c.legs[j].cell, own = true; }
            if (!own && !drawn && size_t(c.leg) >= c.legs.size() && !c.legs.empty() && r.fast >= 0.4f * r.power) {
                const int next = onwards(c, landing(from(r), me), r.power, o.objective);         // answer.cpp
                if (next < 0) {
                    for (int i : r.units) tasks.push_back({i, Mission::Hold, units[size_t(i)].cell});
                    o.arrows.push_back({r.hq, from(r), from(r)}), lane += int(r.units.size());
                    continue;
                }
                to = next, own = next != o.objective;
            }
        }
        if (o.plan == Hq::Trap && !own && r.fast < 0.4f * r.power) {      // infantry presses from the front while the others go round
            float best = 1e9f;
            for (auto& s : seen_[me]) if (g.apart(s.first, o.objective) <= 9 && within(bounds, s.first)) if (float d = float(std::hypot(r.x - g.x(s.first), r.y - g.y(s.first))); d < best) best = d, to = s.first;
        }
        // Infantry whose own goals lie behind the motorised corps by now does not march past an enemy to a far one: first the strongest
        // group within a few days before it. Pockets are closed by the fast troops and emptied by those who follow.
        if (!own && !q.runs && r.hq >= 0 && r.hq != index && !hqs[size_t(r.hq)].legs.empty() && r.fast < 0.4f * r.power) {
            float best = 0;
            size_t whom = 0;
            for (size_t j = 0; j < sent.size(); ++j) if (auto& s = seen_[me][j]; free(j)) {
                const float d = float(std::hypot(r.x - g.x(s.first), r.y - g.y(s.first)));
                if (d > float(kFront)) continue;
                if (float v = float(s.second) / 10 + 8 - 1.2f * d; v > best) best = v, to = s.first, own = true, whom = j;
            }
            if (best > 0) sent[whom] += r.power;
        }
        if (given) for (auto& a : old) if (a.hq == r.hq && a.to >= 0 && (!waits || q.nation != player || enemies(me, owner[size_t(a.to)]))) to = a.to, own = true;      // one that has its place goes on with its army
        o.arrows.push_back({r.hq, from(r), to});
        corps(r.units, to, own ? 0 : lane, bounds, tasks);
        lane += int(r.units.size());
    }
    return tasks;
}

// Divisions side by side, 8 to 16 km apart, closing in on the last stretch.
void Campaign::corps(const std::vector<int>& list, int objective, int lane, const Directive& bounds, std::vector<Task>& out) const {
    const Ground& g = *ground;
    double cx = 0, cy = 0;
    for (int i : list) cx += g.x(units[size_t(i)].cell), cy += g.y(units[size_t(i)].cell);
    cx /= double(list.size()), cy /= double(list.size());
    double ax = g.x(objective) - cx, ay = g.y(objective) - cy, l = std::max(0.5, std::hypot(ax, ay));
    std::vector<std::pair<double, int>> across;
    for (int i : list) across.push_back({(g.x(units[size_t(i)].cell) * ay - g.y(units[size_t(i)].cell) * ax) / l, i});
    std::sort(across.begin(), across.end());
    // Three divisions fill a square, so even at the end they stand side by side.
    const double close = std::max(across.size() > 3 ? 0.35 : 0.0, std::clamp((l - 3) / 8, 0.0, 1.0));
    for (size_t k = 0; k < across.size(); ++k) {
        const Unit& u = units[size_t(across[k].second)];
        if (u.cut > 24) continue;
        double off = (double(k) - double(across.size() - 1) / 2 + lane) * 1.3 * close;
        off = std::clamp(off, -6.0, 6.0);
        int to = -1;
        for (int tries = 0; tries < 8 && to < 0; ++tries, off *= 0.7) {                  // pulled in until it lies between the boundaries
            int x = std::clamp(int(std::lround(g.x(objective) + ay / l * off)), 0, g.w - 1), y = std::clamp(int(std::lround(g.y(objective) - ax / l * off)), 0, g.h - 1);
            to = landing(y * g.w + x, u.nation);
            if (to >= 0 && !within(bounds, to)) to = -1;
        }
        out.push_back({across[k].second, Mission::Attack, to >= 0 ? to : objective});
    }
}

// Whoever stands near takes a step over the border and stops there.
void Campaign::demonstrate(int index, const std::vector<int>& mine) {
    Hq& q = hqs[size_t(index)];
    const Ground& g = *ground;
    const uint8_t me = q.nation;
    const Nation& nation = nations[me];
    int to = -1;
    for (auto& l : q.legs) if (to < 0 && enemies(me, law[size_t(l.cell)])) to = l.cell;
    // It is made to help an ally, and lasts as long as he fights for his land: they go home when he has fallen. One who only declared war before we did needs no relief.
    Nations pressed;
    for (int c : g.landCells) if (const uint8_t n = law[size_t(c)]; !pressed.has(n) && enemies(n, owner[size_t(c)])) pressed.add(n);
    bool ally = false;
    for (int n : at_war_) ally |= n != me && pressed.has(n) && friends(me, uint8_t(n)) && !nations[size_t(n)].fallen && nations[size_t(n)].warSince < nation.warSince;
    const bool now = to >= 0 && ally && hour > nation.warSince + 72;
    if (!now && hour > nation.warSince + 72) {                  // it is over: they go home, and then this army holds like any other
        // What they leave goes back to its owner, but not where somebody else of ours is about something.
        auto ours = [&](int c) { return std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.inField() && friends(me, u.nation) && std::find(mine.begin(), mine.end(), int(&u - units.data())) == mine.end() && types[size_t(u.type)].kind != Type::Fortress && enemies(me, law[size_t(u.cell)]) && g.apart(u.cell, c) <= 5; }); };
        if (to >= 0) for (int c : g.landCells) if (g.apart(c, to) <= 5 && owner[size_t(c)] == me && enemies(me, law[size_t(c)]) && at(c).empty() && !ours(c)) take(c, law[size_t(c)]);
        if (std::none_of(mine.begin(), mine.end(), [&](int i) { return units[size_t(i)].cut == 0 && enemies(me, law[size_t(units[size_t(i)].cell)]); })) {
            for (size_t h = 0; h < hqs.size(); ++h) if (Hq& k = hqs[h]; int(h) == index || (k.parent == index && k.stance == Stance::Demonstrate && !k.runs)) k.stance = Stance::Hold, k.legs.clear(), k.leg = 0, k.plan = Hq::Line, k.objective = -1, k.options.clear(), k.until = hour;
            if (waits && me == player && q.leave == Hq::ByStaff) q.leave = Hq::Unsaid, come(index, Hq::Reached, q.name + " has finished its task for our ally and is back on our side of the border.");
        }
    }
    const bool dear = shown(index);                             // what it has taken it keeps while the ally fights, but it goes no further
    q.plan = now ? Hq::Broad : Hq::Line, q.objective = now ? to : -1;
    std::map<int, int> come;                                    // whom we have sent home, by square
    for (int i : mine) {
        Unit& u = units[size_t(i)];
        if (now && g.apart(u.cell, to) <= 4) send(u, u.cell == to || dear ? Mission::Hold : Mission::Attack, dear ? u.cell : to, nation.planHours);
        else if ((u.mission != Mission::Hold && q.stance == Stance::Demonstrate) || enemies(me, law[size_t(u.cell)])) {
            int back = u.cell;                                  // to the nearest square of our own with room on it, however deep it stands
            if (enemies(me, law[size_t(back)])) { double near = 1e18; for (int c : g.landCells) if (friends(me, law[size_t(c)]) && friends(me, owner[size_t(c)]) && int(at(c).size()) + come[c] < 3) if (const double d = g.metres(c, u.cell); d < near) near = d, back = c; ++come[back]; }
            send(u, Mission::Withdraw, back, nation.planHours);
        }
    }
}

// Every division gets a square of its own, or shares one with two others: three fill it. Several corps with one objective, or
// several armies, would otherwise all be sent to the same crossroads. Whoever is too many goes beside it, on his own side.
void Campaign::spread(std::vector<Task>& tasks, uint8_t me) const {
    const Ground& g = *ground;
    std::map<int, int> full;
    std::vector<uint8_t> mine(units.size());
    for (auto& t : tasks) mine[size_t(t.unit)] = 1;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; !mine[i] && friends(me, u.nation) && u.inField() && war(u.nation)) ++full[u.nextTarget >= 0 ? u.nextTarget : u.target];
    // The nearest first: they are there before the others.
    std::stable_sort(tasks.begin(), tasks.end(), [&](const Task& a, const Task& b) { return g.apart(units[size_t(a.unit)].cell, a.target) < g.apart(units[size_t(b.unit)].cell, b.target); });
    for (auto& t : tasks) {
        if (t.target < 0) continue;
        if (full[t.target] >= 3) {
            const int from = units[size_t(t.unit)].cell;
            int best = -1;
            double far = 1e18;
            for (int r = 1; r < 9 && best < 0; ++r) for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
                const int qx = g.x(t.target) + x, qy = g.y(t.target) + y;
                if (std::max(std::abs(x), std::abs(y)) != r || qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
                const int c = qy * g.w + qx;
                if (!g.land[size_t(c)] || beyond(me, c) || !(friends(me, owner[size_t(c)]) || enemies(me, owner[size_t(c)]))) continue;
                if (auto it = full.find(c); it != full.end() && it->second >= 3) continue;
                if (double d = g.metres(c, from); d < far) far = d, best = c;
            }
            if (best >= 0) t.target = best;
        }
        ++full[t.target];
    }
}

void Campaign::attack(int index) {
    Hq& q = hqs[size_t(index)];
    const uint8_t me = q.nation;
    const Nation& nation = nations[me];
    const Force f = gather(index);
    q.until = hour + 9 + int(unit(index, 60) * 4) - 2 * dial(index, Dial::Pace);
    if (f.units.empty()) return;
    q.cell = f.cell;
    // Places already taken are ticked off.
    const int leg = q.leg;
    for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& k = hqs[h];
        bool below = int(h) == index;                           // a corps in a group of corps too: it turned back for its first place each time somebody had cut the road there
        for (int p = k.parent, n = 0; p >= 0 && n < 6 && !below; p = hqs[size_t(p)].parent, ++n) below = p == index;
        if (!below) continue;
        while (size_t(k.leg) < k.legs.size() && !enemies(me, owner[size_t(k.legs[size_t(k.leg)].cell)])) ++k.leg;
    }
    if (q.runs && q.running.objective >= 0 && size_t(q.leg) >= q.legs.size() && !q.legs.empty()) {
        // The player's objective is taken: hold it, and say so.
        if (waits && me == player) return onward(index);        // and ask what next
        say(Event::Done, me, q.running.objective, 2, q.name + " has reached " + place(q.running.objective), true).hq = index;
        q.stance = q.running.stance = Stance::Halt, q.legs.clear(), q.leg = 0;
        if (q.orderIn < 0) q.order.stance = Stance::Halt;       // unless he has signed something new meanwhile
        defend(index);
        return;
    }
    const bool course = waits && me == player && !q.runs && q.leave == Hq::ByCourse;
    if (waits && me == player && !q.runs && q.leave == Hq::ByStaff && q.stance == Stance::Attack && q.leg > leg) {      // on its staff's plan, from place to place
        const std::string there = q.legs[size_t(q.leg) - 1].name + " is taken";
        if (size_t(q.leg) >= q.legs.size()) { q.leave = Hq::Unsaid, come(index, Hq::Reached, q.name + " has carried out its plan: " + there + "."); return await(index); }
        say(Event::Note, me, q.legs[size_t(q.leg) - 1].cell, 1, there + ", and " + q.name + " moves on to " + q.legs[size_t(q.leg)].name, true).hq = index;
    }
    if (q.stance == Stance::Demonstrate && !course) return demonstrate(index, f.units);

    q.options = options(index, f);
    Hq::Option pick = q.options.front();
    if (q.runs && q.running.objective >= 0) for (auto& o : q.options) if (o.plan == Hq::Drive) { pick = o; break; }       // where the player sent it, and no rest on the way that he has not ordered
    bool given = false;
    if (q.chosen.plan != Hq::None && hour < q.chosenUntil) {
        // Approved by the player. A plan with a place in it is done when the place is ours; the staff then has new ones to offer.
        const int c = q.chosen.objective;
        if (q.chosen.plan == Hq::Broad || q.chosen.plan == Hq::Halt || c < 0 || enemies(me, owner[size_t(c)]) || expected(me, c, 2) > 0) pick = q.chosen, given = true;
        else if (course) return onward(index);
        else q.chosen = {}, say(Event::Done, me, c, 1, q.name + " has carried out its plan", true).hq = index;
    } else if (course) return onward(index);
    else if (q.chosen.plan != Hq::None) q.chosen = {};
    if (course || (q.runs && waits && me == player)) onward(index);
    if (q.asks && !given && q.plan != Hq::None) {               // goes on with what it was doing until the player decides
        if (q.options.front().plan != q.plan || (q.objective >= 0 && ground->apart(q.options.front().objective < 0 ? q.objective : q.options.front().objective, q.objective) > 3)) {
            if (hour > q.hold + 20) q.hold = hour, say(Event::Asks, me, q.cell, 2, q.name + " asks for a decision: " + q.options.front().name, true).hq = index;
        }
        pick.plan = q.plan, pick.objective = q.objective, pick.arrows.clear();
        for (auto& o : q.options) if (o.plan == q.plan && (o.objective == q.objective || (o.objective >= 0 && q.objective >= 0 && ground->apart(o.objective, q.objective) <= 3))) pick = o;
        if (pick.objective < 0 && (pick.plan == Hq::Drive || pick.plan == Hq::Trap)) pick = q.options.front();
    }
    if (pick.plan != q.plan || (pick.objective >= 0 && q.objective >= 0 && ground->apart(pick.objective, q.objective) > 3)) q.hold = hour;
    q.plan = pick.plan, q.objective = pick.objective, q.score = pick.score;
    const int delay = settling(q, hour < nation.warSince + 8 ? 0 : paced(q, q.runs || course ? (nation.planHours + 1) / 2 : nation.planHours));       // the first day was planned for months
    std::vector<Task> tasks = share(index, f, pick, given && !(course && pick.plan == Hq::Broad));
    spread(tasks, me);
    const bool his = q.runs && q.running.objective >= 0;          // where he sent it: his order, not only his army
    for (auto& t : tasks) send(units[size_t(t.unit)], t.mission, t.target, delay, his);
    for (auto& a : pick.arrows) if (a.hq >= 0 && a.hq != index) {
        Hq& c = hqs[size_t(a.hq)];
        c.cell = landing(a.from, me), c.plan = q.plan, c.objective = a.to, c.stance = q.stance;
    }
}

// ---- The defence ----------------------------------------------------------------------------------------------
// Spreads an army evenly along a line of any shape.
void Campaign::deploy(int index, const std::vector<int32_t>& line, Mission m, int delay) {
    const Ground& g = *ground;
    if (line.empty()) return;
    std::vector<double> reach{0};
    for (size_t i = 0; i + 1 < line.size(); ++i) reach.push_back(reach.back() + std::max(0.01, g.metres(line[i], line[i + 1])));
    auto along = [&](int cell) {                                // how far along the line its nearest point is
        double best = 1e18, at_ = 0;
        if (line.size() == 1) return 0.0;
        for (size_t i = 0; i + 1 < line.size(); ++i) {
            double ax = g.x(line[i]), ay = g.y(line[i]), dx = g.x(line[i + 1]) - ax, dy = g.y(line[i + 1]) - ay, px = g.x(cell) - ax, py = g.y(cell) - ay;
            double t = std::clamp((px * dx + py * dy) / std::max(0.01, dx * dx + dy * dy), 0.0, 1.0);
            if (double e = std::hypot(px - t * dx, py - t * dy); e < best) best = e, at_ = reach[i] + t * (reach[i + 1] - reach[i]);
        }
        return at_;
    };
    std::vector<std::pair<double, int>> list;
    for (int i : gather(index).units) list.push_back({along(units[size_t(i)].cell), i});
    // By his order everybody has a place, also whoever sits in a train or waits for one: he goes there when he has got off.
    const bool his = hqs[size_t(index)].runs && hqs[size_t(index)].nation == player;
    if (his) for (int i : under_[size_t(index)]) if (const Unit& u = units[size_t(i)]; movable(u) && u.train != Rail::None && !u.held && hour >= u.detached && (u.hq == index || u.hq < 0 || !apart(u.hq))) list.push_back({along(u.target >= 0 ? u.target : u.cell), i});
    std::sort(list.begin(), list.end());
    // In works each gets as much of the line as it has men for: a battalion group alone on a division's stretch is a hole. A line that is drawn is shared out evenly, as before.
    const bool works = !his && line.size() > 2;
    double men = 0, sum = 0;
    for (auto& [at_, i] : list) men += works ? units[size_t(i)].men + 1 : 1;
    for (size_t k = 0; k < list.size(); ++k) {
        const double own = works ? units[size_t(list[k].second)].men + 1 : 1;
        double f = (sum + own / 2) / men * reach.back();
        sum += own;
        size_t i = 0;
        while (i + 2 < reach.size() && reach[i + 1] < f) ++i;
        int a = line[i], b = line[std::min(i + 1, line.size() - 1)];
        double t = line.size() > 1 ? (f - reach[i]) / (reach[i + 1] - reach[i]) : 0;
        int c = landing(int(std::lround(g.y(a) + (g.y(b) - g.y(a)) * t)) * g.w + int(std::lround(g.x(a) + (g.x(b) - g.x(a)) * t)), units[size_t(list[k].second)].nation);
        if (his && c >= 0) {
            Unit& u = units[size_t(list[k].second)];
            u.stand = c;
            if (u.train != Rail::None || (longWay(u, c) && entrain(list[k].second, c))) continue;       // far behind the front the trains run for him
        }
        send(units[size_t(list[k].second)], m, c, delay);
    }
}

constexpr float kStrained = 0.8f, kHopeless = 1.6f;            // times what an army is worth where it stands, trenches and works counted, known before it: a second line is dug; the first is given up. Ours
constexpr int kStood = 72;                                      // hours that it stands on a line before it looks for another. Ours

// Those of an army that nobody is before, a third of it at most: to the line behind, side by side, and there they dig.
void Campaign::digBehind(int index, const std::vector<int>& mine, const Leg& l) {
    const Ground& g = *ground;
    std::vector<int> free_;
    for (int i : mine) if (const Unit& u = units[size_t(i)]; types[size_t(u.type)].kind != Type::Fortress && !types[size_t(u.type)].local && u.state == State::Ready && u.assault < 0 && u.post < 0 && !hostileNear(u.cell, u.nation) && expected(u.nation, u.cell, 2) <= 0) free_.push_back(i);
    const size_t many = std::min(free_.size(), (mine.size() + 2) / 3);
    const int end = l.end >= 0 ? l.end : l.cell;
    std::stable_sort(free_.begin(), free_.end(), [&](int a, int b) { return g.metres(units[size_t(a)].cell, l.cell) + g.metres(units[size_t(a)].cell, end) < g.metres(units[size_t(b)].cell, l.cell) + g.metres(units[size_t(b)].cell, end); });
    free_.resize(many);
    std::stable_sort(free_.begin(), free_.end(), [&](int a, int b) { return g.metres(units[size_t(a)].cell, l.cell) < g.metres(units[size_t(b)].cell, l.cell); });
    for (size_t k = 0; k < free_.size(); ++k) {
        const double f = (double(k) + 0.5) / double(free_.size());
        const int c = landing(int(std::lround(g.y(l.cell) + (g.y(end) - g.y(l.cell)) * f)) * g.w + int(std::lround(g.x(l.cell) + (g.x(end) - g.x(l.cell)) * f)), hqs[size_t(index)].nation);
        if (c >= 0) send(units[size_t(free_[k])], Mission::Withdraw, c, nations[hqs[size_t(index)].nation].planHours / 2);
    }
}

// Works stop nobody by themselves. An army that holds and has a line of them near it that the enemy could come at stands in it: each army its own part, where no fortress troops are.
constexpr int kNear = 14;                                       // squares from its headquarters. Ours
std::vector<int32_t> Campaign::worksOf(int index) const {
    const Ground& g = *ground;
    const Hq& q = hqs[size_t(index)];
    std::vector<int32_t> best;
    if (q.cell < 0) return best;
    for (auto& w : g.works) {
        std::vector<int32_t> line;
        int near = kNear + 1, manned = 0, lost = 0;
        for (int32_t c : w.cells) {
            if (fort(c) < 20 || !friends(q.nation, law[size_t(c)]) || std::find(line.begin(), line.end(), c) != line.end()) continue;
            if (!friends(q.nation, owner[size_t(c)])) { ++lost; continue; }
            const int far = g.apart(c, q.cell);
            bool his = far <= kNear;                            // nobody of ours lies nearer to it
            for (size_t h = 0; h < hqs.size() && his; ++h) if (const Hq& o = hqs[h]; int(h) != index && o.level == 2 && o.nation == q.nation && o.cell >= 0 && o.stance != Stance::Attack && !empty(int(h))) his = g.apart(c, o.cell) >= far;
            if (!his) continue;
            line.push_back(c), near = std::min(near, far);
            for (int j : at(c)) manned += types[size_t(units[size_t(j)].type)].kind == Type::Fortress && friends(q.nation, units[size_t(j)].nation);
        }
        if (line.size() < 3 || near > kNear || lost * 2 > int(line.size()) || manned * 3 >= int(line.size()) || line.size() <= best.size()) continue;
        bool faces = false;                                     // an enemy's land within a hundred kilometres
        for (size_t k = 0; k < line.size() && !faces; k += 2) for (int y = -12; y <= 12 && !faces; y += 3) for (int x = -12; x <= 12 && !faces; x += 3) if (const int qx = g.x(line[k]) + x, qy = g.y(line[k]) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) faces = enemies(q.nation, owner[size_t(qy * g.w + qx)]);
        if (faces) best = std::move(line);
    }
    return best;
}

void Campaign::defend(int index) {
    Hq& q = hqs[size_t(index)];
    const Ground& g = *ground;
    const uint8_t me = q.nation;
    const Nation& nation = nations[me];
    std::vector<int> mine;
    for (int i : under_[size_t(index)]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && (companies || u.state != State::Away) && u.train == Rail::None && !u.held && hour >= u.detached && (u.hq == index || u.hq < 0 || !apart(u.hq))) mine.push_back(i);
    q.until = hour + 6;
    if (waits && me == player && !q.runs && q.leave == Hq::ByCourse && q.chosen.plan == Hq::None && (q.plan == Hq::Strike || q.plan == Hq::FallBack ? hour > q.hold + 72 : true)) {      // its blow, or its way back, is over
        q.leave = Hq::Unsaid;
        come(index, Hq::Rested, q.name + (q.plan == Hq::FallBack ? " has fallen back to its next line and is holding there." : " has counter-attacked and is holding again."));
        return await(index);
    }
    q.options.clear();
    if (mine.empty()) return;
    // The staff follows its troops.
    double sx = 0, sy = 0;
    float strength = 0;
    int shaken = 0, turned = 0, beaten = 0, field = 0;
    // his: it does nothing of this by itself, it asks. forward: its places lie before it and not behind it.
    const bool his = idles(index), forward = waits && me == player && !q.runs && (q.stance == Stance::Attack || q.stance == Stance::Demonstrate);
    const int rear = size_t(q.leg) < q.legs.size() && !forward ? q.legs[size_t(q.leg)].cell : -1;
    int capital = -1;
    for (auto& t : g.cities) if (t.capital && country(t) == me) capital = t.cell;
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

    // Under the player's directive: to the line he drew, or stop where they are. Only a delaying army goes back by itself.
    if (q.runs) {
        const int delay = settling(q, paced(q, (nation.planHours + 1) / 2));
        if (q.plan == Hq::None) {
            q.plan = q.stance == Stance::Withdraw ? Hq::FallBack : q.stance == Stance::Halt ? Hq::Halt : Hq::Line, q.hold = hour;
            if (!q.running.line.empty() && q.stance != Stance::Delay) deploy(index, q.running.line, Mission::Withdraw, delay);
            else for (int i : mine) send(units[size_t(i)], Mission::Hold, units[size_t(i)].cell, delay);
        } else for (int i : mine) {
            Unit& u = units[size_t(i)];
            if (u.stand >= 0) {                                 // not at his place yet: off his train, wherever that has come to, he goes on
                if (u.cell == u.stand || !friends(me, owner[size_t(u.stand)]) || u.state == State::Withdrawing || u.state == State::Routed || u.cut >= 24) u.stand = -1;          // he is there; or it is the enemy's, or he has been beaten on the way: then he holds where he is
                else if (u.nextTarget == u.stand || (u.target == u.stand && u.nextTarget < 0)) continue;
                else if (longWay(u, u.stand) && hour % 24 < 6 && entrain(i, u.stand)) continue;
                else { send(u, Mission::Withdraw, u.stand, delay); continue; }
            }
            if ((u.mission == Mission::Attack || u.mission == Mission::Stand || u.mission == Mission::Reserve) && u.nextTarget < 0) send(u, Mission::Hold, u.cell, delay);
        }
        if (q.stance != Stance::Delay || q.running.line.empty() || q.plan == Hq::FallBack) return;
        if ((shaken + turned) * 100 > field * 35 && hour > q.hold + 12) {
            q.plan = Hq::FallBack, q.objective = q.running.line.front(), q.hold = hour;
            deploy(index, q.running.line, Mission::Withdraw, delay);
            say(Event::FallsBack, me, q.cell, 2, q.name + " has delayed the enemy as long as it could and is falling back", true).hq = index;
        }
        return;
    }

    // It has works, and has not been told anything else by a plan of its country's or by the player: there it stands.
    if (q.plan == Hq::None && q.stance == Stance::Hold && !nation.plans && !his && q.legs.empty()) if (const auto line = worksOf(index); !line.empty()) {
        q.plan = Hq::Line, q.objective = -1, q.hold = hour;
        return deploy(index, line, Mission::Withdraw, hour < nation.warSince + 8 ? 0 : nation.planHours);
    }

    // The enemy at its back as well, or an army half gone: save what can be saved over a neutral border.
    int fronts = 0;
    uint64_t sides = 0;
    for (int n : at_war_) if (enemies(me, uint8_t(n)) && side(uint8_t(n)) >= 0) sides |= 1ull << side(uint8_t(n));
    for (; sides; sides &= sides - 1) ++fronts;
    int64_t left = 0;
    for (auto& u : units) if (u.nation == me && !u.gone_()) left += u.state == State::Mobilising ? std::max(u.men, u.start) : u.men;      // whoever has not been called up yet is not lost
    int16_t far = 0;                                            // as long as there is land of its own that nobody reaches soon, they go there and not over a border: the government does the same (states.cpp)
    if (fronts > 1 && left * 100 < int64_t(nation.start) * 90 && (refuge(me, &far) < 0 || far < 120)) {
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
    // What it could do. Stay: always open. A blow at a neighbour who has gone too far: the strongest enemy group it can
    // outmatch locally. Back to the next line: when too many are shaken or turned.
    // A nation attacking elsewhere holds its other fronts with as little as it can: no blows there.
    bool elsewhere = false;
    for (auto& h : hqs) elsewhere |= h.nation == me && h.level == 2 && h.stance == Stance::Attack;
    const float bold = float(nation.boldness) / 100 * wary(index) * venture(index) * (leaning(index, Hq::Strike, false) > 0 ? 0.88f : 1.0f);                     // and more after a blow that gained nothing
    auto fit = [&](const Unit& u) { return types[size_t(u.type)].kind != Type::Fortress && u.cohesion > 650 && stores(u) > 250; };
    auto leaves = [&](const Unit& u, int to) { return fort(u.cell) > 20 && friends(me, law[size_t(u.cell)]) && g.apart(u.cell, to) > 1; };       // it would have to give up works for that, and whoever walks round the blow walks in
    float best = 0, with = 0;
    int at_ = -1;
    const bool abroad = enemies(me, law[size_t(q.cell)]);       // it holds land of the enemy's: there is no border before it to keep to
    if ((q.stance == Stance::Hold || his) && fronts == 1 && hour > nation.warSince + 16) for (auto& s : seen_[me]) {
        if ((enemies(me, law[size_t(s.first)]) && !abroad) || fort(s.first) > 30) continue;             // not into the enemy's own land, unless it is there already
        float gathered = 0;
        int count = 0;
        for (int i : mine) if (const Unit& u = units[size_t(i)]; fit(u) && g.apart(u.cell, s.first) <= 5 && !leaves(u, s.first)) gathered += power(u, true), ++count;
        float there = expected(me, s.first, 1) * 1.35f + 0.35f * (expected(me, s.first, 4) - expected(me, s.first, 1));
        if (count >= 2 && gathered > bold * there && gathered - bold * there > best) best = gathered - bold * there, at_ = s.first, with = gathered / (gathered + there + 1);
    }
    const int stays = persons ? 8 * dial(index, Dial::Risk) - (Craft(dial(index, Dial::Craft)) == Craft::Defence ? 8 : 0) : 0;         // a bold man holds on longer, one who knows defence steps back in time
    const bool pressed = turned * 100 > field * (40 + stays) || (shaken + turned) * 100 > field * (65 + stays) || beaten * 2 > field;
    // Out of lines of its own plan, and it will not hold where it stands: its staff finds the next one, and whoever is not in contact goes there first and digs. The rest follows when the
    // line is turned, half gone or hopeless, and not before it has stood there for some days: otherwise an army goes back from line to line before nobody.
    bool gives = false;
    if (!forward && size_t(q.leg) >= q.legs.size() && hour > nation.warSince + 16) {
        float stands = 0;                                       // with ground, trenches and works, against open ground
        int touch = 0;
        for (int i : mine) stands += power(units[size_t(i)], false) * std::min(3.0f, shield(units[size_t(i)]) / 1.2f), touch += types[size_t(units[size_t(i)].type)].kind != Type::Fortress && hostileNear(units[size_t(i)].cell, me) > 0;
        const float before = expected(me, q.cell, kFront);
        if (before > kStrained * stands && touch * 4 >= field) if (Leg l = lineBehind(index, mine); l.cell >= 0) {
            if (!his) digBehind(index, mine, l);
            if (hour > q.hold + kStood && (turned * 2 > field || beaten * 2 > field || before > kHopeless * stands)) q.legs.push_back(l), gives = true;
        }
    }
    const bool more = size_t(q.leg) < q.legs.size() && !forward;
    auto option = [&](Hq::Plan plan, int cell, int score, float chance, std::string name) {
        Hq::Option o;
        o.name = std::move(name), o.plan = plan, o.objective = cell, o.score = int16_t(score), o.chance = int16_t(chance * 100);
        o.arrows.push_back({index, q.cell, cell >= 0 ? cell : q.cell});
        q.options.push_back(std::move(o));
    };
    option(Hq::Line, -1, pressed || gives ? 20 : 50, float(field - shaken - turned) / float(field) < 0 ? 0.0f : float(std::max(0, field - shaken - turned)) / float(field), "Hold the line");
    if (at_ >= 0) option(Hq::Strike, at_, elsewhere ? 10 : 70, with, "Counter-attack " + std::string(place(at_).find(' ') == std::string::npos ? "at " : "") + place(at_));
    if (more) option(Hq::FallBack, q.legs[size_t(q.leg)].cell, pressed || gives ? 60 : 15, 0.9f, "Fall back to " + q.legs[size_t(q.leg)].name);
    std::stable_sort(q.options.begin(), q.options.end(), [](const Hq::Option& a, const Hq::Option& b) { return a.score > b.score; });
    Hq::Plan wish = q.options.front().plan;
    if (q.chosen.plan != Hq::None && hour < q.chosenUntil) {
        wish = q.chosen.plan;
        if (wish == Hq::Strike && q.chosen.objective >= 0) at_ = q.chosen.objective;
        if (wish != Hq::Line) q.chosen = {};                    // done once
    } else if (his || (waits && me == player && !q.runs && q.leave == Hq::ByCourse)) {      // or it is still about what he has told it
        const std::string name = q.options.front().name;
        if (his && wish != Hq::Line && (wish == Hq::FallBack || hour <= q.asked + 72 || news(index, at_, q.options.front().chance)) && hour > q.asked + (wish == Hq::Strike ? q.stance == Stance::Hold ? 120 : 72 : 36)) come(index, wish == Hq::Strike ? Hq::Chance : Hq::Pressed, q.name + (wish == Hq::Strike ? " could counter-attack" + name.substr(14) + "." : " is hard pressed. Its staff would fall back to " + q.legs[size_t(q.leg)].name + "."));
        wish = Hq::Line;
    } else if (q.asks && wish != Hq::Line) {
        if (hour > q.hold + 12 || q.plan == Hq::None) say(Event::Asks, me, q.cell, 2, q.name + " asks for a decision: " + q.options.front().name, true).hq = index, q.hold = hour;
        wish = Hq::Line;
    }
    if (q.plan == Hq::Strike && q.objective >= 0 && expected(me, q.objective, 1) <= 0 && friends(me, owner[size_t(q.objective)])) q.bled = 0;      // that one was worth it
    if (q.plan == Hq::Strike && hour < q.hold + 72 && q.objective >= 0 && wish != Hq::FallBack) {      // under way: follow the enemy it was aimed at
        if (expected(me, q.objective, 2) > 0 && (abroad || !enemies(me, law[size_t(q.objective)])) && turned * 2 < field && shaken * 2 < field) {
            float near = 0; int to = q.objective;
            for (auto& s : seen_[me]) if (g.apart(s.first, q.objective) <= 2 && float(s.second) > near && (abroad || !enemies(me, law[size_t(s.first)]))) near = float(s.second), to = s.first;
            q.objective = to;
            for (int i : mine) if (units[size_t(i)].mission == Mission::Attack) send(units[size_t(i)], Mission::Attack, to, 3);
            return;
        }
    }
    if (wish == Hq::Strike && at_ >= 0) {
        const bool fresh = q.plan != Hq::Strike || q.objective < 0 || g.apart(q.objective, at_) > 4;
        q.plan = Hq::Strike, q.objective = at_, q.hold = hour;
        for (int i : mine) if (Unit& u = units[size_t(i)]; fit(u) && g.apart(u.cell, at_) <= 5 && !leaves(u, at_)) send(u, Mission::Attack, at_, paced(q, nation.planHours / 2));
        if (fresh) say(Event::Strikes, me, at_, 1, q.name + " counter-attacks " + (place(at_).find(' ') == std::string::npos ? "at " : "") + place(at_), true).hq = index;
        return;
    }
    if (wish == Hq::FallBack && more && hour > q.hold + 40) {
        const Leg l = q.legs[size_t(q.leg)];
        ++q.leg, q.plan = Hq::FallBack, q.objective = l.cell, q.hold = hour;
        deploy(index, l.end >= 0 ? std::vector<int32_t>{l.cell, l.end} : std::vector<int32_t>{l.cell}, Mission::Withdraw, paced(q, nation.planHours));
        say(Event::FallsBack, me, q.cell, 1, q.name + " falls back to " + l.name, true).hq = index;
        return;
    }
    const bool anew = q.plan == Hq::None || q.plan == Hq::Strike;
    // The blow has come out of works: back into them, or the next one walks through where they stood.
    if (q.plan == Hq::Strike && !nation.plans && q.legs.empty()) if (const auto line = worksOf(index); !line.empty()) {
        q.plan = Hq::Line, q.objective = -1, q.hold = hour;
        return deploy(index, line, Mission::Withdraw, nation.planHours);
    }
    if (anew) q.plan = Hq::Line, q.objective = -1;
    // The blow is over for those too whom its order had not reached yet: they went on with it for months. Who breaks out of a pocket goes on.
    if (q.plan == Hq::Line) for (int i : mine) if (Unit& u = units[size_t(i)]; !u.goes) if ((u.mission == Mission::Attack && u.nextTarget < 0 && u.cut < 24) || (u.nextTarget >= 0 && u.nextMission == Mission::Attack) || (anew && u.mission == Mission::Stand)) send(u, Mission::Hold, u.cell, 3);
    // A new arrival joins the line the others hold.
    if (q.leg > 0 && q.plan == Hq::FallBack && hour > q.hold + 48 && (hour - q.hold) % 24 < 6) {
        const Leg& l = q.legs[size_t(q.leg - 1)];
        deploy(index, l.end >= 0 ? std::vector<int32_t>{l.cell, l.end} : std::vector<int32_t>{l.cell}, Mission::Withdraw, 6);
    }
}

// The nearest neutral border by road, for troops who will not surrender.
int Campaign::refuge(const Unit& u) const {
    const Ground& g = *ground;
    int best = -1;
    float far = 23;                                             // squares; further is hopeless, and they fight on where they are
    for (auto [c, o] : edge_) {
        if (law[size_t(c)] != u.nation || war(law[size_t(o)])) continue;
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
    for (auto& t : g.cities) if (country(t) == u.nation && (t.people >= 80 || t.strong) && friends(u.nation, owner[size_t(t.cell)]) && t.cell != u.cell)
        if (float v = float(g.apart(u.cell, t.cell)) - (t.capital ? 10.0f : 0.0f) + 0.15f * expected(u.nation, t.cell, 2); v < far) far = v, best = t.cell;
    return best;
}

// ---- Drills of a division ------------------------------------------------------------------------------------
constexpr int kHungry = 60, kReach = 160;                       // Unit::supply: ten hours of bread; Campaign::haul: kilometres of road behind it. Ours
constexpr int kAbout = 3;                                       // squares: who can come to help within a day
constexpr float kAlone = 1.2f;                                  // times their strength known about them: then those ahead wait. Ours
constexpr float kGuess = 200;                                   // Unit::dug a staff reckons with on the other bank of a river, for across(). Ours
constexpr int kPatience = 12;                                   // hours beside the enemy, for others under the same order of the player's. Ours

// Is somebody still on the road whom the player sent against the same place?
bool Campaign::companions(int i) const {
    const Unit& u = units[size_t(i)];
    for (size_t j = 0; j < units.size(); ++j) if (const Unit& o = units[j]; int(j) != i && o.nation == u.nation && (o.told || o.nextTold) && o.inField() && o.state == State::Ready && o.cohesion >= kStalled) {
        const bool coming = o.nextTold && o.nextTarget >= 0 && o.nextMission == Mission::Attack && ground->apart(o.nextTarget, u.target) <= 2 && ground->apart(o.cell, u.target) <= 6;
        const bool walking = o.told && o.mission == Mission::Attack && o.target >= 0 && o.assault < 0 && ground->apart(o.target, u.target) <= 2 && ground->apart(o.cell, o.target) > 1 && ground->apart(o.cell, o.target) <= 6 && !hostileNear(o.cell, o.nation);
        if (coming || walking) return true;
    }
    return false;
}

void Campaign::drill(int i) {
    Unit& u = units[size_t(i)];
    const Ground& g = *ground;
    const Nation& nation = nations[u.nation];
    const Type& t = types[size_t(u.type)];
    if (u.state == State::Withdrawing || u.state == State::Routed) { u.assault = -1; if (u.path.empty() && u.next < 0 && hostileNear(u.cell, u.nation)) { if (int c = breakout(u); c >= 0 && u.cut == 0) route(u, c, true), u.path.resize(std::min<size_t>(u.path.size(), u.path.size())); } return; }
    if (t.kind == Type::Fortress) return;
    // The army of a land that has declared no war itself guards what is its own: whoever attacks from there is its power.
    if (u.mission != Mission::Withdraw && u.nextTarget < 0 && keeper(u.nation)) { u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(); return; }

    if (mindsBread(i)) return;                                  // in the desert, before anything else: depots.cpp

    // Cut off: hold a town with stores in it, or try to get out.
    const int town = g.city[size_t(u.cell)] >= 0 ? g.cities[size_t(g.city[size_t(u.cell)])].people : 0;
    // In a country at war with itself the way home leads through villages of the other side, and not through a foreign land.
    const bool own = u.nation == law[size_t(u.cell)] || (!splits.empty() && otherHalf(u.nation) && otherHalf(u.nation) == law[size_t(u.cell)]);
    if (u.cut >= 24 && !u.held && u.mission != Mission::Refuge && own) {
        if (town >= 80 || stronghold(u.cell)) { u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(); return; }
        int c = breakout(u);
        if (c >= 0 && u.mission != Mission::Attack) u.mission = Mission::Attack, u.target = c, u.path.clear(), u.told = false;
        if (c < 0) if (int r = refuge(u); r >= 0) { u.mission = Mission::Refuge, u.target = r, u.path.clear(); return; }
    }
    const Reason was = u.reason;
    u.reason = Reason::None;

    // Beyond the reach of its columns nobody lives for long, cut off or not: with bread for hours and no road that brings any it goes back towards the railway, of its own accord.
    if (skies_ && !u.held && !u.told && u.cut < 24 && u.supply < kHungry && haul[size_t(u.cell)] > kReach && u.mission != Mission::Withdraw && u.mission != Mission::Refuge) {
        int c = u.cell;
        for (int k = 0; k < 40 && haul[size_t(c)] > kReach / 2; ++k) { int best = -1, far = haul[size_t(c)]; for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && haul[size_t(q)] >= 0 && haul[size_t(q)] < far && cost(u, c, d) >= 0) far = haul[size_t(q)], best = q; if (best < 0) break; c = best; }
        if (c != u.cell) { u.assault = -1, u.path.clear(), u.mission = Mission::Withdraw, u.target = c, u.nextTarget = -1, u.reason = Reason::NoSupply; route(u, c, true), u.target = c; return; }
    }

    const bool attacking = u.mission == Mission::Attack;
    // The player's order counts: what a country's staffs ask for before they attack is for what they decide themselves. He has been told what they think of it.
    const bool told = attacking && u.target >= 0 && u.told;
    const bool leaving = u.mission == Mission::Withdraw || u.mission == Mission::Refuge;
    if (attacking || leaving || (u.mission == Mission::Hold && hostileNear(u.cell, u.nation))) {
        // Too worn out: rest where it stands. It takes up the order again above 700, or what it can still reach.
        // An attack by the player's order goes on until it stalls, see fight(), and is taken up again as any other.
        const bool spent = u.cohesion < (told ? kStalled : 560) || (!told && u.fatigue > 880) || (stores(u) < 90 && !u.cut) || driesOut(u);        // shut in it fights with what it has, but no lorry runs without petrol
        const bool stopped = was == Reason::Worn || was == Reason::Tired || was == Reason::NoSupply;
        // One that weeks of battle have worn has 700 in it no more: it goes on with as much as it can get back, a little shorter each time, and not never again.
        const int again = std::min(700, std::max(kStalled, heart(u) - 20));
        const bool resting = u.assault < 0 && u.path.empty() && u.next < 0 && (told ? was == Reason::Worn && u.cohesion < again : u.cohesion < again || u.fatigue > 650);
        if (!leaving && (spent || resting)) {
            u.assault = -1, u.path.clear();
            u.reason = (stores(u) < 90 && !u.cut) || driesOut(u) ? Reason::NoSupply : u.cohesion < again ? Reason::Worn : Reason::Tired;
            if (told && !stopped) say(Event::Stuck, u.nation, u.cell, 2, u.name + (u.reason == Reason::NoSupply ? std::string(" has no ") + dry(u) + " left and stops the attack" : " is exhausted and stops its attack"), true).unit = i;
            return;
        }
        // A blow its staff has thought of itself while it holds stays on our side of the border. A course or an order the player has signed goes where he says.
        const int staff = leads(u.hq);
        const bool limited = attacking && !told && !u.goes && !u.cut && staff >= 0 && hqs[size_t(staff)].stance == Stance::Hold && !hqs[size_t(staff)].runs && hqs[size_t(staff)].leave != Hq::ByCourse && !enemies(u.nation, law[size_t(u.cell)]);
        // Enemies next to it: attack one if the odds are right, counting every neighbour under the same orders.
        int best = -1;
        float reason = 0;
        if (told && u.next < 0 && u.path.empty() && u.target != u.cell && g.apart(u.cell, u.target) > 1) { const int to = u.target; route(u, to, true), u.target = to; }      // first the way, then who stands in it
        const int ahead = u.next >= 0 ? u.next : !u.path.empty() ? u.path.back() : -1;
        // Those he sent against the same place go together, but they do not wait for one who is far off: half a day beside the enemy at most.
        if (told && u.assault < 0 && hostileNear(u.cell, u.nation) && u.waited < kPatience && companions(i)) { u.waited = int8_t(u.waited + 3), u.path.clear(), u.reason = Reason::Neighbours; return; }     // it looks every three hours
        const float man = persons ? 1 - 0.12f * float(dialFor(u, Dial::Risk)) : 1.0f;          // who leads there: people.cpp
        const bool climber = persons && Craft(dialFor(u, Dial::Craft)) == Craft::Mountains;
        for (int d = 0; d < 8 && !leaving; ++d) {
            int c = g.step(u.cell, d);
            if (c < 0 || fear_[u.nation][size_t(c)] <= 0 || cost(u, u.cell, d) < 0) continue;
            if (!attacking && u.post >= 0) continue;            // at a post it holds; the counter-attack is for others
            if ((!attacking || limited) && enemies(u.nation, law[size_t(c)])) continue;    // holding does not mean crossing the border, nor does a blow of an army that holds
            if (attacking && u.target >= 0 && g.apart(c, u.target) > g.apart(u.cell, u.target) + 1 && c != u.assault) continue;       // behind it: somebody else's
            float with = 0;
            // A great town with a garrison is stormed by whole divisions. Whom weeks have worn lies round it, and is not counted for that; and between houses tanks are worth little, which the staff knows as
            // well as fight() does.
            const bool storm = !told && stronghold(c);
            if (storm && u.cohesion < 700 && c != u.assault) { if (c == ahead || ahead < 0) u.reason = Reason::TooStrong; continue; }
            const bool houses = g.city[size_t(c)] >= 0 && g.cities[size_t(g.city[size_t(c)])].people >= 250;
            for (int e = 0; e < 8; ++e) if (int q = g.step(c, e); q >= 0) for (int j : at(q)) {
                const Unit& o = units[size_t(j)];
                if (friends(u.nation, o.nation) && (o.state == State::Ready || (companies && o.state == State::Away)) && o.cohesion > (storm ? 700 : 600) && (o.mission == Mission::Attack || j == i) && types[size_t(o.type)].kind != Type::Fortress) {
                    float p = power(o, true) * room(o, c);
                    if (houses && o.tanks) p -= std::min(p * 0.5f, float(o.tanks) * 0.045f * (0.5f + float(o.experience) / 1000) * craft(o.nation, research::Tank) * 0.9f);
                    with += !((g.great[size_t(c)] | g.river[size_t(c)]) >> e & 1) || frozenOver(o, c, g.great[size_t(c)] >> e & 1) ? p : p * across(g.great[size_t(c)] >> e & 1, false, kGuess);
                }
            }
            float odds = with / std::max(1.0f, worth(u.nation, c));
            // Supporting aircraft count, and a town is not stormed when it can be starved.
            if (int s = side(u.nation); s >= 0) odds *= 1 + float(zones_[size_t(zoneOf(c))].support[s]) / 150;
            float need = float(nation.boldness) / 100 * (ground->sheet(u.cell) ? 100 / float(std::clamp(strikes(u.nation), 10, 200)) : 1);
            if (attacking && ((u.goes && u.nation == player) || ordered(staff))) need = std::min(need, float(kSigned) / 100);        // he has seen the odds, and has said go
            need *= man;
            if (climber && Land(g.land[size_t(c)]) == Land::Mountain) need *= 0.88f;
            if (!attacking) need *= wary(u.hq) * (u.hq >= 0 && hqs[size_t(u.hq)].plan == Hq::Line ? 2.6f : 1.8f);
            if (u.cut) need *= 0.6f;
            if (stronghold(c)) {
                // A town with a garrison and stores is starved before it is stormed: the besieger wants nearly three times the usual odds for the first days,
                // and a tenth less than usual once his troops have stood round it for ten days, as they had round Warsaw when it was stormed (15 to 25 September 1939), or its stores are gone.
                int shut = 0;
                bool empty = true;
                for (int j : at(c)) if (enemies(u.nation, units[size_t(j)].nation)) shut = std::max<int>(shut, units[size_t(j)].siege), empty &= std::min(units[size_t(j)].supply, units[size_t(j)].ammo) < 150;
                need *= empty ? 0.9f : 2.8f - 1.9f * std::clamp(float(shut - 100) / 140, 0.0f, 1.0f);
            }
            if (c == u.assault) need *= 0.7f;                   // do not break off what is going well
            // On the way to where he sent it, and there itself, at any odds.
            const bool his = told && (c == u.target || c == ahead || c == u.assault) && (!u.goes || odds >= need * dares(u));
            if (!his && odds < need) { if (c == ahead || ahead < 0) u.reason = Reason::TooStrong; continue; }
            float v = odds / need + (c == ahead ? 1.0f : 0.0f) + (attacking && u.target >= 0 ? 0.4f * float(g.apart(u.cell, u.target) - g.apart(c, u.target)) : 0.0f) + (c == u.assault ? 0.5f : 0.0f) + (his ? 5.0f : 0.0f) + (told && c == u.target ? 20.0f : 0.0f);
            if (v > reason) reason = v, best = c;
        }
        if (best >= 0 && u.next >= 0 && u.gone > 500) best = -1;                // finish the step first
        if (best >= 0) {
            bool really = false;                                // an old report may name an empty square: then it is just the next step
            for (int j : at(best)) really |= enemies(u.nation, units[size_t(j)].nation);
            if (really) { u.assault = best, u.next = -1, u.gone = 0; if (u.goes) u.waited = 0; return; }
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
            if (h != u.hq && u.hq >= 0 && t.motorised && !ahead(hqs[size_t(u.hq)], u.cell, next)) break;       // the places of its corps are used up, and its army is about something far behind: onwards(), answer.cpp
            if (next != u.target) u.target = next, u.path.clear();
            break;
        }
    if (u.target < 0 || u.target == u.cell) {
        if (u.held && attacking && u.target == u.cell) say(Event::Done, u.nation, u.cell, 1, u.name + " has reached " + place(u.cell), true).unit = i, u.mission = Mission::Hold;
        if (u.mission == Mission::Withdraw) u.mission = Mission::Hold;
        return;
    }
    // Who has gone ahead on wheels does not run on by himself into more than those about him are a match for: he waits for the others. What he has left behind him is for those who follow, and if there is
    // nothing before him he goes on with open flanks: who should close them?
    if (attacking && !told && t.motorised && !u.cut) {
        const int left_ = g.apart(u.cell, u.target);
        float foe = 0;
        for (auto& s : seen_[u.nation]) if (g.apart(s.first, u.cell) <= kAbout && g.apart(s.first, u.target) <= left_) foe += float(s.second) / 10;
        float with = 0;
        if (foe > 0) for (int y = -kAbout; y <= kAbout; ++y) for (int x = -kAbout; x <= kAbout; ++x) if (const int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) for (int j : at(qy * g.w + qx)) if (friends(u.nation, units[size_t(j)].nation)) with += power(units[size_t(j)], true);
        if (foe > kAlone * with) { u.path.clear(); if (u.reason == Reason::None) u.reason = Reason::Neighbours; return; }
    }
    // Infantry facing an enemy it cannot beat waits for its neighbours instead of filing past him, for a day at most.
    if (attacking && !told && !t.motorised && hostileNear(u.cell, u.nation) && u.dug < 110 && !u.cut) { u.path.clear(); if (u.reason == Reason::None) u.reason = Reason::Neighbours; return; }
    if (!u.path.empty() && hour % 12 != i % 12) return;
    const int wanted = u.target;
    const bool found = route(u, u.target, attacking ? t.motorised || told || u.cut > 0 : true);        // the player named a place, not whoever stands on the way there
    if (u.target != wanted) {                                   // no way through: it goes as near as it can
        u.reason = Reason::NoWay;
        if (u.held && !found) say(Event::Stuck, u.nation, u.cell, 2, u.name + " cannot find a way to " + place(wanted), true).unit = i, u.mission = Mission::Hold, u.target = u.cell;
    }
    if (!found && u.next < 0 && leaving) u.mission = Mission::Hold, u.target = u.cell;
}

// Frontier and home guards fight for the land they know: the enemy within some days' march of their own station, then the towns there. The army
// they belong to does not take them along. In 1939 they took Gdynia and the Westerplatte, and followed into Posen when the enemy had left.
constexpr int kDistrict = 12;                                   // squares, 96 km
void Campaign::guards() {
    const Ground& g = *ground;
    for (Unit& u : units) {
        if (!types[size_t(u.type)].local || u.held || u.camp < 0 || !war(u.nation) || nations[u.nation].fallen || !u.inField() || u.state != State::Ready || u.train != Rail::None || hour < u.detached || u.cohesion < 600) continue;
        bool attacks = false;
        for (int h = u.hq; h >= 0 && !attacks; h = hqs[size_t(h)].parent) attacks = hqs[size_t(h)].stance == Stance::Attack;
        if (!attacks || rests(u.hq) || (u.mission == Mission::Attack && hostileNear(u.cell, u.nation))) continue;
        int to = -1;
        float best = float(kDistrict);
        auto look = [&](int c, float more) { if (!beyond(u.nation, c) && g.apart(c, u.camp) <= kDistrict) if (const float d = float(g.apart(c, u.cell)) + more; d < best) best = d, to = c; };
        for (auto& s : seen_[u.nation]) look(s.first, float(s.second) / 100);
        for (auto& q : g.cities) if (enemies(u.nation, owner[size_t(q.cell)])) look(q.cell, 2);
        if (to >= 0) send(u, Mission::Attack, to, 6);
        else if (u.mission == Mission::Attack) send(u, Mission::Hold, u.cell, 0);
    }
}

// ---- The nation: where the reserves go ----------------------------------------------------------------------
void Campaign::reserves() {
    const Ground& g = *ground;
    for (int n : at_war_) {
        const auto me = uint8_t(n);
        if (nations[me].fallen) continue;
        // Divisions under an army group, or nobody, join the army that most needs them.
        std::vector<int> armies;
        for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == me && hqs[h].level == 2 && hqs[h].cell >= 0 && hqs[h].stance != Stance::Stand && expedition(int(h)) < 0 && !(regrouped_ && me == player && empty(int(h)))) armies.push_back(int(h));
        if (armies.empty()) continue;
        int moved = 0;
        std::map<int, size_t> joined;                           // [army]: of tonight. An army of the player's is full at eighteen: he has to lead it, and fifty-seven divisions of one name are nobody's army
        for (size_t i = 0; i < units.size(); ++i) {
            Unit& u = units[i];
            if (u.nation != me || !u.inField() || u.state != State::Ready || u.held || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress || types[size_t(u.type)].local) continue;
            if (u.hq >= 0 && hqs[size_t(u.hq)].level < 3) continue;
            if (warAge() < 26) continue;
            int best = -1;
            float need = -1e9f;
            for (int h : armies) {
                if (hqs[size_t(h)].stance == Stance::Hold && u.hq >= 0 && hqs[size_t(u.hq)].stance == Stance::Attack) continue;
                if (waits && me == player && under_[size_t(h)].size() + joined[h] >= kFull) continue;
                float own = 1, there = expected(me, hqs[size_t(h)].cell, 12);
                for (int j : under_[size_t(h)]) own += power(units[size_t(j)], false);
                float v = there / own * 30 - float(g.apart(u.cell, hqs[size_t(h)].cell));
                if (v > need) need = v, best = h;
            }
            if (best >= 0) {
                u.hq = int16_t(best), ++joined[best]; if (u.origin == u.hq) u.origin = -1;
                int to = hqs[size_t(best)].cell;
                if (g.apart(u.cell, to) > 14 && moved < 4 && entrain(int(i), to)) {
                    ++moved;
                    if (!splits.empty() && leash(u)) u.camp = to;       // from now on it is fed there: leash()
                }
            }
        }
        // Groups the armies have left behind them: divisions near by are told off to deal with each. Near is a day and a half's
        // march; whoever is further off has something better to do, and the front needs him.
        bool attacks = false;
        for (int h : armies) attacks |= hqs[size_t(h)].stance == Stance::Attack && !rests(h);
        // And behind a front that holds: whoever has come through and is alone by now, with our land all round him. The staffs left him to walk about there for weeks.
        bool holds = false;
        for (int h : armies) holds |= hqs[size_t(h)].stance == Stance::Hold && !rests(h);
        if ((attacks || holds) && hour > nations[me].warSince + 24 * 4) {
            std::vector<std::pair<int, int>> dealt;             // square, strength already sent
            for (auto& u : units) if (u.nation == me && u.inField() && hour < u.detached && u.target >= 0) dealt.push_back({u.target, int(power(u, true) * 10)});
            for (auto [c, p] : std::vector<std::pair<int, int>>(seen_[me])) {
                // Only behind an army that attacks; on a front that holds, the enemy is where he belongs.
                int nearest = -1;
                for (int h : armies) if (nearest < 0 || g.metres(hqs[size_t(h)].cell, c) < g.metres(hqs[size_t(nearest)].cell, c)) nearest = h;
                const bool within_ = hqs[size_t(nearest)].stance == Stance::Hold && friends(me, law[size_t(c)]);
                if ((hqs[size_t(nearest)].stance != Stance::Attack && !within_) || rests(nearest)) continue;
                if (beyond(me, c)) continue;
                int around = 0, sent = 0;
                for (int d = 0; d < 8; ++d) { int e = std::clamp(g.y(c) + 5 * kDy[d], 0, g.h - 1) * g.w + std::clamp(g.x(c) + 5 * kDx[d], 0, g.w - 1); around += !g.land[size_t(e)] || !enemies(me, owner[size_t(e)]); }
                if (around < 6) continue;
                for (auto& q : dealt) if (g.apart(q.first, c) <= 4) sent += q.second;
                const float need = 13.0f * worth(me, c) + 5 * expected(me, c, 3) + 60;
                const float there = expected(me, c, 3);
                for (int k = 0; k < 4 && float(sent) < need; ++k) {
                    int best = -1;
                    float near = 36;                            // hours
                    for (size_t i = 0; i < units.size(); ++i) {
                        const Unit& u = units[i];
                        if (u.nation != me || !u.inField() || u.state != State::Ready || u.held || hour < u.detached || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress || types[size_t(u.type)].local || u.cohesion < 700) continue;
                        if (g.apart(u.cell, c) > 12 || goesOn(u, c, there)) continue;
                        bool free = !rests(u.hq);               // not under a staff that holds, nor under the player
                        if (waits && me == player) if (const int a = leads(u.hq); a >= 0) free &= hqs[size_t(a)].leave != Hq::ByCourse;        // nor on a course of his
                        for (int h = u.hq; h >= 0 && free; h = hqs[size_t(h)].parent) free = !hqs[size_t(h)].held && (hqs[size_t(h)].stance != Stance::Hold || within_) && hqs[size_t(h)].stance != Stance::Demonstrate;
                        if (!free) continue;
                        // Fast troops lead at the front; others who face an enemy of their own stay with him.
                        float v = float(g.apart(u.cell, c)) * 210.0f / float(std::max(10, types[size_t(u.type)].speed)) + (types[size_t(u.type)].motorised ? 18.0f : 0.0f) + (hostileNear(u.cell, me) && g.apart(u.cell, c) > 2 ? 14.0f : 0.0f);
                        if (v < near) near = v, best = int(i);
                    }
                    if (best < 0) break;
                    Unit& u = units[size_t(best)];
                    u.detached = hour + 48, sent += int(power(u, true) * 10);
                    send(u, Mission::Attack, c, 4);
                    dealt.push_back({c, 0});
                }
            }
        }
        // When one front is as good as won, infantry goes to the other by rail: at most three divisions a day.
        std::vector<int> quiet, needy;
        float beaten = 0;
        for (int h : armies) (hqs[size_t(h)].stance == Stance::Attack ? quiet : needy).push_back(h);
        if (quiet.empty() || needy.empty() || warAge() < 24 * 12) continue;
        for (int h : quiet) beaten = std::max(beaten, expected(me, hqs[size_t(h)].cell, 15));
        float own = 0;
        for (int h : quiet) for (int j : under_[size_t(h)]) own += power(units[size_t(j)], true);
        if (own < 4 * beaten || own < 60) continue;
        int sent = 0;
        for (int h : quiet) if (!hqs[size_t(h)].held && !(rests(h) && faces(h)) && !(waits && me == player && (hqs[size_t(h)].leave == Hq::ByCourse || hqs[size_t(h)].leave == Hq::Stays)) && !hqs[size_t(h)].own) for (int j : under_[size_t(h)]) {        // from an army the player leads nobody is taken
            Unit& u = units[size_t(j)];
            if (sent >= 3) break;
            if (u.post >= 0 || u.spare || u.goes || u.stand >= 0) continue;                // nor from a corps of it that he leads: whoever has a place by his order keeps it
            if (!u.inField() || u.state != State::Ready || u.held || hour < u.detached || u.train != Rail::None || types[size_t(u.type)].local || hostileNear(u.cell, me) || expected(me, u.cell, 5) > 5 || haul[size_t(u.cell)] < 0 || haul[size_t(u.cell)] > 60) continue;
            int to = -1;
            float worst = 1;                                    // whoever has the most before him for what he has, and no more than he needs
            for (int k : needy) {
                float has = 1;
                for (int i : under_[size_t(k)]) has += power(units[size_t(i)], false);
                if (const float v = expected(me, hqs[size_t(k)].cell, 12) / has; v > worst) worst = v, to = k;
            }
            if (to < 0 || !entrain(j, hqs[size_t(to)].cell)) continue;
            u.hq = int16_t(to), ++sent;
            if (u.origin == u.hq) u.origin = -1;                // the general staff has sent it back itself: groups.cpp
            say(Event::Note, me, u.cell, 0, u.name + " leaves by rail for " + hqs[size_t(to)].name, true).unit = j;
        }
    }
}
}  // namespace campaign
