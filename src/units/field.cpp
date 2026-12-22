#include "field.hpp"
#include "packed.hpp"
#include "physics/flight.hpp"
#include <algorithm>
#include <chrono>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace units {
namespace {
constexpr float kPi = 3.14159265f;
using sim::Branch;
using sim::State;
bool effective(const sim::Company& c) { return !c.gone(); }
float hyp(float x, float y) { return std::sqrt(x * x + y * y); }
// Cut the corners off a road, keeping its ends.
void smooth(std::vector<Spot>& p) {
    for (int k = 0; k < 2 && p.size() > 2; ++k) {
        std::vector<Spot> q{p.front()};
        for (size_t i = 0; i + 1 < p.size(); ++i) {
            Spot a = p[i], b = p[i + 1];
            q.push_back({a.x * 0.75f + b.x * 0.25f, a.y * 0.75f + b.y * 0.25f}), q.push_back({a.x * 0.25f + b.x * 0.75f, a.y * 0.25f + b.y * 0.75f});
        }
        q.push_back(p.back()), p = std::move(q);
    }
}
float arc(const std::vector<Spot>& p) {
    float l = 0;
    for (size_t i = 0; i + 1 < p.size(); ++i) l += hyp(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y);
    return l;
}
void along(const std::vector<Spot>& p, float s, float& x, float& y, float& h) {
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        float dx = p[i + 1].x - p[i].x, dy = p[i + 1].y - p[i].y, l = hyp(dx, dy);
        if (l < 1e-3f) continue;
        if (s <= l || i + 2 == p.size()) { x = p[i].x + dx / l * s, y = p[i].y + dy / l * s, h = std::atan2(dy, dx); return; }
        s -= l;
    }
}
}  // namespace

bool seeAll() { static const bool all = std::getenv("WW2_SEE_ALL"); return all; }
float turnBy(float a, float b, float k) {
    float d = std::remainder(b - a, 2 * kPi);
    return a + d * k;
}

Clip posture(const Item& it, const Stance& s, uint32_t hash) {
    const float r = chance(hash);
    if (it.role == Item::Mount || it.role == Item::Team) return HorseStand;
    if (it.role == Item::Prisoner) return HandsUp;
    if (it.role == Item::Guard || it.role == Item::Crewman) return Stand;
    if (it.role == Item::Holder) return s.suppression > 600 ? Hug : r < 0.6f ? Stand : SitDown;
    if (it.role == Item::Crew) {
        if (s.suppression > 550) return r < 0.6f ? Hug : Serve;
        if (!s.alert) return r < 0.35f ? Stand : r < 0.8f ? SitDown : Serve;
        return it.index == 1 ? Load : it.index == 0 || it.index == 2 ? Serve : r < 0.5f ? Load : r < 0.8f ? Serve : Stand;
    }
    if (s.form == Rest) return it.role == Item::Leader ? (r < 0.4f ? Observe : Stand) : r < 0.55f ? SitDown : Stand;
    if (s.suppression > 640) return Hug;
    if (s.suppression > 230) return r < 0.85f ? Prone : Kneel;
    if (it.role == Item::Leader) return it.index == 0 ? Observe : Kneel;
    if (s.alert) return r < 0.62f ? Prone : Kneel;
    return s.dug > 250 ? (r < 0.35f ? Prone : r < 0.75f ? SitDown : r < 0.9f ? Kneel : Stand) : r < 0.5f ? SitDown : Stand;
}

// The hours and shares are ours: reveille about five, meals at six, noon and seven, asleep from nine on.
Act pastime(const Item& it, uint32_t who, uint32_t squad, bool first, bool grooms, double minute) {
    const auto spell = uint32_t(int64_t(minute / 40 + double(chance(who))));
    const float r = chance(hashOf(who, spell, 21));
    const float hour = float(std::fmod(minute / 60 + (double(chance(squad)) - 0.5) * 0.7 + 24, 24.0));       // no squad does everything on the stroke
    const bool night = hour < 4.8f || hour > 21, meal = (hour > 6 && hour < 7) || (hour > 11.8f && hour < 13) || (hour > 18.6f && hour < 19.6f);
    if (it.role == Item::Mount || it.role == Item::Team) return r < (night ? 0.15f : 0.5f) ? Grazes : NoAct;
    if (it.role == Item::Prisoner || it.role == Item::Guard || it.role == Item::Crewman) return NoAct;
    if (grooms) return night ? r < 0.3f ? Smokes : NoAct : Grooms;
    if (it.role == Item::Rifleman && first) return Sentry;      // one of every squad keeps watch
    if (night) return r < 0.45f ? LiesAsleep : r < 0.72f ? Sleeps : r < 0.84f ? Warms : r < 0.9f ? Talks : r < 0.93f ? Smokes : NoAct;
    if (meal) return r < 0.6f ? Eats : r < 0.76f ? Talks : r < 0.81f ? Smokes : NoAct;
    return r < 0.2f ? Talks : r < 0.27f ? Smokes : r < 0.47f ? LiesDown : r < 0.54f ? Sleeps : r < 0.6f ? Eats : r < 0.7f ? (it.role == Item::Rifleman ? Cleans : NoAct) : r < 0.75f ? Writes : r < 0.79f ? Mends : NoAct;
}

// `after`: when it is seen for the first time. Whoever moves in the next minute was moving already.
void Field::stand(const sim::Battle& b, const sim::Battle* before, int i, Stance& o, const sim::Battle* after) {
    const sim::Company& c = b.companies[size_t(i)];
    const sim::CompanyType& ty = sim::types[c.type];
    Track& t = tracks[size_t(i)];
    const Stance& p = t.s[1];
    const sim::Company* q = before ? &before->companies[size_t(i)] : nullptr;
    const float x = float(c.x) / 10, y = float(c.y) / 10;
    const float span = q ? std::max(1.0f, float(b.seconds() - before->seconds())) / 60 : 0;
    o.step = q ? hyp(float(c.x - q->x), float(c.y - q->y)) / 10 / span : 0;
    if (after && !after->companies[size_t(i)].gone()) {
        const sim::Company& n = after->companies[size_t(i)];
        o.step = hyp(float(n.x - c.x), float(n.y - c.y)) / 10 / (std::max(1.0f, float(after->seconds() - b.seconds())) / 60);
        if (c.fired || n.fired || c.target >= 0 || c.suppression > 30) t.quiet = 1;
    }
    o.moving = o.step > 2, o.firing = c.fired, o.suppression = c.suppression, o.dug = c.dug, o.seen = c.seen, o.wire = c.wire, o.posts = c.works ? c.posts : 0;
    o.assault = c.order == sim::Order::Assault, o.fleeing = c.state == State::Routed || (c.state == State::Withdrawing && o.moving);
    const bool contact = c.fired || c.target >= 0 || c.suppression > 30 || (q && c.men < q->men);
    t.quiet = contact ? 0 : t.quiet + (q ? span : 1);
    o.alert = t.quiet < 6;
    o.face = std::atan2(float(c.faceY), float(c.faceX));
    o.aim = c.target >= 0 ? std::atan2(float(b.companies[size_t(c.target)].y - c.y), float(b.companies[size_t(c.target)].x - c.x)) : before && t.quiet < 8 ? p.aim : o.face;

    const Travel how = t.cast->travel;
    const bool guns = ty.branch == Branch::Artillery || ty.branch == Branch::AntiTank || ty.branch == Branch::AntiAir;
    if (how == Travel::Rail) o.form = Line;
    else if (t.cast->works) o.form = Rest;
    else if (o.moving && !o.assault && !o.fleeing && c.state == State::Ready && (before && p.form == Column ? t.quiet > 0 : (o.step > float(ty.assault) * 1.2f && t.quiet > 0.99f) || t.quiet > 12)) o.form = Column;
    else if (t.cast->unarmed || t.cast->escort || (t.cast->service && p.form == Column && before && c.suppression > 600)) o.form = Column;      // they do not deploy: under aircraft they leave the road, see layout()
    else if (!o.moving && !c.path.empty() && t.quiet > 3 && (quiet || (before && p.form == Column))) o.form = Column;       // a halt on the way
    else o.form = o.moving || guns || c.dug > 150 || t.quiet < 20 || o.assault ? Line : Rest;

    // The front of the formation: it follows an advance slowly, and a company that has dug in never wheels about.
    const auto part = [&](float minute) { return 1 - std::pow(1 - minute, span); };        // of what it would turn in a minute
    if (!before || p.form == Column) o.dir = o.face;
    else if (o.moving && !o.fleeing) o.dir = turnBy(p.dir, o.face, o.form == Column ? 1.0f : part(0.4f));
    else if (!o.moving && c.dug < 300 && contact && std::fabs(std::remainder(o.aim - p.dir, 2 * kPi)) > 1.2f) o.dir = turnBy(p.dir, o.aim, part(0.5f));
    else o.dir = p.dir;

    // The way it has come, with the corners it turned; of a straight piece only its ends every sixty metres.
    if (q && o.moving) {
        const auto &was = q->path, &is = c.path;
        if (is.size() < was.size() && std::equal(is.begin(), is.end(), was.begin()))
            for (size_t k = was.size(); k > is.size() && k >= 2; k -= 2) t.trail.push_back({float(was[k - 2]), float(was[k - 1])});
        else if (const size_t n = t.trail.size(); is.size() == was.size() && n > 1 && hyp(t.trail[n - 1].x - t.trail[n - 2].x, t.trail[n - 1].y - t.trail[n - 2].y) < 60) t.trail.pop_back();
        t.trail.push_back({x, y});
        if (t.trail.size() > 160) t.trail.erase(t.trail.begin(), t.trail.begin() + 60);
    } else if (t.trail.empty()) t.trail.push_back({x, y});
    o.x = o.mx = x, o.y = o.my = y;
    o.way.clear();
    if (how == Travel::Rail) {
        for (size_t k = 0; k + 1 < b.rail.size(); k += 2) o.way.push_back({float(b.rail[k]), float(b.rail[k + 1])});
        float s = 0, best = 1e9f;
        for (size_t k = 0; k + 1 < o.way.size(); ++k) {
            Spot u = o.way[k], v = o.way[k + 1];
            float dx = v.x - u.x, dy = v.y - u.y, l = hyp(dx, dy) + 1e-3f, w = std::clamp(((x - u.x) * dx + (y - u.y) * dy) / (l * l), 0.0f, 1.0f), d = hyp(u.x + dx * w - x, u.y + dy * w - y);
            if (d < best) best = d, o.here = s + w * l;
            s += l;
        }
        return;
    }
    if (o.form == Rest && t.near && !t.cast->works && later() && !(before && p.form == Rest && !o.moving && !p.street.empty())) { t.astray = true; return; }
    if (o.form == Rest && t.near && !t.cast->works) lodge(b, i, o, before && p.form == Rest && !o.moving ? &p : nullptr);
    if (o.form != Column) return;
    if (t.near && follow(b, c, t, o, before && p.form == Column && p.led ? &p : nullptr)) return;
    if (before && p.form == Column && !o.moving && !p.way.empty()) {              // a halt: the road ahead may be changing, but nobody stirs yet
        o.way = p.way, o.here = p.here, o.side = p.side, o.back = p.back;
        return;
    }
    if (before && p.form == Column) {
        o.back = p.back;
        if (std::fabs(std::remainder(o.face - p.face, 2 * kPi)) > 2) o.back = !o.back, t.lag = -t.lag;
    }
    const float need = t.cast->column / 2 + 60, rear = need + 1500;
    std::vector<Spot> back{{x, y}}, front{{x, y}};
    float l = 0;
    for (size_t k = t.trail.size(); k-- > 0 && l < rear;) {
        float d = hyp(t.trail[k].x - back.back().x, t.trail[k].y - back.back().y);
        if (d > 1) back.push_back(t.trail[k]), l += d;
    }
    auto extend = [&](std::vector<Spot>& w, float by, float hx, float hy) {
        if (w.size() > 1) { Spot a = w[w.size() - 2], e = w.back(); float d = hyp(e.x - a.x, e.y - a.y) + 1e-3f; hx = (e.x - a.x) / d, hy = (e.y - a.y) / d; }
        w.push_back({w.back().x + hx * by, w.back().y + hy * by});
    };
    if (l < rear) extend(back, rear - l, -std::cos(o.face), -std::sin(o.face));
    l = 0;
    for (size_t k = c.path.size(); k >= 2 && l < need; k -= 2) {
        Spot n{float(c.path[k - 2]), float(c.path[k - 1])};
        float d = hyp(n.x - front.back().x, n.y - front.back().y);
        if (d > 1) front.push_back(n), l += d;
    }
    if (l < need) extend(front, need - l, std::cos(o.face), std::sin(o.face));
    smooth(back), smooth(front);
    std::reverse(back.begin(), back.end());
    o.here = arc(back);
    o.way = std::move(back), o.way.insert(o.way.end(), front.begin() + 1, front.end());
}

namespace {
struct Spent {                                                  // adds the time from here to the end of the block
    double& to;
    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    ~Spent() { to += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count(); }
};
}  // namespace

// The street the vehicles of a company at rest stand in. Whoever comes later parks further on.
void Field::lodge(const sim::Battle& b, int i, Stance& o, const Stance* p) {
    if (!roads || !roads->known()) return;
    if (p && !p->street.empty()) { o.street = p->street, o.kerb = p->kerb; return; }
    const Spent watch{sought_};
    Spot on;
    float along = 0;
    if (!roads->near({o.x, o.y}, 170, on, nullptr, &along)) return;
    Way back, front;
    const float dx = std::cos(along) * 260, dy = std::sin(along) * 260;
    if (!roads->lead(b.ground, on, {{on.x - dx, on.y - dy}}, true, back) || !roads->lead(b.ground, on, {{on.x + dx, on.y + dy}}, true, front)) return;
    back.turn(), o.street = std::move(back), o.street.join(front);
    float taken = 0;
    for (int v = 0; v < i; ++v) {
        const Track& q = tracks[size_t(v)];
        if (q.cast && q.s[2].form == Rest && !q.s[2].street.empty() && hyp(q.s[2].x - o.x, q.s[2].y - o.y) < 260) taken += float(std::count_if(q.cast->items.begin(), q.cast->items.end(), [](const Item& it) { return it.role == Item::Transport || it.role == Item::Fighting; })) * 7.0f;
    }
    o.kerb = std::fmod(taken, std::max(60.0f, o.street.length() - 80));
}

