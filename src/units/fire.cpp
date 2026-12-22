#include "fire.hpp"
#include <cstring>
#include "units_fire_vert.h"
#include "units_fire_frag.h"

namespace units {
namespace {
constexpr float kReach = 14000;                                 // how far away smoke is still drawn
const Vec3 kWind{0.85f, 0.35f, 0};                              // metres a second on screen
uint32_t rgba(float r, float g, float b, float a) {
    auto q = [](float v) { return uint32_t(std::clamp(v, 0.0f, 1.0f) * 255 + 0.5f); };
    return q(r) | q(g) << 8 | q(b) << 16 | q(a) << 24;
}
float length(Vec3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
}  // namespace

void Fire::init(app::View& v) {
    layout_ = v.gpu.layout(16, v.terrain.setLayout());
    PipelineInfo p{units_fire_vert, units_fire_frag, layout_, v.colour, v.depth, v.samples};
    p.write = false, p.blend = true;
    pipeline_ = v.gpu.pipeline(p);
}
void Fire::shutdown(Gpu& gpu) {
    if (!layout_) return;
    vkDestroyPipeline(gpu.device, pipeline_, nullptr), vkDestroyPipelineLayout(gpu.device, layout_, nullptr);
    layout_ = VK_NULL_HANDLE;
}
void Fire::add(Kind k, Vec3 at, float size, uint32_t colour, float glow, uint32_t hash, Vec3 axis) {
    if (list_.size() < 16000) list_.push_back({at, size, axis, glow, colour, k, chance(hash), chance(hashOf(hash, 1)) * 6.28f});
}
void Fire::puff(Vec3 at, float size, float r, float g, float b, float a, uint32_t hash, float glow) {
    if (a > 0.01f) add(Puff, at, size, rgba(r, g, b, a), glow, hash);
}

void Fire::company(app::Game& g, Field& field, const Moment& m, int i) {
    const sim::Company &was = g.before()->companies[size_t(i)], &c = g.now()->companies[size_t(i)];
    if (was.gone()) return;
    Track& t = field.tracks[size_t(i)];
    const Stance &a = t.s[1], &b = t.s[2];
    const auto [cx, cy] = field.middle(i, m.f);
    const Vec3 mid = from(m, cx, cy, 0);
    const float d = length(mid);
    const bool firing = b.firing && !b.fleeing, fight = firing && c.target >= 0 && d < 6500;
    if (d > kFigureReach || (!fight && !firing && !b.moving && !a.moving)) return;
    if (!m.sees(mid.x, mid.y, mid.z, 700)) return;
    const float share = known(g, i, m.f), size = drawnSize(d), clock = float(std::fmod(m.t / m.stretch, 7200.0));
    const auto& bodies = field.bodies(i);
    const Cast& cast = *t.cast;
    const sim::CompanyType& ty = sim::types[c.type];
    const bool rail = cast.travel == Travel::Rail;
    const Track* foe = c.target >= 0 ? &field.tracks[size_t(c.target)] : nullptr;
    const std::vector<Body>* foes = foe ? &field.bodies(c.target) : nullptr;
    const bool hard = foe && (foe->cast->travel == Travel::Own || foe->cast->travel == Travel::Rail);

    // Somebody or something in the other company, to shoot at.
    auto victim = [&](uint32_t h, float& x, float& y) {
        for (uint32_t k = 0; k < 6; ++k) {
            size_t q = hashOf(h, k, 5) % foes->size();
            const Item& it = foe->cast->items[q];
            if (foe->left(q, m.f) || it.role == Item::Mount || it.role == Item::Team || it.role == Item::Holder || it.role == Item::Transport) continue;
            float yaw; bool go;
            field.at(c.target, q, m.f, size, x, y, yaw, go);
            return;
        }
        x = foe->s[2].mx, y = foe->s[2].my;
    };
    auto tracer = [&](Vec3 muzzle, float age, uint32_t h, float speed, float bright, float thick, bool shell, bool seen) {
        float tx, ty_;
        victim(h, tx, ty_);
        const float miss = shell ? 3.0f : 7.0f;
        tx += (chance(hashOf(h, 11)) - 0.5f) * 2 * miss, ty_ += (chance(hashOf(h, 12)) - 0.5f) * 2 * miss;
        Vec3 end = from(m, tx, ty_, 0.6f + 1.6f * chance(hashOf(h, 13)));
        Vec3 w{end.x - muzzle.x, end.y - muzzle.y, end.z - muzzle.z};
        const float far = length(w), at = speed * age, len = std::min(far * 0.4f, (shell ? 30.0f : 24.0f) * std::sqrt(size));
        if (far < 5) return;
        const float head = std::min(at, far), tail = std::max(0.0f, std::min(at - len, far));
        if (head - tail > 1 && (seen || tail > far * 0.55f)) {
            const float k = tail / far, l = (head - tail) / far, wide = thick * std::sqrt(size) / (land_->frame.pixel * d);
            bright *= std::clamp(wide * 1.6f, 0.16f, 1.0f) * (1 - 0.85f * ramp(2500, 5500, d));             // it is drawn a pixel wide at least; thinner ones fade instead
            add(Streak, {muzzle.x + w.x * k, muzzle.y + w.y * k, muzzle.z + w.z * k}, thick * std::sqrt(size), rgba(1, shell ? 0.75f : 0.62f, shell ? 0.45f : 0.28f, 1), bright, h, {w.x * l, w.y * l, w.z * l});
        }
        const float since = age - far / speed;                  // it strikes the ground
        if (since > 0 && since < 0.7f && !hard) {
            const float k = since / 0.7f, s = (shell ? 2.6f : 0.75f) * size;
            Vec3 e = from(m, tx, ty_, 0);
            add(Spray, e, s * (0.5f + 0.6f * std::sqrt(k)), rgba(0.50f, 0.42f, 0.30f, (1 - k) * 0.8f), 0, h);
            if (shell) puff({e.x, e.y, e.z + s * 0.5f}, s * (0.6f + k), 0.6f, 0.52f, 0.4f, 0.45f * (1 - k), h);
        }
    };

    for (size_t k = 0; k < cast.items.size(); ++k) {
        if (t.left(k, m.f)) continue;
        const Item& it = cast.items[k];
        const Body& o = bodies[k];
        const bool vehicle = it.role == Item::Fighting, wheels = vehicle || it.role == Item::Transport;
        const Mouths arms = mouthsOf(c.type, it);
        auto spent = [&](int store) { return c.ammo[store] < was.ammo[store]; };         // each kind of weapon has its own, and may be out of it
        const bool shoots = firing && ((vehicle && ((arms.mg && spent(0)) || (arms.cannon && spent(arms.store)))) || (it.role == Item::Weapon && !(o.march0 && o.march1) && spent(it.group)) || (it.role == Item::Rifleman && fight)) && !(it.role == Item::Weapon && !foe && ty.branch != sim::Branch::Artillery);
        const bool dusty = d < 4200 && (wheels || (it.role == Item::Mount && k % 3 == 0)) && !rail && hypotf(o.x1 - o.x0, o.y1 - o.y0) > 55;
        if (!shoots && !dusty) continue;
        const uint32_t h = hashOf(uint32_t(i), uint32_t(k), 41);
        const bool seen = share >= 1 || (share > 0 && share - 0.92f * chance(it.host >= 0 ? hashOf(uint32_t(i), uint32_t(it.host), 41) : h) > 0.04f);
        float x, y, yaw;
        bool moving;
        field.at(i, k, m.f, size, x, y, yaw, moving);
        if (dusty && moving && seen) {                          // hangs over the road where it was raised
            const float far = hypotf(o.x1 + o.ox1 - o.x0 - o.ox0, o.y1 + o.oy1 - o.y0 - o.oy0), gone = far * std::clamp((m.f - o.t0) / o.dt, 0.0f, 1.0f), gap = (vehicle ? 3.0f : 3.4f) * size;
            const double phase = double(o.gone + gone) / gap, whole = std::floor(phase);
            const int n = vehicle ? 10 : it.role == Item::Transport ? 9 : 6;
            float sx, sy, sh, qx, qy, qh;
            bool go;
            field.at(i, k, o.t0, size, sx, sy, sh, go);
            for (int q = 0; q < n; ++q) {
                const float back = float(double(q) + phase - whole) * gap + (it.role == Item::Mount ? 1.8f : 3.2f) * size, u = std::min(1.0f, back / (float(n) * gap + 3.2f * size));
                const uint32_t p = hashOf(h, uint32_t(int(whole) - q + 1000));
                if (back < gone) field.at(i, k, o.t0 + o.dt * (gone - back) / far, size, qx, qy, qh, go);
                else qx = sx - std::cos(o.h0) * (back - gone), qy = sy - std::sin(o.h0) * (back - gone);          // from the minute before
                Vec3 e = from(m, qx, qy, 0);
                e.x += kWind.x * u * 4 * size + (chance(p) - 0.5f) * size, e.y += kWind.y * u * 4 * size + (chance(hashOf(p, 2)) - 0.5f) * size, e.z += (0.5f + 2.2f * u) * size;
                puff(e, (1.2f + 2.6f * u) * size, 0.80f, 0.72f, 0.55f, 0.24f * (1 - u) * ramp(0, 0.15f, u), p);
            }
        }
        if (!shoots) continue;

        // Where the muzzle is.
        Model mouth = it.model;
        Mount on;
        float mx = 0.8f, mz = 0.35f, aim = turnBy(a.aim, b.aim, m.f), bx = 0, by = 0;
        const int barrel = rail ? int(h >> 8) % 2 : 0;
        if (vehicle && turretOf(it.model, barrel, on)) mouth = on.turret, bx = on.at.x, by = on.at.y, mz = on.at.z + muzzleOf(mouth).z, mx = muzzleOf(mouth).x;
        else if (!man(it.model)) mx = muzzleOf(it.model).x, mz = muzzleOf(it.model).z, aim = vehicle ? yaw : aim;
        const float s = Field::drawnAs(cast, size);
        Vec3 muzzle = from(m, x + (std::cos(yaw) * bx - std::sin(yaw) * by + std::cos(aim) * mx) * s, y + (std::sin(yaw) * bx + std::cos(yaw) * by + std::sin(aim) * mx) * s, mz * s);
        if (!m.sees(muzzle.x, muzzle.y, muzzle.z, 400)) continue;
        const float eager = 1 - 0.75f * float(b.suppression) / 1000;

        const bool heavyGun = it.role == Item::Weapon && it.model != GermanHmg && it.model != PolishHmg;
        const bool cannon = heavyGun || (arms.cannon && spent(arms.store));
        const bool mg = (it.role == Item::Weapon && !heavyGun) || (it.role == Item::Rifleman && (it.model == GermanLmg || it.model == PolishLmg)) || (arms.mg && spent(0));
        if (mg && fight) {
            const float turn = 1.7f, now = clock / turn + chance(h) * 8;                                  // bursts and pauses
            for (int back = 0; back < 2; ++back) {
                const float slot = std::floor(now) - float(back), into = (now - slot) * turn;
                const uint32_t r = hashOf(h, uint32_t(int(slot)), 21);
                if (chance(r) > 0.55f * eager + 0.1f) continue;
                const float start = 0.5f * chance(hashOf(r, 1)), len = 0.35f + 0.35f * chance(hashOf(r, 2));
                for (int q = 0; q < 6; ++q) {
                    const float age = into - start - len * float(q) / 6;
                    if (age < 0 || age > 2.6f) continue;
                    const uint32_t p = hashOf(r, uint32_t(q), 3);
                    if (age < 0.05f && seen) add(Flash, muzzle, (vehicle ? 0.65f : 0.5f) * s * (0.8f + 0.4f * chance(p)), 0, 0.8f, p);
                    if (q % 2 == 0) tracer(muzzle, age, p, 520, 7, 0.05f, false, seen);
                }
                if (seen && into > start) puff({muzzle.x + kWind.x * (into - start), muzzle.y, muzzle.z + 0.4f * (into - start)}, (0.35f + 0.5f * (into - start)) * s, 0.75f, 0.74f, 0.70f, 0.22f * ramp(1.8f, 0.3f, into - start), r);
            }
        } else if (it.role == Item::Rifleman && fight) {
            const float turn = 2.2f, now = clock / turn + chance(h) * 8, slot = std::floor(now), into = (now - slot) * turn;
            const uint32_t r = hashOf(h, uint32_t(int(slot)), 22);
            if (chance(r) < 0.5f * eager && seen) {
                const float age = into - 1.2f * chance(hashOf(r, 1));
                if (age >= 0 && age < 0.06f) add(Flash, muzzle, 0.38f * s, 0, 0.7f, r);
                if (age >= 0 && age < 0.9f) puff({muzzle.x + kWind.x * age, muzzle.y + kWind.y * age, muzzle.z + 0.3f * age}, (0.22f + 0.5f * age) * s, 0.78f, 0.77f, 0.73f, 0.3f * (1 - age / 0.9f), r);
                if (age >= 0 && r % 5 == 0) tracer(muzzle, age, r, 600, 3, 0.03f, false, seen);
            }
        }
        if (cannon && !(vehicle && !fight)) {
            const bool big = it.model == Field75 || it.model == Howitzer105 || it.model == Pz4 || rail, light = it.model == Pz2 || it.model == Car222;
            const float turn = it.model == Mortar ? 2.4f : big ? 3.4f : light ? 1.5f : 2.6f, now = clock / turn + chance(h) * 8;
            for (int back = 0; back < 2; ++back) {
                const float slot = std::floor(now) - float(back), age = (now - slot) * turn - 0.3f * turn * chance(hashOf(h, uint32_t(int(slot)), 24));
                const uint32_t r = hashOf(h, uint32_t(int(slot)), 23);
                if (chance(r) > 0.75f * eager || age < 0) continue;
                const float w = (it.model == Howitzer105 ? 1.5f : big ? 1.25f : light ? 0.6f : it.model == Mortar ? 0.6f : 0.95f) * s;
                if (seen && age < 0.09f) add(Flash, muzzle, 1.25f * w, 0, 1.3f, r);
                if (seen && age < 0.07f) add(Blaze, muzzle, 0.8f * w, rgba(1, 1, 1, 0.9f), 1, r);
                if (seen && age < 3) {
                    const float u = age / 3, go = 2.2f * (1 - std::exp(-age * 3));
                    for (int q = 0; q < 2; ++q) puff({muzzle.x + std::cos(aim) * go * w * float(q + 1) * 0.7f + kWind.x * age, muzzle.y + std::sin(aim) * go * w * float(q + 1) * 0.7f + kWind.y * age, muzzle.z + 0.5f * age * float(q)}, (0.6f + 1.5f * std::sqrt(u)) * w, 0.80f, 0.79f, 0.75f, 0.5f * (1 - u), hashOf(r, uint32_t(q)));
                    if (big) puff({muzzle.x - std::cos(aim) * w, muzzle.y - std::sin(aim) * w, muzzle.z - mz * s * 0.8f}, (1 + 2 * std::sqrt(u)) * w, 0.78f, 0.69f, 0.52f, 0.35f * (1 - u), hashOf(r, 7));
                }
                if (foe && ty.branch != sim::Branch::Artillery && it.model != Mortar && age < 2.5f) tracer(muzzle, age, r, 620, 10, 0.09f, true, seen);
            }
        }
    }
}

// Something explodes on the ground; size 1 is a 105 mm shell.
void Fire::blast(Vec3 e, float age, float s, float small, uint32_t h) {
    if (age < 0.14f) add(Flash, {e.x, e.y, e.z + 1.2f * s}, 5 * s, 0, 1.2f, h), add(Blaze, {e.x, e.y, e.z + 1.0f * s}, 2.6f * s, rgba(1, 1, 1, 1), 1 - age * 3, h);
    if (age < 1.1f) {
        const float k = age / 1.1f, up = std::sqrt(k) * (1.25f - 0.35f * k);
        for (uint32_t q = 0; q < 2; ++q) add(Spray, {e.x + (float(q) - 0.5f) * s, e.y, e.z - 1.2f * k * s}, (3 + 6.5f * up) * s * (q ? 0.75f : 1.0f), rgba(0.33f, 0.27f, 0.20f, ramp(1.0f, 0.45f, k)), 0, hashOf(h, q));
    }
    for (uint32_t q = 0; q < 5; ++q) {
        const uint32_t p = hashOf(h, q, 9);
        const float life = (3.2f + 3.5f * chance(p)) * small, u = age / life;
        if (u >= 1) continue;
        const float a = 6.28f * chance(hashOf(p, 1)), out = 2.6f * (1 - std::exp(-age * 2.5f)) * s;
        const Vec3 at{e.x + std::cos(a) * out + kWind.x * age * 1.4f, e.y + std::sin(a) * out + kWind.y * age * 1.4f, e.z + (0.8f + 1.3f * float(q) * (1 - std::exp(-age * 2)) + 0.5f * age) * s};
        const float dark = 0.36f + 0.26f * u + 0.05f * float(q % 3);
        puff(at, (1.3f + 3.0f * std::sqrt(u)) * s, dark * 1.08f, dark, dark * 0.84f, 0.75f * (1 - u) * ramp(0, 0.03f, u), p, age < 0.25f ? 0.5f * (1 - age * 4) : 0);
    }
}

void Fire::bursts(app::Game& g, Field& field, const Moment& m) {
    const float minute = float(g.minutes()), shown = std::min(1.0f, 26 / m.stretch);
    for (const Burst& o : field.bursts) {
        const float age = (minute - o.born) * 60 / m.stretch;
        const uint32_t h = hashOf(uint32_t(int(o.x * 16)), uint32_t(int(o.y * 16)), uint32_t(o.from));
        if (age < 0 || age > kSmokeLife || chance(h) > shown) continue;
        Vec3 e = from(m, o.x, o.y, 0);
        const float d = length(e);
        if (d > kReach || !m.sees(e.x, e.y, e.z, 120)) continue;
        const float s = o.size * std::min(drawnSize(d), 2.2f);
        if (!o.smoke) { blast(e, age, s, o.size < 0.4f ? 0.6f : 1, h); continue; }
        for (uint32_t q = 0; q < 4; ++q) {                      // a smoke shell: a white cloud that stays low
            const uint32_t p = hashOf(h, q, 9);
            const float u = age / kSmokeLife, a = 6.28f * chance(p), out = (1 + 5 * (1 - std::exp(-age))) * s;
            puff({e.x + std::cos(a) * out + kWind.x * age, e.y + std::sin(a) * out + kWind.y * age, e.z + (1 + 1.6f * std::sqrt(age)) * s}, (1.5f + 4 * std::sqrt(u)) * s, 0.90f, 0.90f, 0.88f, 0.7f * (1 - u) * ramp(0, 0.03f, u), p);
        }
    }
}

// The bombs of dive bombers: one of 250 kg from each, and four of 50 kg around it.
void Fire::raids(app::Game& g, Field& field, const Moment& m) {
    for (const Raid& r : field.raids) {
        if (r.state != Raid::Hits) continue;
        const Spot c = raidPoint(r, g.minutes(), m.stretch);
        for (int k = 0; k < r.aircraft; ++k) {
            const float age = r.since(k, g.minutes(), m.stretch);
            if (age < 0 || age > kSmokeLife * 1.6f) continue;
            const Spot t = r.target(k);
            const uint32_t h = hashOf(uint32_t(r.tick), uint32_t(k), 90);
            const Vec3 e = from(m, c.x + t.x, c.y + t.y, 0);
            const float d = length(e);
            if (d > kReach || !m.sees(e.x, e.y, e.z, 200)) continue;
            const float s = std::min(drawnSize(d), 2.2f);
            blast(e, age, 2.7f * s, 1.6f, h);
            for (uint32_t q = 0; q < 4; ++q) {
                const float a = 6.28f * chance(hashOf(h, q)), w = 14 + 16 * chance(hashOf(h, q, 1)), late = age - 0.08f * float(q + 1);
                if (late > 0 && late < kSmokeLife) blast(from(m, c.x + t.x + std::cos(a) * w, c.y + t.y + std::sin(a) * w, 0), late, 1.1f * s, 1, hashOf(h, q, 2));
            }
        }
    }
}

// Rising smoke from a fire on the ground. `left` runs from 1, burning well, to 0, dying; `age` in seconds on screen.
void Fire::plume(Vec3 e, float s, float age, float left, bool black, uint32_t hash, double clock) {
    const float every = black ? 0.34f : 0.7f, life = black ? 8 + 8 * left : 3.5f;
    const double turn = clock / every;
    const int64_t last = int64_t(std::floor(turn));
    for (int q = int(life / every); q >= 0; --q) {
        const float a = float(turn - double(last - q)) * every;
        if (a > age || a > life) continue;                      // from before it was hit
        const uint32_t p = hashOf(hash, uint32_t(last - q), 31);
        const float u = a / life, r = (chance(p) - 0.5f) * 0.9f;
        const float up = (black ? 1.7f : 1.2f) + (black ? 3.6f : 1.4f) * a * (1 - 0.3f * u);
        Vec3 at{e.x + (kWind.x * a * a * 0.15f + r * (0.4f + a * 0.4f)) * s, e.y + (kWind.y * a * a * 0.15f + (chance(hashOf(p, 1)) - 0.5f) * (0.4f + a * 0.4f)) * s, e.z + up * s};
        const float tone = black ? 0.13f + 0.20f * u + 0.16f * (1 - left) : 0.50f + 0.15f * u;
        puff(at, (black ? 1.15f + 4.4f * u : 0.5f + 1.4f * u) * s, tone, tone * 0.98f, tone * 0.96f, (black ? 0.62f * (0.45f + 0.55f * left) : 0.35f) * ramp(1, 0.45f, u) * ramp(0, 0.05f, u), p, black && left > 0.45f ? 0.35f * ramp(0.05f, 0, u) : 0);
    }
}
void Fire::flames(Vec3 e, float s, float wide, int many, uint32_t hash, double clock) {      // a new shape ten times a second
    for (uint32_t q = 0; q < uint32_t(many); ++q) {
        const uint32_t p = hashOf(hash, uint32_t(int64_t(clock * 10 + q * 0.33) % 100000), q);
        add(Blaze, {e.x + (chance(p) - 0.5f) * wide * s, e.y + (chance(hashOf(p, 1)) - 0.5f) * wide * s, e.z + 0.5f * chance(hashOf(p, 2)) * s}, (0.8f + 0.5f * chance(hashOf(p, 3))) * s, rgba(1, 1, 1, 0.85f), 0.5f + 0.3f * chance(hashOf(p, 4)), p);
    }
}

// What the battle has standing in the air: burning villages, smoke screens, the mist of the morning.
void Fire::air(app::View& v, app::Game& g, const Moment& m) {
    const sim::Battle &a = *g.before(), &b = *g.now();
    const float minute = float(g.minutes());
    const double clock = m.t / m.stretch;
    for (const sim::Smoke& o : b.smokes) {
        const float was = o.fixed ? 0.0f : 1.0f, x0 = float(o.x) - was * float(b.weather.windX), y0 = float(o.y) - was * float(b.weather.windY);
        const bool old = std::any_of(a.smokes.begin(), a.smokes.end(), [&](const sim::Smoke& s) { return s.until == o.until && s.radius == o.radius && std::fabs(float(s.x) - x0) < 2 && std::fabs(float(s.y) - y0) < 2; });
        const float x = old ? x0 + (float(o.x) - x0) * m.f : float(o.x), y = old ? y0 + (float(o.y) - y0) * m.f : float(o.y);
        const float in = old ? 1 : m.f, left = float(o.until) - minute, r = float(o.radius);
        const Vec3 c = from(m, x, y, 0);
        const float d = length(c);
        if (d > kReach || !m.sees(c.x, c.y, c.z, r * 3 + 150)) continue;
        const uint32_t h = hashOf(uint32_t(o.until), uint32_t(o.radius), uint32_t(o.fixed ? o.x * 7 + o.y : o.until * 3 + int(std::lround(double(o.y) - b.weather.windY * double(b.tick))) + int(std::lround(double(o.x) - b.weather.windX * double(b.tick)))));
        if (o.fixed) {                                          // houses on fire
            const float s = 1.9f * std::sqrt(drawnSize(d)), k = in * ramp(0, 15, left);
            for (uint32_t q = 0; q < 4; ++q) {
                const uint32_t p = hashOf(h, q, 61);
                const float t = 6.28f * (float(q) + chance(p)) / 4, w = r * (0.15f + 0.45f * chance(hashOf(p, 1)));
                const Vec3 e = from(m, x + std::cos(t) * w, y + std::sin(t) * w, 2.5f);
                plume(e, s * (0.75f + 0.5f * chance(hashOf(p, 2))), 100 * in, std::max(0.1f, 0.75f * k), true, p, clock + 10 * chance(p));
                if (left > 12 && d < 4000) flames(e, s * 1.3f, 3.5f, 5, p, clock);
            }
            continue;
        }
        const float thick = 0.62f * in * ramp(0, 2, left);
        for (uint32_t q = 0; q < 26; ++q) {                     // a bank that hides who stands behind it, turning over slowly
            const uint32_t p = hashOf(h, q, 62);
            const float t = 6.28f * chance(p) + float(std::fmod(clock * 0.05 * (chance(hashOf(p, 5)) - 0.5), 6.2832)), w = r * 0.9f * std::sqrt(chance(hashOf(p, 1))), z = r * (0.05f + 0.13f * chance(hashOf(p, 2)));
            const float tone = 0.84f + 0.10f * chance(hashOf(p, 3));
            puff(from(m, x + std::cos(t) * w, y + std::sin(t) * w, z), r * (0.24f + 0.16f * chance(hashOf(p, 4))), tone, tone, tone * 0.98f, thick, p);
        }
    }

    // Mist lies in sheets a few metres deep, thicker where one can see less.
    const float sight = float(b.visibility()), mist = ramp(4200, 900, sight);
    if (mist <= 0 || v.camera.dist > 6000) return;
    constexpr float kSheet = 230;
    const double cx = v.camera.x - m.ox, cy = v.camera.y - m.oy;
    const int n = int(std::min(3200.0, v.camera.dist * 1.6 + 700) / kSheet);
    const double drift = m.t / 60;
    const auto ix = int64_t(std::floor((cx - drift * b.weather.windX * 0.3) / kSheet)), iy = int64_t(std::floor((cy - drift * b.weather.windY * 0.3) / kSheet));
    for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) {
        const uint32_t p = hashOf(uint32_t(ix + i), uint32_t(iy + j), 63);
        const float x = float(double(ix + i) * kSheet + drift * b.weather.windX * 0.3) + kSheet * chance(p), y = float(double(iy + j) * kSheet + drift * b.weather.windY * 0.3) + kSheet * chance(hashOf(p, 1));
        const float edge = ramp(1, 0.7f, std::sqrt(float(i * i + j * j)) / float(n + 1));
        const Vec3 e = from(m, x, y, 3 + 5 * chance(hashOf(p, 2)));
        if (!m.sees(e.x, e.y, e.z, 260)) continue;
        add(Sheet, e, 170 + 90 * chance(hashOf(p, 3)), rgba(0.86f, 0.88f, 0.90f, 0.55f * mist * edge * (0.5f + 0.5f * chance(hashOf(p, 4)))), 0, p);
    }
}

void Fire::wrecks(app::Game& g, Field& field, const Moment& m) {
    const float minute = float(g.minutes());
    const double clock = m.t / m.stretch;
    for (const Fallen& o : field.fallen) {
        if ((o.kind != Fallen::Burnt && o.kind != Fallen::Broken) || o.born > minute) continue;
        if (!field.shows(o, g.player)) continue;
        const float old = minute - o.born, age = old * 60 / m.stretch, burns = o.kind == Fallen::Burnt ? 70 + 80 * chance(o.hash) : 9.0f;
        if (old > burns) continue;
        float x, y;
        const float s = field.drawnAs(o, drawnSize(length(from(m, o.x, o.y, 0))));
        field.lies(o, s, x, y);
        Vec3 e = from(m, x, y, 0);
        const float d = length(e);
        if (d > kReach || !m.sees(e.x, e.y, e.z, 260)) continue;
        const float left = 1 - old / burns;
        if (age < 0.6f) {
            const float k = age / 0.6f;
            add(Flash, {e.x, e.y, e.z + 1.6f * s}, (o.kind == Fallen::Burnt ? 4.5f : 2.2f) * s, 0, 1.4f * (1 - k), o.hash);
            if (o.kind == Fallen::Burnt) add(Blaze, {e.x, e.y, e.z + (1.5f + 2.5f * k) * s}, (1.6f + 2.4f * std::sqrt(k)) * s, rgba(1, 1, 1, 1), 1 - k, o.hash);
        }
        const bool black = o.kind == Fallen::Burnt;
        plume(e, s, age, left, black, o.hash, clock);
        if (black && left > 0.45f && d < 2500) flames({e.x, e.y, e.z + 1.5f * s}, s, 1.4f, 3, o.hash, clock);
    }
}

void Fire::update(app::View& v, app::Game& g, Field& field, const Moment& m) {
    list_.clear(), count = 0;
    if (!g.now() || v.camera.dist > kReach) return;
    land_ = &v.terrain, exag_ = v.terrain.frame.exag;
    air(v, g, m), wrecks(g, field, m), bursts(g, field, m), raids(g, field, m);
    if (v.camera.dist < kFigureReach) for (size_t i = 0; i < field.tracks.size(); ++i) company(g, field, m, int(i));
    if (list_.empty()) return;
    // The land shrinks smoke out of sight at the end of its reach, and paint goes on from back to front.
    order_.clear();
    for (size_t i = 0; i < list_.size(); ++i) {
        Sprite& s = list_[i];
        const float d = length(s.at);
        order_.push_back({-d, uint32_t(i)});
        if (d > kReach * 0.75f && s.kind != Streak) s.size *= std::max(0.0f, (kReach - d) / (kReach * 0.25f));
    }
    std::sort(order_.begin(), order_.end());
    Slice out = v.gpu.alloc(list_.size() * sizeof(Sprite));
    for (size_t i = 0; i < order_.size(); ++i) std::memcpy(out.map + i * sizeof(Sprite), &list_[order_[i].second], sizeof(Sprite));
    sprites_ = out.address, count = int(list_.size());
}

void Fire::draw(app::View& v) {
    if (!count) return;
    VkCommandBuffer c = v.gpu.cmd;
    VkDescriptorSet set = v.terrain.set();
    vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &set, 0, nullptr);
    VkDeviceAddress push[2] = {v.terrain.frameAddress, sprites_};
    vkCmdPushConstants(c, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, push);
    vkCmdDraw(c, 6, uint32_t(count), 0, 0);
}
}  // namespace units
