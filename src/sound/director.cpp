#include "director.hpp"
#include "levels.hpp"
#include "physics/flight.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace sound {
namespace {
using namespace sim;
float daylight(double minutes, const Weather& w) {              // as sim::Battle::light, for any minute
    float t = float(std::fmod(minutes, 1440.0));
    return std::clamp(std::min((t - float(w.dawn) + 20) / 50, (float(w.dusk) + 25 - t) / 50), 0.0f, 1.0f);
}

// How each weapon sounds. Levels are peaks at 100 m against full scale, ours: the order is right, but the real span of
// 25 dB between a rifle and a howitzer is squeezed so that both can be heard on ordinary speakers.
struct Voicing { Kind close, far; float db, closeTo, farFrom, fall, rate; Kind burst; float burstDb; };
const Voicing voicing[] = {
    /* Rifle      */ {kRifle, kRifleFar, -11, 200, 750, 1.0f, 1, kSnap, -60},
    /* Mg34       */ {kMg34, kMg34Far, -10, 200, 800, 1.0f, 1, kSnap, -60},
    /* Mg13       */ {kMg13, kMg13Far, -11, 200, 800, 1.0f, 1, kSnap, -60},
    /* Wz30       */ {kWz30, kWz30Far, -10, 200, 800, 1.0f, 1, kSnap, -60},
    /* Wz28       */ {kWz28, kWz28Far, -11, 200, 800, 1.0f, 1, kSnap, -60},
    /* Hotchkiss  */ {kHotchkiss, kHotchkissFar, -10, 200, 800, 1.0f, 1, kSnap, -60},
    /* AtRifle    */ {kRifle, kRifleFar, -8, 220, 800, 1.0f, 0.82f, kSnap, -60},
    /* Mortar     */ {kMortar, kMortar, -13, 5000, 9000, 1.0f, 1, kBurst75, -4},
    /* Gun20      */ {kGun20, kGun20Far, -7, 250, 1000, 0.97f, 1, kBurstSmall, -20},
    /* Gun37      */ {kGun37, kGun37Far, -5, 300, 1100, 0.93f, 1, kBurstSmall, -14},
    /* Gun75Short */ {kGun75, kGun75Far, -3, 350, 1300, 0.88f, 1.12f, kBurst75, -2},
    /* Gun75      */ {kGun75, kGun75Far, 0, 400, 1400, 0.85f, 1, kBurst75, 0},
    /* Gun105     */ {kGun105, kGun105Far, 4, 500, 1600, 0.80f, 1, kBurst105, 5},
};
static_assert(sizeof voicing / sizeof *voicing == size_t(Arm::Count));

constexpr float kLand = 5;                                      // decibels added to everything the land does
constexpr double kSquare = 3000;                                // metres
constexpr float kApart = 9000;                                  // beyond this, fighting is one rumble from each side; below, one from each square
constexpr float kDim = 1800;                                    // whoever is unseen is never heard as if he were nearer than this
constexpr double kBlur = 2000;                                  // and only from the middle of a square of this size
}  // namespace

float Director::u() {
    dice_ += 0x9e3779b97f4a7c15ull;
    uint64_t v = dice_;
    v ^= v >> 30, v *= 0xbf58476d1ce4e5b9ull, v ^= v >> 27, v *= 0x94d049bb133111ebull, v ^= v >> 31;
    return float(v >> 40) / 16777216.0f;
}
// The ear knows a recording again within some seconds: never one of the last three. Of the guns that fire bursts every fourth
// is of the same length, and stays it.
void Director::strike(Play p, Mixer& mix) {
    const size_t n = bank_.of(p.kind).size(), step = (p.kind >= kMg34 && p.kind <= kGun20Far) ? 4 : 1;
    if (n > step) {
        uint8_t(&last)[3] = takes_[p.kind];
        const size_t back = std::min<size_t>(3, n / step - 1);
        size_t v = p.variant % n;
        while (std::any_of(last, last + back, [&](uint8_t o) { return o == v + 1; })) v = (v + step) % n;
        last[2] = last[1], last[1] = last[0], last[0] = uint8_t(v + 1), p.variant = uint8_t(v);
    }
    mix.play(p);
}
float Director::distance(const Play& p) const { float x = p.x - ear_.x, y = p.y - ear_.y, z = p.z - ear_.z; return std::sqrt(x * x + y * y + z * z); }
float Director::level(const Play& p) const { return p.gain * std::pow(100 / std::max(distance(p), p.near), p.fall); }

Play Director::at(const Ground& w, Kind k, float x, float y, float db, float fall) {
    Play p;
    const sim::Ground& g = w.now->ground;
    int cx = int(x) / g.cell, cy = int(y) / g.cell;
    p.kind = k, p.variant = uint8_t(u() * 251), p.gain = gain(db), p.fall = fall;
    // At three times and less sound takes its time; when hours fly by it must not arrive in the evening of what it was fired in.
    p.hurry = std::max(1.0f, times_ / 3);
    p.x = float(w.x + double(x)), p.y = float(w.y + double(y)), p.z = g.inside(cx, cy) && x >= 0 && y >= 0 ? float(g.height[g.at(cx, cy)]) / 10 + 1.5f : 0;
    return p;
}
void Director::want(uint64_t id, const Play& p) {
    float l = level(p);
    if (l > 0.0010f) wanted_.push_back({id, p, l});             // 60 dB down is the end of it
}

void Director::update(const Moment& m, Mixer& mix) {
    dt_ = std::clamp(m.dt, 0.0f, 0.25f), real_ += double(dt_);
    // The ear hangs halfway between the ground looked at and the eye: what is on the left of the picture is heard on
    // the left, and a closer look is a closer listen. Halfway is our choice.
    double ex, ey, ez;
    m.camera.eye(ex, ey, ez);
    ear_ = {float((m.camera.x + ex) / 2), float((m.camera.y + ey) / 2), float((m.camera.ground + ez) / 2), float(m.camera.yaw)};
    mix.listen(ear_), mix.hold(m.paused);
    times_ = float(std::max(1e-3, m.speed * 60));
    weather_ = {};
    for (const Ground& g : m.grounds) if (g.now) { weather_ = g.now->weather; if (g.fought) break; }
    sure_ = m.sky != nullptr, sky_ = sure_ ? *m.sky : map::Sky();
    day_ = sure_ ? smooth(-0.12f, 0.08f, sky_.sun) : daylight(m.minutes, weather_);
    if (screen_ = m.reel; !screen_) reel_.run(m.minutes * 60, double(times_)), screen_ = &reel_;
    wanted_.clear(), stats = {}, work_ = 0;
    if (!m.paused) fear_ *= std::exp(-dt_ / 20), rate_ *= std::exp(-dt_ / 0.5f), guns_ *= std::exp(-dt_ / 0.5f), rattle_ *= std::exp(-dt_ / 0.5f);
    for (Place& p : places_) p.seen = false;
    for (const Ground& g : m.grounds) if (g.now && g.before && g.now->companies.size() == g.before->companies.size()) listen(m, g, mix);
    std::erase_if(places_, [](const Place& p) { return !p.seen; });
    if (!m.paused) rumble(m), front(m, mix);
    trains(m), aircraft(m), sea(m, mix), machines(m), burning(m.fires, true), ambience(m, mix);

    // Say every wanted loop again, the loudest first, and take leave of the others once.
    std::sort(wanted_.begin(), wanted_.end(), [](const Wanted& a, const Wanted& b) { return a.level != b.level ? a.level > b.level : a.id < b.id; });
    if (wanted_.size() > 44) wanted_.resize(44);
    for (uint64_t id : on_) if (std::none_of(wanted_.begin(), wanted_.end(), [&](const Wanted& w) { return w.id == id; })) {
        Play p;
        p.kind = kSounds, p.gain = 0;
        mix.loop(id, p);
    }
    on_.clear();
    for (const Wanted& w : wanted_) mix.loop(w.id, w.play), on_.push_back(w.id);
    stats.grounds = int(places_.size()), stats.rumbles = int(rumbles_.size()), stats.loops = int(wanted_.size()), stats.work = int(work_);
    minutes_ = m.minutes;
}