// Along the roads. The first time it looks for them ahead and behind; from then on its way only grows at the front.
bool Field::follow(const sim::Battle& b, const sim::Company& c, Track& t, Stance& o, const Stance* p) {
    if (!roads || !roads->known()) return false;
    const Spot me{float(c.x) / 10, float(c.y) / 10};
    const float half = t.cast->column / 2, need = half + 60;
    o.led = true, o.side = 0;
    if (p && !o.moving) {                                       // a halt: after a minute they make room
        o.road = p->road, o.here = o.was = p->here, o.back = p->back, t.halted += span_;
        o.off = t.halted > 1.01f ? 1.0f : p->off;
        return true;
    }
    t.halted = 0;
    // Where the battle will take it, and straight on from there, for whoever marches in front of its middle.
    Way ahead;
    ahead.add(me, 0);
    for (size_t k = c.path.size(); k >= 2 && ahead.length() < 2500; k -= 2) ahead.add({float(c.path[k - 2]), float(c.path[k - 1])}, 0);
    const bool more = ahead.length() >= 2500;
    float h = o.face;
    if (!ahead.empty()) ahead.point(ahead.length(), &h);
    ahead.add({ahead.p.back().x + std::cos(h) * (need + 700), ahead.p.back().y + std::sin(h) * (need + 700)}, 0);
    const float known = ahead.length() - (more ? 0 : need + 700);
    auto grow = [&](Way& w, float to) {                         // until it is that long
        for (int k = 0; k < 5 && w.length() < to; ++k) {
            const float s = ahead.nearest(w.p.back(), 0, ahead.length()), e = std::min(ahead.length(), s + 800);
            if (e - s < 20) { w.add({w.p.back().x + std::cos(h) * 400, w.p.back().y + std::sin(h) * 400}, 0); continue; }
            Way part = ahead, piece;
            part.cut(s + 1, e);
            if (roads->lead(b.ground, w.p.back(), part.p, e < known, piece) && piece.length() > 30) w.join(piece);
            else w.join(part);
        }
    };
    const bool again = p;
    if (p) {
        o.road = p->road, o.back = p->back, o.was = p->here;
        // Where the road leads, over the next two hundred metres: in a hairpin it points backwards for a moment, and nobody turns about for that.
        const Spot at = o.road.point(t.mid), on = o.road.point(t.mid + 220);
        float along = std::atan2(on.y - at.y, on.x - at.x);
        if (hyp(on.x - at.x, on.y - at.y) < 60) o.road.point(t.mid, &along);
        if (std::cos(o.face - along) < -0.4f) {                 // about turn: the rear leads
            const float l = o.road.length();
            o.road.turn(), o.was = l - o.was, t.mid = l - t.mid, t.lag = -t.lag, o.back = !o.back, o.turned = true;
        }
        const Spot end = o.road.p.back();
        float off = 0;
        ahead.nearest(end, 0, ahead.length(), &off);
        if (off > 330 || o.turned) o.road.cut(0, std::max(t.mid, o.was) + half + 15);      // its orders lead elsewhere now
        // Looking for a road takes half a millisecond, and there may be two hundred on the march: whoever has enough for this step waits for his turn.
        const float must = std::max(t.mid, o.was) + need + o.step * 2, good = must + 200 + o.step * 4;
        if (o.road.length() < must || (o.road.length() < good && grown_ < 4)) grow(o.road, good), ++grown_;
        // It looks a minute ahead, or a loop of the road would hold it up; and goes at twice its pace at most.
        t.mid = std::max(t.mid, std::min(o.road.nearest(me, t.mid, t.mid + o.step * 1.6f + 40, &off), t.mid + o.step * span_ * 2 + 12));
        const Spot got = o.road.point(t.mid);
        if (off > 300 || hyp(got.x - me.x, got.y - me.y) > 360) p = nullptr;                             // it has lost its way: begin again
    }
    if (!p && later()) {
        t.astray = true;
        if (!again) return o.led = false;                       // for the time being as the battle has him
        o.turned = false, o.road = t.s[1].road, o.here = o.was = t.s[1].here, o.back = t.s[1].back;       // or he waits where he is
        t.mid = o.here + std::fabs(t.lag);
        return true;
    }
    if (!p) {
        const Spent watch{sought_};
        if (!o.moving) o.off = 1, t.halted = 2;
        o.turned = again;                                       // nobody can follow the old way into the new one
        const float behind = half + (clock < 0 || arrives_ ? 1080.0f : 160.0f);       // room for the queue
        Way back, rear, front;
        back.add(me, 0);
        for (size_t k = t.trail.size(); k-- > 0 && back.length() < behind;) back.add(t.trail[k], 0);
        float r = o.face + kPi;
        if (!back.empty()) back.point(back.length(), &r);
        if (back.length() < behind) back.add({back.p.back().x + std::cos(r) * (behind + 40 - back.length()), back.p.back().y + std::sin(r) * (behind + 40 - back.length())}, 0);
        Spot start = me;
        roads->near(me, 180, start);
        if (!roads->lead(b.ground, start, back.p, true, rear)) rear = back;
        if (rear.length() < behind) { float e; const Spot q = rear.point(rear.length(), &e); rear.add({q.x + std::cos(e) * (behind - rear.length()), q.y + std::sin(e) * (behind - rear.length())}, 0); }
        rear.turn(), t.mid = o.was = rear.length();
        o.road = std::move(rear), o.back = false;
        grow(o.road, t.mid + need + 200);
    }
    if (const float drop = std::min(t.mid, o.was) - half - 1100; drop > 200) o.road.cut(drop, o.road.length()), t.mid -= drop, o.was -= drop;
    o.here = t.mid;
    return true;
}
void Field::attend(const sim::Battle& before, const sim::Battle& now, int i, bool near) {
    Track& t = tracks[size_t(i)];
    if (t.near == near) return;
    t.near = near;
    if (!near || !roads || now.companies[size_t(i)].gone() || before.companies[size_t(i)].gone()) return;
    bool any = false;
    arrives_ = true;
    for (int k = 1; k <= 2; ++k) {
        Stance& s = t.s[k];
        const sim::Battle& b = k == 1 ? before : now;
        if (s.form == Rest && t.cast->works) continue;
        if (s.form == Rest) { lodge(b, i, s, k == 2 && t.s[1].form == Rest && !s.moving ? &t.s[1] : nullptr), any = true; continue; }
        if (s.form != Column || t.cast->travel == Travel::Rail) continue;
        t.lag = 0;
        if (!follow(b, b.companies[size_t(i)], t, s, k == 2 && t.s[1].form == Column && t.s[1].led ? &t.s[1] : nullptr)) continue;
        const Spot q = s.road.point(s.here);
        s.mx = q.x, s.my = q.y, any = true;
    }
    if (any) t.cached = -1, t.arrived = anew_ = true;
    arrives_ = false;
}

// Till then he stands where the last beat left him, see bodies(); if it takes too long he goes as the battle has him.
void Field::seek(const sim::Battle& b, int i) {
    Track& t = tracks[size_t(i)];
    Stance& s = t.s[2];
    if (!std::exchange(t.astray, false) || t.cached == clock || b.companies[size_t(i)].gone()) return;
    seeks_ = true;
    if (s.form == Rest) lodge(b, i, s, nullptr);
    else if (const bool again = s.led; s.form == Column && follow(b, b.companies[size_t(i)], t, s, nullptr)) {
        s.turned = again;
        t.lag += std::clamp(std::min(queue(b, i), 1000.0f) - t.lag, -70 * span_, 70 * span_);       // as in spread()
        s.here = std::max(t.cast->column / 2 + 5, t.mid - t.lag);
        const Spot q = s.road.point(s.here);
        s.mx = q.x, s.my = q.y;
    }
    seeks_ = false;
}

// How many metres company i waits for those of its side on the same road.
float Field::queue(const sim::Battle& b, int i) {
    Track& t = tracks[size_t(i)];
    Stance& s = t.s[2];
    if (t.cast->escort) return t.beside = false, s.side = 0;    // those keep to whom they guard
    // Whoever may be on it at all: with two hundred on the march each asks this of all others, so the cheap questions come first.
    auto near = [&](size_t v, float need) {
        const Track& q = tracks[v];
        const Stance& r = q.s[2];
        if (r.form != Column || !r.led || int(v) == i || q.cast->escort || b.companies[v].side != b.companies[size_t(i)].side) return false;
        const float dx = r.x - s.x, dy = r.y - s.y, most = need + 1100;
        return dx * dx + dy * dy <= most * most && std::cos(r.face - s.face) > -0.5f;
    };
    // How far ahead of my place by the war's count he is on my road, metres; false if he is on another. As the war has him, or where he waits:
    // that may be on another road than his own place, round the last corner, and there he is met.
    auto ahead = [&](size_t v, bool waits, float need, float& on) {
        const Track& q = tracks[v];
        const float middle_ = waits ? std::max(q.cast->column / 2 + 5, q.mid - q.lag) : q.mid;
        // They may share it for a part only: its middle, its ends or a place between them must be on it.
        static constexpr float kParts[5] = {0.0f, 0.5f, -0.5f, 0.25f, -0.25f};
        const Way& his = q.s[2].road;
        Track::Marks& m = q.marks[waits];
        if (m.middle != middle_ || m.length != his.length() || m.road != his.p.data() || m.at != clock) {
            m.middle = middle_, m.length = his.length(), m.road = his.p.data(), m.at = clock;
            for (int n = 0; n < 5; ++n) m.spots[n] = his.point(middle_ + kParts[n] * q.cast->column);
        }
        for (int n = 0; n < 5; ++n) {
            const float k = kParts[n] * q.cast->column;
            float off = 0;
            on = s.road.nearest(m.spots[n], std::max(0.0f, t.mid - need - 1050), t.mid + need + 50, &off, 10) - k - t.mid;
            if (off < 10) return true;
        }
        return false;
    };
    auto behind = [&](bool beside) {
        float w = 0, war, now;
        for (size_t v = 0; v < tracks.size(); ++v) {
            const Track& q = tracks[v];
            if (q.beside != beside) continue;
            const float need = (q.cast->column + t.cast->column) / 2 + 25;       // as far behind him as both are long
            if (!near(v, need)) continue;
            const bool same = ahead(v, false, need, war), meets = ahead(v, true, need, now);
            // Whoever is in front by the war's count stays there; of two in one place, or from two roads, the first in the list.
            if ((!same && !meets) || !(same && std::fabs(war) >= 1 ? war > 0 : int(v) < i)) continue;
            if (meets) w = std::max(w, need - now);
            else if (war < need) w = std::max(w, need - war + q.lag);
        }
        return w;
    };
    // Two of a division's columns may come together on one road, which has room for one: then the later one goes in the field beside it. [the 300 and 100 m are ours]
    const float there = behind(false);
    if (t.cast->unarmed) t.beside = false;
    else if (t.beside ? there < 100 : there > 300) t.beside = !t.beside;
    if (!t.beside) { s.side = 0; return there; }
    // Where the road is free at his place he takes it all the same.
    const float mine = behind(true);
    bool full = false;
    float on;
    for (size_t v = 0; v < tracks.size() && !full; ++v) {
        const Track& q = tracks[v];
        const float need = (q.cast->column + t.cast->column) / 2 + (t.s[1].side > 0 ? 60 : 25);
        full = !q.beside && near(v, need) && ahead(v, true, need, on) && std::fabs(on + mine) < need;
    }
    s.side = full ? 1.0f : 0.0f;
    return mine;
}

// Those who have just been put on their roads have not queued yet, and it would take them minutes: now, before anybody sees them.
// Up to six rounds, until nobody moves. A round of two hundred takes some milliseconds, so each has a picture of its own.
void Field::queued(const sim::Battle& b) {
    if (anew_) anew_ = false, rounds_ = 6;
    while (rounds_ > 0) {
        bool still = true;                                      // nobody has moved in a whole round: nor would he in the next
        for (size_t i = 0; i < tracks.size(); ++i) {
            Track& t = tracks[i];
            if (!t.arrived || t.s[2].form != Column || !t.s[2].led) continue;
            const bool beside = t.beside;
            const float side = t.s[2].side, lag = std::min(queue(b, int(i)), 1000.0f), more = lag - t.lag, least = t.cast->column / 2 + 5;
            still &= lag == t.lag && beside == t.beside && side == t.s[2].side;
            t.lag = lag;
            if (Stance& a = t.s[1]; a.form == Column && a.led) a.side = t.s[2].side, a.here = std::max(least, a.here - more);
            Stance& s = t.s[2];
            s.was = std::max(least, s.was - more), s.here = std::max(least, t.mid - lag);
            for (Stance* z : {&t.s[1], &t.s[2]}) if (z->form == Column && z->led) { const Spot q = z->road.point(z->here); z->mx = q.x, z->my = q.y; }
            t.cached = -1;
        }
        if (--rounds_ && still) rounds_ = 0;
        if (!rounds_) for (Track& t : tracks) t.arrived = false;
        if (most_ < 1e8) return;
    }
}

// The simulation lets companies stand on the same spot. Move their pictures apart; only within a battalion, where it happens.
void Field::spread(const sim::Battle& b) {
    const bool first = clock < 0;
    const float ahead_ = 70 * span_, calm = std::pow(0.88f, span_);
    for (const auto& bn : b.battalions) {
        for (int pass = 0; pass < (first ? 40 : 2); ++pass)
            for (size_t u = 0; u < bn.companies.size(); ++u) for (size_t v = u + 1; v < bn.companies.size(); ++v) {
                const int i = bn.companies[u], j = bn.companies[v];
                Track &p = tracks[size_t(i)], &q = tracks[size_t(j)];
                if (!effective(b.companies[size_t(i)]) || !effective(b.companies[size_t(j)]) || p.cast->travel == Travel::Rail) continue;
                Stance &s = p.s[2], &r = q.s[2];
                if (s.form == Column || r.form == Column || p.cast->works || q.cast->works) continue;
                float need = (s.form == Rest ? p.cast->room : 95) + (r.form == Rest ? q.cast->room : 95);
                float dx = r.x + q.push.x - s.x - p.push.x, dy = r.y + q.push.y - s.y - p.push.y, d = hyp(dx, dy);
                if (d >= need) continue;
                if (d < 2) { float a = chance(hashOf(uint32_t(i), uint32_t(j))) * 6.28f; dx = std::cos(a), dy = std::sin(a), d = 1; }
                auto ease = [](const Stance& z) { return z.dug > 300 && !z.moving ? 0.08f : 1.0f; };
                const float a = ease(s), c = ease(r), by = (first ? std::min((need - d) * 0.5f, 60.0f) : std::min((need - d) * 0.5f, 22.0f) * std::min(1.0f, span_)) / (a + c);
                p.push.x -= dx / d * by * a, p.push.y -= dy / d * by * a, q.push.x += dx / d * by * c, q.push.y += dy / d * by * c;
            }
        // On the same road they follow one another.
        for (size_t u = 0; u < bn.companies.size(); ++u) {
            const int i = bn.companies[u];
            Track& t = tracks[size_t(i)];
            Stance& s = t.s[2];
            if (!effective(b.companies[size_t(i)])) continue;
            struct Middle {                                     // wherever the stance ends up, that is where the company is seen
                Stance& s;
                ~Middle() {
                    float h;
                    s.mx = s.x, s.my = s.y;
                    if (s.led) { const Spot q = s.road.point(s.here); s.mx = q.x, s.my = q.y; }
                    else if (!s.way.empty()) along(s.way, s.here, s.mx, s.my, h);
                }
            } middle{s};
            if (t.cast->travel == Travel::Rail) continue;
            if (s.form == Column && !s.moving && !first && t.s[1].form == Column) continue;
            if (s.form == Column) {
                int ahead = 0;                                  // two abreast, the next two behind them
                float wait = 0;
                if (s.led) {                                    // there is room for one on a road: all behind one another, whoever they belong to
                    wait = queue(b, i);
                    t.lag += std::clamp(std::min(wait, 1000.0f) - t.lag, first ? -1000.0f : -ahead_, first ? 1000.0f : ahead_);
                    if (t.cast->escort) {                       // they go beside those they guard, who come before them in the list
                        float near = 90;
                        for (int v = 0; v < i; ++v) if (const Track& q = tracks[size_t(v)]; q.cast->nameless && q.cast->unarmed && q.s[2].form == Column && q.s[2].led) if (const float d = hyp(q.s[2].x - s.x, q.s[2].y - s.y); d < near) near = d, t.lag = q.lag;
                    }
                    s.here = std::max({t.cast->column / 2 + 5, t.mid - t.lag, t.s[1].led && t.s[1].form == Column && !first ? s.was : 0.0f});
                    t.push = {0, 0};
                    continue;
                }
                for (size_t v = 0; v < u; ++v) {
                    const Track& q = tracks[size_t(bn.companies[v])];
                    if (q.s[2].form == Column && hyp(q.s[2].x - s.x, q.s[2].y - s.y) < 150 && ++ahead % 2 == 0) wait += q.cast->column / 2 + t.cast->column / 2 + 25;
                }
                t.lag += std::clamp(std::min(wait, 1000.0f) - t.lag, first ? -1000.0f : -ahead_, first ? 1000.0f : ahead_);
                s.here = std::max(t.cast->column / 2 + 5, s.here - t.lag), s.side = ahead % 2 ? 11.0f : 0.0f;
                t.push = {0, 0};
                continue;
            }
            if (t.lag != 0 || (t.s[1].form == Column && t.s[1].led && !first)) {                                   // it deploys from where it was on the road
                float x = t.s[1].x, y = t.s[1].y, h;
                if (t.s[1].form == Column && t.s[1].led) x = t.s[1].mx, y = t.s[1].my;
                else if (t.s[1].form == Column) along(t.s[1].way, t.s[1].here, x, y, h);
                t.push = {x - t.s[1].x, y - t.s[1].y}, t.lag = 0;
            }
            if (s.moving && !first) t.push.x *= calm, t.push.y *= calm;
            float l = hyp(t.push.x, t.push.y);
            if (l > 380) t.push.x *= 380 / l, t.push.y *= 380 / l;
            s.x += t.push.x, s.y += t.push.y;
        }
    }
}

