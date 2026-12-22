// The sea and the airfields: guns over water, what falls into it, ships close by, aircraft on the ground and just above it.
// Levels and the bends in them are ours; what is fired, when and by whom is the war's.
#include "director.hpp"
#include "levels.hpp"

namespace sound {
void Director::sea(const Moment& m, Mixer& mix) {
    const double t1 = m.minutes * 60;
    double t0 = sea_;
    if (t0 < 0 || t1 < t0 || t1 - t0 > 240) t0 = t1, falling_.clear(), over_.clear();
    sea_ = t1;
    auto put = [&](Kind k, double x, double y, float db, float fall) {
        Play p;
        p.kind = k, p.variant = uint8_t(u() * 251), p.x = float(x), p.y = float(y), p.z = 5, p.gain = gain(db), p.fall = fall, p.hurry = std::max(1.0f, times_ / 3);
        return p;
    };
    if (!m.paused) {
        const float keep = share(double(times_));
        for (const Salvo& s : m.salvos) {
            if (s.at <= t0 || s.at > t1 || float(mixed(s.id) >> 8) / 16777216.0f >= keep) continue;
            const double there = s.at + double(s.flight);
            falling_.push_back({there, s});
            if (s.what != Salvo::Gun) continue;
            // A heavy gun is louder and lower, by its calibre against 28 cm.
            const float big = std::log10(std::max(20.0f, float(s.calibre)) / 280), pitch = std::pow(10.0f, -0.32f * big);
            double x = s.x, y = s.y;
            if (!s.seen) x = (std::floor(x / 5000) + 0.5) * 5000, y = (std::floor(y / 5000) + 0.5) * 5000;        // only the direction
            Play p = put(kShipGun, x, y, 9 + 17 * big + 3 * std::log10(std::max(1.0f, float(s.shots)) / 3), 0.72f);
            if (!s.seen) p.near = 6000;
            const float d = std::max(distance(p), p.near), k = s.seen ? smooth(900, 3500, d) : 1.0f, g = p.gain;
            p.after = due(s.at, t0), p.rate = pitch * (0.96f + 0.08f * u());
            Play f = p;
            f.kind = kShipGunFar, f.gain = g * std::sin(k * 1.5708f), p.gain = g * std::cos(k * 1.5708f), f.rate *= 1 - 0.18f * smooth(8000, 22000, d);
            if (level(f) > 0.0008f && k > 0.05f) strike(f, mix);
            if (level(p) > 0.0008f && k < 0.95f) strike(p, mix);
            fear_ += level(p);
            // Overhead: these go much higher than a field gun's, and are heard from further off. A plain parabola.
            const double dx = s.tx - s.x, dy = s.ty - s.y, l2 = std::max(1.0, dx * dx + dy * dy), a = ((double(ear_.x) - s.x) * dx + (double(ear_.y) - s.y) * dy) / l2;
            if (times_ < 12 && a > 0.08 && a < 0.94 && std::hypot(s.x + dx * a - double(ear_.x), s.y + dy * a - double(ear_.y)) < 1500)
                over_.push_back({s.at + a * double(s.flight), float(s.x + dx * a), float(s.y + dy * a), float(4 * a * (1 - a) * 9.81 * double(s.flight * s.flight) / 8) + 20, std::clamp(0.62f * pitch, 0.5f, 1.0f)});
        }
    }
    pass(over_, t0, t1, mix);
    std::erase_if(falling_, [&](const Fallen& o) {
        if (o.due > t1) return false;
        const Salvo& s = o.s;
        const float big = std::log10(std::max(50.0f, float(s.calibre)) / 280), pitch = std::pow(10.0f, -0.28f * big), wide = s.what == Salvo::Gun ? 90 : 40;
        const bool torpedo = s.what == Salvo::Torpedo;
        if (torpedo && !s.hits) return true;                    // it runs on, and nobody hears it
        const int missed = torpedo ? 1 : std::clamp(s.shots - s.hits, 0, 4);
        for (int k = 0; k < missed + std::min(s.hits, 3); ++k) {
            const bool hit = !torpedo && k >= missed;
            const double x = s.tx + double(wide * (u() + u() - 1)), y = s.ty + double(wide * (u() + u() - 1));
            const float after = due(o.due, t0) + (k ? 0.5f * u() : 0);
            Play p = s.land ? put(kBurst105, x, y, 9 + 14 * big, 0.8f) : hit ? put(kBurst105, x, y, 8 + 12 * big, 0.8f) : put(kColumn, x, y, (torpedo ? 7.0f : s.what == Salvo::Charge ? 0.0f : 2.0f) + 14 * (torpedo ? 0 : big), 0.85f);
            p.after = after, p.rate = std::clamp((torpedo ? 0.72f : 0.85f * pitch) * (0.93f + 0.14f * u()), 0.5f, 1.6f), p.near = 40;
            const float d = distance(p), far = s.land || hit ? smooth(700, 2500, d) : 0;
            if (far > 0.05f) { Play f = p; f.kind = kBurstFar, f.gain *= std::sin(far * 1.5708f), p.gain *= std::cos(far * 1.5708f); if (level(f) > 0.0008f) strike(f, mix); }
            if (level(p) > 0.0008f) strike(p, mix);
            if (hit) { Play c = p; c.kind = kTurret, c.gain = gain(0), c.rate = 0.7f, c.after += 0.02f; if (level(c) > 0.0008f) strike(c, mix); }       // steel
        }
        return true;
    });

    // Ships themselves.
    const float still = 1 - smooth(60, 240, times_);
    const bool fog = sure_ && sky_.cloud > 0.85f && sky_.base < 160;
    int yards = 0;
    for (const Ship& s : m.ships) {
        const double off = std::hypot(s.x - double(ear_.x), s.y - double(ear_.y));
        if (off > 9000) continue;
        const uint64_t id = kShipId | (uint64_t(s.id) & 0xffffffffffull) * 8;
        const float size = std::log10(std::max(15.0f, s.length) / 180), own = 0.95f + 0.1f * float(mixed(uint64_t(s.id)) & 255) / 255;
        auto say = [&](int slot, Kind k, float db, float rate) {
            Play p = put(k, s.x, s.y, db, 1);
            p.variant = 0, p.rate = rate * own, p.near = 20 + s.length / 2, p.gain *= still, p.bus = Bus::Troops;
            want(id + uint64_t(slot), p);
        };
        auto once = [&](Kind k, float db, float every, float near) {
            if (m.paused || !chance(1 / every)) return;
            Play p = put(k, s.x, s.y, db, 0.85f);
            p.near = near, p.bus = Bus::Troops, p.rate = own;
            if (level(p) > 0.0008f) strike(p, mix);
        };
        if (s.sunk < 0.9f && off < 2500) {
            const float way = std::clamp(s.speed / 12, 0.0f, 1.3f);
            say(0, kHull, -25 + 9 * way + 8 * size, 0.85f + 0.3f * way);
            if (s.speed > 0.5f) say(1, kShip, -23 + 5 * way + 9 * size, (0.75f + 0.35f * way) * std::pow(10.0f, -0.25f * size));
        }
        if (s.fire > 0.02f) {
            Play p = put(kBlaze, s.x, s.y, -17 + 8 * std::log10(std::max(0.05f, s.fire)) + 6 * size, 0.95f);
            p.near = 30, p.rate = 0.8f * own;
            want(id + 2, p);
        }
        if (s.sunk > 0.02f && s.sunk < 0.95f) once(kGroan, -4, 14, 60);
        if (fog && s.speed > 0.5f) once(kFoghorn, -5, 110, 80);
        // Work goes on alongside; by night a watch and the water.
        if (s.moored && s.length > 60 && yards < 3 && off < 3000 && !m.siege) ++yards, say(3, kHarbour, -24 - 12 * (1 - day_), 1);
    }
}

bool warming(uint64_t machine, double minutes) { return mixed(machine * 0x9e3779b97f4a7c15ull ^ uint64_t(minutes / 4)) % 37 == 0; }

void Director::machines(const Moment& m) {
    for (Flight& f : flights_) f.seen = false;
    const float still = 1 - smooth(60, 240, times_), step = dt_ * times_;
    for (const Machine& a : m.machines) {
        auto it = std::find_if(flights_.begin(), flights_.end(), [&](const Flight& f) { return f.id == a.id; });
        if (it == flights_.end()) flights_.push_back({a.id, a.x, a.y, a.z, 0, true}), it = flights_.end() - 1;
        else if (!m.paused && step > 0) {
            const float v = float(std::hypot(a.x - it->x, a.y - it->y)) / step;
            it->v += ((v < 250 ? v : it->v) - it->v) * std::min(1.0f, dt_ / 0.4f), it->x = a.x, it->y = a.y, it->z = a.z;
        }
        it->seen = true;
        const float d = float(std::hypot(a.x - double(ear_.x), a.y - double(ear_.y)));
        const bool up = a.z > 1.5f, rolls = it->v > 0.4f, warm = !up && !rolls && day_ > 0.2f && warming(a.id, m.minutes);
        if (d > 6000 || !(up || rolls || warm)) continue;
        Play p;
        const float own = 0.96f + 0.08f * float(mixed(a.id) & 255) / 255, more = 10 * std::log10(float(std::max(1, a.engines)));
        const float full = up ? 0.85f : smooth(6, 16, it->v);   // on the grass slowly; at the start everything
        p.kind = warm ? kIdle : kAero, p.variant = uint8_t(a.id), p.x = float(a.x), p.y = float(a.y), p.z = float(m.camera.ground) + 2 + a.z, p.near = 25, p.fall = 1.05f, p.bus = Bus::Troops;
        p.gain = gain((warm ? -21.0f : -19 + 12 * full) + more) * still, p.rate = warm ? 1.25f * own : (0.55f + 0.5f * full) * own * (a.engines > 1 ? 0.94f : 1.0f);
        want(kMachineId | (a.id & 0xffffffffffffffull), p);
    }
    std::erase_if(flights_, [](const Flight& f) { return !f.seen; });
}
}  // namespace sound