void Director::listen(const Moment& m, const Ground& g, Mixer& mix) {
    const int from = g.before->seconds(), until = g.now->seconds();
    const double t1 = from + double(g.between) * (until - from);
    auto it = std::find_if(places_.begin(), places_.end(), [&](const Place& p) { return p.key == g.key; });
    // A battle keeps its key when its ground moves on, and then everything counts from another corner.
    if (it != places_.end() && (it->x != g.x || it->y != g.y || t1 < it->time - 1)) places_.erase(it), it = places_.end();
    if (it == places_.end()) places_.emplace_back(), it = places_.end() - 1, it->key = g.key, it->x = g.x, it->y = g.y, it->time = t1;
    Place& p = *it;
    p.seen = true;
    double t0 = p.time;
    if (t1 < t0 || t1 - t0 > 240) t0 = t1;                      // time was skipped
    p.time = t1;
    const std::vector<Troop>* troops = g.troops;
    if (!troops || troops->size() != g.now->companies.size()) muster(*g.before, *g.now, g.between, m.player, g.key, p.troops), troops = &p.troops;
    const Scene s{m, g, p, *troops, t0, t1};
    if (g.fought && !m.paused) battle(s, mix);
    moving(s, mix), fires(s);
    if (!m.paused) breaking(s, mix);
}

// ---- Fire -----------------------------------------------------------------------------------------------------
void Director::shoot(const Scene& c, const Shot& s, float after, Mixer& mix) {
    const Voicing& v = voicing[size_t(s.arm)];
    const Troop* t = size_t(s.company) < c.troops.size() ? &c.troops[size_t(s.company)] : nullptr;
    const bool dim = t && !t->ours && t->known <= 0;
    auto blur = [&](float a, double corner) { return dim ? float((std::floor((corner + double(a)) / kBlur) + 0.5) * kBlur - corner) : a; };
    Play p = at(c.g, v.close, blur(s.x, c.g.x), blur(s.y, c.g.y), v.db, v.fall);
    if (dim) p.near = kDim;
    const float d = dim ? std::max(distance(p), kDim) : distance(p);
    if (small(s.arm)) {
        if (d > 4500) return;
        p.gain *= 1 - smooth(2500, 4500, d);
        // Beyond a few hundred metres single shots run together: fewer of them, and the crackle below for the rest.
        float keep = std::min(1.0f, std::pow(650 / std::max(d, 1.0f), 1.4f)) * std::min(1.0f, 60 / std::max(rate_, 1.0f));
        if (u() > keep) return;
        rate_ += 2;                                             // decays with half a second: twice the number a second
    } else {
        // So with guns when a dozen battles are in earshot: the near ones are told apart, the rest is rumble.
        if (d > 5000 && u() > std::pow(5000 / d, 1.5f) * std::min(1.0f, 16 / std::max(guns_, 1.0f))) return;
        guns_ += 2;
    }
    p.after = after, p.rate = v.rate * (s.arm == Arm::Rifle ? 0.92f + 0.16f * s.chance : 0.96f + 0.08f * s.chance);
    // Bursts are recorded by length: take the nearest.
    if (s.arm >= Arm::Mg34 && s.arm <= Arm::Hotchkiss) {
        static const int lengths[5][4] = {{5, 7, 9, 13}, {3, 4, 6, 8}, {6, 9, 12, 18}, {2, 3, 4, 6}, {4, 6, 8, 10}};
        const int* l = lengths[int(s.arm) - int(Arm::Mg34)];
        p.variant = 0;
        while (p.variant < 3 && l[p.variant] < s.rounds) ++p.variant;
        p.rate = 0.97f + 0.06f * s.chance;                      // a gun's rate of fire is its signature
        p.variant = uint8_t(p.variant + 4 * (++turn_ % 3));     // of each length there are several takes
    } else if (s.arm == Arm::Gun20) p.variant = uint8_t(std::clamp(int(s.rounds), 1, 4) - 1 + 4 * (++turn_ % 3)), p.rate = 0.96f + 0.08f * s.chance;
    if (v.far != v.close) {
        float k = dim ? 1.0f : smooth(v.closeTo, v.farFrom, d), g = p.gain;
        Play f = p;
        f.kind = v.far, f.gain = g * std::sin(k * 1.5708f) * (small(s.arm) ? 1.6f : 0.85f), p.gain = g * std::cos(k * 1.5708f) * 1.25f;      // what is close is close
        if (f.gain > g * 0.05f) strike(f, mix);
    }
    if (p.gain > gain(v.db) * 0.05f) strike(p, mix);
    fear_ += level(p) * 0.5f;

    // Bullets passing the ear crack before the gun is heard; they were faster than their own sound. They would point back at
    // whoever fired them, so of the unseen only those are heard that strike close by.
    if (small(s.arm)) {
        float ex = ear_.x - float(c.g.x), ey = ear_.y - float(c.g.y), dx = s.tx - s.x, dy = s.ty - s.y, l = std::max(1.0f, std::hypot(dx, dy));
        float along = ((ex - s.x) * dx + (ey - s.y) * dy) / l, off = std::fabs((ex - s.x) * dy - (ey - s.y) * dx) / l;
        if (dim) along = std::hypot(ex - s.tx, ey - s.ty) < 200 ? l : -1;
        if (along > 60 && along < l + 60 && off < 160 && u() < 0.5f) {
            Play q = at(c.g, u() < 0.05f ? kRicochet : kSnap, s.x + dx / l * std::min(along, l), s.y + dy / l * std::min(along, l), -22);
            q.after = after + along / 700, q.rate = 0.85f + 0.3f * u();
            strike(q, mix);
            for (int k = 1; k < std::min<int>(s.rounds, 6); ++k) q.after += 0.075f, q.variant++, strike(q, mix);
        }
    }
}

void Director::land(const Scene& c, const Shot& s, float after, Mixer& mix, float louder, float rate) {
    const Voicing& v = voicing[size_t(s.arm)];
    if (s.smoke) {                                              // opens with a dull pop
        Play p = at(c.g, kMortar, s.tx, s.ty, -18);
        p.after = after, strike(p, mix);
        return;
    }
    Play p = at(c.g, v.burst, s.tx, s.ty, v.burstDb + louder, 0.86f);
    p.after = after, p.rate = (0.92f + 0.16f * s.chance) * rate;
    float d = distance(p);
    if (d > 5000 && u() > std::pow(5000 / d, 1.5f) * std::min(1.0f, 16 / std::max(guns_, 1.0f))) return;
    guns_ += 2;
    if (s.armour) {
        if (d < 1200 && u() < 0.35f) { Play q = p; q.kind = kClang, q.gain = gain(-14), q.fall = 1, strike(q, mix); }
        if (s.arm != Arm::Gun75 && s.arm != Arm::Gun75Short) return;        // solid shot does not burst
    }
    if (v.burstDb > -10) {
        float k = smooth(450, 1500, d);
        Play f = p;
        f.kind = kBurstFar, f.gain = p.gain * std::sin(k * 1.5708f), p.gain *= std::cos(k * 1.5708f);
        if (k > 0.05f) strike(f, mix);
        // What it does to the place: twigs and tiles of its own. Whole trees and roofs are told by whoever breaks them.
        const Cover on = c.g.now->ground.coverAt(int32_t(s.tx), int32_t(s.ty));
        if (d < 1100 && (on == Wood || on == Buildings) && u() < 0.75f) {
            Play q = at(c.g, on == Wood ? kSplinters : kTiles, s.tx, s.ty, -13 + 0.5f * (v.burstDb + louder));
            q.after = after + 0.05f, q.rate = 0.88f + 0.24f * u();
            strike(q, mix);
        }
        if (k > 0.95f) return;
    }
    strike(p, mix), fear_ += level(p);
}

