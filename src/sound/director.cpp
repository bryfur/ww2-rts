#include "director.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace sound {
namespace {
using namespace sim;
float gain(float db) { return std::pow(10.0f, db / 20); }
float smooth(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return t * t * (3 - 2 * t); }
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

// Where the front was loud beyond our own battle on the first days, for the thunder over the horizon. Places and dates
// from the usual accounts of the campaign; how loud each is, is ours. The campaign should feed this one day.
struct Front { double lon, lat, from, until; float weight; double x = 0, y = 0; };      // minutes since midnight of 1 September
Front fronts[] = {
    {18.67, 54.41, 287, 7 * 1440 + 600, 0.7f},                  // Westerplatte, from 04:47
    {17.56, 53.70, 285, 2 * 1440, 0.7f},                        // Chojnice and the Tuchola forest
    {20.38, 53.13, 300, 4 * 1440, 1.0f},                        // Mlawa
    {18.92, 50.97, 300, 1440 + 600, 1.0f},                      // Mokra
    {18.90, 50.80, 300, 2 * 1440 + 900, 0.8f},                  // west of Czestochowa
    {18.90, 50.10, 300, 2 * 1440, 0.8f},                        // Pszczyna and Mikolow
    {19.10, 49.60, 300, 2 * 1440, 0.5f},                        // Wegierska Gorka
    {19.85, 49.62, 300, 2 * 1440, 0.6f},                        // Jordanow
};
constexpr float kLand = 5;                                      // decibels added to everything the land does
enum : uint32_t { kAmbientId = 0x40000000u, kCellId = 0x20000000u, kWingId = 0x10000000u, kFireId = 0x08000000u, kPlaneId = 0x04000000u };
}  // namespace

float Director::u() {
    dice_ += 0x9e3779b97f4a7c15ull;
    uint64_t v = dice_;
    v ^= v >> 30, v *= 0xbf58476d1ce4e5b9ull, v ^= v >> 27, v *= 0x94d049bb133111ebull, v ^= v >> 31;
    return float(v >> 40) / 16777216.0f;
}
float Director::distance(const Play& p) const { float x = p.x - ear_.x, y = p.y - ear_.y, z = p.z - ear_.z; return std::sqrt(x * x + y * y + z * z); }
float Director::level(const Play& p) const { return p.gain * std::pow(100 / std::max(distance(p), p.near), p.fall); }

Play Director::at(const Moment& m, Kind k, float x, float y, float db, float fall) {
    Play p;
    const Ground& g = m.now->ground;
    int cx = int(x) / g.cell, cy = int(y) / g.cell;
    p.kind = k, p.variant = uint8_t(u() * 251), p.gain = gain(db), p.fall = fall;
    p.x = float(m.sceneX) + x, p.y = float(m.sceneY) + y, p.z = g.inside(cx, cy) && x >= 0 && y >= 0 ? float(g.height[g.at(cx, cy)]) / 10 + 1.5f : 0;
    return p;
}
void Director::want(uint32_t id, const Play& p) {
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
    day_ = daylight(m.minutes, m.now ? m.now->weather : Weather{});
    wanted_.clear();
    if (!m.paused) fear_ *= std::exp(-dt_ / 20), rate_ *= std::exp(-dt_ / 0.5f);
    if (m.now && m.before) {
        if (!m.paused) battle(m, mix);
        moving(m, mix), fires(m);
    }
    if (!m.paused) front(m, mix);
    aircraft(m, mix), ambience(m, mix);

    // Say every wanted loop again, the loudest first, and take leave of the others once.
    std::sort(wanted_.begin(), wanted_.end(), [](const Wanted& a, const Wanted& b) { return a.level != b.level ? a.level > b.level : a.id < b.id; });
    if (wanted_.size() > 44) wanted_.resize(44);
    for (uint32_t id : on_) if (std::none_of(wanted_.begin(), wanted_.end(), [&](const Wanted& w) { return w.id == id; })) {
        Play p;
        p.kind = kSounds, p.gain = 0;
        mix.loop(id, p);
    }
    on_.clear();
    for (const Wanted& w : wanted_) mix.loop(w.id, w.play), on_.push_back(w.id);
    minutes_ = m.minutes;
}

