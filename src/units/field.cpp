#include "field.hpp"
#include <algorithm>
#include <cmath>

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

float turnBy(float a, float b, float k) {
    float d = std::remainder(b - a, 2 * kPi);
    return a + d * k;
}

Clip posture(const Item& it, const Stance& s, uint32_t hash) {
    const float r = chance(hash);
    if (it.role == Item::Mount || it.role == Item::Team) return HorseStand;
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

void Field::stand(const sim::Battle& b, const sim::Battle* before, int i, Stance& o) {
    const sim::Company& c = b.companies[size_t(i)];
    const sim::CompanyType& ty = sim::types[c.type];
    Track& t = tracks[size_t(i)];
    const Stance& p = t.s[1];
    const sim::Company* q = before ? &before->companies[size_t(i)] : nullptr;
    const float x = float(c.x) / 10, y = float(c.y) / 10;
    o.step = q ? hyp(float(c.x - q->x), float(c.y - q->y)) / 10 : 0;
    o.moving = o.step > 2, o.firing = c.fired, o.suppression = c.suppression, o.dug = c.dug, o.seen = c.seen;
    o.assault = c.order == sim::Order::Assault, o.fleeing = c.state == State::Routed || (c.state == State::Withdrawing && o.moving);
    const bool contact = c.fired || c.target >= 0 || c.suppression > 30 || (q && c.men < q->men);
    t.quiet = contact ? 0 : t.quiet + 1;
    o.alert = t.quiet < 6;
    o.face = std::atan2(float(c.faceY), float(c.faceX));
    o.aim = c.target >= 0 ? std::atan2(float(b.companies[size_t(c.target)].y - c.y), float(b.companies[size_t(c.target)].x - c.x)) : before && t.quiet < 8 ? p.aim : o.face;

    const Travel how = t.cast->travel;
    const bool guns = ty.branch == Branch::Artillery || ty.branch == Branch::AntiTank;
    if (how == Travel::Rail) o.form = Line;
    else if (o.moving && !o.assault && !o.fleeing && c.state == State::Ready && (before && p.form == Column ? t.quiet > 0 : o.step > float(ty.assault) * 1.2f || t.quiet > 12)) o.form = Column;
    else if (!o.moving && before && p.form == Column && !c.path.empty() && t.quiet > 3) o.form = Column;       // a halt on the way
    else o.form = o.moving || guns || c.dug > 150 || t.quiet < 20 || o.assault ? Line : Rest;

    // The front of the formation: it follows an advance slowly, and a company that has dug in never wheels about.
    if (!before || p.form == Column) o.dir = o.face;
    else if (o.moving && !o.fleeing) o.dir = turnBy(p.dir, o.face, o.form == Column ? 1.0f : 0.4f);
    else if (!o.moving && c.dug < 300 && contact && std::fabs(std::remainder(o.aim - p.dir, 2 * kPi)) > 1.2f) o.dir = turnBy(p.dir, o.aim, 0.5f);
    else o.dir = p.dir;

    // The way it has come, with the corners it turned during the minute.
    if (q && o.moving) {
        const auto &was = q->path, &is = c.path;
        if (is.size() < was.size() && std::equal(is.begin(), is.end(), was.begin()))
            for (size_t k = was.size(); k > is.size() && k >= 2; k -= 2) t.trail.push_back({float(was[k - 2]), float(was[k - 1])});
        t.trail.push_back({x, y});
        if (t.trail.size() > 160) t.trail.erase(t.trail.begin(), t.trail.begin() + 60);
    } else if (t.trail.empty()) t.trail.push_back({x, y});
    o.x = x, o.y = y;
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
    if (o.form != Column) return;
    if (before && p.form == Column && !o.moving) {              // a halt: the road ahead may be changing, but nobody stirs yet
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

// The simulation lets companies stand on the same spot. Move their pictures apart; only within a battalion, where it happens.
void Field::spread(const sim::Battle& b) {
    const bool first = tick < 0;
    for (const auto& bn : b.battalions) {
        for (int pass = 0; pass < (first ? 40 : 2); ++pass)
            for (size_t u = 0; u < bn.companies.size(); ++u) for (size_t v = u + 1; v < bn.companies.size(); ++v) {
                const int i = bn.companies[u], j = bn.companies[v];
                Track &p = tracks[size_t(i)], &q = tracks[size_t(j)];
                if (!effective(b.companies[size_t(i)]) || !effective(b.companies[size_t(j)]) || p.cast->travel == Travel::Rail) continue;
                Stance &s = p.s[2], &r = q.s[2];
                if (s.form == Column || r.form == Column) continue;
                float need = (s.form == Rest ? p.cast->room : 95) + (r.form == Rest ? q.cast->room : 95);
                float dx = r.x + q.push.x - s.x - p.push.x, dy = r.y + q.push.y - s.y - p.push.y, d = hyp(dx, dy);
                if (d >= need) continue;
                if (d < 2) { float a = chance(hashOf(uint32_t(i), uint32_t(j))) * 6.28f; dx = std::cos(a), dy = std::sin(a), d = 1; }
                auto ease = [](const Stance& z) { return z.dug > 300 && !z.moving ? 0.08f : 1.0f; };
                const float a = ease(s), c = ease(r), by = std::min((need - d) * 0.5f, first ? 60.0f : 22.0f) / (a + c);
                p.push.x -= dx / d * by * a, p.push.y -= dy / d * by * a, q.push.x += dx / d * by * c, q.push.y += dy / d * by * c;
            }
        // On the same road they follow one another.
        for (size_t u = 0; u < bn.companies.size(); ++u) {
            const int i = bn.companies[u];
            Track& t = tracks[size_t(i)];
            Stance& s = t.s[2];
            if (t.cast->travel == Travel::Rail || !effective(b.companies[size_t(i)])) continue;
            if (s.form == Column && !s.moving && !first && t.s[1].form == Column) continue;
            if (s.form == Column) {
                int ahead = 0;                                  // two abreast, the next two behind them
                float wait = 0;
                for (size_t v = 0; v < u; ++v) {
                    const Track& q = tracks[size_t(bn.companies[v])];
                    if (q.s[2].form == Column && hyp(q.s[2].x - s.x, q.s[2].y - s.y) < 150 && ++ahead % 2 == 0) wait += q.cast->column / 2 + t.cast->column / 2 + 25;
                }
                t.lag += std::clamp(std::min(wait, 1000.0f) - t.lag, first ? -1000.0f : -70.0f, first ? 1000.0f : 70.0f);
                s.here = std::max(t.cast->column / 2 + 5, s.here - t.lag), s.side = ahead % 2 ? 11.0f : 0.0f;
                t.push = {0, 0};
                continue;
            }
            if (t.lag != 0) {                                   // it deploys from where it was on the road
                float x = t.s[1].x, y = t.s[1].y, h;
                if (t.s[1].form == Column) along(t.s[1].way, t.s[1].here, x, y, h);
                t.push = {x - t.s[1].x, y - t.s[1].y}, t.lag = 0;
            }
            if (s.moving && !first) t.push.x *= 0.88f, t.push.y *= 0.88f;
            float l = hyp(t.push.x, t.push.y);
            if (l > 380) t.push.x *= 380 / l, t.push.y *= 380 / l;
            s.x += t.push.x, s.y += t.push.y;
        }
    }
}

void Field::layout(const Track& t, const Stance& s, uint32_t seed) {
    const Cast& c = *t.cast;
    places_.resize(c.items.size());
    const float cd = std::cos(s.dir), sd = std::sin(s.dir);
    for (size_t i = 0; i < c.items.size(); ++i) {
        const Item& it = c.items[i];
        Place& p = places_[i];
        const uint32_t h = hashOf(seed, uint32_t(i), 3);
        const float wobble = (chance(h) - 0.5f) * 2;
        Spot a = it.at[s.form];
        p.hide = it.inside && s.form == Column;
        if (it.hosted >> s.form & 1) {
            const Place& q = places_[size_t(it.host)];
            const float ch = std::cos(q.h), sh = std::sin(q.h);
            p.x = q.x, p.y = q.y, p.ox = q.ox + ch * a.x - sh * a.y, p.oy = q.oy + sh * a.x + ch * a.y;
            p.h = q.h + (it.role == Item::Crew && it.index > 2 && s.form != Column ? wobble * 1.2f : 0);
            continue;
        }
        p.ox = p.oy = 0;
        if (s.form == Column || c.travel == Travel::Rail) {
            along(s.way, s.here + (s.back ? -a.x : a.x), p.x, p.y, p.h);
            p.x -= std::sin(p.h) * (a.y + s.side), p.y += std::cos(p.h) * (a.y + s.side);
            continue;
        }
        if (s.fleeing) a.x += (chance(hashOf(h, 1)) - 0.5f) * 90, a.y += (chance(hashOf(h, 2)) - 0.5f) * 60;
        p.x = s.x + cd * a.x - sd * a.y, p.y = s.y + sd * a.x + cd * a.y;
        switch (it.role) {
        case Item::Fighting: p.h = s.dir + wobble * (s.form == Rest ? 0.05f : 0.22f); break;
        case Item::Weapon: p.h = (s.alert ? s.aim : s.dir) + wobble * 0.06f; break;
        case Item::Transport: p.h = s.dir + wobble * 0.10f; break;
        case Item::Mount: p.h = s.dir + kPi / 2 + wobble * 0.25f; break;
        case Item::Holder: p.h = wobble * kPi; break;
        default: p.h = s.form == Rest ? wobble * kPi : (s.alert ? s.aim : s.dir) + wobble * (s.alert ? 0.3f : 0.9f);
        }
    }
}

const std::vector<Body>& Field::bodies(int company) {
    Track& t = tracks[size_t(company)];
    if (t.cached == tick) return t.bodies;
    t.cached = tick;
    const auto seed = uint32_t(company);
    layout(t, t.s[0], seed), p0_.swap(places_);
    layout(t, t.s[1], seed), p1_.swap(places_);
    layout(t, t.s[2], seed);
    const Cast& c = *t.cast;
    const Stance &a = t.s[1], &b = t.s[2];
    t.bodies.resize(c.items.size());
    for (size_t i = 0; i < c.items.size(); ++i) {
        const Item& it = c.items[i];
        const Place &z = p0_[i], &p = p1_[i], &q = places_[i];
        Body& o = t.bodies[i];
        const uint32_t h = hashOf(seed, uint32_t(i), 17);
        const float far = hyp(q.x + q.ox - p.x - p.ox, q.y + q.oy - p.y - p.oy), was = hyp(p.x + p.ox - z.x - z.ox, p.y + p.oy - z.y - z.oy);
        const bool moving = far > 0.6f, animal = it.role == Item::Mount || it.role == Item::Team, foot = man(it.model);
        o = {p.x, p.y, q.x, q.y, p.ox, p.oy, q.ox, q.oy, 0, 0, 0, 0, 1, 0, 0, 0, p.hide, q.hide, false, false, false};
        o.hm = moving ? std::atan2(q.y + q.oy - p.y - p.oy, q.x + q.ox - p.x - p.ox) : q.h;
        o.h0 = a.moving && was > 0.6f ? std::atan2(p.y + p.oy - z.y - z.oy, p.x + p.ox - z.x - z.ox) : p.h;
        o.h1 = b.moving && moving ? o.hm : q.h;
        o.march0 = a.form == Column, o.march1 = b.form == Column;
        const bool riding = o.march0 && o.march1 && foot;
        if (!foot && !animal && (it.role == Item::Weapon || c.travel == Travel::Rail)) o.h0 = p.h, o.h1 = o.hm = q.h;       // guns are dragged, trains back up
        if (c.travel == Travel::Truck && it.role == Item::Weapon && b.form == Column) o.h0 = a.form == Column ? p.h : p.h, o.hm = o.h1 = q.h;
        // Marching goes on all through the minute. Changing places takes as long as it takes, and under fire men rush by turns.
        if (moving && !(a.form == Column && b.form == Column)) {
            const float pace = foot ? (b.alert || b.fleeing ? 3.2f : 1.5f) : animal ? 3.0f : 4.0f, need = std::clamp(far / (pace * 60), 0.04f, 1.0f);
            if (b.assault && b.moving && foot && b.suppression > 60) o.dt = std::min(0.5f, std::max(0.2f, need)), o.t0 = (it.index % 2 ? 0.5f : 0.0f) + chance(h) * (0.5f - o.dt);
            else if (!b.moving) o.dt = need, o.t0 = chance(h) * (1 - need) * 0.6f;
        }
        const bool horse = c.travel == Travel::Horse, cycle = c.travel == Travel::Cycle;
        if (foot) {
            o.clip0 = uint8_t(a.form != Column ? posture(it, a, h) : horse ? Ride : cycle ? Drive : Stand);
            o.clip1 = uint8_t(b.form != Column ? posture(it, b, h) : horse ? Ride : cycle ? Drive : Stand);
            o.clipMove = riding ? (horse ? Ride : cycle ? Drive : March) : b.fleeing || (b.assault && b.suppression > 60) || far > 100 ? Run : b.assault || b.alert ? Advance : March;
        } else if (animal) o.clip0 = o.clip1 = HorseStand, o.clipMove = far < 110 ? HorseWalk : far < 290 ? HorseTrot : HorseGallop;
        else o.clip0 = o.clip1 = o.clipMove = Still;
        const bool carried = it.role == Item::Weapon && it.inside;
        o.hideMove = carried ? true : p.hide && q.hide;
    }
    return t.bodies;
}

void Field::at(const Body& b, float f, float size, float& x, float& y, float& h, bool& moving) {
    const float u = std::clamp((f - b.t0) / b.dt, 0.0f, 1.0f);
    const float bx = b.x0 + (b.x1 - b.x0) * u, by = b.y0 + (b.y1 - b.y0) * u;
    x = bx + (b.ox0 + (b.ox1 - b.ox0) * u) * size, y = by + (b.oy0 + (b.oy1 - b.oy0) * u) * size;
    const float dx = b.x1 + b.ox1 - b.x0 - b.ox0, dy = b.y1 + b.oy1 - b.y0 - b.oy0;
    moving = dx * dx + dy * dy > 0.36f && (u > 0 || b.t0 == 0) && (u < 1 || b.t0 + b.dt >= 1);
    const float into = std::clamp((f - b.t0) / 0.12f, 0.0f, 1.0f), done = std::clamp((f - b.t0 - b.dt) / 0.06f, 0.0f, 1.0f);
    h = turnBy(turnBy(b.h0, b.hm, into), b.h1, done);
}

void Field::casualties(const sim::Battle& before, const sim::Battle& now, int i) {
    const sim::Company &p = before.companies[size_t(i)], &c = now.companies[size_t(i)];
    Track& t = tracks[size_t(i)];
    for (auto& [item, f] : t.leaving) t.out[size_t(item)] = 1;
    t.leaving.clear();
    if (p.gone()) return;
    const Cast& cast = *t.cast;
    const bool armour = cast.travel == Travel::Own || cast.travel == Travel::Rail;
    int salt = 0;
    auto roll = [&] { return hashOf(uint32_t(i), uint32_t(now.tick), uint32_t(++salt)); };
    auto choose = [&](auto&& fits) {
        int n = 0, pick = -1;
        for (size_t k = 0; k < cast.items.size(); ++k) if (!t.out[k] && fits(cast.items[k]) && roll() % uint32_t(++n) == 0) pick = int(k);
        return pick;
    };
    auto fall = [&](int item, Fallen::Kind kind, float f) {
        const Body& b = bodies(i)[size_t(item)];
        Fallen o{};
        bool moving;
        at(b, f, 1, o.x, o.y, o.heading, moving);
        const uint32_t h = roll();
        const Item& it = cast.items[size_t(item)];
        o.kind = kind, o.model = it.model, o.hash = h, o.company = i, o.side = c.side, o.known = c.seen >= 300;
        o.clip = kind == Fallen::Man ? uint8_t(FallBack_ + h % 3) : kind == Fallen::Beast ? uint8_t(HorseFall) : uint8_t(Still);
        o.born = float(now.tick - 1) + f, o.aim = turnBy(t.s[1].aim, t.s[2].aim, f) + (chance(hashOf(h, 5)) - 0.5f);
        if (kind == Fallen::Man) o.heading += (chance(hashOf(h, 6)) - 0.5f) * 2;
        fallen.push_back(o);
    };
    auto leave = [&](int item, Fallen::Kind kind) {
        const float f = 0.06f + 0.88f * chance(roll());
        t.out[size_t(item)] = 2, t.leaving.push_back({item, f});
        fall(item, kind, f);
        return f;
    };
    std::vector<int> hit;
    for (int k = 0; k < sim::kKinds; ++k) {
        int burnt = c.wrecked[k] - p.wrecked[k], broken = c.broken[k] - p.broken[k];
        auto kind = [&](const Item& it) { return it.role == Item::Fighting && it.group == k; };
        for (; burnt > 0; --burnt) if (int v = choose(kind); v >= 0) leave(v, Fallen::Burnt), hit.push_back(v);
        for (; broken > 0; --broken) if (int v = choose(kind); v >= 0) leave(v, Fallen::Broken), hit.push_back(v);
        for (; broken < 0; ++broken) {                          // put right again: it drives off from where it stood
            for (size_t q = 0; q < cast.items.size(); ++q) if (t.out[q] == 1 && kind(cast.items[q])) { t.out[q] = 0; break; }
            for (size_t q = 0; q < fallen.size(); ++q) if (fallen[q].company == i && fallen[q].kind == Fallen::Broken) { fallen.erase(fallen.begin() + int(q)); break; }
        }
    }
    if (!armour) for (int g = 0; g < sim::kGroups; ++g)
        for (int n = p.arms[g] - c.arms[g]; n > 0; --n)
            if (int v = choose([&](const Item& it) { return it.role == Item::Weapon && it.group == g; }); v >= 0) leave(v, Fallen::Gun);
    int lost = std::max(0, t.men - int(c.men));
    for (int n = 0; n < lost; ++n) {
        if (armour) {                                           // beside their machine
            int v = !hit.empty() ? hit[size_t(n) % hit.size()] : choose([](const Item& it) { return it.role == Item::Fighting; });
            if (v < 0) break;
            fall(v, Fallen::Man, 0.5f + 0.4f * chance(roll()));
            Fallen& o = fallen.back();
            float a = chance(roll()) * 6.28f, r = 2.2f + 2 * chance(roll());
            o.x += std::cos(a) * r, o.y += std::sin(a) * r, o.model = c.side == sim::Side::Germany ? GermanBare : PolishBare;
            continue;
        }
        int v = choose([](const Item& it) { return man(it.model); });
        if (v < 0) break;
        const float f = leave(v, Fallen::Man);
        if (t.s[2].form == Column && cast.travel == Travel::Horse)
            for (size_t q = 0; q < cast.items.size(); ++q) if (cast.items[q].role == Item::Mount && cast.items[q].index == v && !t.out[q]) { t.out[q] = 2, t.leaving.push_back({int(q), f}), fall(int(q), Fallen::Beast, f); break; }
    }
    if (lost < 0 || c.men > t.men) for (size_t k = 0, n = size_t(c.men - t.men); k < t.out.size() && n; ++k) if (t.out[k] == 1 && man(cast.items[k].model)) t.out[k] = 0, --n;     // reinforced
    t.men = c.men;
    if (c.gone() && !armour) for (size_t k = 0; k < cast.items.size(); ++k) if (!t.out[k] && cast.items[k].role == Item::Weapon && !cast.items[k].inside) leave(int(k), Fallen::Gun);
    if (fallen.size() > 12000) fallen.erase(fallen.begin(), fallen.begin() + 2000);
}

// How many shells come down, and how far they scatter, is invented: the battle only says who shoots at whom.
void Field::shells(const sim::Battle& b, int i) {
    const sim::Company& c = b.companies[size_t(i)];
    if (!c.fired || c.gone()) return;
    const sim::CompanyType& ty = sim::types[c.type];
    int salt = 1000;
    auto roll = [&] { return chance(hashOf(uint32_t(i), uint32_t(b.tick), uint32_t(++salt))); };
    int rounds = 0;
    float size = 0, scatter = 0;
    if (ty.branch == Branch::Artillery) rounds = c.arms[0] * 3, size = c.side == sim::Side::Germany ? 1.0f : 0.8f, scatter = 75;
    else if (ty.branch == Branch::Train) rounds = c.running[0] * 2, size = 0.8f, scatter = 60;
    else for (int g = 0; g < sim::kGroups; ++g) if (ty.group[g].weapon >= 0 && sim::weapons[ty.group[g].weapon].indirect) rounds = c.arms[g] * 2, size = 0.62f, scatter = 55;
    for (int k = 0; k < sim::kKinds; ++k) if (c.running[k] > 0 && ty.vehicles[k].vehicle >= 0 && ty.branch != Branch::Train) {
        const int g = sim::vehicles[ty.vehicles[k].vehicle].gun;
        if (g >= 0 && sim::weapons[g].soft > 0.2f) rounds += c.running[k] * 2, size = 0.6f, scatter = 35;                    // tank guns with high explosive
    }
    if (ty.branch == Branch::AntiTank) rounds = c.arms[1], size = 0.28f, scatter = 14;
    if (!rounds) return;
    float tx, ty_;
    const Track* t = nullptr;
    if (c.target >= 0) t = &tracks[size_t(c.target)], tx = t->s[2].x, ty_ = t->s[2].y;
    else {                                                      // a planned bombardment: what one of our attacks is going for
        std::vector<Spot> goals;
        for (const auto& n : b.battalions) if (n.side == c.side && n.task >= 0 && size_t(n.task) < n.plan.size() && n.plan[size_t(n.task)].mission == sim::Mission::Attack && n.phase <= 1)
            goals.push_back({float(n.plan[size_t(n.task)].x), float(n.plan[size_t(n.task)].y)});
        if (goals.empty()) return;
        Spot g = goals[size_t(i) % goals.size()];
        tx = g.x, ty_ = g.y, scatter = 170;
    }
    for (int k = 0; k < rounds; ++k) {
        float a = roll() * 6.28f, r = scatter * std::sqrt(-2 * std::log(std::max(0.02f, roll()))) * 0.8f;
        Burst o{tx + std::cos(a) * r, ty_ + std::sin(a) * r, float(b.tick - 1) + roll(), size * (0.8f + 0.4f * roll()), i, true};
        bursts.push_back(o);
        if (size > 0.4f && roll() < 0.14f) holes.push_back({o.x, o.y, (0.6f + 0.65f * roll()) * o.size, o.born});
    }
}

void Field::minute(const sim::Battle& before, const sim::Battle& now) {
    if (before.tick != tick || tracks.size() != now.companies.size()) sync(before, before, true);
    tick = now.tick;
    for (size_t i = 0; i < tracks.size(); ++i) {
        Track& t = tracks[i];
        t.s[0] = std::move(t.s[1]), t.s[1] = std::move(t.s[2]), t.s[2] = Stance();
        if (now.companies[i].gone() && before.companies[i].gone()) continue;
        stand(now, &before, int(i), t.s[2]);
    }
    spread(now);
    for (size_t i = 0; i < tracks.size(); ++i) casualties(before, now, int(i)), shells(now, int(i));
    std::erase_if(bursts, [&](const Burst& b) { return b.born < float(tick) - 6; });
    if (holes.size() > 6000) holes.erase(holes.begin(), holes.begin() + 1000);
    // The other side finds the dead when it comes near them.
    for (int k = 0; k < 150 && !fallen.empty(); ++k) {
        Fallen& f = fallen[check_++ % fallen.size()];
        if (f.known) continue;
        for (const auto& c : now.companies) if (c.side != f.side && !c.gone() && hyp(float(c.x) / 10 - f.x, float(c.y) / 10 - f.y) < 700) { f.known = true; break; }
    }
}

void Field::sync(const sim::Battle& before, const sim::Battle& now, bool restart) {
    if (!restart && now.tick == tick && tracks.size() == now.companies.size()) return;
    tracks.assign(now.companies.size(), {}), fallen.clear(), bursts.clear(), holes.clear();
    tick = -1;
    for (size_t i = 0; i < tracks.size(); ++i) {
        const sim::Company& c = now.companies[i];
        Track& t = tracks[i];
        t.cast = &castOf(c.type, c.side), t.out.assign(t.cast->items.size(), 0), t.men = sim::types[c.type].men;
        stand(now, nullptr, int(i), t.s[2]);
    }
    spread(now);
    tick = now.tick;
    for (size_t i = 0; i < tracks.size(); ++i) {
        Track& t = tracks[i];
        t.s[0] = t.s[1] = t.s[2];
        // Losses from before we were watching: whom it hit is guessed, and only machines are shown where they might lie.
        const sim::Company& c = now.companies[i];
        auto drop = [&](int n, auto&& fits, bool show, Fallen::Kind kind) {
            for (uint32_t k = 0; n > 0 && k < 4000; ++k) {
                size_t v = hashOf(uint32_t(i), k, 71) % t.out.size();
                if (t.out[v] || !fits(t.cast->items[v])) continue;
                t.out[v] = 1, --n;
                if (!show) continue;
                Fallen o{};
                const uint32_t h = hashOf(uint32_t(i), k, 72);
                const float back = 60 + 500 * chance(h), side = (chance(hashOf(h, 1)) - 0.5f) * 260;
                o.kind = kind, o.model = t.cast->items[v].model, o.side = c.side, o.company = int(i), o.hash = h, o.born = float(now.tick) - 20 - 60 * chance(hashOf(h, 2));
                o.x = t.s[2].x - std::cos(t.s[2].dir) * back - std::sin(t.s[2].dir) * side, o.y = t.s[2].y - std::sin(t.s[2].dir) * back + std::cos(t.s[2].dir) * side;
                o.heading = o.aim = t.s[2].dir, o.known = c.seen >= 300;
                fallen.push_back(o);
            }
        };
        for (int k = 0; k < sim::kKinds; ++k) {
            auto kind = [&](const Item& it) { return it.role == Item::Fighting && it.group == k; };
            drop(c.wrecked[k], kind, true, Fallen::Burnt), drop(c.broken[k], kind, true, Fallen::Broken);
        }
        if (t.cast->travel != Travel::Own && t.cast->travel != Travel::Rail) drop(std::max(0, t.men - int(c.men)), [](const Item& it) { return man(it.model); }, false, Fallen::Man);
        t.men = c.men;
    }
    (void)before;
}
}  // namespace units