// Does this shell pass over the listener? Then it is heard to, when it is nearest, where src/physics has it.
void Director::over(const Scene& c, const Shot& s, double when) {
    if (s.arm < Arm::Mortar || s.arm == Arm::Gun20 || s.arm == Arm::Gun37 || times_ > 12 || s.flight < 1.5f) return;
    const float ex = float(double(ear_.x) - c.g.x), ey = float(double(ear_.y) - c.g.y), dx = s.tx - s.x, dy = s.ty - s.y, l = std::max(1.0f, std::hypot(dx, dy));
    const float along = ((ex - s.x) * dx + (ey - s.y) * dy) / (l * l);
    if (along < 0.12f || along > 0.9f || std::hypot(s.x + dx * along - ex, s.y + dy * along - ey) > 900) return;
    float lo = 0, hi = 1;
    for (int k = 0; k < 14; ++k) { const float u = (lo + hi) / 2; (physics::pointOf(s.arm, l, u).along < along ? lo : hi) = u; }
    const Play a = at(c.g, kRush, s.x, s.y, 0), b = at(c.g, kRush, s.tx, s.ty, 0);
    const float up = physics::pointOf(s.arm, l, lo).up;
    c.p.passing.push_back({when + double(s.flight) * double(lo), float(c.g.x) + s.x + dx * along, float(c.g.y) + s.y + dy * along, a.z + (b.z - a.z) * along + up, s.arm == Arm::Gun105 ? 0.86f : s.arm == Arm::Mortar ? 1.2f : 1.02f});
}

void Director::breaking(const Scene& s, Mixer& mix) {
    if (!s.g.breaks) return;
    static const struct How { Kind kind; float db, metres; } how[] = {{kRoof, -4, 12}, {kWall, -3, 12}, {kTree, -7, 20}, {kFence, -14, 8}, {kWall, 0, 30}, {kWreck, 2, 6}, {kClang, -10, 6}, {kTurret, -9, 3}};
    for (const Break& b : *s.g.breaks) {
        if (b.at <= s.t0 || b.at > s.t1 || b.kind >= Break::kKinds) continue;
        const How& h = how[b.kind];
        const float big = std::clamp(b.size / h.metres, 0.3f, 3.0f);
        Play p = at(s.g, h.kind, b.x, b.y, h.db + 10 * std::log10(big), 0.95f);
        p.after = due(b.at, s.t0), p.rate = std::clamp(std::pow(big, -0.3f), 0.75f, 1.35f) * (0.94f + 0.12f * u()), p.near = 15;
        if (level(p) > 0.0008f) strike(p, mix);
    }
}

// Each aircraft as it is drawn: its engine, its siren on the way down, its bombs.
void Director::raiding(const Scene& s, Mixer& mix) {
    const app::Reel& reel = *screen_;
    const double minute = s.t1 / 60;
    std::vector<Flown>& planes = s.p.planes;
    for (const Raid& r : s.g.raids ? *s.g.raids : s.p.raids) {
        for (int k = 0; k < r.aircraft; ++k) {
            const float t = r.since(k, reel);
            if (t < kComes || t > kGone) continue;
            auto it = std::find_if(planes.begin(), planes.end(), [&](const Flown& p) { return p.tick == r.tick && p.px == r.px && p.plane == k; });
            if (it == planes.end()) planes.push_back({r.tick, r.px, k, t > -6, t > 0.5f}), it = planes.end() - 1;
            const Point g = r.over(k, reel);
            const Plane q = planeAt(t, r.state != Raid::Nothing), next = planeAt(t + 0.1f, r.state != Raid::Nothing);
            const float cd = std::cos(r.dir), sd = std::sin(r.dir), x = g.x, y = g.y;
            Play p = at(s.g, kBomber, x + cd * q.ahead, y + sd * q.ahead, -7, 1.1f);
            p.z += q.up, p.near = 90, p.variant = 0, p.gain *= r.there(k, reel);
            const float d = distance(p), dx = (p.x - ear_.x) / d, dy = (p.y - ear_.y) / d, dz = (p.z - ear_.z) / d;
            const float away = ((next.ahead - q.ahead) * (cd * dx + sd * dy) + (next.up - q.up) * dz) * 10;       // metres a second
            p.rate = (1.25f + 0.05f * float(k % 4)) * kSpeed / (kSpeed + std::clamp(away, -160.0f, 160.0f));       // one engine, not two; and Doppler
            want(kPlaneId | uint64_t(uint32_t(s.g.key)) << 24 | (uint32_t(r.tick) % 4096) << 8 | uint32_t(k), p);
            if (r.state == Raid::Hits && !it->dive && t >= -8.2f) {            // the siren lasts until the bombs hit
                it->dive = true;
                Play o = at(s.g, kDive, x + cd * -130, y + sd * -130, 0, 0.9f);
                o.z += 380, o.near = 80, o.rate = 0.95f + 0.1f * u();
                strike(o, mix);
            }
            if (r.state == Raid::Hits && !it->bombs && t >= 0) {
                it->bombs = true;
                Shot b{};
                b.arm = Arm::Gun105, b.tx = x, b.ty = y, b.chance = u();
                land(s, b, 0, mix, 5, 0.8f);
            }
        }
    }
    std::erase_if(planes, [&](const Flown& p) { return minute - p.tick > 60 || minute < p.tick - 60; });
}

// A new beat, or minute, of this ground's fire.
void Director::beat(const Scene& s, Mixer& mix) {
    const Ground& g = s.g;
    Place& p = s.p;
    p.from = g.before->seconds(), p.until = g.now->seconds(), p.planned = false, p.plan.clear(), p.next = 0;
    const float span = float(std::max(1, p.until - p.from));
    if (!g.shots) { p.own.clear(); for (size_t i = 0; i < g.now->companies.size(); ++i) fire(*g.before, *g.now, int(i), p.own); }
    if (!g.raids) follow(p.raids, *g.before, *g.now);
    // Where it is loud, by squares of the map: the rumble comes from there.
    p.squares.clear();
    auto count = [&](double x, double y, float w) {
        const int cx = int(std::floor(x / kSquare)), cy = int(std::floor(y / kSquare));
        auto it = std::find_if(p.squares.begin(), p.squares.end(), [&](const Square& c) { return c.x == cx && c.y == cy; });
        if (it == p.squares.end()) p.squares.push_back({cx, cy, 0, 0, 0}), it = p.squares.end() - 1;
        w *= 60 / span, it->ax += x * double(w), it->ay += y * double(w), it->weight += w;
    };
    for (const Shot& o : g.shots ? *g.shots : p.own) {
        const float w = o.arm == Arm::Gun105 ? 1 : o.arm >= Arm::Gun75Short ? 0.7f : o.arm == Arm::Mortar ? 0.3f : o.arm == Arm::Gun37 ? 0.2f : o.arm == Arm::Gun20 ? 0.05f : 0.004f;
        const Troop* t = size_t(o.company) < s.troops.size() ? &s.troops[size_t(o.company)] : nullptr;
        double x = g.x + double(o.x), y = g.y + double(o.y);
        if (t && !t->ours && t->known <= 0) x = (std::floor(x / kBlur) + 0.5) * kBlur, y = (std::floor(y / kBlur) + 0.5) * kBlur;
        count(x, y, w);
        if (w >= 0.3f) count(g.x + double(o.tx), g.y + double(o.ty), w);
    }
    for (Square& c : p.squares) c.ax /= double(c.weight), c.ay /= double(c.weight);
    // What was lost in this time.
    for (size_t i = 0; i < g.now->companies.size() && i < s.troops.size(); ++i) {
        const Company &c = g.now->companies[i], &o = g.before->companies[i];
        const Troop& t = s.troops[i];
        if (!t.ours && t.known <= 0) continue;
        // Close to the enemy an attack on foot goes in shouting.
        if (c.order == Order::Assault && c.moving && c.men > 50 && t.way != Troop::Own && c.suppression < 500 && c.target >= 0 && size_t(c.target) < s.troops.size() && std::hypot(s.troops[size_t(c.target)].x - t.x, s.troops[size_t(c.target)].y - t.y) < 170 && u() < 0.2f * span / 10) {
            Play q = at(g, kCheer, t.x, t.y, -13);
            q.bus = Bus::Voices, q.near = 40, q.after = span * u() / times_, q.rate = 0.96f + 0.08f * u();
            if (level(q) > 0.0008f) strike(q, mix);
        }
        if (c.men == o.men && c.vehiclesRunning() == o.vehiclesRunning()) continue;
        int wrecked = 0, broken = 0;
        for (int k = 0; k < kKinds; ++k) wrecked += std::max(0, c.wrecked[k] - o.wrecked[k]), broken += std::max(0, c.broken[k] - o.broken[k]);
        for (int k = 0; k < wrecked + broken && !g.breaks; ++k) {       // else src/units says which, where and in what second
            Play q = at(g, k < wrecked ? kWreck : kClang, float(c.x) / 10 + 260 * (u() - 0.5f), float(c.y) / 10 + 260 * (u() - 0.5f), k < wrecked ? 2 : -12, k < wrecked ? 0.88f : 1);
            q.after = span * u() / times_;
            if (level(q) > 0.0008f) strike(q, mix);
        }
        if (const int lost = o.men - c.men; lost > 0 && t.way == Troop::Horse && u() < 0.12f * float(lost)) {
            Play q = at(g, kNeigh, float(c.x) / 10, float(c.y) / 10, -20);
            q.after = span * u() / times_, q.rate = 0.9f + 0.2f * u();
            if (level(q) > 0.0008f) strike(q, mix);
        }
    }
}

