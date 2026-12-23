// An attack out of a front (docs/orders.md, rules 15 to 17; docs/campaign.md, "An attack out of a front"). An army that holds one (front.cpp) is sent ahead: its reserve
// goes and whoever can be missed, the others keep the front manned, and that comes after them. What he has signed is a goal, an hour and a price in men. It ends for one of
// seven reasons, holds where it stands, and says which it was; at the goal the front runs there, and all have posts again.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// All ours.
constexpr float kMost[] = {2.5f, 3.5f, 6.0f};                   // km a battalion of those who stay, as shared() counts them: until then divisions of the line go too, by price
constexpr int kLeast[] = {30, 40, 50}, kTop[] = {50, 67, 75};    // of a hundred divisions so many go in any case, and at most
constexpr float kFurther = 6.0f;                                // the same when he asks for more
constexpr int kLook = 3;                                        // hours between two looks of its staff
constexpr int kStep = 3;                                        // squares ahead of a division its next task lies; of one on wheels twice that
constexpr int kLeash[] = {3, 5, 99};                            // squares nobody goes further than the last quarter of them, by price
constexpr int kStuckFor[] = {24, 48, 96};                       // hours without coming nearer after which it is held up, by price
constexpr float kWants = 2.5f;                                  // times what an enemy is worth where he stands: so much goes at him, the others go on
constexpr int kRestFor = 48;

std::string count(int64_t n) { std::string s = std::to_string(n); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
int64_t about(int64_t n) { return n < 100 ? n : n < 1000 ? (n + 5) / 10 * 10 : (n + 50) / 100 * 100; }
std::string days(int n) { static const char* w[] = {"no days", "a day", "two days", "three days", "four days", "five days", "six days"}; return n >= 0 && n < 7 ? w[n] : std::to_string(n) + " days"; }
float fit(const Unit& u, const Type& t) { const float n = t.battalions > 0 ? float(t.battalions) : float(u.start) / 900; return std::max(0.5f, n * float(u.men) / float(std::max(1, u.start))); }
}  // namespace

// Out of a front, or, where his armies wait for him, any attack he has painted: then the whole army goes, and nobody stays.
bool Campaign::striking(const Hq& q) const { return q.runs && q.level <= 2 && q.running.stance == Stance::Attack && q.running.objective >= 0 && (q.running.against || (waits && q.nation == player)) && war(q.nation); }

void Campaign::drop(Hq& q) { q.stopped = false, q.ended = Hq::Under, q.began = -1, q.menThen = q.spent = q.total = q.reckoned = 0, q.by = q.best = q.bestAt = q.dryAt = -1; }

std::vector<int> Campaign::goers(int h) const {
    std::vector<int> out;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.goes && !u.gone_() && mans(h, u)) out.push_back(i);        // not of a corps he leads by itself since
    return out;
}

float Campaign::dares(const Unit& u) const {
    if (!u.goes) return 0;
    for (int h = u.hq, k = 0; h >= 0 && k < 8; h = hqs[size_t(h)].parent, ++k) if (const Hq& q = hqs[size_t(h)]; striking(q)) return q.running.price == Directive::Careful ? 1.0f : q.running.price == Directive::Steady ? 0.67f : 0.0f;
    return 0;
}