// ---- Fire -----------------------------------------------------------------------------------------------------
void Director::shoot(const Shot& s, float after, const Moment& m, Mixer& mix) {
    const Voicing& v = voicing[size_t(s.arm)];
    Play p = at(m, v.close, s.x, s.y, v.db, v.fall);
    const float d = distance(p);
    if (small(s.arm)) {
        if (d > 3200) return;
        // Beyond a few hundred metres single shots run together: fewer of them, and the crackle below for the rest.
        float keep = std::min(1.0f, std::pow(650 / std::max(d, 1.0f), 1.4f)) * std::min(1.0f, 60 / std::max(rate_, 1.0f));
        if (u() > keep) return;
        rate_ += 2;                                             // decays with half a second: twice the number a second
    }
    p.after = after, p.rate = v.rate * (0.96f + 0.08f * s.chance);
    // Bursts are recorded by length: take the nearest.
    if (s.arm >= Arm::Mg34 && s.arm <= Arm::Hotchkiss) {
        static const int lengths[5][4] = {{5, 7, 9, 13}, {3, 4, 6, 8}, {6, 9, 12, 18}, {2, 3, 4, 6}, {4, 6, 8, 10}};
        const int* l = lengths[int(s.arm) - int(Arm::Mg34)];
        p.variant = 0;
        while (p.variant < 3 && l[p.variant] < s.rounds) ++p.variant;
        p.rate = 0.97f + 0.06f * s.chance;                      // a gun's rate of fire is its signature
    } else if (s.arm == Arm::Gun20) p.variant = uint8_t(s.rounds - 1), p.rate = 1;
    if (v.far != v.close) {
        float k = smooth(v.closeTo, v.farFrom, d), g = p.gain;
        Play f = p;
        f.kind = v.far, f.gain = g * std::sin(k * 1.5708f) * (small(s.arm) ? 1.6f : 0.85f), p.gain = g * std::cos(k * 1.5708f);
        if (f.gain > g * 0.05f) mix.play(f);
    }
    if (p.gain > gain(v.db) * 0.05f) mix.play(p);
    fear_ += level(p) * 0.5f;

    // Bullets passing the ear crack before the gun is heard; they were faster than their own sound.
    if (small(s.arm)) {
        float ex = ear_.x - float(m.sceneX), ey = ear_.y - float(m.sceneY), dx = s.tx - s.x, dy = s.ty - s.y, l = std::max(1.0f, std::hypot(dx, dy));
        float along = ((ex - s.x) * dx + (ey - s.y) * dy) / l, off = std::fabs((ex - s.x) * dy - (ey - s.y) * dx) / l;
        if (along > 60 && along < l + 60 && off < 160 && u() < 0.5f) {
            Play c = at(m, u() < 0.05f ? kRicochet : kSnap, s.x + dx / l * std::min(along, l), s.y + dy / l * std::min(along, l), -22);
            c.after = after + along / 700, c.rate = 0.85f + 0.3f * u();
            mix.play(c);
            for (int k = 1; k < std::min<int>(s.rounds, 6); ++k) c.after += 0.075f, c.variant++, mix.play(c);
        }
    }
}

void Director::land(const Shot& s, float after, const Moment& m, Mixer& mix, float louder, float rate) {
    const Voicing& v = voicing[size_t(s.arm)];
    if (s.smoke) {                                              // opens with a dull pop
        Play p = at(m, kMortar, s.tx, s.ty, -18);
        p.after = after, mix.play(p);
        return;
    }
    Play p = at(m, v.burst, s.tx, s.ty, v.burstDb + louder, 0.86f);
    p.after = after, p.rate = (0.92f + 0.16f * s.chance) * rate;
    float d = distance(p);
    if (s.armour) {
        if (d < 1200 && u() < 0.35f) { Play c = p; c.kind = kClang, c.gain = gain(-14), c.fall = 1, mix.play(c); }
        if (s.arm != Arm::Gun75 && s.arm != Arm::Gun75Short) return;        // solid shot does not burst
    }
    if (v.burstDb > -10) {
        float k = smooth(450, 1500, d);
        Play f = p;
        f.kind = kBurstFar, f.gain = p.gain * std::sin(k * 1.5708f), p.gain *= std::cos(k * 1.5708f);
        if (k > 0.05f) mix.play(f);
        if (k > 0.95f) return;
    }
    mix.play(p), fear_ += level(p);
}