void Director::pass(std::vector<Pass>& list, double t0, double t1, Mixer& mix) {
    std::erase_if(list, [&](const Pass& o) {
        const double lead = 1.5 * double(times_);               // the recording has it overhead after a second and a half
        if (o.due - lead > t1) return false;
        Play w;
        w.hurry = std::max(1.0f, times_ / 3), w.kind = kRush, w.variant = uint8_t(u() * 251), w.x = o.x, w.y = o.y, w.z = o.z, w.gain = gain(-13), w.near = 60, w.after = due(o.due - lead, t0), w.rate = o.rate * (0.95f + 0.1f * u());
        if (o.due - lead > t0 - 1 && level(w) > 0.001f) strike(w, mix);
        return true;
    });
}

void Director::battle(const Scene& s, Mixer& mix) {
    const Ground& g = s.g;
    Place& p = s.p;
    const double t0 = s.t0, t1 = s.t1;
    // Faster than real time only some of the shots are played, so that the ear is not buried; the rumble grows instead.
    const float keep = share(double(times_));
    double late = 0;                                            // how long this beat has been kept waiting
    auto playUntil = [&](double t) {
        for (; p.next < p.plan.size() && p.from + double(p.plan[p.next].at) <= t; ++p.next) {
            const Shot& o = p.plan[p.next];
            const double when = p.from + double(o.at);
            if (when < t0 - 1 - late || (o.chance >= keep && !o.kill)) continue;
            shoot(s, o, due(when, t0), mix);
            if (small(o.arm)) continue;
            p.flying.push_back({when + double(o.flight), o, false, physics::flightOf(o.arm, std::hypot(o.tx - o.x, o.ty - o.y)).end}), over(s, o, when);
        }
    };
    // The list may come a frame later than the battle; until then the beat before goes on to its end.
    if (p.until != g.now->seconds()) {
        playUntil(p.until);
        // Forty battles begin a new beat in the same picture. Only so many are looked through at once, the others some pictures
        // later: this much is a millisecond.
        const size_t work = g.shots ? g.shots->size() / 8 : g.now->companies.size();
        const bool full = work_ && work_ + work > 400 && p.waited < 0.15f;
        if (full) p.waited += dt_;
        else if (!g.shots || g.until == g.now->seconds()) work_ += work, late = double(p.waited * times_), p.waited = 0, beat(s, mix);
    }
    if (!p.planned && p.until == g.now->seconds()) {            // in earshot? Far fire is only counted
        const sim::Ground& w = g.now->ground;
        const double wide = w.w * w.cell, high = w.h * w.cell, ex = double(ear_.x), ey = double(ear_.y);
        const double off = std::hypot(std::max({g.x - ex, ex - g.x - wide, 0.0}), std::max({g.y - ey, ey - g.y - high, 0.0}), double(ear_.z) * 0.7);
        if (off < double(kApart)) {
            p.planned = true, p.plan = g.shots ? *g.shots : p.own, p.next = 0;
            std::sort(p.plan.begin(), p.plan.end(), [](const Shot& a, const Shot& b) { return a.at != b.at ? a.at < b.at : a.company != b.company ? a.company < b.company : a.chance < b.chance; });
        }
    }
    playUntil(t1);
    raiding(s, mix);

    for (size_t i = 0; i < p.flying.size();) {
        Impact& f = p.flying[i];
        const double lead = 1.88 * double(times_);              // a shell coming in is heard for its last two seconds
        if (!f.whistled && f.due - t1 < lead) {
            f.whistled = true;
            Play w = at(g, kWhistle, f.shot.tx, f.shot.ty, -15);
            // One that is faster than its own sound is not heard coming at all.
            if (distance(w) < 700 && times_ < 12 && f.shot.arm >= Arm::Gun75 && f.speed < 0.97f * kSpeed && f.due - t0 > lead * 0.8) {
                w.near = 40, w.after = due(f.due - lead, t0), w.rate = std::clamp(f.speed / 290, 0.8f, 1.25f) * (0.95f + 0.1f * f.shot.chance);
                strike(w, mix);
            }
        }
        if (f.due <= t1) { land(s, f.shot, due(f.due, t0), mix), p.flying[i] = p.flying.back(), p.flying.pop_back(); }
        else ++i;
    }

    pass(p.passing, t0, t1, mix);

    // The rattle of whole companies, from half a kilometre outwards, and nearer when time runs fast.
    for (size_t i = 0; i < g.now->companies.size() && i < s.troops.size(); ++i) {
        const Company& c = g.now->companies[i];
        const Troop& t = s.troops[i];
        if (!c.fired || types[c.type].branch == Branch::Artillery || (c.men < 20 && !c.vehiclesRunning()) || (!t.ours && t.known <= 0)) continue;
        if (!chance(0.34f * (1 - 0.6f * float(c.suppression) / 1000) * std::min(1.0f, 8 / std::max(rattle_, 1.0f)))) continue;
        Play q = at(g, kCrackle, t.x, t.y, -7);
        float d = distance(q);
        if (d > 7000) continue;
        q.gain *= (1 - smooth(2800, 7000, d)) * std::max(smooth(500, 1500, d), 0.7f * smooth(6, 40, times_)), q.rate = 0.88f + 0.24f * u(), q.near = 150;
        if (level(q) > 0.0008f) strike(q, mix), rattle_ += 2;
    }
}

