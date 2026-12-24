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
constexpr int kLook = 3;                                        // hours between two looks of its staff
constexpr int kStep = 3;                                        // squares ahead of a division its next task lies; of one on wheels twice that
constexpr int kLeash[] = {3, 5, 99};                            // squares nobody goes further than the last quarter of them, by price
constexpr int kStuckFor[] = {36, 48, 96};                       // hours without coming nearer after which it is held up, by price
constexpr float kWants = 2.5f;                                  // times what an enemy is worth where he stands: so much goes at him, the others go on
constexpr int kRestFor = 48;

std::string count(int64_t n) { std::string s = std::to_string(n); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
int64_t about(int64_t n) { return n < 100 ? n : n < 1000 ? (n + 5) / 10 * 10 : (n + 50) / 100 * 100; }
std::string days(int n) { static const char* w[] = {"no days", "a day", "two days", "three days", "four days", "five days", "six days"}; return n >= 0 && n < 7 ? w[n] : std::to_string(n) + " days"; }
std::string near_(const std::string& place) { return !place.empty() && place[0] >= 'a' && place[0] <= 'z' ? place : "at " + place; }
float fit(const Unit& u, const Type& t) { const float n = t.battalions > 0 ? float(t.battalions) : float(u.start) / 900; return std::max(0.5f, n * float(u.men) / float(std::max(1, u.start))); }
}  // namespace

// ---- The phase of an attack ----------------------------------------------------------------------------------------------
// Everything that hangs on it is set here and nowhere else: who goes, the numbers, what those divisions are told. Signed: nobody is told off yet; the front is held, or the army
// holds where it is. Gathers: those who go stand ready for the hour. Goes. Rests: until running.begins. Halted: by him, before its hour (then nobody is told off) or under way.
// Stands: it has stopped by itself, `ended` says why, and he is asked.
bool Campaign::striking(const Hq& q) const { return q.phase != Hq::NoAttack; }
bool Campaign::toldOff(const Hq& q) const { return q.phase == Hq::Gathers || q.phase == Hq::Goes || q.phase == Hq::Rests || q.phase == Hq::Stands || (q.phase == Hq::Halted && q.began >= 0); }
// An order that is an attack of this kind: out of a front, or, where his armies wait for him, any he has painted: then the whole army goes, and nobody stays.
bool Campaign::assault(const Hq& q, const Directive& d) const { return q.level <= 2 && d.stance == Stance::Attack && d.objective >= 0 && (d.against || (waits && q.nation == player)); }

// Who belongs to it, asked by everybody: told off for it, alive, not in his own hand, not on a train, and under no corps with a word of its own.
bool Campaign::with(int h, const Unit& u) const { return u.goes && !u.gone_() && !u.held && u.fresh < 0 && u.train == Rail::None && mans(h, u); }
std::vector<int> Campaign::goers(int h) const {
    std::vector<int> out;
    for (int i : under_[size_t(h)]) if (with(h, units[size_t(i)])) out.push_back(i);
    return out;
}

// Whose attack it goes with, -1: none any more. Whoever has come under another staff meanwhile does not.
int Campaign::whose(const Unit& u) const {
    for (int h = u.hq, k = 0; u.goes && h >= 0 && k < 8; h = hqs[size_t(h)].parent, ++k) {
        if (toldOff(hqs[size_t(h)])) return h;
        if (apart(h)) return -1;
    }
    return -1;
}

// They hold where they are. all: also whoever is about something older, as one whose army has begun to attack elsewhere.
void Campaign::stand(int h, bool all) {
    const int delay = (nations[hqs[size_t(h)].nation].planHours + 1) / 4;
    for (int i : under_[size_t(h)]) {
        Unit& u = units[size_t(i)];
        if (all ? u.held || u.train != Rail::None || u.fresh >= 0 || !mans(h, u) || types[size_t(u.type)].kind == Type::Fortress || u.post >= 0 || u.spare : !with(h, u)) continue;
        if (!u.inField() || u.state == State::Mobilising) continue;
        if (!all || u.mission == Mission::Attack || (u.nextTarget >= 0 && u.nextMission == Mission::Attack) || (u.mission == Mission::Hold && u.target != u.cell)) send(u, Mission::Hold, u.cell, delay, true);
    }
}

void Campaign::turn(int h, Hq::Phase to, Hq::End why) {
    Hq& q = hqs[size_t(h)];
    const bool under = toldOff(q);
    q.phase = to, q.ended = why, q.until = hour, q.gain = q.best = 0, q.bestAt = hour, q.dryAt = -1;
    if (waits) q.wants = Hq::Nothing, q.said.clear();           // whoever has something to ask says so after this
    switch (to) {
    case Hq::NoAttack: case Hq::Signed:
        for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; u.goes && !ownStrike(u, h)) u.goes = false;
        if (to == Hq::NoAttack && (why == Hq::AtGoal || why == Hq::Nobody)) break;          // the slip still speaks of it
        static_cast<Account&>(q) = {}, q.bestAt = hour;
        if (to == Hq::Signed && hour < q.running.begins - 24) stand(h, true);              // until then it holds
        if (q.running.against) q.plan = Hq::None;               // and those who had gone get their posts
        break;
    case Hq::Gathers: break;
    case Hq::Goes:
        for (int i : goers(h)) units[size_t(i)].left = -1;      // from here on
        if (q.began < 0) q.began = hour;
        q.running.begins = -1;
        if (q.orderIn < 0) q.order.begins = -1;
        break;
    case Hq::Halted:
        if (!under || q.began < 0) {                            // before its hour: to their posts, or where they are if they have none
            stand(h, true);
            for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; u.goes && !ownStrike(u, h)) u.goes = false;
            q.began = -1, q.plan = Hq::None;
        } else stand(h, false);
        break;
    case Hq::Rests: case Hq::Stands: stand(h, false); break;
    default: break;
    }
}