float Field::room(const Item& it, const Stance& s, Travel travel) {
    if (man(it.model)) return s.form == Column && travel == Travel::Horse && !(it.hosted >> Column & 1) ? 0.85f : 0.5f;           // the horse he sits on
    if (it.role == Item::Mount || it.role == Item::Team) return 0.85f;
    if (it.role == Item::Weapon) return it.inside ? 0.7f : 1.5f;
    return it.model == Motorcycle ? 0.9f : it.model == Bicycle ? 0.5f : 1.75f;
}

static Spot onRoad(const Way& w, float arc, float left, float& h) {
    const Spot q = w.point(arc, &h);
    return {q.x - std::sin(h) * left, q.y + std::cos(h) * left};
}
template <class P> static Spot onRoad(const Stance& s, const P& p, float size, float& h) { return onRoad(s.road, p.arc + p.hx * size, p.left + p.hy * size, h); }

void Field::layout(Track& t, const Stance& s, uint32_t seed, int memory) {
    const Cast& c = *t.cast;
    places_.assign(c.items.size(), {}), taken_.clear();
    const bool known = land.tiles() > 0 && land.has(s.mx, s.my), sheltered = s.form == Line && !s.moving && (s.alert || s.dug > 100) && c.travel != Travel::Own && c.travel != Travel::Rail;
    if (known) for (auto& k : t.kept) k.resize(c.items.size());
    // Out of the trees and the water, and to the edge of a wood if there is one near. The same question gets the same answer.
    auto stand = [&](size_t i, float& x, float& y, float dir, bool hide, bool wade) {
        const float ax = x, ay = y, key = hide ? dir : -99;
        uint8_t& by = places_[i].by;
        for (auto& m : t.kept) if (m[i].ax == ax && m[i].ay == ay && m[i].dir == key) { x = m[i].x, y = m[i].y, by = m[i].by; if (by) taken_.push_back({x, y}); return; }
        // Under fire, or waiting for it, men look for what there is: the edge of a wood, a house, a wall, the ditch of a road.
        if (hide && !land.edge(x, y, dir)) {
            by = land.shelter(x, y, dir, man(c.items[i].model) ? 20.0f : 0.0f, taken_);
            Spot on;
            float half, along;
            if (!by && man(c.items[i].model) && roads && roads->near({x, y}, 16, on, &half, &along) && std::fabs(std::sin(along - dir)) > 0.6f) {
                const float side = std::sin(along - dir) > 0 ? 1.0f : -1.0f;       // the ditch on this side of the road
                x = on.x - std::sin(along) * side * (half + 1.1f), y = on.y + std::cos(along) * side * (half + 1.1f), by = Land::Ditch;
            }
        }
        // A company at rest keeps the road free for others: nobody lies on it, and no horse stands there.
        if (s.form == Rest && !s.moving && !hide && roads && (man(c.items[i].model) || horse(c.items[i].model))) {
            const Place& p = places_[i];
            Spot on;
            float half, along;
            if (const Spot q{x + p.ox, y + p.oy}; roads->near(q, 16, on, &half, &along)) {
                const float off = (q.y - on.y) * std::cos(along) - (q.x - on.x) * std::sin(along), clear = half + (man(c.items[i].model) ? 1.0f : 1.8f);
                const float to = std::copysign(clear + std::fabs(off) * (1 - clear / 16), off) - off;        // everybody near it moves over, those on it most
                x -= std::sin(along) * to, y += std::cos(along) * to;
            }
        }
        land.settle(x, y, room(c.items[i], s, c.travel) + (s.moving || man(c.items[i].model) ? 0 : 0.6f), wade);
        t.kept[size_t(memory)][i] = {ax, ay, key, x, y, by};
    };
    // At rest a company is quartered: squads and horses in yards or under trees, vehicles along the street.
    const bool quarters = known && s.form == Rest && !s.moving;
    const std::vector<Land::Yard> yards = quarters ? land.yards(s.x, s.y, 130, 24) : std::vector<Land::Yard>{};
    int parked = 0;
    // Two squads to a yard. In a hamlet the others find themselves a place outside, apart from one another and under trees if there are any.
    std::vector<std::pair<int, Spot>> camps;
    std::vector<int> there;                                     // how many are in each already
    auto camp = [&](int squad, int& number) {
        for (size_t k = 0; k < camps.size(); ++k) if (camps[k].first == squad) { number = there[k]++; return camps[k].second; }
        number = 0, there.push_back(1);
        Spot at;
        if (camps.size() < yards.size() * 2) {
            const Land::Yard& y = yards[(camps.size() + size_t(seed % 5)) % yards.size()];
            const float half = camps.size() < yards.size() ? -5.5f : 5.5f;       // one along this half of the wall, one along the other
            at = {y.x + std::cos(y.along) * half, y.y + std::sin(y.along) * half};
        } else for (uint32_t k = 0; k < 14; ++k) {
            const uint32_t q = hashOf(seed, uint32_t(squad), 6 + k);
            at = {s.x + (chance(q) - 0.5f) * 130, s.y + (chance(hashOf(q, 1)) - 0.5f) * 130};
            land.edge(at.x, at.y, chance(hashOf(q, 2)) * 6.2832f);
            if (std::none_of(camps.begin(), camps.end(), [&](auto& c) { return hyp(c.second.x - at.x, c.second.y - at.y) < 13; })) break;
        }
        camps.push_back({squad, at});
        return at;
    };
    const float cd = std::cos(s.dir), sd = std::sin(s.dir);
    for (size_t i = 0; i < c.items.size(); ++i) {
        const Item& it = c.items[i];
        Place& p = places_[i];
        const uint32_t h = hashOf(seed, uint32_t(i), 3);
        const float wobble = (chance(h) - 0.5f) * 2;
        Spot a = it.at[s.form];
        p.hide = (it.inside || it.packed) && s.form == Column;
        if (it.hosted >> s.form & 1) {
            const Place& q = places_[size_t(it.host)];
            if (it.walks && it.seat == kClips && s.suppression > 600) a = {0.35f, 0};      // the child that is led: before her, under her arms
            if (s.form == Column && s.led) {                    // round the bend after what draws it
                p.arc = q.arc, p.left = q.left, p.hx = q.hx + a.x, p.hy = q.hy + a.y;
                const Spot u = onRoad(s, p, 0, p.h), v = onRoad(s, p, 1, p.h);
                p.x = u.x, p.y = u.y, p.ox = v.x - u.x, p.oy = v.y - u.y;
                continue;
            }
            // The crew stands where the gun has its wheels, breech and trail, if its model says so.
            float turned = 0;
            bool post = false;
            if (it.role == Item::Crew && s.form != Column) if (const auto& posts = crewPosts(c.items[size_t(it.host)].model, c.items[size_t(it.host)].look); size_t(it.index) < posts.size()) {
                const Post& to = posts[size_t(it.index)];
                a = {to.x, to.y}, turned = to.yaw, post = true;
            }
            const float ch = std::cos(q.h), sh = std::sin(q.h);
            p.x = q.x, p.y = q.y, p.ox = q.ox + ch * a.x - sh * a.y, p.oy = q.oy + sh * a.x + ch * a.y;
            p.h = q.h + turned + (it.role == Item::Crew && it.index > 2 && !post && s.form != Column ? wobble * 1.2f : 0);
            if (known && !post && s.form != Column && it.role == Item::Crew) {
                float x = p.x + p.ox, y = p.y + p.oy;
                stand(i, x, y, 0, false, false);
                p.ox = x - p.x, p.oy = y - p.y;
            }
            continue;
        }
        p.ox = p.oy = p.hx = p.hy = 0;
        if (c.works) {                                          // where he is put, or as near to it as there is room
            p.x = s.x + cd * a.x - sd * a.y, p.y = s.y + sd * a.x + cd * a.y, p.h = s.dir + it.faces;
            if (known) land.settle(p.x, p.y, 0.4f, false);
            continue;
        }
        if (s.form == Column && s.led) {
            p.arc = s.here + (s.back ? -a.x : a.x);
            const float wide = s.road.width(p.arc), right = c.unarmed || c.escort ? std::min(wide * 0.75f, 2.6f) : std::min(wide * 0.35f, 1.3f), verge = wide > 0 ? wide + 1.7f : 4.0f;
            // Right of the middle; those who have to make way for the army keep to the very edge. [ours]
            const bool walks = man(it.model) && it.seat == kClips, attacked = s.suppression > 600;
            // From aircraft: into the ditch, or some way into the field beside it; carts and beasts stay where they are. How far is ours.
            if (attacked && walks && (!it.walks || it.hides != it.walks)) {
                float side = chance(hashOf(h, 13)) < 0.5f ? 1.0f : -1.0f;
                for (uint32_t n = 0; n < 6; ++n, side = -side) {
                    p.left = side * (verge - 0.4f + 11 * chance(hashOf(h, 14 + n)) * chance(hashOf(h, 24 + n)));
                    const Spot u = onRoad(s, p, 1, p.h);
                    if (!known || (land.clearance(u.x, u.y, 1) > 0.35f && !land.water(u.x, u.y))) break;
                }
                const Spot u = onRoad(s, p, 0, p.h);
                p.x = u.x, p.y = u.y;
                continue;
            }
            if (s.off > 0 && !attacked && walks) {             // each file to its own side, the outer ones further out; guards outside of all
                const float out = verge + (c.escort ? 3.2f : std::fabs(a.y) * 1.15f - 0.3f) + 0.3f * chance(hashOf(h, 7));
                p.left = a.y > 0 ? out : -out;
            } else if (s.side > 0 && !attacked) {               // beside the road, or as near to it as trees, houses and water leave room
                const float need = 0.5f * room(it, s, c.travel) + 0.3f;
                for (p.left = wide + 3.6f + a.y; p.left > a.y - right; p.left -= 0.8f) {
                    const Spot u = onRoad(s.road, p.arc, p.left, p.h);
                    if (!known || (land.clearance(u.x, u.y, 3) > need && !land.water(u.x, u.y))) break;
                }
            } else {
                p.left = a.y - right;
                if (s.off > 0 && !attacked) {                   // off the road, unless a tree or a house stands there: then as far to the side as there is room
                    const float need = 0.5f * room(it, s, c.travel) + 0.4f;
                    for (float left = -verge; left < p.left; left += 0.7f) {
                        const Spot u = onRoad(s.road, p.arc, left, p.h);
                        if (!known || (land.clearance(u.x, u.y, 3) > need && !land.water(u.x, u.y))) { p.left = left; break; }
                    }
                }
            }
            const Spot u = onRoad(s, p, 0, p.h);
            p.x = u.x, p.y = u.y;
            continue;
        }
        if (s.form == Column || c.travel == Travel::Rail) {
            along(s.way, s.here + (s.back ? -a.x : a.x), p.x, p.y, p.h);
            p.x -= std::sin(p.h) * (a.y + s.side), p.y += std::cos(p.h) * (a.y + s.side);
            if (it.turned) p.h += kPi;
            if (c.travel == Travel::Rail) p.ox = p.x - s.mx, p.oy = p.y - s.my, p.x = s.mx, p.y = s.my;      // coupled at any size
            else if (known) stand(i, p.x, p.y, 0, false, true);             // roads cross water
            continue;
        }
        if (s.fleeing) a.x += (chance(hashOf(h, 1)) - 0.5f) * 90, a.y += (chance(hashOf(h, 2)) - 0.5f) * 60;
        p.x = s.x + cd * a.x - sd * a.y, p.y = s.y + sd * a.x + cd * a.y;
        if (quarters) {
            const bool drives = it.role == Item::Transport || it.role == Item::Fighting, towed = it.role == Item::Weapon && !it.inside;
            if ((drives || towed) && it.model != Bicycle && !s.street.empty()) {
                // Both sides of the street, and round again behind the first ones when it is full.
                const float gap = it.role == Item::Fighting ? 14.0f : it.model == Motorcycle ? 4.0f : 13.5f, room_ = std::max(30.0f, s.street.length() - 16);
                const float arc = s.kerb + float(parked / 2) * gap, side = parked % 2 ? 1.0f : -1.0f, row = std::floor(arc / room_);
                ++parked;
                const Spot u = onRoad(s.street, 8 + std::fmod(arc, room_), side * (s.street.width(8 + std::fmod(arc, room_)) + 1.9f + row * 3.6f), p.h);
                p.x = u.x, p.y = u.y, p.h += side > 0 ? kPi : 0.0f;                      // on the right, seen by whoever drives
                stand(i, p.x, p.y, 0, false, false);
                continue;
            }
            // A squad to a yard; without houses, spread out and in among the trees.
            const int squad = it.role == Item::Mount ? 40 + it.index / 10 : it.role == Item::Rifleman ? it.index : it.role == Item::Leader ? 30 : it.role == Item::Holder ? 31 + it.index / 6 : it.role == Item::Weapon ? 34 : -1;
            if (squad >= 0) {
                // Round the middle like the seeds of a sunflower: nobody sits on another. Horses need twice the room.
                int number;
                const Spot at = camp(squad, number);
                const float turn = chance(hashOf(seed, uint32_t(squad), 11)) * 6.2832f + float(number) * 2.39996f + wobble * 0.15f, out = it.role == Item::Mount ? 1.8f + 1.75f * std::sqrt(float(number)) : 1.3f + 0.95f * std::sqrt(float(number));
                p.x = at.x + std::cos(turn) * out, p.y = at.y + std::sin(turn) * out, p.h = it.role == Item::Mount ? turn : turn + kPi;
                stand(i, p.x, p.y, 0, false, false);
                continue;
            }
        }
        // Those who have dug for hours stand in their trench, wherever there was room for one.
        if (it.trench && s.form == Line && !s.moving && s.dug >= kLinked) {
            const float ahead = it.front + bayAt(a.y, seed, s.dug), x = s.x + cd * ahead - sd * a.y, y = s.y + sd * ahead + cd * a.y;
            if (roomAt(x, y) > 0.75f) { p.x = x, p.y = y, p.h = (s.alert ? s.aim : s.dir) + wobble * (s.alert ? 0.3f : 0.6f), p.by = 0; continue; }
        }
        switch (it.role) {
        case Item::Fighting: p.h = s.dir + wobble * (s.form == Rest ? 0.05f : 0.22f); break;
        case Item::Weapon: p.h = (s.alert ? s.aim : s.dir) + wobble * 0.06f; break;
        case Item::Transport: p.h = s.dir + wobble * 0.10f; break;
        case Item::Mount: p.h = s.dir + kPi / 2 + wobble * 0.25f; break;
        case Item::Holder: p.h = wobble * kPi; break;
        default: p.h = s.form == Rest ? wobble * kPi : (s.alert ? s.aim : s.dir) + wobble * (s.alert ? 0.3f : 0.9f);
        }
        if (known) stand(i, p.x, p.y, s.dir, sheltered && (it.role == Item::Rifleman || it.role == Item::Leader || (it.role == Item::Weapon && it.direct)), false);
    }
    // Works take sixteen men each: they are in them, and not in holes before them. First the machine guns with their crews. They fire from there too.
    if (s.posts > 0 && s.form == Line && !s.moving) {
        const auto works = known ? land.bunkers(s.x, s.y, 350, size_t(s.posts)) : std::vector<std::pair<float, float>>{};
        int left_ = s.posts * 16, in = 0;
        auto enter = [&](size_t i) {
            Place& p = places_[i];
            if (!works.empty()) {
                const auto& w = works[size_t(in / 16) % works.size()];
                p.x = w.first + cd * 2.6f + -sd * (float(in % 16) - 7.5f) * 0.3f, p.y = w.second + sd * 2.6f + cd * (float(in % 16) - 7.5f) * 0.3f, p.h = s.alert ? s.aim : s.dir;
            }
            p.ox = p.oy = 0, p.by = 0, p.hide = true;
        };
        for (size_t i = 0; i < c.items.size() && left_ > 0; ++i) if (c.items[i].role == Item::Weapon && c.items[i].inside && !t.out[i]) {
            enter(i);
            for (size_t k = 0; k < c.items.size(); ++k) if (c.items[k].role == Item::Crew && c.items[k].host == int16_t(i)) enter(k), ++in, --left_;
        }
        for (size_t part = 0; part < 3; ++part) for (size_t i = 0; i < c.items.size() && left_ > 0; ++i)       // some of every squad: the trench is not left empty at one end
            if (i % 3 == part && (c.items[i].role == Item::Leader || c.items[i].role == Item::Rifleman) && !t.out[i]) enter(i), ++in, --left_;
    }
    // Every other of those who look after the horses stands at the flank of one, 0.55 m from it.
    if (s.form == Rest && !s.moving && c.travel == Travel::Horse) {
        size_t first = 0, n = 0;
        while (first < c.items.size() && c.items[first].role != Item::Mount) ++first;
        while (first + n < c.items.size() && c.items[first + n].role == Item::Mount) ++n;
        if (n) for (size_t i = 0; i < c.items.size(); ++i) if (c.items[i].role == Item::Holder && c.items[i].seat != Drive && c.items[i].index % 2 == 0) {
            Place& p = places_[i];
            const Place& at = places_[first + size_t(c.items[i].index) * 3 % n];
            const float side = at.h + (c.items[i].index % 4 ? kPi / 2 : -kPi / 2);
            p.x = at.x, p.y = at.y, p.ox = at.ox + std::cos(side) * 0.83f, p.oy = at.oy + std::sin(side) * 0.83f, p.h = side + kPi, p.grooms = true, p.by = 0;
        }
    }
}