// Each aircraft as it is drawn: its engine, its siren on the way down, its bombs.
void Director::raiding(const Moment& m, double minute, Mixer& mix) {
    if (!m.reel) reel_.run(minute * 60, double(times_));
    const app::Reel& reel = m.reel ? *m.reel : reel_;
    for (const Raid& r : m.raids ? *m.raids : raids_) {
        const Point c = r.aim(reel);
        for (int k = 0; k < r.aircraft; ++k) {
            const float t = r.since(k, reel);
            if (t < kComes || t > kGone) continue;
            auto it = std::find_if(planes_.begin(), planes_.end(), [&](const Heard& p) { return p.tick == r.tick && p.px == r.px && p.plane == k; });
            if (it == planes_.end()) planes_.push_back({r.tick, r.px, k, t > -6, t > 0.5f, t}), it = planes_.end() - 1;
            const Point g = r.target(k);
            const Plane q = planeAt(t, r.state != Raid::Nothing), next = planeAt(t + 0.1f, r.state != Raid::Nothing);
            const float cd = std::cos(r.dir), sd = std::sin(r.dir), x = c.x + g.x, y = c.y + g.y;
            Play p = at(m, kBomber, x + cd * q.ahead, y + sd * q.ahead, -7, 1.1f);
            p.z += q.up, p.near = 90, p.variant = 0, p.gain *= r.there(k, reel);
            const float d = distance(p), dx = (p.x - ear_.x) / d, dy = (p.y - ear_.y) / d, dz = (p.z - ear_.z) / d;
            const float away = ((next.ahead - q.ahead) * (cd * dx + sd * dy) + (next.up - q.up) * dz) * 10;       // metres a second
            p.rate = (1.25f + 0.05f * float(k % 4)) * kSpeed / (kSpeed + std::clamp(away, -160.0f, 160.0f));       // one engine, not two; and Doppler
            if (!m.paused) want(kPlaneId + (uint32_t(r.tick) % 256) * 64 + uint32_t(k), p);
            if (r.state == Raid::Hits && !it->dive && t >= -8.2f) {            // the siren lasts until the bombs hit
                it->dive = true;
                Play s = at(m, kDive, x + cd * -130, y + sd * -130, 0, 0.9f);
                s.z += 380, s.near = 80, s.rate = 0.95f + 0.1f * u();
                mix.play(s);
            }
            if (r.state == Raid::Hits && !it->bombs && t >= 0) {
                it->bombs = true;
                Shot b{};
                b.arm = Arm::Gun105, b.tx = x, b.ty = y, b.chance = u();
                land(b, 0, m, mix, 5, 0.8f);
            }
        }
    }
    std::erase_if(planes_, [&](const Heard& p) { return minute - p.tick > 60 || minute < p.tick - 60; });
}