// All the fighting on all grounds together: near the ear one loop for each square, further off one for each eighth of the
// horizon, so that thirty battles cost no more than three.
void Director::rumble(const Moment& m) {
    for (Rumble& r : rumbles_) r.weight = 0, r.ax = r.ay = 0;
    for (const Place& p : places_) for (const Square& c : p.squares) {
        const double dx = c.ax - double(ear_.x), dy = c.ay - double(ear_.y), d = std::hypot(dx, dy, double(ear_.z));
        const bool far = d > double(kApart);
        const uint64_t id = far ? kRumbleId | uint64_t(std::floor((std::atan2(dy, dx) / 6.283185307 + 1.0625) * 8)) % 8 : kRumbleId | 1ull << 56 | uint64_t(uint32_t(c.x) & 0xffffff) << 24 | (uint32_t(c.y) & 0xffffff);
        auto it = std::find_if(rumbles_.begin(), rumbles_.end(), [&](const Rumble& r) { return r.id == id; });
        if (it == rumbles_.end()) rumbles_.push_back({id, 0, 0, 0, 0, float(c.ax), float(c.ay)}), it = rumbles_.end() - 1;
        const float w = c.weight * (far ? float(std::pow(double(kApart) / d, 1.44)) : 1.0f);        // as loud as if it were all at kApart
        it->ax += c.ax * double(w), it->ay += c.ay * double(w), it->weight += w;
    }
    const float soon = 1 - std::exp(-dt_ / 1.5f), high = std::log10(float(m.camera.dist));
    for (Rumble& r : rumbles_) {
        r.shown += (r.weight - r.shown) * soon;
        const bool far = !(r.id >> 56 & 1);
        if (r.weight > 0) r.x += (float(r.ax / double(r.weight)) - r.x) * soon, r.y += (float(r.ay / double(r.weight)) - r.y) * soon;
        if (r.shown < 0.05f) continue;
        // One loop stands for about sixty rounds a minute; the ear hears ten times as much as twice as loud.
        float db = -4 + 7 * std::log10(r.shown / 60) - 13 * (1 - smooth(0, 1.6f, std::log10(std::max(1.0f, times_))));
        // From very high up the fighting is still to be made out below, though nobody could hear it there.
        // But it must stay fainter than from lower down, also when little is fired: then it is the near guns that are missed first.
        // From a kilometre up it grows by and by, as the single shots are lost: the whole must never get louder on the way out.
        db += 16 * std::pow(std::clamp((high - 3.0f) / 1.7f, 0.0f, 1.0f), 1.6f) - 30 * smooth(5.2f, 6.2f, high);
        // Down among them the same shots are heard one by one: the sum of them steps back, or 200 metres would sound like two kilometres.
        db -= 9 * (1 - smooth(2.4f, 3.4f, high));
        Play p;
        p.kind = kBarrage, p.variant = 0, p.x = r.x, p.y = r.y, p.z = ear_.z, p.near = 700, p.fall = 0.72f, p.rate = 0.94f + 0.03f * float(r.id % 5);
        // The far ones have been counted as if at kApart: the way beyond that must not make them fainter once more.
        p.gain = gain(db) * (far ? std::pow(std::max(1.0f, distance(p) / kApart), 0.72f) : 1.0f);
        want(r.id, p);
    }
    std::erase_if(rumbles_, [](const Rumble& r) { return r.weight <= 0 && r.shown < 0.05f; });
}

// ---- Engines, hooves, boots -----------------------------------------------------------------------------------
void Director::moving(const Scene& s, Mixer& mix) {
    const float wet = smooth(0.25f, 0.9f, sky_.mud) * (sky_.frost > 3 ? 0.0f : 1.0f), deep = smooth(3, 15, sky_.snow);
    const float still = 1 - smooth(60, 240, times_);            // when the clock flies nobody can be followed any more
    for (size_t i = 0; still > 0.01f && i < s.troops.size(); ++i) {
        const Troop& t = s.troops[i];
        if (!t.here() || t.pace > 1500 || (!t.ours && t.known <= 0)) continue;
        const float ex = float(s.g.x + double(t.x) - double(ear_.x)), ey = float(s.g.y + double(t.y) - double(ear_.y));
        const float range = t.way == Troop::Own || t.way == Troop::Rail ? 3500 : t.way == Troop::Truck || t.way == Troop::Cycle ? 2600 : 1500;
        if (ex * ex + ey * ey > (range + t.length) * (range + t.length)) continue;
        const uint64_t id = kTroopId | (uint64_t(t.id) & 0xffffffffffffull) * 8;
        const float heard = still * (t.ours ? 1.0f : t.known) * (s.g.fought ? 1.0f : 0.5f), v = t.pace;       // away from the fighting softly: there may be hours of it
        const float own = 0.95f + 0.1f * float(uint64_t(t.id) * 2654435761u >> 16 & 255) / 255;      // no two columns hum the same note
        // Along a column its nearest part is heard; `side` is from there: along the road, or along the front.
        float lx = t.length > 0 ? t.dirX : -t.dirY, ly = t.length > 0 ? t.dirY : t.dirX, near = 0;
        if (t.length > 0) near = std::clamp(-(ex * lx + ey * ly), -t.length / 2, t.length / 2);
        auto say = [&](int slot, Kind k, float side, float db, float rate, float close = 60) {
            if (t.length > 0) side = std::clamp(near + side, -t.length / 2, t.length / 2);
            Play p = at(s.g, k, t.x + lx * side, t.y + ly * side, db);
            p.variant = uint8_t(uint64_t(t.id) + size_t(slot)), p.rate = rate, p.near = close, p.gain *= heard, p.bus = Bus::Troops;
            want(id + uint64_t(slot), p);
        };
        if (t.role != Troop::Fighting) { rear(s, t, heard, near, mix); continue; }
        const bool rolling = v > 5;
        auto ruined = [&](float x, float y) { return std::any_of(s.g.now->smokes.begin(), s.g.now->smokes.end(), [&](const Smoke& f) { return f.fixed && std::hypot(float(f.x) - x, float(f.y) - y) < float(f.radius) + 60; }); };
        const float many = 10 * std::log10(std::max(20.0f, float(t.men)) / 150);
        if (t.way == Troop::Rail) {
            say(0, rolling ? kSteam : kSteamIdle, 0, rolling ? -14 : -26, rolling ? std::clamp(v / 420, 0.65f, 1.3f) : 1.0f);
            if (!s.m.paused && rolling && chance(0.012f)) { Play p = at(s.g, kSteamWhistle, t.x, t.y, -14); p.gain *= heard, p.bus = Bus::Troops, strike(p, mix); }
            continue;
        }
        if (t.light || t.heavy || t.cars) {
            const float pace = 0.86f + 0.22f * std::clamp(v / 300, 0.0f, 1.0f);
            const int counts[] = {t.light, t.heavy, t.cars}, tracked = t.light + t.heavy;
            for (int k = 0; k < 3; ++k) {
                if (!counts[k]) continue;
                const float more = 10 * std::log10(float(counts[k]) / 6), side = (float(k) - 0.7f) * 90;
                if (rolling) say(k, k == 2 ? kEngineCar : k ? kEngineHeavy : kEngineLight, side, (k == 2 ? -22.0f : k ? -19.0f : -21.0f) + more, pace);
                else if (t.running) say(k, kIdle, side, -29 + more, k == 1 ? 0.95f : 1.2f);
            }
            if (rolling && tracked) say(4, kTracks, 0, -20 + 10 * std::log10(float(tracked) / 10), std::clamp(0.6f + v / 380, 0.7f, 1.45f)), say(5, kTracks, 110, -23 + 10 * std::log10(float(tracked) / 10), std::clamp(0.64f + v / 380, 0.7f, 1.5f));
            if (rolling && tracked && ruined(t.x, t.y)) say(6, kRubble, 0, -21 + 5 * std::log10(float(tracked) / 10), std::clamp(0.7f + v / 500, 0.75f, 1.3f), 30);
            if (rolling && wet > 0.1f) say(7, kMud, 60, -31 + 12 * wet, 0.8f, 30);
            continue;
        }
        if (rolling) switch (t.way) {
            case Troop::Horse: say(0, kHooves, 40, -25 + many, std::clamp(0.75f + v / 700, 0.80f, 1.25f)), say(1, kHooves, -60, -27 + many, std::clamp(0.71f + v / 700, 0.76f, 1.2f)); break;
            case Troop::Cycle: say(0, kMotorcycle, 50, -22 + many, (0.9f + v / 2500) * own), say(1, kMotorcycle, -50, -23 + many, (0.97f + v / 2500) * own); break;
            case Troop::Truck: say(0, kLorries, 40, -21 + many, 0.97f * own), say(1, kLorries, -90, -23 + many, 1.03f * own); break;
            case Troop::Bicycle: say(0, kMarch, 0, -40 + many, 1.1f, 40); break;       // tyres on gravel; nearly nothing
            default: say(0, kMarch, 0, -33 + many, 0.9f + std::min(v, 180.0f) / 600, 40);
        }
        if (rolling && t.carts) say(2, kWagon, -20, -30 + 5 * std::log10(float(t.carts) / 4), std::clamp(0.8f + v / 500, 0.8f, 1.15f), 40);
        // Behind the front some sing, a third of an hour at a time. How many is ours.
        if (rolling && t.length > 0 && !s.g.fought && t.way == Troop::Foot && v > 12 && t.men > 90 && day_ > 0.3f && sky_.rain < 1 && (uint64_t(t.id) * 2654435761u + uint64_t(s.m.minutes / 20) * 40503u) % 97 % 7 == 0) {
            Play p = at(s.g, kSong, t.x + lx * near, t.y + ly * near, -19 + many);
            p.bus = Bus::Voices, p.near = 40, p.gain *= still * (t.ours ? 1.0f : t.known), p.variant = uint8_t(uint64_t(t.id) % 251);
            want(kSongId | (uint64_t(t.id) & 0xffffffffffffull), p), ++stats.singing;
        }
        if (rolling && t.way != Troop::Truck && t.way != Troop::Cycle) {       // what the road is like
            if (deep > 0.1f) say(6, kSnow, 10, -31 + many + 6 * deep, 0.9f + std::min(v, 180.0f) / 700, 40);
            else if (wet > 0.1f) say(6, kMud, 10, -34 + many + 12 * wet, 0.85f + std::min(v, 180.0f) / 600, 40);
        }
        if (!rolling && sky_.rain > 0.2f && !sky_.snowing() && t.men > 40) say(4, kRainCanvas, 20, -30 + 8 * std::log10(sky_.rain), 1, 25);
        if (!rolling && !t.firing && t.men > 40) say(3, kCamp, 0, -21 + 0.5f * many, 1, 40);
        // The kitchen cooks for three meals, and is heard while it does.
        if (const float hour = float(std::fmod(s.m.minutes, 1440.0)) / 60; !rolling && !t.running && !s.g.fought && t.men > 100 && ((hour > 5.3f && hour < 7.2f) || (hour > 11 && hour < 13.3f) || (hour > 17 && hour < 19.3f))) say(5, kKitchen, -30, -23, own, 25);
        if (!s.m.paused && (t.way == Troop::Horse || t.carts) && chance(0.010f)) { Play p = at(s.g, kNeigh, t.x + lx * near, t.y + ly * near, -27); p.rate = 0.88f + 0.25f * u(), p.gain *= heard, p.bus = Bus::Troops; if (level(p) > 0.002f) strike(p, mix); }
    }
}