// How much longer than natural a move takes, so that a man never seems to run faster than about 3.7 m/s [invented].
static float drawnOut(const Item& it, float hurry) {
    const float bears = man(it.model) ? 1.15f : it.role == Item::Mount || it.role == Item::Team ? 1.7f : 2.4f;       // natural speeds are 3.2, 3 and 4 m/s
    return std::max(1.0f, hurry / bears);
}
static void timing(Body& o, float longer) {
    if (o.timing == Body::Whole) return;
    if (o.timing == Body::Settle) { o.dt = std::min(1.0f, o.need * longer), o.t0 = o.lot * (1 - o.dt) * 0.6f; return; }
    // Group after group, as many as the time has room for, so that somebody is always on his feet and the others fire. The men of a
    // group do not rise as one, their leader first.
    o.dt = std::min(0.84f, o.need * longer);
    const int n = std::clamp(int(1 / o.dt), 1, 4);
    const float slack = 1 - o.dt, late = std::min(slack * 0.5f, 0.12f * o.dt) * o.lot;
    const int k = std::max(n, 3);                               // what is left of the time parts those who go together
    o.t0 = std::clamp(float(o.wave % k) / float(k - 1) * (slack - 0.12f * o.dt) + late, 0.0f, slack);
}
bool Field::retime(Track& t, float f) {
    if (t.cached != clock || std::fabs(hurry / t.brisk - 1) < 0.12f) return false;
    t.brisk = hurry;
    bool any = false;
    for (size_t k = 0; k < t.bodies.size(); ++k) {
        Body& o = t.bodies[k];
        if (o.host >= 0 && t.bodies[size_t(o.host)].reach > 0) {                    // with what it belongs to
            const Body& u = t.bodies[size_t(o.host)];
            if (t.out[k] != Track::Going) any |= o.t0 != u.t0 || o.dt != u.dt, o.t0 = u.t0, o.dt = u.dt;
            continue;
        }
        if (o.timing == Body::Whole || t.out[k] == Track::Going || f >= o.t0 + o.dt) continue;       // where a man will fall is settled
        const float longer = drawnOut(t.cast->items[k], hurry), t0 = o.t0, dt = o.dt;
        timing(o, longer);
        if (f <= t0) o.t0 = std::max(o.t0, f), o.dt = std::min(o.dt, 1 - o.t0);         // has not set out yet
        else {
            const float u = (f - t0) / dt, rest = std::min(o.need * longer * (1 - u), 0.98f - f);
            if (rest < 0.01f) { o.t0 = t0, o.dt = dt; continue; }
            o.dt = rest / (1 - u), o.t0 = f - u * o.dt;
        }
        any = true;
    }
    if (any) t.retimed = f;
    return any;
}

// Where the ways of two vehicles of a company would cross at the same time, the later one in the list drives more slowly, or
// waits, and makes the rest of its way in the next beat.
void Field::giveWay(Track& t) {
    constexpr int kLooks = 13;
    constexpr float kNear = 2.9f;
    struct Way { size_t item; std::array<Spot, kLooks> at; };
    static thread_local std::vector<Way> ways;
    ways.clear();
    auto look = [&](size_t k, std::array<Spot, kLooks>& out) {
        float h;
        bool go;
        for (int q = 0; q < kLooks; ++q) at(t, k, float(q) / (kLooks - 1), 1, out[size_t(q)].x, out[size_t(q)].y, h, go);
    };
    auto meets = [&](const std::array<Spot, kLooks>& w) {       // not those who stand in one another already: they must get apart
        for (const Way& o : ways) if (hyp(o.at[0].x - w[0].x, o.at[0].y - w[0].y) >= kNear)
            for (size_t q = 1; q < kLooks; ++q) if (std::fabs(o.at[q].x - w[q].x) < kNear && hyp(o.at[q].x - w[q].x, o.at[q].y - w[q].y) < kNear) return true;
        return false;
    };
    for (size_t k = 0; k < t.bodies.size(); ++k) {
        const Item& it = t.cast->items[k];
        Body& b = t.bodies[k];
        if (t.out[k] || (it.role != Item::Fighting && it.role != Item::Transport) || it.model == Bicycle || it.model == Motorcycle || b.host >= 0 || b.led) continue;
        Way w{k, {}};
        look(k, w.at);
        if (b.reach > 0 && b.far > 0.6f && meets(w.at)) {
            const Body was = b;
            const float far = b.far / b.reach;
            bool good = false;
            for (const auto& [share, wait] : {std::pair{0.75f, 0.0f}, {0.5f, 0.0f}, {0.6f, 0.35f}, {0.3f, 0.0f}, {0.35f, 0.6f}, {0.0f, 0.0f}}) {
                b = was, b.reach = was.reach * share, b.far = far * b.reach, b.down = 0, b.timing = Body::Whole;
                if (wait > 0) b.t0 = was.t0 + was.dt * wait, b.dt = was.dt * (1 - wait);
                look(k, w.at);
                if ((good = !meets(w.at))) break;
            }
            if (!good) b = was, look(k, w.at);                  // it cannot be helped
            for (size_t q = k + 1; q < t.bodies.size(); ++q) if (Body& o = t.bodies[q]; o.host == int16_t(k)) {        // and what belongs to it
                if (o.reach > 0) o.far = o.far / o.reach * b.reach;
                o.reach = b.reach, o.t0 = b.t0, o.dt = b.dt, o.up = b.up, o.down = b.down;
                for (size_t r = q + 1; r < t.bodies.size(); ++r) if (Body& n = t.bodies[r]; n.host == int16_t(q)) { if (n.reach > 0) n.far = n.far / n.reach * b.reach; n.reach = b.reach, n.t0 = b.t0, n.dt = b.dt, n.up = b.up, n.down = b.down; }
            }
        }
        ways.push_back(w);
    }
}