void Director::battle(const Moment& m, Mixer& mix) {
    // A beat or a minute lies between the two, whatever the pace asks for.
    const int from = m.before->seconds(), until = m.now->seconds();
    const double t1 = from + double(m.between) * (until - from);
    if (battle_ != m.now && (until_ > until || !battle_)) plan_.clear(), flying_.clear(), cells_.clear(), raids_.clear(), planes_.clear(), next_ = 0, until_ = -1, time_ = t1;
    battle_ = m.now;
    double t0 = time_;
    if (t1 < t0 || t1 - t0 > 240) t0 = t1;                      // another battle, or time was skipped
    time_ = t1;
    // Faster than real time only some of the shots are played, so that the ear is not buried; the rumble grows instead.
    const float keep = share(double(times_));
    auto due = [&](double t) { return float(std::max(0.0, t - t0) / double(times_)); };
    auto playUntil = [&](double minute, double t) {
        for (; next_ < plan_.size() && minute + double(plan_[next_].at) <= t; ++next_) {
            const Shot& s = plan_[next_];
            double when = minute + double(s.at);
            if (when < t0 - 1 || s.chance >= keep) continue;
            shoot(s, due(when), m, mix);
            if (!small(s.arm)) flying_.push_back({when + double(s.flight), s, false});
        }
    };
    if (until_ != until) {
        if (until_ >= 0) playUntil(from_, until_);              // the end of the one before
        until_ = until, from_ = from, plan_.clear(), next_ = 0;
        const float span = float(std::max(1, until - from));
        if (m.shots) plan_ = *m.shots;
        else for (size_t i = 0; i < m.now->companies.size(); ++i) fire(*m.before, *m.now, int(i), plan_);
        if (!m.raids) follow(raids_, *m.before, *m.now);
        std::sort(plan_.begin(), plan_.end(), [](const Shot& a, const Shot& b) { return a.at != b.at ? a.at < b.at : a.company != b.company ? a.company < b.company : a.chance < b.chance; });
        // Where it is loud, by squares of 3 km: the rumble comes from there.
        for (Cell& c : cells_) c.weight = 0, c.ax = c.ay = 0;
        auto count = [&](float x, float y, float w) {
            int cx = int(std::floor(x / 3000)), cy = int(std::floor(y / 3000));
            auto it = std::find_if(cells_.begin(), cells_.end(), [&](const Cell& c) { return c.x == cx && c.y == cy; });
            if (it == cells_.end()) { if (cells_.size() >= 40) return; cells_.push_back({cx, cy, 0, 0, 0, 0, true}), it = cells_.end() - 1; }
            it->ax += x * w, it->ay += y * w, it->weight += w * 60 / span;       // rounds a minute
        };
        for (const Shot& s : plan_) {
            const float w = s.arm == Arm::Gun105 ? 1 : s.arm >= Arm::Gun75Short ? 0.7f : s.arm == Arm::Mortar ? 0.3f : s.arm == Arm::Gun37 ? 0.2f : s.arm == Arm::Gun20 ? 0.05f : 0.004f;
            count(s.x, s.y, w);
            if (w >= 0.3f) count(s.tx, s.ty, w);
        }
        for (Cell& c : cells_) if (c.weight > 0) c.ax /= c.weight * span / 60, c.ay /= c.weight * span / 60;
        // Vehicles lost in this time.
        for (size_t i = 0; i < m.now->companies.size() && i < m.before->companies.size(); ++i) {
            const Company &c = m.now->companies[i], &o = m.before->companies[i];
            int wrecked = 0, broken = 0;
            for (int k = 0; k < kKinds; ++k) wrecked += std::max(0, c.wrecked[k] - o.wrecked[k]), broken += std::max(0, c.broken[k] - o.broken[k]);
            for (int k = 0; k < wrecked + broken; ++k) {
                Play p = at(m, k < wrecked ? kWreck : kClang, float(c.x) / 10 + 260 * (u() - 0.5f), float(c.y) / 10 + 260 * (u() - 0.5f), k < wrecked ? 2 : -12, k < wrecked ? 0.88f : 1);
                p.after = span * u() / times_;
                mix.play(p);
            }
            const char* type = types[c.type].name;
            if (const int lost = o.men - c.men; lost > 0 && u() < 0.12f * float(lost) && (std::strstr(type, "uhlan") || std::strstr(type, "cavalry") || std::strstr(type, "horse"))) {
                Play p = at(m, kNeigh, float(c.x) / 10, float(c.y) / 10, -20);
                p.after = span * u() / times_, p.rate = 0.9f + 0.2f * u();
                mix.play(p);
            }
        }
    }
    playUntil(from_, t1);
    raiding(m, t1 / 60, mix);

    for (size_t i = 0; i < flying_.size();) {
        Impact& f = flying_[i];
        const double lead = 1.88 * double(times_);              // a shell coming in is heard for its last two seconds
        if (!f.whistled && f.due - t1 < lead) {
            f.whistled = true;
            Play w = at(m, kWhistle, f.shot.tx, f.shot.ty, -15);
            if (distance(w) < 700 && times_ < 12 && f.shot.arm >= Arm::Gun75 && f.due - t0 > lead * 0.8) {
                w.near = 40, w.after = due(f.due - lead), w.rate = 0.9f + 0.2f * f.shot.chance;
                mix.play(w);
            }
        }
        if (f.due <= t1) { land(f.shot, due(f.due), m, mix), flying_[i] = flying_.back(), flying_.pop_back(); }
        else ++i;
    }

    // The rattle of whole companies, from half a kilometre outwards, and nearer when time runs fast.
    for (size_t i = 0; i < m.now->companies.size() && i < m.before->companies.size(); ++i) {
        const Company& c = m.now->companies[i];
        if (!c.fired || types[c.type].branch == Branch::Artillery || (c.men < 20 && !c.vehiclesRunning())) continue;
        if (!chance(0.34f * (1 - 0.6f * float(c.suppression) / 1000))) continue;
        Play p = at(m, kCrackle, float(c.x) / 10, float(c.y) / 10, -7);
        float d = distance(p);
        if (d > 4000) continue;
        p.gain *= std::max(smooth(500, 1500, d), 0.7f * smooth(6, 40, times_)), p.rate = 0.88f + 0.24f * u(), p.near = 150;
        if (level(p) > 0.0008f) mix.play(p);
    }
    for (size_t i = 0; i < cells_.size(); ++i) {
        Cell& c = cells_[i];
        c.shown += (c.weight - c.shown) * (1 - std::exp(-dt_ / 1.5f));
        if (c.shown < 0.05f) continue;
        // One loop stands for about sixty rounds a minute; the ear hears ten times as much as twice as loud.
        float db = -4 + 7 * std::log10(c.shown / 60) - 13 * (1 - smooth(0, 1.6f, std::log10(std::max(1.0f, times_))));
        // From very high up the fighting is still to be made out below, though nobody could hear it there.
        db += 20 * smooth(3.9f, 4.7f, std::log10(float(m.camera.dist))) - 30 * smooth(5.2f, 6.2f, std::log10(float(m.camera.dist)));
        Play p = at(m, kBarrage, c.ax, c.ay, db, 0.72f);
        p.near = 700, p.variant = 0, p.rate = 0.94f + 0.03f * float(i % 5);
        want(kCellId + uint32_t(i), p);
    }
}