// This staff has another word now: neither its own attack nor the one its divisions went along with counts any more.
void Campaign::quit(int h) {
    if (hqs[size_t(h)].phase || hqs[size_t(h)].ended) turn(h, Hq::NoAttack, Hq::Under);
    if (size_t(h) < under_.size()) for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; u.goes && !ownStrike(u, h)) u.goes = false;
}

// The same attack signed once more, at another price or hour: nobody turns round, and an hour he has not touched stays what it was.
bool Campaign::same(const Hq& q) const { return q.phase && assault(q, q.order) && q.order.objective == q.running.objective && q.order.axis == q.running.axis && (q.order.against != 0) == (q.running.against != 0) && (toldOff(q) || q.order.many == q.running.many); }
void Campaign::amend(int h) {
    Hq& q = hqs[size_t(h)];
    const int was = q.running.begins;
    if (toldOff(q)) q.order.many = q.running.many;              // who goes is settled
    q.orderIn = -1, q.running = q.order;
    if (q.running.begins <= hour) q.running.begins = q.order.begins = -1;
    const int now = q.running.begins;
    switch (q.phase) {
    case Hq::Signed: break;
    case Hq::Gathers: if (now - 24 > hour) turn(h, Hq::Signed, Hq::Under); else q.by += std::max(now, hour) - std::max(was, hour); break;
    case Hq::Goes: if (now > hour) turn(h, Hq::Rests, Hq::Under); break;
    case Hq::Rests: if (now < 0) turn(h, Hq::Goes, Hq::Under); else q.by += now - was; break;
    default: resume(h);                                         // it stood, and he has pressed Start
    }
    dueBy(q);
}
void Campaign::dueBy(Hq& q) { if (waits && q.nation == player && q.by >= 0) q.due = q.by; }

int64_t Campaign::paid(int h) const {
    int64_t men = hqs[size_t(h)].fallen;
    for (int i : goers(h)) men += units[size_t(i)].paid;
    return men;
}
// Each pays for itself: whoever leaves it takes his losses along, and whoever comes brings none.
int Campaign::limit(int h, Directive::Price price, bool anew) const {
    const Hq& q = hqs[size_t(h)];
    const float part = share(price);
    if (part <= 0 || !toldOff(q)) return 0;
    const int64_t lost = anew ? 0 : paid(h);
    int64_t men = lost;
    for (int i : goers(h)) men += units[size_t(i)].men;
    return std::max(1, int(q.total - lost + int64_t(part * float(men))));
}
void Campaign::joins(Unit& u) { if (!u.goes) u.goes = true, u.paid = 0, u.left = -1; u.post = u.stand = -1, u.spare = false; }
// The price counts from nothing.
void Campaign::anew(int h) { hqs[size_t(h)].fallen = 0; for (int i : under_[size_t(h)]) if (units[size_t(i)].goes) units[size_t(i)].paid = 0; }

// The third nearest to the goal and whoever is not eight squares behind him. The others are on their way to it: nobody waits for them, and they are no reason to stop.
std::vector<int> Campaign::closed(int h) const {
    std::vector<int> out;
    std::vector<int> far;
    const int32_t goal = hqs[size_t(h)].running.objective;
    for (int i : goers(h)) if (const Unit& u = units[size_t(i)]; u.inField()) out.push_back(i), far.push_back(ground->apart(u.cell, goal));
    if (out.size() < 2) return out;
    std::sort(far.begin(), far.end());
    const int most = far[std::min<size_t>(2, far.size() - 1)] + 8;
    std::erase_if(out, [&](int i) { return ground->apart(units[size_t(i)].cell, goal) > most; });
    return out;
}

// An army that attacks as a whole has nobody else who sees to its staff, and to those of its corps: whoever is sent to it goes there.
void Campaign::follow(int h) {
    if (hqs[size_t(h)].running.against) return;                 // front.cpp, settle()
    const auto near = closed(h);
    for (size_t k = 0; k < hqs.size(); ++k) if (Hq& q = hqs[k]; int(k) == h || (q.parent == h && !apart(int(k)))) {
        double x = 0, y = 0;
        int n = 0;
        for (int i : near) if (const Unit& u = units[size_t(i)]; int(k) == h || u.hq == int(k)) x += ground->x(u.cell), y += ground->y(u.cell), ++n;
int best = -1;                                          // with the one in the middle: between two groups of them there may be nobody
        double least = 1e18;
        for (int i : near) if (const Unit& u = units[size_t(i)]; int(k) == h || u.hq == int(k)) if (const double m = std::hypot(ground->x(u.cell) - x / n, ground->y(u.cell) - y / n); m < least) least = m, best = u.cell;
        if (best >= 0) q.cell = best;
    }
}

int Campaign::togo(int h) const {
    int near = -1;
    for (int i : goers(h)) if (const Unit& u = units[size_t(i)]; u.inField()) { const int d = ground->apart(u.cell, hqs[size_t(h)].running.objective); near = near < 0 ? d : std::min(near, d); }
    return near;
}