std::vector<Body>& Field::bodies(Track& t, uint32_t seed, bool now) {
    // When more of the land becomes known, whoever was put in his place without it is put there again. The others are on
    // their way and see the trees in the next beat.
    if (t.cached == clock && (t.tiles == land.tiles() || !t.anew || t.cast->travel == Travel::Rail)) return t.bodies;
    const bool fresh = t.cached != clock;
    // A company that crosses country takes a millisecond or more, and a dozen of them begin their beat in the same picture. Beyond some
    // milliseconds the others stand for a picture or two where the last beat left them, which is where this one begins.
    if (fresh && !now && (spent_ > most_ || t.astray) && t.cached >= 0 && clock - t.cached <= int(t.secs) && t.left_.size() == t.cast->items.size() && !t.bodies.empty()) { t.held = true; return t.bodies; }
    t.held = false;
    struct Watch { double& to; std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now(); ~Watch() { to += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count(); } } watch{spent_};
    const int seen = land.seen(t.s[2].mx, t.s[2].my);            // a house that falls sends nobody anywhere before the next beat
    if (t.tiles != land.tiles()) for (auto& k : t.kept) k.clear();
    // Something has fallen near by: whoever's place is still good keeps it, also behind the house that stands. The others look for a new one.
    else if (t.land != seen) for (auto& k : t.kept) for (size_t i = 0; i < k.size(); ++i) {
        const bool foot = i < t.cast->items.size() && man(t.cast->items[i].model), house = k[i].by == Land::Corner || k[i].by == Land::Wall;
        if (land.clearance(k[i].x, k[i].y, 0.5f) < 0.4f || (!foot && land.rubble(k[i].x, k[i].y, 1.5f) < 1.4f) || (house && land.clearance(k[i].x, k[i].y, 4) > 3.5f && land.rubble(k[i].x, k[i].y, 2) > 1.5f)) k[i] = {};
    }
    if (fresh) t.brisk = hurry, t.retimed = 0, t.anew = t.cached < 0 || clock - t.cached > 2 * int(t.secs) + 10 || t.left_.size() != t.cast->items.size(), ++t.turn;
    t.cached = clock, t.tiles = land.tiles(), t.land = seen, t.routes.clear(), t.driven = 0;
    const int m = t.turn % 3;
    if (t.anew) layout(t, t.s[0], seed, (m + 1) % 3), p0_.swap(places_), layout(t, t.s[1], seed, (m + 2) % 3), p1_.swap(places_);
    layout(t, t.s[2], seed, m);
    std::vector<float> way;
    const Cast& c = *t.cast;
    const Stance &a = t.s[1], &b = t.s[2];
    const float secs = t.secs, company = b.moving ? b.step / 60 : 0;            // metres a second
    t.bodies.resize(c.items.size()), t.left_.resize(c.items.size());
    for (size_t i = 0; i < c.items.size(); ++i) {
        const Item& it = c.items[i];
        const Place& q = places_[i];
        Body& o = t.bodies[i];
        const uint32_t h = hashOf(seed, uint32_t(i), 17);
        const bool animal = it.role == Item::Mount || it.role == Item::Team, foot = man(it.model), towed_ = it.role == Item::Weapon;
        // Where it was left. Or, if nobody looked until now, where it would stand, coming from where it would have stood before.
        Left w = t.left_[i];
        float was = 0;
        if (t.anew) {
            const Place &z = p0_[i], &p = p1_[i];
            was = hyp(p.x + p.ox - z.x - z.ox, p.y + p.oy - z.y - z.oy);
            w = {p.x, p.y, p.ox, p.oy, p.h, p.arc - a.here + b.was, p.left, p.hx, p.hy, a.form == Column && a.led, p.hide, a.moving, 0};
            if (a.moving && was > 0.6f && (foot || animal || (!towed_ && c.travel != Travel::Rail))) w.h = std::atan2(p.y + p.oy - z.y - z.oy, p.x + p.ox - z.x - z.ox);
        }
        const float gone = !fresh ? o.gone : std::fmod(o.gone + o.far, 4000.0f);
        const Body last = o;
        o = {w.x, w.y, q.x, q.y, w.ox, w.oy, q.ox, q.oy, w.h, 0, 0, 0, 1, 0, 0, 0, w.hide, q.hide, false, false, false};
        const bool drives = !foot && !animal && !towed_ && c.travel != Travel::Rail && it.model != Bicycle;
        if (!fresh) o.came = last.came, std::copy(std::begin(last.push), std::end(last.push), o.push);
        else {
            const bool still = t.anew ? !a.moving : last.far < 0.6f || last.t0 + last.dt < 0.999f || last.down > 0;
            o.came = still ? 0 : t.anew ? was / secs : last.far / (last.dt * secs);
            for (int q = 0; q < 4 && !t.anew; ++q) o.push[q] = last.push[q], o.push[q].at -= secs;
        }
        o.gone = gone, o.stride = last.stride, o.roll = last.roll, o.way = fresh ? 0 : last.way;
        float far = hyp(q.x + q.ox - w.x - w.ox, q.y + q.oy - w.y - w.oy);
        const bool hosted = it.host >= 0 && (it.hosted >> a.form & 1) && (it.hosted >> b.form & 1), road = b.form == Column && b.led && a.form == Column && a.led && !b.turned;
        if (road && w.led && !t.anew) w.a += b.was - a.here;    // the road may have lost its rear end
        // Does that place on the road lie where he was left? Bends are rounded, and the road ahead may have been planned anew.
        const Spot me{w.x + w.ox, w.y + w.oy};
        auto fits = [&] { float dir; const Spot u = onRoad(b.road, w.a + w.hx, w.l + w.hy, dir); return hyp(u.x - me.x, u.y - me.y) < 0.15f; };
        if (road && w.led && !t.anew && !fits()) w.led = false;
        if (road && !w.led) {
            float off, along;
            const float arc = b.road.nearest(me, std::max(0.0f, q.arc - 600), std::min(b.road.length(), q.arc + 600), &off);
            const Spot on = b.road.point(arc, &along);
            const float side = (me.y - on.y) * std::cos(along) - (me.x - on.x) * std::sin(along);
            if (off < 12) w.a = arc - q.hx, w.l = side - q.hy, w.hx = q.hx, w.hy = q.hy, w.led = fits();
            if (w.led) {}                                       // it has reached the road
            else if (hosted) o.x1 = t.bodies[size_t(it.host)].x1, o.y1 = t.bodies[size_t(it.host)].y1;
            else {                                              // to the road first, and then along it
                const Spot to = onRoad(b.road, std::min(arc + off * 0.7f, std::max(arc, q.arc)), q.left, along);
                o.x1 = to.x, o.y1 = to.y, o.ox1 = o.oy1 = 0;
            }
            far = hyp(o.x1 + o.ox1 - w.x - w.ox, o.y1 + o.oy1 - w.y - w.oy);
        }
        if (road && w.led) {                                    // whoever is ahead of his place waits until it comes
            o.led = true, o.a0 = w.a, o.a1 = b.moving && !t.anew ? std::max(q.arc, w.a) : q.arc, o.l0 = w.l, o.l1 = q.left, o.hx = q.hx, o.hy = q.hy;
            far = hyp(o.a1 - o.a0, o.l1 - o.l0);
        }
        if (hosted && b.form == a.form && !o.led && !man(c.items[size_t(it.host)].model)) if (const Body& piece = t.bodies[size_t(it.host)]; piece.reach <= 0) {       // what they belong to stays, so they do
            o.x1 = piece.x0, o.y1 = piece.y0;
            far = hyp(o.x1 + o.ox1 - w.x - w.ox, o.y1 + o.oy1 - w.y - w.oy);
        }
        // A vehicle across country drives: bends it can take, round what stands in the way. Where it stands it does not turn like a top.
        if (drives && !o.led && !hosted) {
            const bool spins = tracked(it.model);
            if (!spins && far <= 0.6f) o.hm = w.h;
            if (far > 0.6f) {
                // No further ahead than he can get in this beat, and some metres more.
                const float wide = std::max(room(it, a, c.travel), room(it, b, c.travel)), way_ = hyp(o.x1 + o.ox1 - me.x, o.y1 + o.oy1 - me.y), can = std::max(6.0f, company * 1.6f + 1) * secs + 40, part = std::min(1.0f, can / way_), dx = (o.x1 + o.ox1 - me.x) * part, dy = (o.y1 + o.oy1 - me.y) * part, l = hyp(dx, dy);
                static thread_local std::vector<physics::Point2> guide;
                guide.assign(1, {me.x, me.y});
                if (land.route(me.x, me.y, me.x + dx, me.y + dy, wide, way, spins)) for (size_t q = 1; q + 1 < way.size(); ++q) { const float s = float(q) / float(way.size() - 1); guide.push_back({me.x + dx * s - dy / l * way[q], me.y + dy * s + dx / l * way[q]}); }
                guide.push_back({me.x + dx, me.y + dy});
                if (size_t(t.driven) == t.drives.size()) t.drives.emplace_back();
                physics::Drive& d = t.drives[size_t(t.driven)];
                const bool known = land.tiles() > 0;
                physics::plan({it.role == Item::Fighting && !spins ? 5.5f : 6.5f, spins, wide * 0.8f}, {me.x, me.y, w.h}, guide, !b.moving && !road && part >= 1, q.h, [&](float x, float y, float cap) { return known ? land.space(x, y, cap, spins) : cap; }, d);
                if (!d.empty()) o.drive = int16_t(t.driven++), far = d.length + (part < 1 ? 1.0f : 0.0f);
            }
        }
        // Everybody goes at his own pace, faster if his company is ahead of him; and gets there when he gets there.
        // A gun is pushed by its crew, a machine gun or a mortar goes on their shoulders.
        const bool heavy = towed_ && b.form == Line && c.travel != Travel::Rail;
        const float own = heavy ? (!it.inside ? 1.2f : b.alert || b.fleeing ? 2.2f : 1.5f) : foot ? (b.alert || b.fleeing ? 3.2f : 1.5f) : animal ? 3.0f : b.alert ? 6.0f : 4.0f, pace = std::max(own, b.moving ? std::max(company * 1.4f + 0.4f, foot && b.form == Column ? 2.2f : 0.0f) : 0.0f);
        const bool bounds = b.assault && b.moving && foot && b.suppression > 60 && !o.led && b.form == Line, going = w.going || t.late > 0;
        o.reach = far > 0.6f ? std::min(1.0f, pace * secs / far) : 0;
        if (!b.moving && !t.anew && !going && b.form == a.form && !q.hide && !o.led && far < (foot ? 1.4f : 2.5f) && !hosted) o.reach = 0;      // not worth getting up for
        // While the company goes forward the heavy weapons stand and fire, and follow in bounds, not all of them at once. How far they let it get ahead is ours.
        if (heavy && a.form == Line && b.moving && !b.fleeing && !t.anew && !w.going && t.late <= 0 && far < (it.model == Mortar || !it.inside ? 90.0f : 50.0f) + 60.0f * float(it.index % 2) + 25 * chance(h)) o.reach = 0;
        o.lot = chance(h);
        const Body* host = hosted ? &t.bodies[size_t(it.host)] : nullptr;
        if (host && host->reach > 0) o.reach = host->reach, o.t0 = host->t0, o.dt = host->dt, o.up = host->up, o.down = host->down, o.timing = Body::Whole;
        else if (o.reach > 0) {
            const float longer = drawnOut(it, t.brisk);
            const int turns = bounds && 3 * company * longer < own * 0.9f ? 3 : 2, squad = (it.index + clock / std::max(1, int(secs))) % turns;        // one group of each platoon runs while the other two fire, if there is time for it
            o.need = std::clamp(far * o.reach / (own * secs), 0.04f, 1.0f);
            if (bounds && secs > 30) o.timing = Body::Bounds, o.need = std::min(0.5f, std::max(0.2f, o.need)), o.wave = uint8_t((it.index * 5 + clock / 60) % 12), o.lot = it.leads ? 0 : 0.25f + 0.75f * o.lot;
            else if (bounds && float(turns) * company * longer < own) {    // by turns: half of the squads run in one beat, the others in the next
                if (squad != 0) o.reach = 0;
                else o.timing = Body::Bounds, o.wave = uint8_t(it.index / turns), o.lot = it.leads ? 0 : 0.25f + 0.75f * o.lot;
            } else if (!b.moving) o.timing = Body::Settle, o.lot = going || o.reach < 1 ? 0 : o.lot;
            else if (!going && !t.anew && !o.led && secs < 30) o.t0 = 0.35f * o.lot, o.dt = 1 - o.t0;       // they do not all get up at once
            timing(o, longer);
            if (!fresh) o.t0 = last.t0, o.dt = last.dt;         // only the land has changed
            // An engine takes some seconds to bring it to its speed, and brakes to stop it. The rates are ours: 1.2 and 1.8 metres a second in a second.
            if (drives && far > 0.6f) {
                const float lasts = o.dt * secs, rate = far * o.reach / lasts;
                if (o.came < 0.3f * rate) o.up = std::min(0.5f, rate / 1.2f / lasts);
                if (o.reach >= 1 && !b.moving) o.down = std::min(0.5f, rate / 1.8f / lasts);
                if (fresh && !t.anew) {
                    const float most = rate * physics::easedPace(o.up, o.up, o.down);
                    auto push = [&](float at, float for_, float pull) { std::copy_backward(o.push, o.push + 3, o.push + 4), o.push[0] = {at, for_, pull}; };
                    if (o.up > 0) push(o.t0 * secs, o.up * lasts, most / (o.up * lasts));
                    if (o.down > 0) push((o.t0 + o.dt * (1 - o.down)) * secs, o.down * lasts, -most / (o.down * lasts));
                }
            }
        }
        // Whoever is pinned down finds himself a better place a metre away now and then, flat on the ground. How often is ours.
        if (!b.moving && a.form == Line && b.form == Line && it.role == Item::Rifleman && !t.anew && secs < 30 && b.suppression > 250 && b.dug < 100 && !it.walks && !c.unarmed && far < 1.4f && o.reach <= 0 && chance(hashOf(h, uint32_t(clock / 10), 51)) < 0.09f) {
            const float to = b.dir + (chance(hashOf(h, uint32_t(clock / 10), 52)) - 0.5f) * 3.6f, by = 0.7f + 0.6f * chance(hashOf(h, uint32_t(clock / 10), 53)), nx = w.x + w.ox + std::cos(to) * by, ny = w.y + w.oy + std::sin(to) * by;
            if (hyp(nx - q.x - q.ox, ny - q.y - q.oy) < 1.35f && (land.tiles() <= 0 || land.clearance(nx, ny, 1) > 0.4f))
                o.x1 = nx - o.ox1, o.y1 = ny - o.oy1, far = by, o.reach = 1, o.crawls = true, o.timing = Body::Whole, o.dt = std::min(0.9f, by / 0.41f / secs), o.t0 = chance(hashOf(h, uint32_t(clock / 10), 54)) * (1 - o.dt);
        }
        if (t.late > 0) o.timing = Body::Whole, o.t0 = t.late, o.dt = 1 - t.late;
        const bool moving = o.reach > 0 && far > 0.6f;
        const float turn = std::atan2(o.y1 + o.oy1 - w.y - w.oy, o.x1 + o.ox1 - w.x - w.ox);
        o.far = far * o.reach;
        o.hm = moving ? turn : q.h, o.h1 = moving && (b.moving || o.reach < 1) ? o.hm : q.h;
        if (drives && !tracked(it.model) && !moving) o.hm = o.h1 = w.h;      // a car cannot turn where it stands
        if (!foot && !animal && (towed_ || c.travel == Travel::Rail)) o.h1 = o.hm = q.h;        // guns are dragged, trains back up
        o.march0 = a.form == Column, o.march1 = b.form == Column, o.grooms = q.grooms && !moving;
        const bool riding = o.march0 && o.march1 && foot, cycle = c.travel == Travel::Cycle;
        const float rate = moving ? o.far / (secs * o.dt) : 0;  // metres a second
        if (foot) {
            const uint8_t seat = it.seat != kClips ? it.seat : uint8_t(cycle ? Drive : Stand);
            auto rests = [&](const Stance& s) { return s.form != Column ? uint8_t(posture(it, s, h)) : s.suppression > 600 && it.seat == kClips && !it.walks ? uint8_t(Hug) : s.off > 0 && it.seat == kClips && !cycle ? uint8_t(chance(hashOf(h, 8)) < 0.7f ? SitDown : Stand) : seat; };
            auto behind = [&](const Stance& s, uint8_t by, uint8_t& clip) { if (by && it.role != Item::Crew && s.suppression <= 640) clip = by == Land::Ditch ? Prone : by == Land::Wall || chance(hashOf(h, 9)) < 0.6f ? Kneel : Stand; };
            o.clip1 = rests(b), behind(b, q.by, o.clip1);
            if (bounds && it.role != Item::Crew) o.clip1 = uint8_t(b.suppression > 640 ? Hug : chance(h) < 0.6f ? Prone : Kneel);       // who is not running lies down and fires
            if (t.anew) { o.clip0 = rests(a), behind(a, p1_[i].by, o.clip0); if (bounds) o.clip0 = o.clip1; }
            else o.clip0 = w.clip;
            if (riding && it.role != Item::Prisoner && it.role != Item::Guard && it.role != Item::Crewman && (it.seat != kClips || cycle)) o.clipMove = seat;
            else o.clipMove = it.role == Item::Prisoner ? Captive : it.role == Item::Guard ? Advance : riding && it.role != Item::Crewman ? March : b.fleeing || (b.assault && b.suppression > 60) || rate > 2.1f ? Run : b.assault || b.alert ? Advance : March;
        } else if (animal) o.clip0 = o.clip1 = HorseStand, o.clipMove = rate < 1.9f ? HorseWalk : rate < 4.8f ? HorseTrot : HorseGallop;
        else o.clip0 = o.clip1 = o.clipMove = Still;
        if (host && host->reach > 0) o.host = it.host;
        else if (moving && !o.led && o.drive < 0 && c.travel != Travel::Rail) {
            const float wide = std::max(room(it, a, c.travel), room(it, b, c.travel));
            if (land.route(w.x + w.ox, w.y + w.oy, o.x1 + o.ox1, o.y1 + o.oy1, wide, way, tracked(it.model), o.reach)) o.route = int32_t(t.routes.size()), o.steps = int32_t(way.size()) - 1, t.routes.insert(t.routes.end(), way.begin(), way.end());
        }
        const bool carried = towed_ && it.inside;
        o.hideMove = carried ? true : w.hide && q.hide;
    }
    if (fresh) giveWay(t);
    if (const auto at_ = size_t(&t - tracks.data()); fresh && &t >= tracks.data() && at_ < tracks.size() && !t.anew) driven.push_back(at_);
    // Where this leaves them.
    for (size_t i = 0; i < c.items.size(); ++i) {
        const Body& o = t.bodies[i];
        Left& w = t.left_[i];
        float x, y, h;
        bool go;
        at(t, i, 1, 0, w.x, w.y, h, go), at(t, i, 1, 1, x, y, w.h, go);
        w.ox = x - w.x, w.oy = y - w.y, w.led = o.led;
        if (o.led) w.a = o.a0 + (o.a1 - o.a0) * o.reach, w.l = o.l0 + (o.l1 - o.l0) * o.reach, w.hx = o.hx, w.hy = o.hy;
        w.going = o.reach > 0 && o.far > 0.6f && (o.reach < 1 || (b.moving && c.items[i].role != Item::Weapon)), w.hide = w.going && o.reach < 1 ? o.hideMove : o.reach > 0 || o.far <= 0.6f ? o.hide1 : o.hide0;
        w.clip = o.clip1;
    }
    // Where one sees the company: whoever has just left the road is still on his way to his place.
    const bool was = fresh && !t.anew;
    if (was) t.seen0 = t.seen1;
    Spot from{0, 0}, to{0, 0};
    float n = 0;
    for (size_t i = 0; i < c.items.size(); ++i) if (!t.out[i] && (man(c.items[i].model) || c.items[i].role == Item::Fighting)) {
        const Left& w = t.left_[i];
        const Body& o = t.bodies[i];
        from.x += o.x0 + o.ox0, from.y += o.y0 + o.oy0, to.x += w.x + w.ox, to.y += w.y + w.oy, ++n;
    }
    if (n) t.seen1 = {to.x / n, to.y / n};
    else t.seen1 = {b.mx, b.my};
    if (!was) t.seen0 = n && !(a.led && b.led) ? Spot{from.x / n, from.y / n} : Spot{a.mx, a.my};
    return t.bodies;
}