// ---- Engines, hooves, boots -----------------------------------------------------------------------------------
void Director::moving(const Moment& m, Mixer& mix) {
    for (size_t i = 0; i < m.now->companies.size() && i < m.before->companies.size(); ++i) {
        const Company &c = m.now->companies[i], &o = m.before->companies[i];
        if (c.gone()) continue;
        const CompanyType& ty = types[c.type];
        float mx = float(c.x - o.x) / 10, my = float(c.y - o.y) / 10, v = std::hypot(mx, my) * 60 / float(std::max(1, m.now->seconds() - m.before->seconds()));          // metres a minute
        if (v > 1500) continue;
        float x = float(o.x) / 10 + mx * m.between, y = float(o.y) / 10 + my * m.between;
        if (i < m.drawn.size()) x = float(m.drawn[i][0] - m.sceneX), y = float(m.drawn[i][1] - m.sceneY);        // a column on the road is not where the battle has its middle
        const float sx = -float(c.faceY) / 1000, sy = float(c.faceX) / 1000;                       // along the front
        const uint32_t id = uint32_t(i) * 8 + 1;
        { Play p = at(m, kTracks, x, y, 0); if (distance(p) > 3500) continue; }
        auto say = [&](int slot, Kind k, float side, float db, float rate, float near = 60) {
            Play p = at(m, k, x + sx * side, y + sy * side, db);
            p.variant = uint8_t(i + size_t(slot)), p.rate = rate, p.near = near;
            want(id + uint32_t(slot), p);
        };
        const bool rolling = v > 5;
        if (ty.branch == Branch::Train) {
            say(0, rolling ? kSteam : kSteamIdle, 0, rolling ? -14 : -26, rolling ? std::clamp(v / 420, 0.65f, 1.3f) : 1.0f);
            if (!m.paused && rolling && chance(0.012f)) { Play p = at(m, kSteamWhistle, x, y, -14); mix.play(p); }
            continue;
        }
        if (c.vehiclesRunning() > 0) {
            float pace = 0.86f + 0.22f * std::clamp(v / 300, 0.0f, 1.0f);
            bool near = c.fired || c.moving || o.moving;
            int slot = 0, tracked = 0;
            for (int k = 0; k < kKinds; ++k) {
                if (ty.vehicles[k].vehicle < 0 || c.running[k] <= 0) continue;
                const char* n = vehicles[ty.vehicles[k].vehicle].name;
                bool heavy = std::strstr(n, "Panzer II") || std::strstr(n, "Panzer IV"), car = std::strstr(n, "car") != nullptr;
                float more = 10 * std::log10(float(c.running[k]) / 6);
                if (!car) tracked += c.running[k];
                float side = (float(k) - 0.7f) * 90;
                if (rolling) say(slot++, car ? kEngineCar : heavy ? kEngineHeavy : kEngineLight, side, (car ? -22.0f : heavy ? -19.0f : -21.0f) + more, pace * (std::strstr(n, "TK") ? 1.18f : 1.0f));
                else if (near) say(slot++, kIdle, side, -29 + more, heavy ? 0.95f : 1.2f);
            }
            if (rolling && tracked) say(4, kTracks, 0, -20 + 10 * std::log10(float(tracked) / 10), std::clamp(0.6f + v / 380, 0.7f, 1.45f)), say(5, kTracks, 110, -23 + 10 * std::log10(float(tracked) / 10), std::clamp(0.64f + v / 380, 0.7f, 1.5f));
            continue;
        }
        const bool horse = std::strstr(ty.name, "uhlan") || std::strstr(ty.name, "cavalry") || std::strstr(ty.name, "horse");
        if (rolling) {
            // Fast means mounted; near the enemy everybody is on foot.
            if (v > 80 && horse) say(0, kHooves, 40, -25, std::clamp(0.75f + v / 700, 0.85f, 1.25f)), say(1, kHooves, -60, -27, std::clamp(0.71f + v / 700, 0.8f, 1.2f));
            else if (v > 110 && std::strstr(ty.name, "motorcycle")) say(0, kMotorcycle, 50, -22, 0.9f + v / 2500), say(1, kMotorcycle, -50, -23, 0.97f + v / 2500);
            else if (v > 110) say(0, kEngineCar, 40, -24, 0.74f), say(1, kEngineCar, -70, -26, 0.80f);
            else say(0, kMarch, 0, -33, 0.9f + v / 600, 40);
        }
        if (!m.paused && horse && chance(0.010f)) { Play p = at(m, kNeigh, x, y, -27); p.rate = 0.88f + 0.25f * u(); if (level(p) > 0.002f) mix.play(p); }
    }
}