// The roads behind the front, and those who work there. People are heard softly and seldom: steps, wheels, low talk; nobody's
// misery is made a sound of.
void Director::rear(const Scene& s, const Troop& t, float heard, float near, Mixer& mix) {
    const uint64_t id = kTroopId | (uint64_t(t.id) & 0xffffffffffffull) * 8;
    const uint32_t lot = mixed(uint64_t(t.id));
    const float own = 0.95f + 0.1f * float(lot & 255) / 255, many = 10 * std::log10(std::max(6.0f, float(t.men)) / 100), v = t.pace;
    const bool rolling = v > 5;
    auto say = [&](int slot, Kind k, float side, float db, float rate, float close = 40, Bus bus = Bus::Troops) {
        side = t.length > 0 ? std::clamp(near + side, -t.length / 2, t.length / 2) : side;
        Play p = at(s.g, k, t.x + t.dirX * side, t.y + t.dirY * side, db);
        p.variant = uint8_t(lot + uint32_t(slot)), p.rate = rate, p.near = close, p.gain *= heard, p.bus = bus;
        want(id + uint64_t(slot), p);
    };
    auto once = [&](Kind k, float db, float every) {
        if (s.m.paused || !chance(1 / every)) return;
        Play p = at(s.g, k, t.x + 40 * (u() - 0.5f), t.y + 40 * (u() - 0.5f), db);
        p.gain *= heard, p.bus = Bus::Troops, p.near = 25, p.rate = 0.95f + 0.1f * u();
        if (level(p) > 0.001f) strike(p, mix);
    };
    const float wheels = -28 + 5 * std::log10(std::max(1.0f, float(t.carts)) / 4), roll = std::clamp(0.8f + v / 500, 0.8f, 1.15f);
    switch (t.role) {
    case Troop::People:
        if (rolling) say(0, kPeople, 0, -22 + many, own);
        if (rolling && t.carts) say(2, kWagon, -10, wheels - 3, roll);
        say(4, kMurmur, 5, -29 + many, own, 30, Bus::Voices);
        if (lot % 3 == 0) once(kCow, -24, 150);
        break;
    case Troop::Captives: if (rolling) say(0, kFeet, 0, -20 + many, own); break;
    case Troop::Wounded: if (rolling) say(0, kFeet, 0, -27 + many, 0.92f * own); break;
    case Troop::Guards: if (rolling) say(0, kMarch, 0, -44, own); break;
    case Troop::Medical: case Troop::Supply:
        if (rolling && t.way == Troop::Truck) say(0, kLorries, 0, t.role == Troop::Medical ? -26.0f : -20.0f, (t.role == Troop::Medical ? 1.10f : 0.97f) * own);
        else if (rolling) say(2, kWagon, 0, wheels, roll);
        break;
    case Troop::Dump: say(0, kCrates, 0, -18, own); break;
    case Troop::Railhead: say(0, kCrates, 15, -21, own), say(1, kSteamIdle, -40, -26, own, 50), once(kShunt, -8, 45), once(kSteamWhistle, -22, 240); break;
    case Troop::Staff: once(kTypewriter, -27, 14), once(kTelephone, -27, 170); break;
    default: break;                                             // ground crews are heard by their aircraft; a hospital is quiet
    }
}

// Fires: each by itself close by; further off all those of a square of 250 m together.
void Director::burning(const std::vector<Fire>& fires, bool houses) {
    struct Heap { int64_t key; double x, y, weight; };
    std::vector<Heap> heaps;
    auto blaze = [&](uint64_t id, double x, double y, float weight, float size, float less = 0) {
        Play p;                                                 // weight: metres of front burning, about
        p.kind = houses ? kBlaze : kFire, p.x = float(x), p.y = float(y), p.z = ear_.z * 0.3f, p.variant = uint8_t(id), p.near = houses ? 15 + size / 2 : 12, p.fall = houses ? 1.15f : 1;
        p.gain = gain((houses ? -13 + 5 * std::log10(std::max(0.5f, weight) / 12) : -30 + 10 * std::log10(std::max(0.05f, weight) / 5)) - less), p.rate = std::clamp(std::pow(std::max(1.0f, weight) / 12, -0.2f), 0.7f, 1.2f);
        if (!houses) p.rate = 0.95f + 0.1f * float(id >> 8 & 255) / 255;
        want(kFireId | (houses ? 1ull : 2ull) << 57 | (id & 0xffffffffffffull), p);
    };
    for (const Fire& f : fires) {
        const double d = std::hypot(f.x - double(ear_.x), f.y - double(ear_.y));
        if (f.strong <= 0.02f || d > 6000) continue;
        if (d < 300) { blaze(f.id, f.x, f.y, f.size * f.strong, f.size); continue; }
        const int64_t key = int64_t(std::floor(f.x / 250)) * 100003 + int64_t(std::floor(f.y / 250));
        auto it = std::find_if(heaps.begin(), heaps.end(), [&](const Heap& h) { return h.key == key; });
        if (it == heaps.end()) heaps.push_back({key, 0, 0, 0}), it = heaps.end() - 1;
        const double w = double(f.size * f.strong);
        it->x += f.x * w, it->y += f.y * w, it->weight += w;
    }
    // A village that burns a mile off roared louder than the machine guns at seven hundred metres (measured on 24 December 2026: -34 dB against -38): from further off it stands behind the fighting.
    for (const Heap& h : heaps) blaze(uint64_t(h.key) & 0xffffffffffull, h.x / h.weight, h.y / h.weight, float(h.weight), 120, 7 * smooth(300, 900, float(std::hypot(h.x / h.weight - double(ear_.x), h.y / h.weight - double(ear_.y)))));
}