// ---- Who goes ----------------------------------------------------------------------------------------------------------
// Of the line, one after another the one whose neighbours have least to take over and who has not far to the goal, until a battalion there would have more than `most` kilometres; `least` in any case, `top` at most.
std::vector<int> Campaign::spared(int h, std::vector<FrontView::Part>& parts, int32_t goal, float most, int least, int top) const {
    std::vector<int> out;
    const auto& own = under_[size_t(h)];
    double nearest = 1e18;
    for (auto& p : parts) if (p.unit >= 0 && goal >= 0 && std::find(own.begin(), own.end(), p.unit) != own.end()) nearest = std::min(nearest, ground->metres(units[size_t(p.unit)].cell, goal));
    while (int(out.size()) < top) {
        size_t best = parts.size();
        float low = 1e18f, load = 0;
        for (size_t k = 0; k < parts.size(); ++k) if (const auto& p = parts[k]; p.unit >= 0 && std::find(own.begin(), own.end(), p.unit) != own.end()) {
            const Unit& u = units[size_t(p.unit)];
            const Type& t = types[size_t(u.type)];
            if ((u.state != State::Ready && !(companies && u.state == State::Away)) || u.cohesion < kStalled || u.train != Rail::None || t.kind == Type::Fortress || t.local) continue;
            float km = p.load * p.men, men = 0;
            for (size_t o : {k - 1, k + 1}) if (o < parts.size() && parts[o].piece == p.piece && parts[o].unit >= 0) km += parts[o].load * parts[o].men, men += parts[o].men;
            if (men <= 0) continue;                             // nobody beside him: he stays
            const float far = goal >= 0 ? float((ground->metres(u.cell, goal) - nearest) / 60e3) : 0;
            if (const float v = km / men * (t.motorised ? 0.7f : 1.0f) * (1 + far); v < low) low = v, load = km / men, best = k;       // fast ones sooner
        }
        if (best == parts.size() || (load > most && int(out.size()) >= least)) break;
        const auto p = parts[best];                             // what he held falls to his neighbours, to each by his strength
        float men = 0;
        for (size_t o : {best - 1, best + 1}) if (o < parts.size() && parts[o].piece == p.piece && parts[o].unit >= 0) men += parts[o].men;
        for (size_t o : {best - 1, best + 1}) if (o < parts.size() && parts[o].piece == p.piece && parts[o].unit >= 0) parts[o].load += p.load * p.men / men;
        out.push_back(p.unit), parts.erase(parts.begin() + long(best));
    }
    return out;
}

std::map<int, Campaign::Sending> Campaign::sending(const std::vector<int>& who, const std::vector<Directive>& orders) const {
    std::map<int, Sending> out;
    struct Shared { std::vector<int> staffs; std::vector<FrontView::Part> parts; float km = 0, men = 0; };
    std::vector<Shared> fronts_;                                // several armies of one front draw on it one after the other
    for (size_t turn = 0; turn < who.size(); ++turn) if (const int h = who[turn]; h >= 0 && size_t(h) < hqs.size() && painted(hqs[size_t(h)]) && hqs[size_t(h)].running.against && !out.count(h)) {
        const Directive& order = turn < orders.size() ? orders[turn] : hqs[size_t(h)].running;
        const int price = order.price;
        Shared* f = nullptr;
        for (auto& k : fronts_) if (std::find(k.staffs.begin(), k.staffs.end(), h) != k.staffs.end()) f = &k;
        if (!f) {
            const Directive& d = hqs[size_t(h)].running;
            Shared k;
            for (size_t i = 0; i < hqs.size() && i < under_.size(); ++i) if (const Directive& o = hqs[i].running; hqs[i].nation == hqs[size_t(h)].nation && painted(hqs[i]) && o.against == d.against && o.from == d.from && o.to == d.to) k.staffs.push_back(int(i));
            const FrontView v = shared(k.staffs);
            k.parts = v.parts;
            for (auto& p : v.pieces) { k.km += 8; for (size_t i = 1; i < p.size(); ++i) k.km += float(ground->metres(p[i - 1], p[i]) / 1000); }
            for (auto& p : v.parts) if (p.unit >= 0) k.men += p.men;
            for (int i : v.reserve) k.men += fit(units[size_t(i)], types[size_t(units[size_t(i)].type)]);
            fronts_.push_back(std::move(k)), f = &fronts_.back();
        }
        Sending s;
        const auto& own = under_[size_t(h)];
        auto mine = [&](int i) { return i >= 0 && std::find(own.begin(), own.end(), i) != own.end(); };
        s.km = f->km, s.before = f->km / std::max(0.5f, f->men);
        s.go = goers(h);
        const bool under = !s.go.empty();                       // it is attacking already: they go on, to the new goal
        if (!under) for (int i : own) if (const Unit& u = units[size_t(i)]; u.spare && !u.held && mans(h, u) && (u.state == State::Ready || (companies && u.state == State::Away))) s.go.push_back(i), f->men -= fit(u, types[size_t(u.type)]);
        const int back = int(s.go.size());
        int all = back;
        for (auto& p : f->parts) all += mine(p.unit) && types[size_t(units[size_t(p.unit)].type)].kind != Type::Fortress;
        if (!under) for (int i : spared(h, f->parts, order.objective, kMost[price], std::max(std::min(2, all - 1), (all * kLeast[price] + 50) / 100) - back, (all * kTop[price] + 50) / 100 - back)) s.go.push_back(i), f->men -= fit(units[size_t(i)], types[size_t(units[size_t(i)].type)]);
        for (auto& p : f->parts) if (mine(p.unit)) s.stay.push_back(p.unit);
        s.after = f->km / std::max(0.5f, f->men);
        out[h] = std::move(s);
    }
    return out;
}