void Director::fires(const Moment& m) {                         // a tank burns for half an hour or so
    const auto& h = m.now->hulks;
    for (size_t i = h.size() > 60 ? h.size() - 60 : 0; i < h.size(); ++i) {
        if (!h[i].wrecked || m.now->tick - h[i].since > 25 + int(i * 7 % 20)) continue;
        Play p = at(m, kFire, float(h[i].x) / 10, float(h[i].y) / 10, -30);
        p.near = 12, p.variant = uint8_t(i);
        want(kFireId + uint32_t(h[i].company) * 64 + uint32_t(h[i].kind) * 21 + uint32_t(h[i].number) % 21, p);
    }
}

// ---- Beyond the battle ----------------------------------------------------------------------------------------
void Director::front(const Moment& m, Mixer& mix) {
    if (!fronts[0].x) for (Front& f : fronts) map::project(f.lon, f.lat, f.x, f.y);
    const float high = 1 / (1 + float(m.camera.dist * m.camera.dist / (2.5e5 * 2.5e5)));
    for (const Front& f : fronts) {
        if (m.minutes < f.from || m.minutes > f.until) continue;
        float dx = float(f.x - m.camera.x), dy = float(f.y - m.camera.y), d = std::hypot(dx, dy) / 1000;
        if (d < 11 || d > 120) continue;                        // near: the battle itself; far: too far even for howitzers
        if (!chance(f.weight * (0.35f + 0.65f * day_) * std::min(3.0f, std::pow(times_, 0.25f)) / 9)) continue;
        Play p;
        p.kind = kThunder, p.variant = uint8_t(u() * 251), p.placed = false, p.rate = 0.85f + 0.3f * u();
        p.x = std::clamp((dx * std::cos(ear_.yaw) - dy * std::sin(ear_.yaw)) / (d * 1000) * 0.8f + 0.2f * (u() - 0.5f), -1.0f, 1.0f);
        p.gain = gain(-21 - 17 * std::log10(std::max(d, 12.0f) / 15) - 7 * u()) * high;
        if (p.gain > 0.001f) mix.play(p);
    }
}