float Field::drawnAs(const Track& t, size_t item, float f, float size) {
    if (t.cast->travel == Travel::Rail) return std::min(size, kCoupled);
    if (size <= kParked) return size;
    auto stands = [&](const Stance& s) { return s.form == Rest && !s.street.empty(); };
    if (stands(t.s[1]) && stands(t.s[2])) return kParked;       // one behind the other along a street
    if (size <= kClose) return size;
    auto room = [&](Form form) {
        const Item* it = &t.cast->items[item];
        for (int k = 0; k < 3 && it->host >= 0 && (it->hosted >> form & 1); ++k) it = &t.cast->items[size_t(it->host)];      // as large as what it sits on
        return form == Line && (it->role == Item::Rifleman || it->role == Item::Leader || it->role == Item::Crew || it->role == Item::Weapon || it->role == Item::Fighting) ? 1.0f : 0.0f;
    };
    const float a = room(t.s[1].form), b = room(t.s[2].form), k = a + (b - a) * f * f * (3 - 2 * f);
    return kClose + (size - kClose) * k;
}
Spot Field::behind(const Track& t, const Body& b, float back, float size) {
    float h;
    return onRoad(t.s[2].road, b.a0 - (b.a1 < b.a0 ? -back : back) + b.hx * size, b.l0 + b.hy * size, h);
}
void Field::at(const Track& t, size_t item, float f, float size, float& x, float& y, float& h, bool& moving) {
    const Body& b = t.bodies[item];
    if (t.held) f = 1;                                          // they wait for their turn, see bodies()
    size = drawnAs(t, item, f, size);
    const float v = std::clamp((f - b.t0) / b.dt, 0.0f, 1.0f), u = b.share(f) * b.reach;
    moving = b.far > 0.6f && (v > 0 || b.t0 <= 0) && (v < 1 || b.t0 + b.dt >= 1);
    if (b.led) {
        const Spot q = onRoad(t.s[t.held ? 1 : 2].road, b.a0 + (b.a1 - b.a0) * u + b.hx * size, b.l0 + (b.l1 - b.l0) * u + b.hy * size, h);
        x = q.x, y = q.y;
        return;
    }
    if (b.drive >= 0) {
        const physics::Drive& d = t.drives[size_t(b.drive)];
        const physics::Pose p = d.pose(u * d.length);
        x = p.x, y = p.y, h = p.yaw;
        return;
    }
    if (b.host >= 0 && t.bodies[size_t(b.host)].drive >= 0) {   // keeps its place on it, or behind it, as it turns
        const Body& o = t.bodies[size_t(b.host)];
        float ax, ay, ah;
        bool go;
        at(t, size_t(b.host), f, size, ax, ay, ah, go);
        const physics::Drive& d = t.drives[size_t(o.drive)];
        const auto &e = d.steps.front(), &z = d.steps.back();
        const float w = o.share(f) * o.reach, c0 = std::cos(e.yaw), s0 = std::sin(e.yaw), c1 = std::cos(z.yaw), s1 = std::sin(z.yaw), h0 = e.yaw, h1 = z.yaw;
        // From its middle, and then what grows with the size; along and across it.
        const float dx0 = b.x0 - e.x + b.ox0 * size, dy0 = b.y0 - e.y + b.oy0 * size, dx1 = b.x1 - z.x + b.ox1 * size, dy1 = b.y1 - z.y + b.oy1 * size;
        const float u0 = c0 * dx0 + s0 * dy0, v0 = c0 * dy0 - s0 * dx0, u1 = c1 * dx1 + s1 * dy1, v1 = c1 * dy1 - s1 * dx1, p = u0 + (u1 - u0) * w, q = v0 + (v1 - v0) * w;
        x = ax + std::cos(ah) * p - std::sin(ah) * q, y = ay + std::sin(ah) * p + std::cos(ah) * q, h = turnBy(b.h0 - h0, b.h1 - h1, w) + ah;
        return;
    }
    const float bx = b.x0 + (b.x1 - b.x0) * u, by = b.y0 + (b.y1 - b.y0) * u;
    x = bx + (b.ox0 + (b.ox1 - b.ox0) * u) * size, y = by + (b.oy0 + (b.oy1 - b.oy0) * u) * size;
    const float dx = b.x1 + b.ox1 - b.x0 - b.ox0, dy = b.y1 + b.oy1 - b.y0 - b.oy0, far = hyp(dx, dy);
    // A man turns in two seconds, a horse or a vehicle in five.
    const float quick = man(t.cast->items[item].model) ? 2.0f : 5.0f, into = b.far > 0.6f ? std::clamp((f - b.t0) * t.secs / quick, 0.0f, 1.0f) : 0.0f, done = std::clamp((f - (b.far > 0.6f ? b.t0 + b.dt : 0.0f)) * t.secs / quick, 0.0f, 1.0f);
    h = turnBy(turnBy(b.h0, b.hm, into), b.h1, done);
    if (b.route >= 0) {                                         // weaving between trees, round houses
        const float s = u * float(b.steps);
        const int i = std::min(b.steps - 1, int(s));
        const float k = s - float(i), *r = &t.routes[size_t(b.route)];
        auto to = [&](int j) { return r[std::clamp(j, 0, b.steps)]; };
        const float p0 = to(i - 1), p1 = to(i), p2 = to(i + 1), p3 = to(i + 2);
        const float a = -p0 + 3 * p1 - 3 * p2 + p3, c = 2 * p0 - 5 * p1 + 4 * p2 - p3, d = p2 - p0;
        const float left = p1 + 0.5f * k * (d + k * (c + k * a)), slope = 0.5f * (d + k * (2 * c + 3 * k * a)) * float(b.steps) / far;
        x -= dy / far * left, y += dx / far * left;
        if (moving) h += std::atan(slope) * into * (1 - done);
    } else if (b.host >= 0 && t.bodies[size_t(b.host)].route >= 0) {        // follows what it belongs to
        const Body& o = t.bodies[size_t(b.host)];
        const float w = o.share(f) * o.reach;
        float ax, ay, ah;
        bool go;
        at(t, size_t(b.host), f, size, ax, ay, ah, go);
        x += ax - (o.x0 + (o.x1 - o.x0) * w + (o.ox0 + (o.ox1 - o.ox0) * w) * size), y += ay - (o.y0 + (o.y1 - o.y0) * w + (o.oy0 + (o.oy1 - o.oy0) * w) * size);
    }
}
float Field::roomAt(float x, float y) const {
    if (land.tiles() <= 0 || !land.has(x, y)) return 1;
    return land.water(x, y) ? -1 : std::min(land.clearance(x, y, 1), land.rubble(x, y, 1));
}
const Works& Field::worksOf(Track& t) {
    const Stance& s = t.s[2];
    const int dug = s.form == Line && !s.moving && t.s[1].form == Line ? s.dug : 0;
    // It is looked at anew when the picture would change: another place, another stage, a hand deeper, more of the land known.
    const bool wired = (s.wire > 0 || !t.works.wire.empty()) && s.form == Line && !s.moving;       // what has been cut lies there still
    const std::array<float, 5> of{s.x, s.y, s.dir, float((dug < kLinked ? 0 : dug / 25 + 1) * 2 + wired), float(land.seen(s.x, s.y))};
    if (of != t.worksFor) t.worksFor = of, t.works = units::worksOf(*t.cast, s.x, s.y, s.dir, dug, wired, t.seed, [&](float x, float y) { return roomAt(x, y); }), ++t.worksTurn;
    return t.works;
}
Spot Field::middle(const Track& t, float f) {
    const Stance &a = t.s[1], &b = t.s[2];
    if (a.form == Column && b.form == Column && a.led && b.led && !b.turned) return b.road.point(b.was + (b.here - b.was) * f);
    if (t.held) return t.seen1;
    if (t.bodies.size() && t.cached == t.shown) return {t.seen0.x + (t.seen1.x - t.seen0.x) * f, t.seen0.y + (t.seen1.y - t.seen0.y) * f};
    return {a.mx + (b.mx - a.mx) * f, a.my + (b.my - a.my) * f};
}
void Field::lies(const Fallen& f, float size, float& x, float& y) const {
    size = drawnAs(f, size);
    x = f.x + f.ox * size, y = f.y + f.oy * size;
}
bool Field::shows(const Fallen& f, sim::Side to) const { return f.known || f.side == to || seeAll(); }

void Field::casualties(const sim::Battle& before, const sim::Battle& now, int i) {
    const sim::Company &p = before.companies[size_t(i)], &c = now.companies[size_t(i)];
    Track& t = tracks[size_t(i)];
    for (auto& [item, f] : t.leaving) t.out[size_t(item)] = Track::Gone;
    t.leaving.clear();
    if (p.gone() && c.gone()) return;
    const Cast& cast = *t.cast;
    const bool armour = cast.travel == Travel::Own || cast.travel == Travel::Rail;
    int salt = 0;
    auto roll = [&] { return hashOf(uint32_t(i), uint32_t(now.seconds()), uint32_t(++salt)); };
    auto choose = [&](auto&& fits) {
        int n = 0, pick = -1;
        for (size_t k = 0; k < cast.items.size(); ++k) if (!t.out[k] && fits(cast.items[k]) && roll() % uint32_t(++n) == 0) pick = int(k);
        return pick;
    };
    auto fall = [&](int item, Fallen::Kind kind, float f) {
        bodies(i, true);
        Fallen o{};
        bool moving;
        float x, y;                                             // apart from what grows with the drawn size
        at(i, size_t(item), f, 0, o.x, o.y, o.heading, moving), at(i, size_t(item), f, 1, x, y, o.heading, moving);
        o.ox = x - o.x, o.oy = y - o.y, o.settled = land.has(x, y);
        const uint32_t h = roll();
        const Item& it = cast.items[size_t(item)];
        o.most = drawnAs(t, size_t(item), f, 5.5f);
        o.kind = kind, o.model = it.model, o.look = it.look, o.who = whoIs(t.seed, size_t(item)), o.hash = h, o.company = i, o.item = item, o.side = c.side, o.known = c.seen >= 600;
        o.clip = kind == Fallen::Man ? uint8_t(FallBack_ + h % 3) : kind == Fallen::Beast ? uint8_t(HorseFall) : uint8_t(Still);
        o.born = (from_ + double(f) * secs_) / 60, o.aim = turnBy(t.s[1].aim, t.s[2].aim, f) + (chance(hashOf(h, 5)) - 0.5f);
        if (kind == Fallen::Man) o.heading += (chance(hashOf(h, 6)) - 0.5f) * 2;
        fallen.push_back(o);
    };
    auto leave = [&](int item, Fallen::Kind kind, int machine = -1) {
        float f = 0.06f + 0.88f * chance(roll());
        if (Round* r = machine >= 0 ? sentence(i, machine, kind == Fallen::Burnt, f) : nullptr) {        // where it is when that shot comes down
            float x, y, h;
            bool go;
            bodies(i, true), at(i, size_t(item), f, 1, x, y, h, go), r->s.tx = x, r->s.ty = y;
        }
        t.out[size_t(item)] = Track::Going, t.leaving.push_back({item, f});
        fall(item, kind, f);
        return f;
    };
    if (quiet) {                                                // as many as it says, more or fewer, without a word
        const bool in = !c.men;                                 // indoors, with all they have: only its sign is left. When they come out they are counted as if they had never been seen
        if (in != !t.men) { std::fill(t.out.begin(), t.out.end(), uint8_t(in ? Track::Gone : Track::Here)); if (!in) t.men = cast.men; }
        if (in) { t.men = 0; return; }
        for (int k = 0; k < sim::kKinds; ++k) {
            auto kind = [&](const Item& it) { return it.role == Item::Fighting && it.group == k; };
            for (int n = c.running[k] - p.running[k], v; n < 0 && (v = choose(kind)) >= 0; ++n) t.out[size_t(v)] = Track::Gone;
            for (size_t v = 0, n = size_t(std::max(0, c.running[k] - p.running[k])); v < t.out.size() && n; ++v) if (t.out[v] == Track::Gone && kind(cast.items[v])) t.out[v] = 0, --n;
        }
        if (!armour) for (int n = t.men - c.men, v; n > 0 && (v = choose([](const Item& it) { return man(it.model); })) >= 0; --n) t.out[size_t(v)] = Track::Gone;
        if (!armour) for (size_t v = 0, n = size_t(std::max(0, c.men - t.men)); v < t.out.size() && n; ++v) if (t.out[v] == Track::Gone && man(cast.items[v].model)) t.out[v] = 0, --n;
        t.men = c.men;
        return;
    }
    std::vector<int> hit;
    for (int k = 0; k < sim::kKinds; ++k) {
        int burnt = c.wrecked[k] - p.wrecked[k], broken = c.broken[k] - p.broken[k];
        auto kind = [&](const Item& it) { return it.role == Item::Fighting && it.group == k; };
        for (int v; burnt > 0 && (v = choose(kind)) >= 0; --burnt) leave(v, Fallen::Burnt, k), hit.push_back(v);
        for (int v; broken > 0 && (v = choose(kind)) >= 0; --broken) leave(v, Fallen::Broken, k), hit.push_back(v);
        // Lost while it was on its own: then it is there again after all.
        for (; burnt > 0; --burnt) if (int v = recall(i, kind); v >= 0) leave(v, Fallen::Burnt, k);
        for (; broken > 0; --broken) if (int v = recall(i, kind); v >= 0) leave(v, Fallen::Broken, k);
        for (; broken < 0; ++broken) {                          // put right again: it drives home from where it stood
            auto f = std::find_if(fallen.begin(), fallen.end(), [&](const Fallen& q) { return q.company == i && q.kind == Fallen::Broken && (q.item >= 0 ? cast.items[size_t(q.item)].group == k : q.model == cast.items[0].model); });
            int v = f != fallen.end() ? f->item : -1;
            for (size_t q = 0; q < cast.items.size() && v < 0; ++q) if (t.out[q] == Track::Gone && kind(cast.items[q])) v = int(q);
            if (v < 0) break;
            t.out[size_t(v)] = Track::Here;
            if (f == fallen.end()) continue;
            const Member m{cast.items[size_t(v)].model, Item::Fighting, f->x + f->ox, f->y + f->oy, f->heading, cast.items[size_t(v)].look};
            if (hyp(m.x - t.s[2].mx, m.y - t.s[2].my) > 120 && send(now, c.side, {m}, i, {v}, t.s[2].mx, t.s[2].my, 170, true)) t.out[size_t(v)] = Track::Away;
            fallen.erase(f);
        }
    }
    if (!armour) for (int g = 0; g < sim::kGroups; ++g)
        for (int n = p.arms[g] - c.arms[g]; n > 0; --n)
            if (int v = choose([&](const Item& it) { return it.role == Item::Weapon && cast.serves(it, g, sim::weapons[std::max(0, sim::types[c.type].group[g].weapon)].name); }); v >= 0) leave(v, Fallen::Gun);
    int lost = std::max(0, t.men - int(c.men));
    if (int taken = armour ? 0 : std::min(lost, std::max(0, c.captured - p.captured)); taken > 0) {       // hands up, and off to the rear
        std::vector<int> who;
        auto any = [](const Item& it) { return man(it.model); };
        for (int v; int(who.size()) < taken && ((v = choose(any)) >= 0 || (v = recall(i, any)) >= 0);) t.out[size_t(v)] = Track::Going, t.leaving.push_back({v, 0.0f}), who.push_back(v);
        lost -= int(who.size());
        captives(now, i, who);
    }
    std::vector<int> dead(hit.size(), 0);
    // The shells that come down near them in this beat, each good for one look.
    struct Burst { float f, x, y, kilos; };
    std::vector<Burst> bursts;
    if (lost > 0 && !armour) for (const Volley& w : volleys) for (const Round& r : w.shots) if (r.s.mark) {
        const double lands = w.from + double(r.s.at) + double(r.s.flight) - from_;
        if (lands < 0.02 * double(secs_) || lands > 0.97 * double(secs_) || hyp(r.s.tx - t.s[2].mx, r.s.ty - t.s[2].my) > 160 || bursts.size() > 24) continue;
        physics::Strike to[5];
        physics::strikesOf(r.s.mark, to), bursts.push_back({float(lands / double(secs_)), r.s.tx, r.s.ty, to[0].kilos});
    }
    size_t used = 0;
    auto strikes = [&]() -> const Burst* { return used < bursts.size() ? &bursts[used++] : nullptr; };
    for (int n = 0; n < lost; ++n) {
        if (armour) {                                           // beside their machine
            int v = !hit.empty() ? hit[size_t(n) % hit.size()] : choose([](const Item& it) { return it.role == Item::Fighting; });
            if (v < 0) break;
            for (size_t q = 0; q < hit.size(); ++q) if (hit[q] == v) ++dead[q];
            float when = 0.5f + 0.4f * chance(roll());
            for (auto& [item, f] : t.leaving) if (item == v) when = std::max(f, 0.0f);       // with the machine
            fall(v, Fallen::Man, when);
            Fallen& o = fallen.back();
            float a = chance(roll()) * 6.28f, r = 2.2f + 2 * chance(roll());
            o.ox += std::cos(a) * r, o.oy += std::sin(a) * r, o.model = bareOf(cast.nation), o.look = cast.crew, o.who = roll();
            continue;
        }
        // The battle says how many, not who: if a shell has come down among them in this beat, one who was near it, and it throws him over.
        if (const Burst* b = strikes(); b) {
            int who = -1;
            float best = 3 + 4 * std::cbrt(b->kilos / 1.4f), x, y, h;
            const float reach = best;
            bool go;
            bodies(i, true);
            for (size_t k = 0; k < cast.items.size(); ++k) if (!t.out[k] && man(cast.items[k].model)) if (at(i, k, b->f, 1, x, y, h, go); hyp(x - b->x, y - b->y) < best) best = hyp(x - b->x, y - b->y), who = int(k);
            if (who >= 0) {
                t.out[size_t(who)] = Track::Going, t.leaving.push_back({who, b->f}), fall(who, Fallen::Man, b->f);
                Fallen& o = fallen.back();
                float dx = o.x + o.ox - b->x, dy = o.y + o.oy - b->y;
                const float d = std::max(hyp(dx, dy), 0.3f), far = 2.4f * (1 - best / reach);
                dx /= d, dy /= d;
                o.px = dx * far, o.py = dy * far, o.x += o.px, o.y += o.py, o.heading = std::atan2(-dy, -dx) + (chance(hashOf(o.hash, 6)) - 0.5f) * 0.8f, o.clip = uint8_t(FallBack_), o.settled = false;
                continue;
            }
        }
        int v = choose([](const Item& it) { return man(it.model); });
        if (v < 0) v = recall(i, [](const Item& it) { return man(it.model); });
        if (v < 0) break;
        const float f = leave(v, Fallen::Man);
        if (t.s[2].form == Column && cast.travel == Travel::Horse)
            for (size_t q = 0; q < cast.items.size(); ++q) if (cast.items[q].role == Item::Mount && cast.items[q].index == v && !t.out[q]) { t.out[q] = Track::Going, t.leaving.push_back({int(q), f}), fall(int(q), Fallen::Beast, f); break; }
    }
    if (lost < 0 || c.men > t.men) for (size_t k = 0, n = size_t(c.men - t.men); k < t.out.size() && n; ++k) if (t.out[k] == Track::Gone && man(cast.items[k].model)) t.out[k] = 0, --n;     // reinforced
    if (cast.travel == Travel::Own) for (size_t q = 0; q < hit.size(); ++q) for (auto& [item, f] : t.leaving) if (item == hit[q])
        bail(now, i, item, f, sim::vehicles[std::max(0, sim::types[c.type].vehicles[std::min<int>(cast.items[size_t(item)].group, sim::kKinds - 1)].vehicle)].crew - dead[q]);
    t.men = c.men;
    if (c.state == State::Gone && !armour) for (size_t k = 0; k < cast.items.size(); ++k) if (!t.out[k] && cast.items[k].role == Item::Weapon && !cast.items[k].inside) leave(int(k), Fallen::Gun);
    if (fallen.size() > 12000) fallen.erase(fallen.begin(), fallen.begin() + 2000);
}