float Campaign::dares(const Unit& u) const {
    const int h = whose(u);
    return h < 0 ? 0.0f : hqs[size_t(h)].running.price == Directive::Careful ? 1.0f : hqs[size_t(h)].running.price == Directive::Steady ? 0.67f : 0.0f;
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
        const Hq& q = hqs[size_t(h)];
        if (toldOff(q)) s.go = goers(h);
        const bool under = !s.go.empty();                       // it is attacking already: they go on, to the new goal
        if (!under) for (int i : own) if (const Unit& u = units[size_t(i)]; u.spare && !u.held && u.train == Rail::None && mans(h, u) && (u.state == State::Ready || (companies && u.state == State::Away))) s.go.push_back(i), f->men -= fit(u, types[size_t(u.type)]);
        if (!under && order.many > 0 && int(s.go.size()) > order.many) {                   // he wants fewer than lie in reserve: the nearest
            std::stable_sort(s.go.begin(), s.go.end(), [&](int a, int b) { return order.objective >= 0 && ground->metres(units[size_t(a)].cell, order.objective) < ground->metres(units[size_t(b)].cell, order.objective); });
            for (size_t k = size_t(order.many); k < s.go.size(); ++k) f->men += fit(units[size_t(s.go[k])], types[size_t(units[size_t(s.go[k])].type)]), s.stay.push_back(s.go[k]);
            s.go.resize(size_t(order.many));
        }
        const int back = int(s.go.size());
        int all = back + int(s.stay.size());
        for (auto& p : f->parts) all += mine(p.unit) && types[size_t(units[size_t(p.unit)].type)].kind != Type::Fortress;
        if (!under) for (int i : order.many > 0 ? spared(h, f->parts, order.objective, 1e9f, order.many - back, order.many - back) : spared(h, f->parts, order.objective, kMost[price], std::max(std::min(2, all - 1), (all * kLeast[price] + 50) / 100) - back, (all * kTop[price] + 50) / 100 - back)) s.go.push_back(i), f->men -= fit(units[size_t(i)], types[size_t(units[size_t(i)].type)]);
        // And if their own staff would say that these are too few, more of the line, up to half of all: what is proposed to him is an attack that somebody believes in, and the slip says how thin the front becomes.
        if (!under && !order.many && price != Directive::Any && order.objective >= 0) while (int(s.go.size()) * 2 < all) {
            const Reckoning r = reckon(h, order, s.go);
            if (s.go.empty() || !r.odds || r.odds >= std::max(100, r.needs)) break;
            const auto one = spared(h, f->parts, order.objective, 1e9f, 1, 1);
            if (one.empty()) break;
            s.go.push_back(one[0]), f->men -= fit(units[size_t(one[0])], types[size_t(units[size_t(one[0])].type)]);
        }
        for (auto& p : f->parts) if (mine(p.unit)) s.stay.push_back(p.unit);
        if (under) for (int i : own) if (const Unit& u = units[size_t(i)]; u.spare && !u.goes && !u.held && u.train == Rail::None && u.inField() && mans(h, u)) s.stay.push_back(i);          // its reserve holds the front too
        s.after = f->km / std::max(0.5f, f->men);
        out[h] = std::move(s);
    }
    return out;
}

// A whole army that goes, and nobody stays.
std::vector<int> Campaign::everybody(int h) const {
    std::vector<int> go;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && !u.held && u.fresh < 0 && u.state != State::Mobilising && u.train == Rail::None && mans(h, u) && types[size_t(u.type)].kind != Type::Fortress) go.push_back(i);
    return go;
}
void Campaign::tellOff(int h, const std::vector<int>& go) {
    Hq& q = hqs[size_t(h)];
    if (go.empty()) return endStrike(h, Hq::Held);
    const Reckoning r = reckon(h, q.running, go);
    turn(h, Hq::Gathers, Hq::Under);
    for (int i : go) { Unit& u = units[size_t(i)]; u.goes = false, joins(u); }
    q.began = -1, q.reckoned = r.men, q.by = std::max(hour, q.running.begins) + r.days * 24, dueBy(q);
    if (!q.running.against) return;
    int stay = 0;
    for (int i : under_[size_t(h)]) stay += units[size_t(i)].post >= 0 || units[size_t(i)].spare;
    say(Event::Note, q.nation, q.running.objective, 1, q.name + " attacks " + (place(q.running.objective)[0] >= 'a' ? "" : "towards ") + place(q.running.objective) + " with " + std::to_string(go.size()) + " division" + (go.size() == 1 ? "" : "s") + (stay == 0 ? "" : stay == 1 ? "; 1 holds the front" : "; " + std::to_string(stay) + " hold the front"), true).hq = h;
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
    float hours = 0, lose = 0, hard = 0;
    std::vector<int32_t> done;                                  // several reports may name one square: what stands there is fought once
    if (me < seen_.size()) for (auto& s : seen_[me]) {
        double off = 1e18;
        for (size_t k = 1; k < way.size(); ++k) {
            const double dx = way[k].first - way[k - 1].first, dy = way[k].second - way[k - 1].second, t = std::clamp(((g.x(s.first) - way[k - 1].first) * dx + (g.y(s.first) - way[k - 1].second) * dy) / std::max(0.01, dx * dx + dy * dy), 0.0, 1.0);
            off = std::min(off, std::hypot(g.x(s.first) - way[k - 1].first - t * dx, g.y(s.first) - way[k - 1].second - t * dy));
        }
        if (off > wide) continue;
        ++r.foe;
        if (std::find(done.begin(), done.end(), s.first) != done.end()) continue;
        done.push_back(s.first), hard = std::max(hard, worth(me, s.first));
        const float there = worth(me, s.first), with = std::min(strength, kWants * there + 10), odds = std::clamp(with / std::max(1.0f, there), 0.3f, 12.0f), last = 43 / std::pow(odds, 0.8f);
        lose += 1.5f * 1.2f * std::min(there, with * 3) * last * 0.75f, hours += last * with / std::max(1.0f, strength);
    }
    if (hard > 1) r.odds = std::clamp(int(100 * strength / hard), 1, 999);      // all of them against the strongest place on the way
    r.needs = int(float(me == player ? std::min<int>(nations[me].boldness, kSigned) : nations[me].boldness) * (d.price == Directive::Careful ? 1.0f : d.price == Directive::Steady ? 0.67f : 0.0f));
    r.men = std::min(int(lose), int(men / 4));                  // and up to two and a half times that: of 10th Army's attacks on Kielce it knew two to four divisions, met more, and lost one to three times this
    // As the ground is where they stand and where they are to go, and by the light there is to fight in: sky.cpp.
    double gets = 0, all = 0;
    for (int i : go) { const Unit& u = units[size_t(i)]; const double k = double(power(u, true)) + 0.1; gets += k * (pace(u, u.cell) + pace(u, d.objective)) / 200.0, all += k; }
    gets = std::clamp(gets / std::max(0.1, all), 0.1, 1.0);
    r.days = std::max(1, int(std::ceil(squares / ((fast > strength * 0.3f ? 4.5 : 3.0) * gets) + double(hours) / (skies_ ? std::clamp(lit(d.objective) / 4.0, 5.0, 14.0) : 14.0))));
    return r;
}