void Campaign::sendAll(int h) {
    Hq& q = hqs[size_t(h)];
    const bool first = !q.menThen;
    std::vector<int> go;
    for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; !u.goes && u.inField() && !u.held && u.state != State::Mobilising && u.train == Rail::None && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && (u.hq == h || u.hq < 0 || !apart(u.hq))) u.goes = true, q.menThen += u.men, go.push_back(i);
    if (!first) return;                                         // who has come since goes after them
    if (go.empty()) { if (hour % 24 == 0) q.menThen = 0; return; }
    const Reckoning r = reckon(h, q.running, go);
    q.began = -1, q.spent = q.total = 0, q.reckoned = r.men, q.by = std::max(hour, q.running.begins) + r.days * 24, q.best = -1, q.dryAt = -1, q.until = hour;
}
void Campaign::sendOut(const std::vector<int>& who) {
    for (auto& [h, s] : sending(who)) {
        Hq& q = hqs[size_t(h)];
        if (s.go.empty()) { endStrike(h, Hq::Held); continue; }
        const Reckoning r = reckon(h, q.running, s.go);
        for (int i : s.go) { Unit& u = units[size_t(i)]; u.post = -1, u.spare = false, u.goes = true, q.menThen += u.men; }
        q.began = -1, q.spent = q.total = 0, q.reckoned = r.men, q.by = std::max(hour, q.running.begins) + r.days * 24, q.best = -1, q.dryAt = -1, q.until = hour;
        say(Event::Note, q.nation, q.running.objective, 1, q.name + " sends " + std::to_string(s.go.size()) + " division" + (s.go.size() == 1 ? "" : "s") + " towards " + place(q.running.objective) + "; " + std::to_string(s.stay.size()) + " hold the front", true).hq = h;
    }
}

// ---- What its staff thinks of it ---------------------------------------------------------------------------------------
// By the rules of fight(): how long a defender lasts against so much, and what that costs. Only of whom its country knows.
Campaign::Reckoning Campaign::reckon(int h, const Directive& d, const std::vector<int>& go) const {
    Reckoning r;
    if (go.empty() || d.objective < 0) return r;
    const Ground& g = *ground;
    const uint8_t me = hqs[size_t(h)].nation;
    double x = 0, y = 0;
    float strength = 0, fast = 0;
    int64_t men = 0;
    for (int i : go) { const Unit& u = units[size_t(i)]; const float p = power(u, true); x += g.x(u.cell), y += g.y(u.cell), strength += p, men += u.men; if (types[size_t(u.type)].motorised) fast += p; }
    r.limit = int(share(d.price) * float(men));
    std::vector<std::pair<double, double>> way{{x / double(go.size()), y / double(go.size())}};
    for (int32_t c : d.axis) way.push_back({g.x(c), g.y(c)});
    way.push_back({g.x(d.objective), g.y(d.objective)});
    double squares = 0;
    for (size_t k = 1; k < way.size(); ++k) squares += std::hypot(way[k].first - way[k - 1].first, way[k].second - way[k - 1].second);
    r.km = float(squares * 8);
    const double wide = std::max(1.5, double(go.size()) * 0.375 + 1);          // as advance() spreads them
    float hours = 0, lose = 0;
    if (me < seen_.size()) for (auto& s : seen_[me]) {
        double off = 1e18;
        for (size_t k = 1; k < way.size(); ++k) {
            const double dx = way[k].first - way[k - 1].first, dy = way[k].second - way[k - 1].second, t = std::clamp(((g.x(s.first) - way[k - 1].first) * dx + (g.y(s.first) - way[k - 1].second) * dy) / std::max(0.01, dx * dx + dy * dy), 0.0, 1.0);
            off = std::min(off, std::hypot(g.x(s.first) - way[k - 1].first - t * dx, g.y(s.first) - way[k - 1].second - t * dy));
        }
        if (off > wide) continue;
        const float there = worth(me, s.first), with = std::min(strength, kWants * there + 10), odds = std::clamp(with / std::max(1.0f, there), 0.3f, 12.0f), last = 43 / std::pow(odds, 0.8f);
        ++r.foe, lose += 1.5f * 1.2f * std::min(there, with * 3) * last * 0.75f, hours += last * with / std::max(1.0f, strength);
    }
    r.men = std::min(int(lose), int(men / 4));                  // and up to two and a half times that: of 10th Army's attacks on Kielce it knew two to four divisions, met more, and lost one to three times this
    r.days = std::max(1, int(std::ceil(squares / (fast > strength * 0.3f ? 4.5 : 3.0) + double(hours) / 14)));
    return r;
}