// ---- On their own -----------------------------------------------------------------------------------------------------
Party* Field::send(const sim::Battle& b, sim::Side side, std::vector<Member> who, int home, std::vector<int> lent, float toX, float toY, float pace, bool vehicle, float late, float haste) {
    if (who.empty() || parties.size() > 120) return nullptr;
    Party p;
    p.cast = std::make_unique<Cast>(), p.side = side, p.home = home, p.lent = std::move(lent), p.pace = pace, p.haste = haste, p.id = 1000000 + ++serial_;
    p.cast->travel = vehicle ? Travel::Own : Travel::Foot;
    float x = 0, y = 0, n = 0;
    for (auto& m : who) if (m.role != Item::Guard) x += m.x, y += m.y, ++n;
    x /= n, y /= n;
    int file = 0, guard = 0;
    for (auto& m : who) {                                       // two by two, the guards beside them
        Item it{m.role, m.model, m.model};
        it.look = m.look, it.at[Line] = it.at[Rest] = {m.x - x, m.y - y};
        if (m.role == Item::Guard) it.at[Column] = {-1.0f - float(guard) * 9, guard % 2 ? 2.1f : -2.1f}, ++guard, p.prisoners = true;
        else it.at[Column] = {-float(file / 2) * 1.9f, vehicle ? 0 : file % 2 ? 0.55f : -0.55f}, ++file;
        p.prisoners |= m.role == Item::Prisoner;
        p.cast->items.push_back(it);
    }
    p.cast->column = float(file);
    std::vector<int32_t> path;
    const auto cell = [&](float v) { return int32_t(v); };
    p.way.push_back({x, y});
    if (b.ground.path(cell(x), cell(y), cell(toX), cell(toY), vehicle ? sim::Mover::Light : sim::Mover::Men, path))
        for (size_t k = path.size(); k >= 2; k -= 2) if (Spot n{float(path[k - 2]), float(path[k - 1])}; hyp(n.x - p.way.back().x, n.y - p.way.back().y) > 20) p.way.push_back(n);
    if (p.way.size() < 2) p.way.push_back({toX, toY});
    if (arc(p.way) < 30) return nullptr;
    smooth(p.way);
    const float dx = p.way[1].x - x, dy = p.way[1].y - y, l = hyp(dx, dy) + 1e-3f;
    p.way.insert(p.way.begin(), {x - dx / l * 40, y - dy / l * 40});           // room for the tail
    p.length = arc(p.way), p.gone = 40;
    p.t.cast = p.cast.get(), p.t.out.assign(who.size(), 0);
    Stance& s = p.t.s[1];                                       // where they stood; walk() makes the first step
    s.x = s.mx = x, s.y = s.my = y, s.form = Line;
    p.t.s[2] = s, p.t.s[0] = s, p.t.late = late, p.t.secs = secs_;
    parties.push_back(std::move(p));
    return &parties.back();
}
void Field::release(Party& p) {
    if (p.home >= 0) for (int v : p.lent) if (v >= 0 && tracks[size_t(p.home)].out[size_t(v)] == Track::Away) tracks[size_t(p.home)].out[size_t(v)] = Track::Here;
    p.over = true;
}
int Field::recall(int company, const std::function<bool(const Item&)>& fits) {
    for (Party& p : parties) if (!p.over && p.home == company) for (size_t k = 0; k < p.lent.size(); ++k) {
        const int v = p.lent[k];
        if (v < 0 || !fits(tracks[size_t(company)].cast->items[size_t(v)])) continue;
        p.lent[k] = -1, p.t.out[k] = Track::Gone, tracks[size_t(company)].out[size_t(v)] = Track::Here;
        return v;
    }
    return -1;
}
// Who can still walk leaves the machine and makes for the rear, running at first.
void Field::bail(const sim::Battle& b, int i, int item, float when, int crew) {
    if (crew <= 0) return;
    const sim::Company& c = b.companies[size_t(i)];
    const Track& t = tracks[size_t(i)];
    float x, y, h;
    bool go;
    bodies(i, true), at(i, size_t(item), when, 1, x, y, h, go);
    std::vector<Member> who;
    for (int k = 0; k < crew; ++k) {
        const float a = h + 1.6f + float(k) * 1.3f;             // out over the sides and the back
        who.push_back({bareOf(t.cast->nation), Item::Crewman, x + std::cos(a) * 2.6f, y + std::sin(a) * 2.6f, a, t.cast->crew});
    }
    float tx = t.s[2].mx - std::cos(t.s[2].dir) * 900, ty = t.s[2].my - std::sin(t.s[2].dir) * 900;
    if (c.battalion >= 0) if (const auto& n = b.battalions[size_t(c.battalion)]; n.rallyX || n.rallyY) tx = float(n.rallyX), ty = float(n.rallyY);
    send(b, c.side, who, -1, std::vector<int>(who.size(), -1), tx, ty, 78, false, std::min(when + 1.8f / secs_, 0.97f), 450);
}
// The nearest company of the other side with men to spare sends some along, back to its battalion's rallying point.
void Field::captives(const sim::Battle& b, int i, const std::vector<int>& items) {
    if (items.empty()) return;
    const sim::Company& c = b.companies[size_t(i)];
    int by = -1;
    float best = 500;
    for (size_t j = 0; j < b.companies.size(); ++j) {
        const sim::Company& o = b.companies[j];
        const float d = hyp(float(o.x - c.x), float(o.y - c.y)) / 10;
        if (o.side == c.side || o.gone() || o.state == State::Routed || d >= best || o.men < 25 || tracks[j].cast->travel == Travel::Own || tracks[j].cast->travel == Travel::Rail) continue;
        best = d, by = int(j);
    }
    std::vector<Member> who;
    std::vector<int> lent;
    bodies(i, true);
    bool go;
    for (int v : items) {
        Member m{man(tracks[size_t(i)].cast->items[size_t(v)].model) ? bareAs(tracks[size_t(i)].cast->items[size_t(v)].model) : bareOf(tracks[size_t(i)].cast->nation), Item::Prisoner, 0, 0, 0, tracks[size_t(i)].cast->plain};
        at(i, size_t(v), 0, 1, m.x, m.y, m.heading, go), who.push_back(m), lent.push_back(-1);
    }
    float tx, ty;
    if (by >= 0) {
        Track& t = tracks[size_t(by)];
        bodies(by, true);
        for (size_t k = 0, n = 1 + items.size() / 10; k < t.out.size() && n; ++k) {
            const Item& it = t.cast->items[k];
            if (t.out[k] || it.role != Item::Rifleman || lmg(it.model)) continue;
            Member m{it.model, Item::Guard, 0, 0, 0, it.look};
            at(by, k, 0, 1, m.x, m.y, m.heading, go), who.push_back(m), lent.push_back(int(k)), --n;
        }
        const sim::Battalion* n = b.companies[size_t(by)].battalion >= 0 ? &b.battalions[size_t(b.companies[size_t(by)].battalion)] : nullptr;
        tx = n ? float(n->rallyX) : t.s[2].mx, ty = n ? float(n->rallyY) : t.s[2].my;
    } else tx = float(c.x) / 10 + std::cos(tracks[size_t(i)].s[2].dir) * 800, ty = float(c.y) / 10 + std::sin(tracks[size_t(i)].s[2].dir) * 800;     // towards the enemy, by themselves
    // Everybody starts from his own place, so the way begins where the prisoners are.
    if (Party* p = send(b, c.side == sim::Side::Germany ? sim::Side::Poland : sim::Side::Germany, who, by, lent, tx, ty, 72, false))
        for (int v : p->lent) if (v >= 0) tracks[size_t(by)].out[size_t(v)] = Track::Away;
}
void Field::walk(const sim::Battle& b) {
    const size_t n = parties.size();
    for (size_t k = 0; k < n; ++k) {
        if (parties[k].over) continue;
        Party& p = parties[k];
        if (p.gone >= p.length) {                               // there. The guards go back to their company
            std::vector<Member> who;
            std::vector<int> lent;
            const bool guards = p.prisoners && p.home >= 0 && !b.companies[size_t(p.home)].gone();
            bodies(p.t, p.id, true);
            for (size_t q = 0; guards && q < p.lent.size(); ++q) if (p.lent[q] >= 0) {
                Member m{p.cast->items[q].model, Item::Rifleman, 0, 0, 0, p.cast->items[q].look};
                bool go;
                at(p.t, q, 1, 1, m.x, m.y, m.heading, go), who.push_back(m), lent.push_back(p.lent[q]);
            }
            const int home = p.home;
            const sim::Side side = p.side;
            release(p);
            if (guards && !who.empty()) {
                const Track& t = tracks[size_t(home)];
                if (hyp(who[0].x - t.s[2].mx, who[0].y - t.s[2].my) > 60) if (Party* back = send(b, side, who, home, lent, t.s[2].mx, t.s[2].my, 95, false)) for (int v : back->lent) tracks[size_t(home)].out[size_t(v)] = Track::Away;
            }
        }
    }
    for (Party& p : parties) {
        if (p.over) continue;
        p.t.s[0] = std::move(p.t.s[1]), p.t.s[1] = std::move(p.t.s[2]), p.t.s[2] = Stance();
        Stance& s = p.t.s[2];
        if (p.t.cached >= 0 || p.gone > 40) p.t.late = 0;
        const float pace = p.gone < p.haste ? 150 : p.pace;
        p.t.secs = secs_, p.gone = std::min(p.gone + pace * span_ * (1 - p.t.late), p.length);
        s.form = Column, s.moving = true, s.step = pace, s.way = p.way, s.here = p.gone;
        along(s.way, s.here, s.mx, s.my, s.face), s.dir = s.aim = s.face, s.x = s.mx, s.y = s.my;
    }
    std::erase_if(parties, [](const Party& p) { return p.over; });
}

// ---- Fire --------------------------------------------------------------------------------------------------------------
// Who fires when, and at what, is src/sound's list. Shells on the way to a company are moved with its picture; the rest is
// tied to figures only where somebody looks.
physics::Mark Field::markOf(const sim::Burst& b) const {
    physics::Mark m;
    m.cx = int32_t(std::lround((ox - map::kX0) / physics::kMarkCell)) + b.x, m.cy = int32_t(std::lround((oy - map::kY0) / physics::kMarkCell)) + b.y, m.kind = uint8_t(b.kind);
    m.n = uint16_t(std::min(65535, b.number + (lain ? lain(m.cx, m.cy, m.kind) : 0)));
    return m;
}
// The battle has written down how many shells of which weapon fell where in this beat. The list of shots knows when guns fire and is kept to that:
// as many shots as fell, each to its place. Only solid shot, smoke and small arms go where the list says.
void Field::mark(const sim::Battle& now, int i, std::vector<sound::Shot>& list) {
    const sim::Company& c = now.companies[size_t(i)];
    const sim::CompanyType& ty = sim::types[c.type];
    struct Kind { int weapon, group; bool vehicle; sound::Arm arm; };
    Kind kinds[sim::kGroups + sim::kKinds * 2];
    int n = 0;
    auto add = [&](int w, int g, const char* vehicle) { if (w >= 0 && sim::weapons[w].shell > 0.8f && (sim::weapons[w].indirect || sim::weapons[w].shell >= 3)) kinds[n++] = {w, g, vehicle != nullptr, sound::armOf(sim::weapons[w], c.side, vehicle)}; };
    for (int g = 0; g < sim::kGroups; ++g) add(ty.group[g].weapon, g, nullptr);
    for (int k = 0; k < sim::kKinds; ++k) if (const int v = ty.vehicles[k].vehicle; v >= 0) add(sim::vehicles[v].weapon, k, sim::vehicles[v].name), add(sim::vehicles[v].gun, k, sim::vehicles[v].name);
    if (!n) return;
    std::vector<const sim::Burst*> fell;
    std::vector<sound::Shot*> shots;
    std::vector<sound::Shot> more;
    for (int k = 0; k < n; ++k) {
        const int w = kinds[k].weapon;
        if (std::any_of(kinds, kinds + k, [&](const Kind& o) { return o.weapon == w; })) continue;        // in two groups: done with the first
        fell.clear(), shots.clear();
        for (auto& b : now.bursts) if (b.shooter == i && b.weapon == w && b.when >= from_ && b.when < clock) fell.push_back(&b);
        for (auto& s : list) if (!s.smoke && !s.armour && !s.mark && std::any_of(kinds, kinds + n, [&](const Kind& o) { return o.weapon == w && o.vehicle == s.vehicle && o.group == s.group && o.arm == s.arm; })) shots.push_back(&s);
        for (size_t q = 0; q < std::max(fell.size(), shots.size()); ++q) {
            if (q >= fell.size()) { shots[q]->rounds = 0; continue; }           // the battle has fewer
            sound::Shot s{};
            const uint32_t h = hashOf(uint32_t(i) * 64 + uint32_t(k), uint32_t(from_), uint32_t(q));
            if (q < shots.size()) s = *shots[q];
            else {                                              // and here more than the list: from any of its guns, at any time
                s.at = secs_ * chance(h), s.x = float(c.x) / 10, s.y = float(c.y) / 10, s.chance = chance(hashOf(h, 1)), s.arm = kinds[k].arm, s.rounds = 1, s.company = int16_t(i);
                s.vehicle = kinds[k].vehicle, s.group = int8_t(kinds[k].group), s.gun = uint8_t(h >> 24);
            }
            physics::Strike to[5];
            s.mark = markOf(*fell[q]), physics::strikesOf(s.mark, to);
            s.tx = float(to[0].x - ox), s.ty = float(to[0].y - oy), s.flight = physics::flightOf(s.arm, hyp(s.tx - s.x, s.ty - s.y)).seconds;
            if (q < shots.size()) *shots[q] = s; else more.push_back(s);
        }
    }
    std::erase_if(list, [](const sound::Shot& s) { return !s.rounds; });
    list.insert(list.end(), more.begin(), more.end());
}
void Field::shoot(const sim::Battle& before, const sim::Battle& now) {
    while (!volleys.empty() && float(from_ - volleys.front().until) > kSmokeLife * sound::kFastest + 60) volleys.pop_front();
    Volley v;
    v.from = from_, v.until = clock, v.placed.assign(now.companies.size(), 0);
    std::vector<sound::Shot> list;
    for (size_t i = 0; i < now.companies.size(); ++i) {
        v.first.push_back(uint32_t(v.shots.size()));
        list.clear(), sound::fire(before, now, int(i), list, tracks[i].cast->country), mark(now, int(i), list);
        const sim::Company& c = now.companies[i];
        const bool at = c.target >= 0 && !c.aimed;
        const Stance* t = at ? &tracks[size_t(c.target)].s[2] : nullptr;
        for (sound::Shot& s : list) {
            if (t && !s.mark) s.tx += t->mx - float(now.companies[size_t(c.target)].x) / 10, s.ty += t->my - float(now.companies[size_t(c.target)].y) / 10;
            v.shots.push_back({s});
        }
    }
    v.first.push_back(uint32_t(v.shots.size()));
    volleys.push_back(std::move(v));
}