// ---- Under way ---------------------------------------------------------------------------------------------------------
// Every hour. What an attack waits for has come, or it is over.
void Campaign::strikes() {
    for (Unit& u : units) if (u.goes && whose(u) < 0) u.goes = false;
    for (size_t k = 0; k < hqs.size(); ++k) {
        const int h = int(k);
        Hq& q = hqs[k];
        const bool war_ = war(q.nation) && !nations[q.nation].fallen;
        if (!q.phase) {
            if (war_ && q.runs && assault(q, q.running)) turn(h, Hq::Signed, Hq::Under);                  // signed on the eve
            else continue;
        }
        if (!war_) { peaceful(h); continue; }
        const uint8_t o = owner[size_t(q.running.objective)];   // also while it stands still, or waits for his answer: then that is no question any more
        if (friends(q.nation, o)) { endStrike(h, Hq::AtGoal); continue; }
        if (!enemies(q.nation, o) || nations[o].fallen) { endStrike(h, Hq::Nobody); continue; }
        if (q.phase == Hq::Signed && hour >= q.running.begins - 24) {
            if (q.running.against) { const auto all = sending({h}); const auto it = all.find(h); tellOff(h, it == all.end() ? std::vector<int>{} : it->second.go); }
            else tellOff(h, everybody(h));
        }
        if (q.phase == Hq::Signed || q.phase == Hq::Halted || q.phase == Hq::Stands) continue;
        if (!q.running.against && hour % 6 == 0) for (int i : everybody(h)) if (Unit& u = units[size_t(i)]; !u.goes) joins(u);          // who has come since goes after them
        const auto go = goers(h);
        if (go.empty()) { endStrike(h, Hq::Held); continue; }
        if (q.phase == Hq::Rests && hour < q.running.begins) continue;
        if (q.phase != Hq::Goes && q.running.begins <= hour) turn(h, Hq::Goes, Hq::Under);
        if (hour < q.until) continue;
        q.until = hour + kLook, follow(h);
        if (q.phase == Hq::Gathers) { gatherAt(h); continue; }
        advance(h);
        // Nearer is who has come nearer since the last look. Whoever has only just come is counted from then on, so nobody makes the way longer by joining, or by leaving.
        const float n = float(std::max<size_t>(1, go.size()));
        const auto first = closed(h);
        double metres = 0;
        int counted = 0;
        for (int i : go) if (Unit& u = units[size_t(i)]; u.inField()) {
            double way = 0;
            int at_ = u.cell;
            for (size_t l = size_t(q.leg); l < q.legs.size(); ++l) way += ground->metres(at_, q.legs[l].cell), at_ = q.legs[l].cell;
            const int left = int(way);
            if (u.left >= 0 && std::find(first.begin(), first.end(), i) != first.end()) metres += u.left - left, ++counted;          // and who still marches up behind them brings the attack no nearer
            u.left = left;
        }
        if (counted) q.gain += int(metres / counted);
        if (q.gain >= q.best + 2400) q.best = q.gain, q.bestAt = hour;
        int dry = 0, cut = 0;
        for (int i : go) dry += stores(units[size_t(i)]) < 90 || (ground->south() && units[size_t(i)].reason == Reason::NoSupply && ground->desert[size_t(units[size_t(i)].cell)]), cut += units[size_t(i)].cut >= 24;
        if (ground->south() && !(q.heard & 8)) {                // in the desert: who goes on, and who has to stay behind because there is no more bread
            int stay = 0, first_ = -1;
            for (int i : go) if (const Unit& u = units[size_t(i)]; u.inField() && u.reason == Reason::NoSupply && ground->desert[size_t(u.cell)] && stores(u) > 300) if (++stay, first_ < 0 || ground->metres(u.cell, q.running.objective) < ground->metres(units[size_t(first_)].cell, q.running.objective)) first_ = i;
            if (stay) {
                static const char* const many[] = {"none", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"};
                auto word = [&](int k) { return k < 13 ? std::string(many[k]) : std::to_string(k); };
                const Unit& u = units[size_t(first_)];
                const std::string at_ = place(u.cell), where = at_.find(" of ") == std::string::npos ? "at " + at_ : at_;
                const int on = int(go.size()) - stay;
                q.heard |= 8;
                say(Event::Stuck, q.nation, u.cell, 2, q.name + " cannot feed all its divisions any farther: " + (on ? word(stay) + " of " + word(int(go.size())) + (stay == 1 ? " stays " : " stay ") : std::string(stay == 1 ? "it stays " : "they stay ")) + where
                    + (on ? ", " + word(on) + (on == 1 ? " goes on" : " go on") : "") + ". " + tells(living(q.nation, u.cell)), true).hq = h;
            }
        }
        const int price = q.running.price, most = limit(h);
        if (float(dry) * 2 < n) q.dryAt = -1; else if (q.dryAt < 0) q.dryAt = hour;
        if (most && q.total >= most) endStrike(h, Hq::Paid);
        else if (float(cut * (price == Directive::Any ? 2 : 4)) >= n) endStrike(h, Hq::CutOff);
        else if (q.dryAt >= 0 && hour >= q.dryAt + 24) endStrike(h, Hq::Dry);
        else if (hour >= q.bestAt + kStuckFor[price]) endStrike(h, Hq::Held);
        else if (waits && q.nation == player && q.orderIn < 0) question(h);
    }
}

// Peace, or the country has laid down its arms: no attack is left over for a later war. What he has signed meanwhile stays on the wire.
void Campaign::peaceful(int h) {
    Hq& q = hqs[size_t(h)];
    turn(h, Hq::NoAttack, Hq::Under);
    if (q.running.against) return holds(q);
    stand(h, true);
    if (q.orderIn >= 0) { q.runs = false, q.running = {}; return; }
    releaseHq(h);
    if (waits && q.nation == player) q.leave = Hq::Unsaid;
}

// The way is open: before the foremost on wheels nobody is known for days of marching, and the others are far behind and hold them back.
Campaign::Open Campaign::open(int h) const {
    const Hq& q = hqs[size_t(h)];
    const Ground& g = *ground;
    const int32_t goal = q.running.objective;
    Open r;
    if (q.through || q.running.price == Directive::Any) return r;
    int first = -1;
    double behind = 0;
    for (int i : closed(h)) if (const Unit& u = units[size_t(i)]; types[size_t(u.type)].motorised) { if (u.cohesion > 700 && stores(u) > 300 && (first < 0 || g.apart(u.cell, goal) < g.apart(units[size_t(first)].cell, goal))) first = i; } else ++r.slow, behind += g.metres(u.cell, goal);
    if (first < 0 || !r.slow) return r;
    const Unit& u = units[size_t(first)];
    const int all = g.apart(u.cell, goal);
    r.km = (behind / r.slow - g.metres(u.cell, goal)) / 1000, r.far = std::min(6, all);
    if (r.km < 16 || r.far < 4 || hostileNear(u.cell, q.nation) || u.assault >= 0) return r;
    for (int k = 1; k <= r.far; ++k) if (expected(q.nation, (g.y(u.cell) + (g.y(goal) - g.y(u.cell)) * k / all) * g.w + g.x(u.cell) + (g.x(goal) - g.x(u.cell)) * k / all, 2) > 0) return r;
    return r.unit = first, r;
}
// A flank is bare: a stretch of the front beside them that hardly anybody holds, and an enemy before it who is stronger.
int32_t Campaign::bare(int h) const {
    const Hq& q = hqs[size_t(h)];
    const Ground& g = *ground;
    const auto go = goers(h);
    if (!q.running.against || go.size() < 2) return -1;
    const FrontView v = front(h);
    int32_t worst = -1;
    float most = 1.5f;
    for (auto& p : v.parts) if (p.last >= p.first && (p.unit < 0 || p.load > 3 * kMost[1])) {
        const auto& l = v.pieces[size_t(p.piece)];
        for (int k = p.first; k <= p.last; k += 2) {
            const int32_t c = l[size_t(k)];
            if (std::none_of(go.begin(), go.end(), [&](int i) { return g.apart(units[size_t(i)].cell, c) <= 6; })) continue;
            float ours = 5;
            bool held = false;                                  // the attack itself stands there
            for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && g.apart(u.cell, c) <= 2) ours += power(u, false), held |= u.goes;
            if (held) continue;
            if (const float r = expected(q.nation, c, 2) / ours; r > most) most = r, worst = c;
        }
    }
    return worst;
}
// On the way he is asked, only when it is so; and when it is so no longer, the question is gone, whether he has seen it or not. The same one comes again a day later at the soonest.
void Campaign::question(int h) {
    Hq& q = hqs[size_t(h)];
    if (q.wants != Hq::Nothing) {
        const bool still = q.beside >= 0 ? [&] { const int32_t c = bare(h); return c >= 0 && ground->apart(c, q.beside) <= 4 && coverer(h) >= 0; }() : open(h).unit >= 0;
        if (!still) q.heard &= uint8_t(q.beside >= 0 ? ~2 : ~1), q.wants = Hq::Nothing, q.said.clear(), q.beside = -1, q.lapsed = hour;
        return;
    }
    // Who leads there: one who goes his own way acts and reports it, one who keeps to his orders asks sooner. people.cpp
    const int will = persons ? dial(h, Dial::Obedience) : 0;
    if (hour < q.began + (will > 0 ? 6 : 12) || (q.lapsed >= 0 && hour < q.lapsed + 24)) return;
    if (!(q.heard & 1)) if (const Open o = open(h); o.unit >= 0) {
        q.heard |= 1;
        if (will < 0) {
            say(Event::Person, q.nation, units[size_t(o.unit)].cell, 2, surname(leader(h)) + " has not waited for the infantry. We know of no enemy for " + std::to_string(o.far * 8) + " km ahead of " + units[size_t(o.unit)].name + ", and the fast divisions of " + q.name + " go on; those on foot are " + std::to_string(int(o.km / 8 + 0.5) * 8) + " km behind", true).hq = h;
            return answer(h, After::Through);
        }
        return come(h, Hq::Chance, voice(h) + ": the way ahead is open. We know of no enemy for " + std::to_string(o.far * 8) + " km ahead of " + units[size_t(o.unit)].name + ". " + (o.slow == 1 ? "The division on foot is " : "The divisions on foot are ") + std::to_string(int(o.km / 8 + 0.5) * 8) + " km behind, and it cannot go far without them.");
    }
    if (!(q.heard & 2)) if (const int32_t c = bare(h); c >= 0) {
        q.beside = c;
        if (coverer(h) < 0) { q.beside = -1; return; }
        q.heard |= 2;
        int foe = 0;
        for (auto& s : seen_[q.nation]) foe += ground->apart(s.first, c) <= 2;
        if (will < 0) {                                         // by his own judgement: a bold one goes on
            const bool on = dial(h, Dial::Risk) > 0;
            say(Event::Person, q.nation, c, 2, surname(leader(h)) + (on ? " goes on although the flank of " + q.name + " is open " + near_(place(c)) + ". We know of " + (foe == 1 ? "an enemy division" : std::to_string(foe) + " enemy divisions") + " there" : " has turned " + units[size_t(coverer(h))].name + " aside to cover the open flank of " + q.name + " " + near_(place(c))), true).hq = h;
            return answer(h, on ? After::Leave : After::Cover);
        }
        return come(h, Hq::Pressed, voice(h) + ": its flank is open " + near_(place(c)) + ". We know of " + (foe == 1 ? "an enemy division" : std::to_string(foe) + " enemy divisions") + " there, and have next to nothing to stop " + (foe == 1 ? "it." : "them."));
    }
}
// The nearest of those who go, not one who is fighting.
int Campaign::coverer(int h) const {
    const Hq& q = hqs[size_t(h)];
    int best = -1;
    const auto go = goers(h);
    if (go.size() < 2 || q.beside < 0) return -1;
    for (int i : go) if (const Unit& u = units[size_t(i)]; u.inField() && u.state == State::Ready && u.assault < 0 && u.cohesion >= kStalled) if (best < 0 || ground->metres(u.cell, q.beside) < ground->metres(units[size_t(best)].cell, q.beside)) best = i;
    return best;
}