// ---- Under way ---------------------------------------------------------------------------------------------------------
void Campaign::strikes() {
    for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& q = hqs[h];
        if (q.menThen && q.runs && q.running.stance == Stance::Attack && !war(q.nation)) {        // peace: they hold the front they came from, or are their staff's again
            for (int i : goers(int(h))) units[size_t(i)].goes = false;
            if (q.running.against) holds(q); else { releaseHq(int(h)); if (waits && q.nation == player) q.leave = Hq::Unsaid; }
            drop(q), q.wants = Hq::Nothing, q.said.clear();
            continue;
        }
        if (!striking(q)) continue;
        const uint8_t o = owner[size_t(q.running.objective)];
        if (q.menThen || q.stopped) {                           // also while it stands still, or waits for his answer: then that is no question any more
            if (friends(q.nation, o)) { endStrike(int(h), Hq::AtGoal); continue; }
            if (!enemies(q.nation, o) || nations[o].fallen) { endStrike(int(h), Hq::Nobody); continue; }
        }
        if (q.ended || q.stopped) continue;
        if (!q.running.against && hour >= q.running.begins - 24 && (!q.menThen || hour % 6 == 0)) sendAll(int(h));
        if (!q.menThen) continue;
        if (q.running.begins > hour && q.began >= 0) continue;  // rests, by his order
        if (hour < q.until && !(q.running.begins >= 0 && q.running.begins <= hour)) continue;
        q.until = hour + kLook;
        const auto go = goers(int(h));
        if (go.empty()) { endStrike(int(h), Hq::Held); continue; }
        if (q.running.begins <= hour && (q.began < 0 || q.running.begins >= 0)) {
            if (q.began < 0) q.began = hour;
            q.running.begins = -1, q.best = -1, q.dryAt = -1;
            if (q.orderIn < 0) q.order.begins = -1;
        }
        advance(int(h));
        if (q.began < 0) continue;                              // on their way to where it begins
        int near = 0, n = 0, dry = 0, cut = 0;
        for (int i : go) { const Unit& u = units[size_t(i)]; if (!u.inField()) continue; near += ground->apart(u.cell, q.running.objective), ++n, dry += stores(u) < 90, cut += u.cut >= 24; }
        if (!n) continue;
        const int mean = near * 10 / n, price = q.running.price;
        if (q.best < 0 || mean <= q.best - 3) q.best = mean, q.bestAt = hour;
        if (dry * 2 < n) q.dryAt = -1; else if (q.dryAt < 0) q.dryAt = hour;
        const float part = share(q.running.price);
        if (part > 0 && float(q.spent) >= part * float(q.menThen)) endStrike(int(h), Hq::Paid);
        else if (cut * (price == Directive::Any ? 2 : 4) >= n) endStrike(int(h), Hq::CutOff);
        else if (q.dryAt >= 0 && hour >= q.dryAt + 24) endStrike(int(h), Hq::Dry);
        else if (hour >= q.bestAt + kStuckFor[price]) endStrike(int(h), Hq::Held);
    }
}