// Bombers going over, high up and never drawn, on their way elsewhere. When and how often is ours.
void Director::aircraft(const Moment& m, Mixer&) {
    const bool war = m.minutes > 285 && m.minutes < 20 * 1440.0 && m.camera.dist < 9000 && day_ > 0.5f && m.now && m.now->weather.flying;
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
    mix.play(p);
}
void Director::ambience(const Moment& m, Mixer& mix) {
    const float dist = float(m.camera.dist), low = 1 / (1 + std::pow(dist / 1500, 1.5f)), day = day_, high = smooth(3.4f, 4.7f, std::log10(dist));
    const Land& g = m.land;
    const float t = float(std::fmod(real_, 3600.0));
    const float gust = std::exp(0.45f * (std::sin(t * 0.21f) + 0.7f * std::sin(t * 0.083f + 1) + 0.5f * std::sin(t * 0.47f + 2)));
    const float blow = m.now ? std::clamp(0.7f + std::hypot(float(m.now->weather.windX), float(m.now->weather.windY)) / 500, 0.7f, 2.2f) : 1.0f;
    const float hour = float(std::fmod(m.minutes, 1440.0)) / 60, calm = std::exp(-fear_ * 1.2f);        // creatures fall silent under fire
    // 1 September 1939 was hot, dry and nearly still.
    ambient(0, kWindField, -45, low * gust * blow * (0.35f + 0.65f * std::min(1.0f, g.field + 0.5f * g.sea)));
    ambient(1, kWindTrees, -42, low * gust * blow * g.wood * (0.6f + 0.4f * day));
    ambient(2, kWindHigh, -45 - 5 * smooth(5, 6.5f, std::log10(dist)), high * (0.8f + 0.2f * gust));
    ambient(3, kGrasshoppers, -50, low * low * g.field * day * smooth(8, 11, hour) * std::max(0.3f, calm));
    ambient(4, kCrickets, -45, low * low * (1 - day) * std::min(1.0f, g.field + g.village + 0.4f * g.wood) * calm);
    ambient(5, kSea, -36, std::sqrt(low) * std::min(1.0f, g.sea * 1.6f));
    ambient(6, kWater, -47, low * low * std::min(1.0f, 3 * g.water));

    const float near = low * low * calm;
    if (near < 0.05f) return;
    const float k = 20 * std::log10(near), dawn = 1 + 2 * smooth(4.4f, 5.2f, hour) * (1 - smooth(6.5f, 8, hour)), awake = smooth(0.1f, 0.5f, day);
    // September is a quiet month for birds: robins, tits calling, rooks and pigeons; larks only on fine mornings.
    call(kRobin, -30 + k, awake * dawn * (0.06f * g.wood + 0.03f * g.village), mix), call(kTit, -31 + k, awake * dawn * (0.05f * g.wood + 0.02f * g.village), mix);
    call(kLark, -34 + k, awake * g.field * 0.012f * dawn, mix), call(kCrow, -30 + k, awake * (0.022f * g.field + 0.012f * g.wood), mix);
    call(kPigeon, -32 + k, awake * dawn * (0.018f * g.wood + 0.01f * g.village), mix), call(kOwl, -31 + k, (1 - awake) * 0.03f * (g.wood + 0.2f * g.village), mix);
    call(kDog, -33 + k, std::min(1.0f, 3 * g.village) * 0.03f, mix), call(kHen, -34 + k, awake * std::min(1.0f, 3 * g.village) * 0.05f, mix);
    call(kRooster, -31 + k, std::min(1.0f, 3 * g.village) * (0.006f + 0.07f * smooth(3.8f, 4.5f, hour) * (1 - smooth(6.5f, 8, hour))), mix);
    // The Angelus at six, noon and six, if anybody is left to ring it.
    if (g.village > 0.08f && minutes_ >= 0 && m.minutes > minutes_ && fear_ < 0.05f)
        for (double at : {360.0, 720.0, 1080.0}) if (std::fmod(minutes_, 1440.0) < at && std::fmod(m.minutes, 1440.0) >= at) {
            Play p;
            p.kind = kBell, p.bus = Bus::Ambience, p.placed = false, p.x = 0.6f * u() - 0.3f, p.gain = gain(-32 + kLand + k);
            mix.play(p);
        }
}
}  // namespace sound