// Before the hour: to the part of our front that lies nearest to the goal, two on a square, and there they rest.
void Campaign::gatherAt(int h) {
    const Directive& d = hqs[size_t(h)].running;
    const Ground& g = *ground;
    const uint8_t me = hqs[size_t(h)].nation;
    std::vector<int> go;
    for (int i : goers(h)) if (const Unit& u = units[size_t(i)]; u.inField() && u.state == State::Ready && hour >= u.detached) go.push_back(i);
    if (go.empty()) return;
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
    auto at_ = [&](const Unit& u) { const int32_t t = u.nextTarget >= 0 ? u.nextTarget : u.target; return (u.nextTarget >= 0 ? u.nextMission : u.mission) == Mission::Hold ? size_t(std::find(to.begin(), to.end(), t) - to.begin()) : to.size(); };
    for (int i : go) if (const size_t k = at_(units[size_t(i)]); k < to.size()) --room[k];
    for (int i : go) {
        Unit& u = units[size_t(i)];
        if (at_(u) < to.size()) continue;
        size_t best = 0;
        for (size_t k = 1; k < to.size(); ++k) if ((room[k] > 0) > (room[best] > 0) || ((room[k] > 0) == (room[best] > 0) && g.metres(u.cell, to[k]) < g.metres(u.cell, to[best]))) best = k;
        --room[best], send(u, Mission::Hold, to[best], (nations[me].planHours + 1) / 4, true);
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
    for (int i : goers(h)) if (const Unit& u = units[size_t(i)]; u.inField() && (u.state == State::Ready || (companies && u.state == State::Away)) && hour >= u.detached) go.push_back(i);
    if (go.empty()) return;
    const int delay = hour < q.began + 6 ? (nations[me].planHours + 1) / 4 : 1;
    while (size_t(q.leg) + 1 < q.legs.size() && !enemies(me, owner[size_t(q.legs[size_t(q.leg)].cell)])) ++q.leg;
    const int32_t to = size_t(q.leg) < q.legs.size() ? q.legs[size_t(q.leg)].cell : d.objective;
    std::vector<int> xs, ys, first = closed(h);
    std::erase_if(first, [&](int i) { return std::find(go.begin(), go.end(), i) == go.end(); });
    if (first.empty()) first = go;
    for (int i : first) xs.push_back(g.x(units[size_t(i)].cell)), ys.push_back(g.y(units[size_t(i)].cell));
    std::sort(xs.begin(), xs.end()), std::sort(ys.begin(), ys.end());
    const double cx = xs[xs.size() / 2], cy = ys[ys.size() / 2], l = std::max(0.5, std::hypot(g.x(to) - cx, g.y(to) - cy)), ax = (g.x(to) - cx) / l, ay = (g.y(to) - cy) / l;
    struct Man { int unit; double lon, lat; int32_t target = -1; };
    std::vector<Man> men;
    for (int i : go) { const Unit& u = units[size_t(i)]; const double x = g.x(u.cell) - cx, y = g.y(u.cell) - cy; men.push_back({i, x * ax + y * ay, y * ax - x * ay}); }        // lat: to the left
    std::vector<double> lons;
    for (auto& m : men) if (units[size_t(m.unit)].cohesion >= kStalled && std::find(first.begin(), first.end(), m.unit) != first.end()) lons.push_back(m.lon);
    std::sort(lons.begin(), lons.end());
    const double last = lons.empty() ? 0 : lons[lons.size() / 4], ahead = last + kLeash[d.price], fastest = q.through ? last + 99 : ahead, wide = std::max(1.0, double(first.size()) * 0.75);
    // Whom they know of before them, the nearest first.
    struct Pair { int far; size_t man; int32_t cell; };
    std::vector<Pair> pairs;
    std::map<int32_t, float> sent;
    for (auto& s : seen_[me]) {
        const int32_t c = s.first;
        if (beyond(me, c) || !within(d, c) || worth(me, c) <= 0.5f) continue;
        const double x = g.x(c) - cx, y = g.y(c) - cy, lon = x * ax + y * ay, lat = y * ax - x * ay;
        if (lon > l + 1.5 || lon > fastest + 1 || std::fabs(lat) > wide / 2 + 1.5) continue;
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
            const double lane = ((double(k) + 0.5) / double(order.size()) - 0.5) * wide * std::clamp((l - m.lon) / 6, 0.25, 1.0), step = units[size_t(m.unit)].type >= 0 && types[size_t(units[size_t(m.unit)].type)].motorised ? 2 * kStep : kStep, lon = std::min(l, std::max(m.lon, std::min(m.lon + step, step > kStep ? fastest : ahead))), lat = m.lat + std::clamp(lane - m.lat, -2.0, 2.0);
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
    for (size_t h = 0; h < hqs.size(); ++h) if (Hq& q = hqs[h]; toldOff(q)) for (int i : under_[h]) if (Unit& u = units[size_t(i)]; u.goes) {
        const bool dead = u.gone_() && u.endHour == hour && !u.held && whose(u) == int(h);
        if (u.lost > 0 && (dead || with(int(h), u))) u.paid += u.lost, q.total += u.lost;
        if (dead) q.fallen += u.paid;
    }
    for (Unit& u : units) if (u.goes && (u.gone_() || whose(u) < 0)) u.goes = false;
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

// Why it stands, in words.
// Without shells or petrol; or, in the desert, no farther than one can be fed.
std::string Campaign::thirst(int h) const {
    const auto go = closed(h).empty() ? goers(h) : closed(h);
    int first = -1;
    for (int i : go) if (const Unit& u = units[size_t(i)]; u.inField() && ground->south() && ground->desert[size_t(u.cell)] && stores(u) >= 90 && (first < 0 || ground->metres(u.cell, hqs[size_t(h)].running.objective) < ground->metres(units[size_t(first)].cell, hqs[size_t(h)].running.objective))) first = i;
    if (first < 0) return "most of its divisions have been without ammunition or fuel for a day.";
    const Living l = living(hqs[size_t(h)].nation, units[size_t(first)].cell);
    return "beyond " + place(units[size_t(first)].cell) + " it cannot be fed. " + tells(l);
}
std::string Campaign::stopped(int h, Hq::End why) const {
    const Hq& q = hqs[size_t(h)];
    const bool never = q.began < 0;
    const int near = togo(h);
    const std::string at_ = place(q.running.objective), where = near <= 1 ? "before " + at_ : std::to_string(near * 8) + " km from " + at_;
    std::string s = q.name;
    if (goers(h).empty()) s += never ? " cannot attack " + at_ + ": all its divisions are needed at the front or still on their way." : " has stopped: it has no divisions left for the attack.";
    else {
        s += " has stopped " + where + ": ";
        s += why == Hq::Paid ? "it has lost " + count(about(paid(h))) + " men, the limit you set." : why == Hq::Dry ? thirst(h) : why == Hq::CutOff ? "its divisions are cut off." : "";
        if (why == Hq::Held) {
            int all = 0, by[9] = {}, most = 0;
            for (int i : goers(h)) if (const Unit& u = units[size_t(i)]; u.inField()) ++all, ++by[u.cohesion < kStalled ? size_t(Reason::Worn) : size_t(u.reason)];
            for (int k = 1; k < 9; ++k) if (by[k] > by[most] || !most) most = k;
            const std::string w = by[most] * 3 >= all ? words(Reason(most)) : "", since = "it has gained no ground for " + days(kStuckFor[q.running.price] / 24) + ".";
            s += since + (w.empty() ? "" : (all == 1 ? std::string(" Its division reports: ") : by[most] < all ? " " + std::to_string(by[most]) + " of its " + std::to_string(all) + (by[most] == 1 ? " divisions reports: " : " divisions report: ") : all == 2 ? std::string(" Both its divisions report: ") : " All its " + std::to_string(all) + " divisions report: ") + w + ".");
        }
    }
    return s;
}

// It is over, or it has stopped by itself.
void Campaign::endStrike(int h, Hq::End why) {
    Hq& q = hqs[size_t(h)];
    const int32_t goal = q.running.objective;
    const bool his = waits && q.nation == player, over = why == Hq::AtGoal || why == Hq::Nobody, never = q.began < 0;
    const int near = togo(h);
    const std::string at_ = place(goal), where = near <= 1 ? "before " + at_ : std::to_string(near * 8) + " km from " + at_;
    std::string s = q.name;
    if (over && !q.running.against) {                           // the whole army was sent: it waits for the next word where it is, as ever. waits.cpp
        const bool there = near >= 0 && near <= 3;              // else others have taken it
        if (his && why == Hq::AtGoal && there) {
            onward(h);
            if (hqs[size_t(h)].phase) turn(h, Hq::NoAttack, Hq::Under);
            return;
        }
        turn(h, Hq::NoAttack, Hq::Under);
        const bool wire = q.orderIn >= 0;
        if (why == Hq::AtGoal && !there) s = at_ + " was taken before " + q.name + " got there";
        else s += why == Hq::AtGoal ? " has reached " + at_ : never ? " is not attacking: there is no enemy left " + near_(at_) : " has stopped: there is no enemy left " + near_(at_);
        if (his && !wire) { releaseHq(h), q.leave = Hq::Unsaid, come(h, Hq::Reached, s + "."); return await(h); }
        if (wire) q.runs = false, q.running = {}; else q.running = {}, q.running.stance = q.order.stance = Stance::Halt, q.order.objective = -1;
        q.stance = Stance::Halt, q.legs.clear(), q.leg = 0, q.plan = Hq::None, q.objective = -1;
        say(Event::Done, q.nation, goal, 2, s, true).hq = h;
        return;
    }
    if (why == Hq::AtGoal) s = near < 0 || near > 3 ? at_ + " was taken before " + q.name + " got there. The army is holding its front." : s + " has reached " + at_ + " and is holding its front there.";
    else if (why == Hq::Nobody) s += (never ? std::string(" is not attacking") : " has stopped " + where) + ": there is no enemy left there. It is holding its front.";
    else s = stopped(h, why);
    turn(h, over ? Hq::NoAttack : Hq::Stands, why);
    if (over) {                                                 // the front has come with them: they hold it
        if (near >= 0 && near <= 3) reach(h);
        holds(q);
        std::vector<int> all;                                   // and all have their posts at once: what he is asked now counts on them
        for (size_t k = 0; k < hqs.size(); ++k) if (const Directive &a = hqs[k].running, &b = q.running; hqs[k].nation == q.nation && painted(hqs[k]) && a.against == b.against && a.from == b.from && a.to == b.to) all.push_back(int(k));
        man(all);
        if (!painted(q)) return;                                // there is no such front any more, and that has been said
    }
    if (his && q.orderIn < 0) come(h, why == Hq::AtGoal ? Hq::Reached : Hq::HeldUp, s);
    else say(why == Hq::AtGoal ? Event::Done : Event::Front, q.nation, goal, 2, s, true).hq = h;
}

// No attack any more: they hold the front. What he has signed meanwhile stays on the wire.
void Campaign::holds(Hq& q) {
    q.running.stance = q.stance = Stance::Hold, q.running.objective = -1, q.running.begins = -1, q.running.many = 0, q.running.axis.clear(), q.running.left.clear(), q.running.right.clear();
    q.legs.clear(), q.leg = 0, q.plan = Hq::None, q.objective = -1;
    if (q.orderIn < 0) q.order = q.running;
}

bool Campaign::pause(int h) {
    if (h < 0 || size_t(h) >= hqs.size() || !hqs[size_t(h)].phase || hqs[size_t(h)].phase == Hq::Halted || hqs[size_t(h)].phase == Hq::Stands) return true;
    // One who goes his own way does not halt an attack that makes headway, once in each: a reconnaissance in force. Told again, he does.
    if (Hq& q = hqs[size_t(h)]; persons && dial(h, Dial::Obedience) <= -2 && q.phase == Hq::Goes && !(q.heard & 4) && q.gain > 0 && hour < q.bestAt + 12) {
        q.heard |= 4;
        say(Event::Person, q.nation, q.cell, 2, surname(leader(h)) + " has not halted " + q.name + ". His foremost troops are on a reconnaissance in force, he reports. Told again, he will halt", true).hq = h;
        return false;
    }
    turn(h, Hq::Halted, Hq::Under);
    return true;
}
// Start again: also when it has stopped by itself. Then the price is counted anew.
void Campaign::resume(int h) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    if (q.phase != Hq::Halted && q.phase != Hq::Stands) return;
    if (q.phase == Hq::Stands) anew(h);
    if (q.running.begins <= hour) { q.running.begins = -1; if (q.orderIn < 0) q.order.begins = -1; }
    if (waits) q.asked = std::max(q.asked, hour);
    turn(h, q.began < 0 || goers(h).empty() ? Hq::Signed : q.running.begins > hour ? Hq::Rests : Hq::Goes, Hq::Under);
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

// Who could still be sent after them: the reserve, then the line.
std::vector<int> Campaign::more(int h) const {
    std::vector<int> out;
    if (h < 0 || size_t(h) >= hqs.size() || !painted(hqs[size_t(h)]) || !hqs[size_t(h)].running.against) return out;
    const int want = std::max(2, int(goers(h).size()));       // of the reserve as many again as went; the line gives up half of its own at the most
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; int(out.size()) < want && u.spare && !u.held && !u.goes && mans(h, u) && u.train == Rail::None && u.state == State::Ready && u.cohesion >= kStalled) out.push_back(i);
    auto parts = front(h).parts;
    int line = 0;
    for (auto& p : parts) line += p.unit >= 0 && types[size_t(units[size_t(p.unit)].type)].kind != Type::Fortress && std::find(under_[size_t(h)].begin(), under_[size_t(h)].end(), p.unit) != under_[size_t(h)].end();
    for (int i : spared(h, parts, hqs[size_t(h)].running.objective, 1e9f, 0, std::min(line / 2, want - int(out.size())))) out.push_back(i);        // half of those who hold it at the most: how thin it gets he is told
    return out;
}

void Campaign::answer(int h, After what) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    q.wants = Hq::Nothing, q.said.clear(), q.asked = hour;
    if (q.phase == Hq::Goes) {                                  // a question on its way
        if (what == After::Through) q.through = true, q.until = hour;
        if (what == After::Cover) if (const int i = coverer(h); i >= 0) { Unit& u = units[size_t(i)]; u.goes = u.spare = false, u.post = q.beside, send(u, Mission::Hold, q.beside, 2, true); }
        q.beside = -1;
        return;
    }
    if (q.phase != Hq::Stands) { if (!q.phase && q.ended) turn(h, Hq::NoAttack, Hq::Under); return; }           // it holds its front already
    if (what == After::Reserve) for (int i : more(h)) joins(units[size_t(i)]);
    if (what == After::Hold || goers(h).empty()) {
        if (!q.running.against) return stay(h);
        turn(h, Hq::NoAttack, Hq::Under), holds(q);
        return;
    }
    if (what == After::GoOn) q.running.price = Directive::Any;
    if (what == After::Harder && q.running.price < Directive::Any) q.running.price = Directive::Price(q.running.price + 1);
    q.running.begins = what == After::Rest ? hour + kRestFor : -1;
    if (q.orderIn < 0) q.order.price = q.running.price, q.order.begins = q.running.begins;
    anew(h);
    if (q.began < 0) q.began = hour;
    turn(h, what == After::Rest ? Hq::Rests : Hq::Goes, Hq::Under);
    q.by = std::max(hour, q.running.begins) + reckon(h, q.running, goers(h)).days * 24, dueBy(q);
}
}  // namespace campaign