// Side by side towards the next place, on a front they can fill: whoever knows of an enemy on their way goes at him, as many as he needs, and the others go on. Nobody leads
// the last of them by more than his price allows.
void Campaign::advance(int h) {
    Hq& q = hqs[size_t(h)];
    const Directive& d = q.running;
    const Ground& g = *ground;
    const uint8_t me = q.nation;
    std::vector<int> go;
    for (int i : goers(h)) if (const Unit& u = units[size_t(i)]; u.inField() && !u.held && u.train == Rail::None && (u.state == State::Ready || (companies && u.state == State::Away)) && hour >= u.detached) go.push_back(i);
    if (go.empty()) return;
    const int delay = q.began < 0 || hour < q.began + 6 ? (nations[me].planHours + 1) / 4 : 1;
    if (q.began < 0) {                                          // before the hour: to the part of our front that lies nearest to the goal, and there they rest
        std::vector<std::pair<double, int32_t>> door;
        const int32_t first = d.axis.empty() ? d.objective : d.axis[0];
        double x = 0, y = 0;
        for (int i : go) x += g.x(units[size_t(i)].cell), y += g.y(units[size_t(i)].cell);
        const int32_t middle = int(y / double(go.size())) * g.w + int(x / double(go.size()));
        for (auto& p : d.against ? stretch(me, d) : border(me, nations[me].foes).pieces) for (int32_t c : p) if (within(d, c) && g.apart(c, middle) <= 20) door.push_back({g.metres(c, first) + 0.5 * g.metres(c, middle), c});
        std::sort(door.begin(), door.end()), door.erase(std::unique(door.begin(), door.end()), door.end());
        if (door.empty()) return;
        std::vector<int32_t> to;
        for (auto& k : door) if (to.size() < (go.size() + 1) / 2) to.push_back(k.second);
        std::vector<int> room(to.size(), 2);
        auto place_ = [&](const Unit& u) { const int32_t t = u.nextTarget >= 0 ? u.nextTarget : u.target; return (u.nextTarget >= 0 ? u.nextMission : u.mission) == Mission::Hold ? size_t(std::find(to.begin(), to.end(), t) - to.begin()) : to.size(); };
        for (int i : go) if (const size_t k = place_(units[size_t(i)]); k < to.size()) --room[k];
        for (int i : go) {
            Unit& u = units[size_t(i)];
            if (place_(u) < to.size()) continue;
            size_t best = 0;
            for (size_t k = 1; k < to.size(); ++k) if ((room[k] > 0) > (room[best] > 0) || ((room[k] > 0) == (room[best] > 0) && g.metres(u.cell, to[k]) < g.metres(u.cell, to[best]))) best = k;
            --room[best], send(u, Mission::Hold, to[best], delay, true);
        }
        return;
    }
    while (size_t(q.leg) + 1 < q.legs.size() && !enemies(me, owner[size_t(q.legs[size_t(q.leg)].cell)])) ++q.leg;
    const int32_t to = size_t(q.leg) < q.legs.size() ? q.legs[size_t(q.leg)].cell : d.objective;
    std::vector<int> xs, ys;
    for (int i : go) xs.push_back(g.x(units[size_t(i)].cell)), ys.push_back(g.y(units[size_t(i)].cell));
    std::sort(xs.begin(), xs.end()), std::sort(ys.begin(), ys.end());
    const double cx = xs[xs.size() / 2], cy = ys[ys.size() / 2], l = std::max(0.5, std::hypot(g.x(to) - cx, g.y(to) - cy)), ax = (g.x(to) - cx) / l, ay = (g.y(to) - cy) / l;
    struct Man { int unit; double lon, lat; int32_t target = -1; };
    std::vector<Man> men;
    for (int i : go) { const Unit& u = units[size_t(i)]; const double x = g.x(u.cell) - cx, y = g.y(u.cell) - cy; men.push_back({i, x * ax + y * ay, y * ax - x * ay}); }        // lat: to the left
    std::vector<double> lons;
    for (auto& m : men) if (units[size_t(m.unit)].cohesion >= kStalled) lons.push_back(m.lon);
    std::sort(lons.begin(), lons.end());
    const double last = lons.empty() ? 0 : lons[lons.size() / 4], ahead = last + kLeash[d.price], wide = std::max(1.0, double(men.size()) * 0.75);
    // Whom they know of before them, the nearest first.
    struct Pair { int far; size_t man; int32_t cell; };
    std::vector<Pair> pairs;
    std::map<int32_t, float> sent;
    for (auto& s : seen_[me]) {
        const int32_t c = s.first;
        if (beyond(me, c) || !within(d, c) || worth(me, c) <= 0.5f) continue;
        const double x = g.x(c) - cx, y = g.y(c) - cy, lon = x * ax + y * ay, lat = y * ax - x * ay;
        if (lon > l + 1.5 || lon > ahead + 1 || std::fabs(lat) > wide / 2 + 1.5) continue;
        sent[c] = 0;
        for (size_t k = 0; k < men.size(); ++k) if (const int far = g.apart(units[size_t(men[k].unit)].cell, c); far <= kStep + 1 && lon >= men[k].lon - 1.5) pairs.push_back({far, k, c});
    }
    std::stable_sort(pairs.begin(), pairs.end(), [](const Pair& a, const Pair& b) { return a.far < b.far; });
    // Who is at one already stays at him.
    for (auto& m : men) if (const int32_t c = units[size_t(m.unit)].assault; c >= 0) m.target = c, sent[c] += power(units[size_t(m.unit)], true);
    for (auto& p : pairs) if (men[p.man].target < 0 && sent[p.cell] < kWants * worth(me, p.cell) + 10) men[p.man].target = p.cell, sent[p.cell] += power(units[size_t(men[p.man].unit)], true);
    // The others along their lanes.
    std::vector<size_t> order(men.size());
    for (size_t k = 0; k < order.size(); ++k) order[k] = k;
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return men[a].lat != men[b].lat ? men[a].lat < men[b].lat : men[a].unit < men[b].unit; });
    std::vector<Task> tasks;
    for (size_t k = 0; k < order.size(); ++k) {
        Man& m = men[order[k]];
        if (m.target < 0) {
            const double lane = ((double(k) + 0.5) / double(order.size()) - 0.5) * wide * std::clamp((l - m.lon) / 6, 0.25, 1.0), step = units[size_t(m.unit)].type >= 0 && types[size_t(units[size_t(m.unit)].type)].motorised ? 2 * kStep : kStep, lon = std::min(l, std::max(m.lon, std::min(m.lon + step, ahead))), lat = m.lat + std::clamp(lane - m.lat, -2.0, 2.0);
            if (l - m.lon <= 1.5) m.target = to;                // before it: into it
            for (double off = 1; off > 0.05 && m.target < 0; off -= 0.25) {
                const int x = std::clamp(int(std::lround(cx + ax * lon - ay * lat * off)), 0, g.w - 1), y = std::clamp(int(std::lround(cy + ay * lon + ax * lat * off)), 0, g.h - 1);
                m.target = landing(y * g.w + x, me);
                if (m.target >= 0 && (!within(d, m.target) || beyond(me, m.target))) m.target = -1;
            }
            if (m.target < 0) m.target = to;
            // As good as where he is going already: he keeps his road.
            if (const Unit& u = units[size_t(m.unit)]; u.mission == Mission::Attack && u.told && u.nextTarget < 0 && u.target >= 0 && g.apart(u.target, m.target) <= 1 && g.apart(u.cell, u.target) >= 2) m.target = u.target;
        }
        tasks.push_back({m.unit, Mission::Attack, m.target});
    }
    spread(tasks, me);
    for (auto& t : tasks) send(units[size_t(t.unit)], t.mission, t.target, delay, true);
    q.plan = Hq::Drive, q.objective = d.objective;
}