void Field::place(const sim::Battle& now, int i) {
    if (volleys.empty() || volleys.back().until != clock) return;
    Volley& v = volleys.back();
    if (v.placed[size_t(i)]) return;
    if (v.first[size_t(i)] == v.first[size_t(i) + 1]) { v.placed[size_t(i)] = 1; return; }
    const sim::Company& c = now.companies[size_t(i)];
    const sim::CompanyType& ty = sim::types[c.type];
    const Track& t = tracks[size_t(i)];
    const Cast& cast = *t.cast;
    const Stance &a = t.s[1], &b = t.s[2];
    bodies(i);
    const Track* foe = c.target >= 0 && !c.aimed ? &tracks[size_t(c.target)] : nullptr;
    if (foe) bodies(c.target);
    if (t.held || (foe && foe->held)) return;                   // in the next picture then
    v.placed[size_t(i)] = 1;
    std::vector<int> who[2][sim::kGroups];                      // by group or kind: the items that can have fired
    for (size_t k = 0; k < cast.items.size(); ++k) {
        const Item& it = cast.items[k];
        if (it.role == Item::Fighting && it.group >= 0) who[1][std::min<int>(it.group, sim::kKinds - 1)].push_back(int(k));
        else if (it.role == Item::Weapon) { for (int g = 0; g < sim::kGroups; ++g) if (ty.group[g].weapon >= 0 && cast.serves(it, g, sim::weapons[ty.group[g].weapon].name)) who[0][g].push_back(int(k)); }
        else if (it.role == Item::Rifleman) for (int g = 0; g < sim::kGroups; ++g) if (ty.group[g].weapon >= 0) {
            const char* n = sim::weapons[ty.group[g].weapon].name;
            if (std::strstr(n, "light machine") ? lmg(it.model) : std::strstr(n, "anti-tank rifle") ? it.pierces : std::strstr(n, "rifles") && !lmg(it.model) && !it.pierces) who[0][g].push_back(int(k));
        }
    }
    // Who had the anti-tank rifles, if none of them is left or the company has other men than the battle thinks.
    for (int g = 0; g < sim::kGroups; ++g) if (who[0][g].empty() && ty.group[g].weapon >= 0 && std::strstr(sim::weapons[ty.group[g].weapon].name, "anti-tank rifle"))
        for (size_t k = 0; k < cast.items.size(); ++k) if (cast.items[k].role == Item::Rifleman && !lmg(cast.items[k].model)) who[0][g].push_back(int(k));
    for (uint32_t q = v.first[size_t(i)]; q < v.first[size_t(i) + 1]; ++q) {
        Round& r = v.shots[q];
        const float f = r.s.at / t.secs;
        if (r.item >= 0 && f <= t.retimed) continue;            // fired already
        const auto& can = who[r.s.vehicle][std::clamp<int>(r.s.group, 0, sim::kGroups - 1)];
        float x, y, h;
        bool go = false;
        int best = -1;
        // Whoever stands fires before one who walks towards the enemy, and nobody while he runs or has a mortar on his shoulder.
        int ill = 3;
        for (size_t k = 0; k < can.size() && r.item < 0 && ill; ++k) if (int m = can[(r.s.gun + k) % can.size()]; !t.left(size_t(m), f)) {
            const Item& it = cast.items[size_t(m)];
            const Body& o = t.bodies[size_t(m)];
            at(t, size_t(m), f, 0, x, y, h, go);
            const int now = !go || it.role == Item::Fighting || cast.travel == Travel::Rail ? 0 : it.role == Item::Weapon || o.clipMove == Run || o.far > 2.1f * o.dt * t.secs || std::fabs(std::remainder(turnBy(a.aim, b.aim, f) - h, 2 * kPi)) > 1.2f ? 2 : 1;
            if (now < ill) ill = now, best = m;
        }
        if (r.item < 0) r.item = int16_t(best);
        if (r.item < 0) continue;                               // his weapon has just fallen silent for good
        if (ill == 2 && !r.s.kill && !r.s.mark) r.s.chance = 2; // all of them are on the way: it is neither seen nor heard
        const Item& it = cast.items[size_t(r.item)];
        if (ill < 3) r.unseen = ill == 2 && r.s.mark && it.role == Item::Weapon && it.inside;
        at(t, size_t(r.item), f, 0, r.s.x, r.s.y, h, go), at(t, size_t(r.item), f, 1, x, y, h, go);
        r.ox = x - r.s.x, r.oy = y - r.s.y;
        if (foe && !r.s.kill) {                                 // somebody or something in the other company
            const float then = std::min(1.0f, f + r.s.flight / t.secs);
            for (uint32_t k = 0; k < 8; ++k) {
                const uint32_t p = hashOf(uint32_t(r.s.chance * 1e6f), k, 5);
                const size_t m = p % foe->bodies.size();
                const Item& o = foe->cast->items[m];
                if (r.s.mark || r.s.arm == sound::Arm::Mortar || (r.s.arm >= sound::Arm::Gun75 && !r.s.armour)) break;       // meant for the place, not the man
                if (foe->left(m, then) || o.role == Item::Mount || o.role == Item::Team || o.role == Item::Holder || o.role == Item::Transport) continue;
                at(*foe, m, then, 1, x, y, h, go);
                const float miss = r.s.armour ? 3.0f : sound::small(r.s.arm) ? 7.0f : 5.0f;
                r.s.tx = x + (chance(hashOf(p, 11)) - 0.5f) * 2 * miss, r.s.ty = y + (chance(hashOf(p, 12)) - 0.5f) * 2 * miss;
                break;
            }
        }
        // The muzzle: of the turret if there is one, else of the thing itself, else of a rifle at the shoulder.
        at(t, size_t(r.item), f, 1, x, y, h, go);
        r.aim = foe || c.aimed ? std::atan2(r.s.ty - y, r.s.tx - x) : turnBy(a.aim, b.aim, f);
        // How far a barrel is raised, from how long the shell flies: without air it would leave at this angle, and the air matters little here.
        if (it.role == Item::Weapon && !sound::small(r.s.arm) && r.s.arm != sound::Arm::Mortar) r.lift = std::clamp(std::atan(4.9f * r.s.flight * r.s.flight / std::max(50.0f, hyp(r.s.tx - x, r.s.ty - y))), 0.0f, 0.75f);
        Vec3 out{0.8f, 0, 0.4f};                                 // lying
        if (!man(it.model)) {
            bool turns;
            out = muzzleAt(it.model, it.look, whoIs(t.seed, size_t(r.item)), r.aim - h, cast.travel == Travel::Rail ? r.s.gun / 2 % 2 : !sound::small(r.s.arm), turns, r.lift);
            if (!turns && it.role == Item::Fighting) r.aim = h; // the whole vehicle points there
            else if (!turns) h = r.aim;
        } else {
            at(t, size_t(r.item), f, 0, x, y, h, go);
            if (go) out = {0.7f, -0.1f, 1.3f}, r.aim = h + std::clamp(std::remainder(r.aim - h, 2 * kPi), -0.6f, 0.6f);      // as he walks, no further round than his chest turns
            else if (posture(it, b, hashOf(t.seed, uint32_t(r.item), 17)) == Kneel) out.z = 1.05f;
            h = r.aim;
        }
        r.up = out.z, r.ox += std::cos(h) * out.x - std::sin(h) * out.y, r.oy += std::sin(h) * out.x + std::cos(h) * out.y;
    }
}

void Field::beat(const sim::Battle& before, const sim::Battle& now) {
    if (before.seconds() != clock || tracks.size() != now.companies.size()) begin(before, &now, false);
    grown_ = 0, sought_ = 0, from_ = before.seconds(), clock = now.seconds(), secs_ = float(std::max(1, clock - from_)), span_ = secs_ / 60;
    for (size_t i = 0; i < tracks.size(); ++i) {
        Track& t = tracks[i];
        t.s[0] = std::move(t.s[1]), t.s[1] = std::move(t.s[2]), t.s[2] = Stance(), t.secs = secs_, t.shown = clock, t.astray = false;
        if (now.companies[i].gone() && before.companies[i].gone()) continue;
        if (before.companies[i].gone()) {                       // back in the fight, with something repaired
            t.quiet = 99, t.trail.clear(), t.push = {0, 0}, t.lag = 0, t.cached = -1;
            stand(now, nullptr, int(i), t.s[2]), t.s[0] = t.s[1] = t.s[2];
        } else stand(now, &before, int(i), t.s[2]);
    }
    spread(now);
    for (size_t i = 0; i < tracks.size(); ++i) if (before.companies[i].gone()) tracks[i].s[0] = tracks[i].s[1] = tracks[i].s[2];
    shoot(before, now), judge(before, now);
    for (size_t i = 0; i < tracks.size(); ++i) casualties(before, now, int(i));
    walk(now), sound::follow(raids, before, now);
    // Each plane's load, in the order in which the raids of this minute were flown.
    auto load = now.bursts.begin();
    for (const auto& q : now.bombed) {
        auto r = std::find_if(raids.begin(), raids.end(), [&](const sound::Raid& o) { return o.state == sound::Raid::Hits && o.tick == q.tick && o.side == q.side && o.x == float(q.x) && o.y == float(q.y); });
        const bool open = r != raids.end() && r->marks.empty();
        for (int k = 0; k < q.aircraft; ++k, ++load) {
            while (load != now.bursts.end() && load->shooter >= 0) ++load;
            if (load == now.bursts.end()) break;
            if (!open) continue;
            const physics::Mark m = markOf(*load);
            physics::Strike s[5];
            physics::strikesOf(m, s), r->marks.push_back(m);
            for (auto& p : s) r->falls.push_back({float(p.x - ox) - r->x, float(p.y - oy) - r->y});
        }
    }
    // The other side finds the dead when it comes near them, or when it can see the company they belong to beside them.
    for (size_t k = 0, looked = 0; k < fallen.size() && looked < size_t(400 * std::clamp(span_, 0.25f, 1.0f)); ++k) {
        Fallen& f = fallen[check_++ % fallen.size()];
        if (f.known) continue;
        ++looked;
        float x, y;
        lies(f, 1, x, y);
        const sim::Company* own_ = f.company >= 0 && size_t(f.company) < now.companies.size() ? &now.companies[size_t(f.company)] : nullptr;
        const sim::Company& own = own_ ? *own_ : now.companies[0];
        f.known = own_ && own.seen >= 600 && !own.gone() && hyp(float(own.x) / 10 - x, float(own.y) / 10 - y) < 400;
        for (const auto& c : now.companies) if (!f.known && c.side != f.side && !c.gone()) f.known = hyp(float(c.x) / 10 - x, float(c.y) / 10 - y) < 700;
    }
}

void Field::sync(const sim::Battle&, const sim::Battle& now, bool restart) {
    if (restart || now.seconds() != clock || tracks.size() != now.companies.size()) begin(now, nullptr, false);
}
void Field::show(const sim::Battle& before, const sim::Battle& now) {
    if (now.seconds() == clock && tracks.size() == now.companies.size()) return;
    if (before.seconds() != clock || tracks.size() != before.companies.size()) begin(before, before.seconds() == now.seconds() ? nullptr : &now, tracks.size() == now.companies.size());
    if (before.seconds() != now.seconds()) beat(before, now);
}

void Field::begin(const sim::Battle& now, const sim::Battle* after, bool keep) {
    tracks.assign(now.companies.size(), {}), volleys.clear(), parties.clear(), raids.clear();
    if (!keep && !heir) fallen.clear();
    heir = false;
    clock = -1, span_ = 1, secs_ = 60, from_ = now.seconds();
    for (size_t i = 0; i < tracks.size(); ++i) {
        const sim::Company& c = now.companies[i];
        Track& t = tracks[i];
        t.cast = i < dress.size() && dress[i] ? dress[i] : &castOf(c.type, c.side), t.out.assign(t.cast->items.size(), 0), t.men = t.cast->men;
        t.seed = 2166136261u;
        for (const char ch : c.name) t.seed = (t.seed ^ uint8_t(ch)) * 16777619u;
        if (c.name.empty()) t.seed = hashOf(t.seed, uint32_t(i));       // groups on the roads have no names, and are not the same people
        if (t.cast->travel == Travel::Own && t.cast->nation == German) t.number = int16_t(std::clamp(std::atoi(c.name.c_str()), 0, 9));
        stand(now, nullptr, int(i), t.s[2], after);
    }
    spread(now);
    clock = now.seconds();
    for (size_t i = 0; i < tracks.size(); ++i) {
        Track& t = tracks[i];
        t.s[0] = t.s[1] = t.s[2];
        // Losses from before we were watching: whom it hit is guessed, and only machines are shown where they might lie.
        const sim::Company& c = now.companies[i];
        int had[2] = {};                                        // those we saw burn or break down
        for (const Fallen& f : fallen) if (f.company == int(i) && (f.kind == Fallen::Burnt || f.kind == Fallen::Broken)) ++had[f.kind == Fallen::Broken];
        auto drop = [&](int n, auto&& fits, bool show, Fallen::Kind kind) {
            for (uint32_t k = 0; n > 0 && k < 4000; ++k) {
                size_t v = hashOf(uint32_t(i), k, 71) % t.out.size();
                if (t.out[v] || !fits(t.cast->items[v])) continue;
                t.out[v] = Track::Gone, --n;
                if (!show || had[kind == Fallen::Broken]-- > 0) continue;
                Fallen o{};
                const uint32_t h = hashOf(uint32_t(i), k, 72);
                const float back = 60 + 500 * chance(h), side = (chance(hashOf(h, 1)) - 0.5f) * 260;
                o.kind = kind, o.model = t.cast->items[v].model, o.look = t.cast->items[v].look, o.who = whoIs(t.seed, v), o.side = c.side, o.company = int(i), o.item = -1, o.hash = h, o.born = now.tick - 20 - 60.0 * chance(hashOf(h, 2));
                o.x = t.s[2].x - std::cos(t.s[2].dir) * back - std::sin(t.s[2].dir) * side, o.y = t.s[2].y - std::sin(t.s[2].dir) * back + std::cos(t.s[2].dir) * side;
                o.heading = o.aim = t.s[2].dir, o.known = c.seen >= 600;
                fallen.push_back(o);
            }
        };
        for (int k = 0; k < sim::kKinds; ++k) {
            auto kind = [&](const Item& it) { return it.role == Item::Fighting && it.group == k; };
            if (!quiet) drop(c.wrecked[k], kind, true, Fallen::Burnt), drop(c.broken[k], kind, true, Fallen::Broken);
            const auto there = int(std::count_if(t.cast->items.begin(), t.cast->items.end(), kind));
            drop(there - c.running[k] - (quiet ? 0 : c.wrecked[k] + c.broken[k]), kind, false, Fallen::Burnt);       // it never had them
        }
        if (t.cast->travel != Travel::Own && t.cast->travel != Travel::Rail) drop(std::max(0, t.men - int(c.men)), [](const Item& it) { return man(it.model); }, false, Fallen::Man);
        t.men = c.men;
        if (quiet && !c.men) std::fill(t.out.begin(), t.out.end(), uint8_t(Track::Gone));      // indoors, with all they have
    }
}
}  // namespace units