void Director::fires(const Scene& s) {
    for (const Smoke& f : s.g.now->smokes) {                    // a village: the more of it the deeper the roar
        if (!f.fixed || std::hypot(s.g.x + double(f.x) - double(ear_.x), s.g.y + double(f.y) - double(ear_.y)) > 3000) continue;
        // Near the camera src/physics burns the houses one by one, and they are heard where they burn.
        if (std::any_of(s.m.fires.begin(), s.m.fires.end(), [&](const Fire& o) { return std::hypot(o.x - s.g.x - f.x, o.y - s.g.y - f.y) < f.radius + 60; })) continue;
        const float big = std::clamp(float(f.radius) / 60, 0.4f, 6.0f);
        Play p = at(s.g, kBlaze, float(f.x), float(f.y), -21 + 9 * std::log10(big));
        p.near = 0.6f * float(f.radius) + 15, p.rate = std::clamp(std::pow(big, -0.22f), 0.7f, 1.2f), p.variant = uint8_t(f.x);
        want(kFireId | 1ull << 59 | uint64_t(uint32_t(s.g.key) & 0xffffff) << 34 | uint64_t(uint32_t(f.x) & 0x1ffff) << 17 | (uint32_t(f.y) & 0x1ffff), p);
    }
    if (s.g.fires) { burning(*s.g.fires, false); return; }
    // A tank burns for half an hour or so.
    const auto& h = s.g.now->hulks;
    for (size_t i = h.size() > 200 ? h.size() - 200 : 0; i < h.size(); ++i) {
        if (!h[i].wrecked || s.g.now->tick - h[i].since > 25 + int(i * 7 % 20)) continue;
        const float x = float(h[i].x) / 10, y = float(h[i].y) / 10;
        if (std::hypot(s.g.x + double(x) - double(ear_.x), s.g.y + double(y) - double(ear_.y)) > 1500) continue;
        const Troop* t = size_t(h[i].company) < s.troops.size() ? &s.troops[size_t(h[i].company)] : nullptr;
        if (t && !t->ours && t->known <= 0 && std::none_of(s.troops.begin(), s.troops.end(), [&](const Troop& o) { return o.ours && o.here() && std::hypot(o.x - x, o.y - y) < 700; })) continue;      // as src/units finds the fallen
        Play p = at(s.g, kFire, x, y, -30);
        p.near = 12, p.variant = uint8_t(i);
        want(kFireId | uint64_t(uint32_t(s.g.key)) << 24 | uint32_t(h[i].company) << 12 | uint32_t(h[i].kind) << 10 | (uint32_t(h[i].number) & 1023), p);
    }
}

void Director::trains(const Moment& m) {
    for (const Train& t : m.trains) {
        const float still = 1 - smooth(60, 240, times_);
        Play p;
        const bool rolling = t.pace > 5;
        p.bus = Bus::Troops, p.kind = rolling ? kSteam : kSteamIdle, p.x = float(t.x), p.y = float(t.y), p.z = float(m.camera.ground), p.gain = gain(rolling ? -16 : -28) * still, p.near = 50;
        p.rate = rolling ? std::clamp(0.6f + t.pace / 1200, 0.65f, 1.3f) : 1.0f;
        want(kTrainId | (uint64_t(t.id) & 0xffffffffffffull), p);
    }
}

// ---- Beyond the battle ----------------------------------------------------------------------------------------
// Batteries over the horizon, from wherever the war is being fought.
void Director::front(const Moment& m, Mixer& mix) {
    const float high = 1 / (1 + float(m.camera.dist * m.camera.dist / (2.5e5 * 2.5e5)));
    struct Side { double x = 0, y = 0; float loud = 0, d = 0; } sides[8];       // by eighths of the horizon
    for (const Front& f : m.fronts) {
        const double dx = f.x - m.camera.x, dy = f.y - m.camera.y;
        const float d = float(std::hypot(dx, dy) / 1000);
        if (d > 120) continue;                                  // too far even for howitzers
        bool heard = false;                                     // its battle is near enough to be on the list
        for (const Ground& g : m.grounds) if (g.fought && g.now) { const double w = g.now->ground.w * g.now->ground.cell, h = g.now->ground.h * g.now->ground.cell; heard |= f.x > g.x - 6000 && f.y > g.y - 6000 && f.x < g.x + w + 6000 && f.y < g.y + h + 6000; }
        if (heard) continue;
        if (d < 11) {                                           // fought by the hour: nobody knows who fires where, but one hears it
            if (!chance(std::min(1.0f, f.weight) * (0.3f + 0.7f * day_) * std::min(3.0f, std::pow(times_, 0.25f)) / 5)) continue;
            Play p;
            const float which = u();
            p.kind = d < 4.5f && which < 0.3f ? kCrackle : which < 0.55f ? kGun75Far : which < 0.75f ? kGun105Far : kBurstFar, p.variant = uint8_t(u() * 251);
            p.x = float(f.x + 5000 * double(u() - 0.5f)), p.y = float(f.y + 5000 * double(u() - 0.5f)), p.z = float(m.camera.ground), p.near = 2500, p.fall = 0.85f, p.gain = gain(p.kind == kCrackle ? -4.0f : 1.0f), p.rate = 0.9f + 0.2f * u(), p.hurry = std::max(1.0f, times_ / 3);
            if (level(p) > 0.0008f) strike(p, mix);
            continue;
        }
        Side& s = sides[int(std::floor((std::atan2(dy, dx) / 6.283185307 + 1.0625) * 8)) % 8];
        const float l = f.weight * std::pow(15 / std::max(d, 12.0f), 1.7f);
        s.x += dx * double(l), s.y += dy * double(l), s.d += d * l, s.loud += l;
    }
    for (const Side& s : sides) {
        if (s.loud <= 0) continue;
        const float d = s.d / s.loud, weight = std::min(2.0f, s.loud * std::pow(std::max(d, 12.0f) / 15, 1.7f));
        if (!chance(std::min(1.5f, weight) * (0.35f + 0.65f * day_) * std::min(3.0f, std::pow(times_, 0.25f)) / 9)) continue;
        const float dx = float(s.x), dy = float(s.y), l = std::max(1.0f, std::hypot(dx, dy));
        Play p;
        p.kind = kThunder, p.variant = uint8_t(u() * 251), p.placed = false, p.rate = 0.85f + 0.3f * u();
        p.x = std::clamp((dx * std::cos(ear_.yaw) - dy * std::sin(ear_.yaw)) / l * 0.8f + 0.2f * (u() - 0.5f), -1.0f, 1.0f);
        p.gain = gain(-21 - 17 * std::log10(std::max(d, 12.0f) / 15) + 5 * std::log10(std::max(1.0f, weight)) - 7 * u()) * high;
        if (p.gain > 0.001f) strike(p, mix);
    }
}

// Bombers going over, high up and never drawn, on their way elsewhere. When and how often is ours.
void Director::aircraft(const Moment& m) {
    const bool war = m.minutes - m.begins > 285 && m.minutes - m.begins < 20 * 1440.0 && m.camera.dist < 9000 && day_ > 0.5f && !m.grounds.empty() && weather_.flying;
    if (!wingUp_) {
        if (real_ < wing_ || !war) return;
        float a = 1.2f + 0.8f * u();                            // eastwards, more or less
        wingDx_ = std::sin(a), wingDy_ = std::cos(a);
        float off = 3000 * (u() - 0.5f);
        wingX_ = ear_.x - wingDx_ * 13000 - wingDy_ * off, wingY_ = ear_.y - wingDy_ * 13000 + wingDx_ * off, wingUp_ = true;
    }
    wingX_ += wingDx_ * 95 * dt_, wingY_ += wingDy_ * 95 * dt_;     // 340 km/h
    Play p;
    p.kind = kBomber, p.bus = Bus::Ambience, p.x = wingX_, p.y = wingY_, p.z = ear_.z + 2800, p.late = false, p.near = 500;
    float dx = p.x - ear_.x, dy = p.y - ear_.y, d = distance(p);
    if (d > 16000 || m.camera.dist > 12000) { wingUp_ = false, wing_ = real_ + 110 + 200 * double(u()); return; }
    p.rate = kSpeed / (kSpeed + 95 * (dx * wingDx_ + dy * wingDy_) / d), p.gain = gain(3);        // Doppler
    want(kWingId, p);
}