// Men lost, every hour, before rest() puts them to the books.
void Campaign::spend() {
    for (size_t h = 0; h < hqs.size(); ++h) if (Hq& q = hqs[h]; q.menThen && !q.ended && striking(q)) for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.goes && u.lost > 0 && (!u.gone_() || u.endHour == hour)) q.spent += u.lost, q.total += u.lost;
}

// ---- The end, and his word ------------------------------------------------------------------------------------------------
void Campaign::reach(int h) {
    const Directive d = hqs[size_t(h)].running;
    if (d.from < 0 || d.to < 0 || d.objective < 0) return;
    int32_t tip = -1;
    double m = 60e3;
    for (auto& p : border(hqs[size_t(h)].nation, whom(hqs[size_t(h)].nation, d)).pieces) for (int32_t q : p) if (const double x = ground->metres(q, d.objective); x < m) m = x, tip = q;
    if (tip < 0) return;
    for (auto& p : stretch(hqs[size_t(h)].nation, d)) if (std::find(p.begin(), p.end(), tip) != p.end()) return;
    const bool left = ground->metres(tip, d.from) < ground->metres(tip, d.to);
    for (Hq& q : hqs) if (q.nation == hqs[size_t(h)].nation) for (Directive* o : {&q.running, &q.order}) if (o->against == d.against && o->from == d.from && o->to == d.to) (left ? o->from : o->to) = tip;
}

// No attack any more: they hold the front. What he has signed meanwhile stays on the wire.
void Campaign::holds(Hq& q) {
    q.running.stance = q.stance = Stance::Hold, q.running.objective = -1, q.running.begins = -1, q.running.axis.clear(), q.running.left.clear(), q.running.right.clear();
    q.legs.clear(), q.leg = 0, q.plan = Hq::None, q.objective = -1;
    if (q.orderIn < 0) q.order = q.running;
}

void Campaign::endStrike(int h, Hq::End why) {
    Hq& q = hqs[size_t(h)];
    const int32_t goal = q.running.objective;
    if (!q.running.against && (why == Hq::AtGoal || why == Hq::Nobody)) {          // the whole army was sent: it waits for the next word where it is, as ever. waits.cpp
        if (why == Hq::AtGoal) { onward(h); if (!q.runs) for (int i : goers(h)) units[size_t(i)].goes = false; if (!q.runs) drop(q); return; }
        const bool wire = q.orderIn >= 0;
        if (wire) { q.runs = false, drop(q); return; }
        releaseHq(h), q.leave = Hq::Unsaid, come(h, Hq::Reached, q.name + " has stopped: there is no enemy " + (place(goal)[0] >= 'a' ? "" : "at ") + place(goal) + " any more.");
        return await(h);
    }
    q.ended = why, q.stopped = false;
    const int delay = (nations[q.nation].planHours + 1) / 4;
    int near = 999;
    for (int i : goers(h)) if (Unit& u = units[size_t(i)]; u.inField() && !u.held) { near = std::min(near, ground->apart(u.cell, goal)); if (why != Hq::AtGoal) send(u, Mission::Hold, u.cell, delay, true); }
    const std::string at_ = place(goal), where = near >= 999 || near <= 1 ? "before " + at_ : std::to_string(near * 8) + " km from " + at_;
    std::string s = q.name;
    if (why == Hq::AtGoal && near > 3) s = at_ + " has been taken before " + q.name + " was there. It holds its front.";
    else if (why == Hq::AtGoal) s += " has reached " + at_ + " and holds its front from there.";
    else {
        s += " has stopped " + where + ": ";
        s += why == Hq::Paid ? "it has paid the price you set, " + count(about(q.spent)) + " men." : why == Hq::Dry ? "for a day most of its divisions have had nothing to shoot or drive with." : why == Hq::CutOff ? "its divisions are cut off." : why == Hq::Nobody ? "there is no enemy there any more." : "";
        if (why == Hq::Held) {
            int all = 0, by[9] = {}, most = 0;
            for (int i : goers(h)) if (const Unit& u = units[size_t(i)]; u.inField()) ++all, ++by[u.cohesion < kStalled ? size_t(Reason::Worn) : size_t(u.reason)];
            for (int k = 1; k < 9; ++k) if (by[k] > by[most] || !most) most = k;
            const std::string w = by[most] ? words(Reason(most)) : "", since = "no nearer for " + days(kStuckFor[q.running.price] / 24);
            if (!all) s += "nobody is left to go on.";
            else s += since + (w.empty() ? "." : ": " + w + (all == 1 ? "." : ", say " + (by[most] < all ? std::to_string(by[most]) + " of its " + std::to_string(all) + " divisions." : all == 2 ? "both its divisions." : "all its " + std::to_string(all) + " divisions.")));
        }
    }
    if (why == Hq::AtGoal || why == Hq::Nobody) {               // the front has come with them: they hold it
        if (near <= 3) reach(h);
        holds(q);
        for (int i : goers(h)) units[size_t(i)].goes = false;
        std::vector<int> all;                                   // and all have their posts at once: what he is asked now counts on them
        for (size_t k = 0; k < hqs.size(); ++k) if (const Directive &a = hqs[k].running, &b = q.running; hqs[k].nation == q.nation && painted(hqs[k]) && a.against == b.against && a.from == b.from && a.to == b.to) all.push_back(int(k));
        man(all);
        if (!q.runs) return;                                    // there is no such front any more, and that has been said
    }
    if (waits && q.nation == player && q.orderIn < 0) come(h, why == Hq::AtGoal ? Hq::Reached : Hq::HeldUp, s);
    else say(why == Hq::AtGoal ? Event::Done : Event::Front, q.nation, goal, 2, s, true).hq = h;
}