// ---- The land below -------------------------------------------------------------------------------------------
void Director::ambient(uint32_t id, Kind k, float db, float share) {
    if (share < 0.02f || !bank_.ready() || bank_.of(k).empty()) return;
    float g = gain(db + kLand) * std::min(1.0f, share) / std::max(0.01f, bank_.of(k)[0].rms);
    if (g * bank_.of(k)[0].rms < 0.0003f) return;
    for (int side = 0; side < 2; ++side) {                      // the same loop at two places in it: wide, and never twice alike
        Play p;
        p.kind = k, p.bus = Bus::Ambience, p.placed = false, p.x = side ? 0.85f : -0.85f, p.gain = g, p.rate = side ? 1.0f : 0.983f;
        wanted_.push_back({kAmbientId + id * 2 + uint32_t(side), p, 1});
    }
}
void Director::call(Kind k, float db, float rate, Mixer& mix) {
    if (!chance(rate)) return;
    Play p;
    float away = u();
    p.kind = k, p.variant = uint8_t(u() * 251), p.bus = Bus::Ambience, p.placed = false, p.x = 2 * u() - 1, p.gain = gain(db + kLand - 16 * away), p.rate = 0.94f + 0.12f * u();
    strike(p, mix);
}
void Director::ambience(const Moment& m, Mixer& mix) {
    const float dist = float(m.camera.dist), low = 1 / (1 + std::pow(dist / 1500, 1.5f)), day = day_, high = smooth(3.4f, 4.7f, std::log10(dist));
    const Land& g = m.land;
    const float t = float(std::fmod(real_, 3600.0));
    const float gust = std::exp(0.45f * (std::sin(t * 0.21f) + 0.7f * std::sin(t * 0.083f + 1) + 0.5f * std::sin(t * 0.47f + 2)));
    // With the real weather at hand its wind, else the battle's. 3 m/s is a common day and sounds as it always did.
    const float speed = std::hypot(sky_.windX, sky_.windY), blow = sure_ ? std::clamp(0.45f + 0.18f * speed, 0.5f, 3.2f) : std::clamp(0.7f + std::hypot(float(weather_.windX), float(weather_.windY)) / 500, 0.7f, 2.2f);
    const float storm = 20 * std::log10(std::max(1.0f, blow)), white = smooth(1, 8, sky_.snow), rain = sky_.snowing() ? 0 : sky_.rain, dry = 1 - smooth(0.05f, 0.8f, rain);
    const float hour = float(std::fmod(m.minutes, 1440.0)) / 60, calm = std::exp(-fear_ * 1.2f);        // creatures fall silent under fire
    // Who sings in which month: months run from 1 to 13, so that 9 is the beginning of September.
    const float month = map::Weather::month(m.minutes / 60), summer = smooth(6.5f, 7.6f, month) * (1 - smooth(9.7f, 10.8f, month)), spring = smooth(2.6f, 4.0f, month) * (1 - smooth(6.4f, 7.4f, month)), warm = sure_ ? smooth(10, 16, sky_.celsius) : 1;
    const float bugs = summer * warm * dry * (1 - white), birds = (0.3f + 0.7f * smooth(2.4f, 3.4f, month) * (1 - smooth(10.0f, 11.2f, month)) + 1.8f * spring) * (0.3f + 0.7f * dry);
    ambient(0, kWindField, -45 + storm, low * gust * blow * (0.35f + 0.65f * std::min(1.0f, g.field + 0.5f * g.sea)));
    ambient(1, kWindTrees, -42 + storm, low * gust * blow * g.wood * (0.6f + 0.4f * day) * (month > 11.2f || month < 4.4f ? 0.7f : 1.0f));      // bare woods whisper less
    ambient(2, kWindHigh, -43 - 5 * smooth(5, 6.5f, std::log10(dist)), high * (0.8f + 0.2f * gust));
    ambient(3, kGrasshoppers, -50, low * low * bugs * g.field * day * smooth(8, 11, hour) * std::max(0.3f, calm));
    ambient(4, kCrickets, -45, low * low * bugs * (1 - day) * std::min(1.0f, g.field + g.village + 0.4f * g.wood) * calm);
    ambient(5, kSea, -43 + 7 * smooth(0, 0.25f, 1 - g.sea), std::sqrt(low) * std::min(1.0f, g.sea * 1.6f));      // surf where there is a shore, a swell where there is none
    ambient(6, kWater, -47, low * low * std::min(1.0f, 3 * g.water) * (sky_.ice > 3 ? 0.0f : 1.0f));
    if (!m.siege) ambient(10, kCity, -39, std::sqrt(low) * m.town * (0.12f + 0.88f * smooth(4.8f, 7, hour) * (1 - smooth(20, 23, hour))));
    if (rain > 0.05f) {
        const float wet = 9 * std::log10(std::min(rain, 12.0f));
        ambient(7, kRainGrass, -38 + wet, low * std::min(1.0f, g.field + g.sea + g.water)), ambient(8, kRainLeaves, -36 + wet, low * g.wood), ambient(9, kRainRoof, -36 + wet, low * std::min(1.0f, 2 * g.village));
    }

    const float near = low * low * calm;
    if (near < 0.05f) return;
    const float k = 20 * std::log10(near), dawn = birds * (1 + 2 * (sure_ ? (hour < 12 ? smooth(-0.16f, -0.05f, sky_.sun) * (1 - smooth(0.2f, 0.4f, sky_.sun)) : 0.0f) : smooth(4.4f, 5.2f, hour) * (1 - smooth(6.5f, 8, hour)))), awake = smooth(0.1f, 0.5f, day);
    // September is a quiet month for birds: robins, tits calling, rooks and pigeons; larks only on fine mornings.
    call(kRobin, -30 + k, awake * dawn * (0.06f * g.wood + 0.03f * g.village), mix), call(kTit, -31 + k, awake * dawn * (0.05f * g.wood + 0.02f * g.village), mix);
    call(kLark, -34 + k, awake * g.field * (0.012f + 0.05f * spring) * dawn * (1 - white), mix), call(kCrow, -30 + k, awake * (0.022f * g.field + 0.012f * g.wood), mix);
    call(kPigeon, -32 + k, awake * dawn * (0.018f * g.wood + 0.01f * g.village), mix), call(kOwl, -31 + k, (1 - awake) * 0.03f * (g.wood + 0.2f * g.village), mix);
    call(kGull, -33 + k, awake * std::min(1.0f, 3 * g.sea) * std::min(1.0f, 4 * (1 - g.sea)) * 0.09f, mix);        // where there is land as well
    if (!m.siege) call(kTram, -35 + k, m.town * smooth(5, 6, hour) * (1 - smooth(22.5f, 23.5f, hour)) * 0.035f, mix);
    call(kDog, -33 + k, std::min(1.0f, 3 * g.village) * 0.03f, mix), call(kHen, -34 + k, awake * std::min(1.0f, 3 * g.village) * 0.05f, mix);
    call(kRooster, -31 + k, std::min(1.0f, 3 * g.village) * (0.006f + 0.07f * smooth(3.8f, 4.5f, hour) * (1 - smooth(6.5f, 8, hour))), mix);
    // The Angelus at six, noon and six, if anybody is left to ring it.
    if (g.village > 0.08f && !m.siege && minutes_ >= 0 && m.minutes > minutes_ && fear_ < 0.05f)
        for (double at : {360.0, 720.0, 1080.0}) if (std::fmod(minutes_, 1440.0) < at && std::fmod(m.minutes, 1440.0) >= at) {
            Play p;
            p.kind = kBell, p.bus = Bus::Ambience, p.placed = false, p.x = 0.6f * u() - 0.3f, p.gain = gain(-32 + kLand + k);
            strike(p, mix);
        }
}
}  // namespace sound