void Campaign::pause(int h) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    if (!striking(q) || q.stopped) return;
    q.stopped = true, q.ended = Hq::Under, q.wants = Hq::Nothing, q.said.clear();
    if (q.began < 0) {                                          // before its hour: back to their posts, and Start tells them off again
        for (int i : goers(h)) units[size_t(i)].goes = false;
        q.menThen = 0, q.plan = Hq::None;
    } else for (int i : goers(h)) if (Unit& u = units[size_t(i)]; u.inField() && !u.held) send(u, Mission::Hold, u.cell, (nations[q.nation].planHours + 1) / 4, true);
}
void Campaign::resume(int h) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    if (!striking(q) || !q.stopped) return;
    q.stopped = false, q.until = hour, q.best = -1, q.dryAt = -1;
    if (q.running.begins <= hour) q.running.begins = q.order.begins = -1;
    if (!q.menThen) q.plan = Hq::None;
}

void Campaign::again(int h) {
    if (h < 0 || size_t(h) >= hqs.size() || !striking(hqs[size_t(h)]) || !hqs[size_t(h)].ended) return;
    const auto price = hqs[size_t(h)].running.price;
    answer(h, After::GoOn);
    if (Hq& q = hqs[size_t(h)]; striking(q)) { q.running.price = price; if (q.orderIn < 0) q.order.price = price; }
}

std::vector<std::pair<int32_t, int>> Campaign::beyondGoal(int h) const {
    const Hq& q = hqs[size_t(h)];
    const Ground& g = *ground;
    auto near = [&](int32_t cell) { double m = 1e18; for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField()) m = std::min(m, g.metres(u.cell, cell)); return m / 1000; };
    std::vector<std::pair<double, int32_t>> best;
    for (auto& t : g.cities) if (t.people >= 20 && enemies(q.nation, owner[size_t(t.cell)]) && !beyond(q.nation, t.cell)) if (const double km = near(t.cell); km > 12 && km < 150) best.push_back({km / 3 - std::min(40.0, double(t.people) / 10), t.cell});
    std::sort(best.begin(), best.end());
    std::vector<std::pair<int32_t, int>> out;
    for (auto& [v, c] : best) if (out.size() < 2 && std::none_of(out.begin(), out.end(), [&](auto& o) { return g.apart(o.first, c) <= 4; })) out.push_back({c, int(near(c) + 0.5)});
    return out;
}

int Campaign::more(int h) const {
    if (h < 0 || size_t(h) >= hqs.size() || !painted(hqs[size_t(h)]) || !hqs[size_t(h)].running.against) return 0;
    int n = 0;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.spare && !u.held && mans(h, u) && u.state == State::Ready && u.cohesion >= kStalled) ++n;
    auto parts = front(h).parts;
    const int want = std::max(1, int(goers(h).size()) / 3);
    return std::min(want, n + int(spared(h, parts, hqs[size_t(h)].running.objective, kFurther, 0, std::max(0, want - n)).size()));
}

void Campaign::answer(int h, After what) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    q.wants = Hq::Nothing, q.said.clear(), q.asked = hour;
    if (!striking(q)) { drop(q); return; }                      // it holds its front already
    const auto go = goers(h);
    int64_t men = 0;
    for (int i : go) men += units[size_t(i)].men;
    if (what == After::Hold && !q.running.against) return stay(h);
    if (what == After::Hold || go.empty()) {
        for (int i : go) units[size_t(i)].goes = false;
        holds(q);
        drop(q);
        return;
    }
    if (what == After::Reserve) {
        std::vector<int> with;
        const int want = more(h);
        for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; int(with.size()) < want && u.spare && !u.held && mans(h, u) && u.state == State::Ready && u.cohesion >= kStalled) with.push_back(i);
        auto parts = front(h).parts;
        for (int i : spared(h, parts, q.running.objective, kFurther, 0, want - int(with.size()))) with.push_back(i);
        for (int i : with) { Unit& u = units[size_t(i)]; u.post = -1, u.spare = false, u.goes = true, men += u.men; }
    }
    if (what == After::GoOn) q.running.price = Directive::Any;
    if (what == After::Harder && q.running.price < Directive::Any) q.running.price = Directive::Price(q.running.price + 1);
    q.running.begins = what == After::Rest ? hour + kRestFor : -1;
    if (q.orderIn < 0) q.order.price = q.running.price, q.order.begins = q.running.begins;
    q.ended = Hq::Under, q.stopped = false, q.menThen = int32_t(men), q.spent = 0, q.until = hour, q.best = -1, q.dryAt = -1, q.began = std::max(q.began, 0);
    q.by = std::max(hour, q.running.begins) + reckon(h, q.running, goers(h)).days * 24;
}
}  // namespace campaign
