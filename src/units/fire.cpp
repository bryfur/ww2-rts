#include "fire.hpp"
#include "physics/flight.hpp"
#include <cstring>
#include "units_fire_vert.h"
#include "units_fire_frag.h"

namespace units {
namespace {
uint32_t rgba(float r, float g, float b, float a) {
    auto q = [](float v) { return uint32_t(std::clamp(v, 0.0f, 1.0f) * 255 + 0.5f); };
    return q(r) | q(g) << 8 | q(b) << 16 | q(a) << 24;
}
float length(Vec3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
}  // namespace

void Fire::init(app::View& v) {
    PipelineInfo p{.vert = units_fire_vert, .frag = units_fire_frag, .buffers = 1, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples, .write = false, .blend = true};
    pipeline_ = v.gpu.pipeline(p);
}
void Fire::shutdown(Gpu& gpu) { gpu.destroy(pipeline_); }
void Fire::add(Kind k, Vec3 at, float size, uint32_t colour, float glow, uint32_t hash, Vec3 axis) {
    if (list_.size() < 16000) list_.push_back({at, size, axis, glow, colour, k, chance(hash), chance(hashOf(hash, 1)) * 6.28f});
}
void Fire::puff(Vec3 at, float size, float r, float g, float b, float a, uint32_t hash, float glow) {
    if (a > 0.01f) add(Puff, at, size, rgba(r, g, b, a), glow, hash);
}

// The dust a company raises on the move.
void Fire::dust(const app::Game& g, Stage& stage, int i) {
    [[maybe_unused]] Field& field = stage.field;
    const Moment& m = stage.m;
    if (stage.before->companies[size_t(i)].gone()) return;
    const Track& t = field.tracks[size_t(i)];
    if ((!t.s[1].moving && !t.s[2].moving) || dry_ + powder_ < 0.03f) return;
    const auto [cx, cy] = field.middle(i, m.f);
    const Vec3 mid = from(m, cx, cy, 0);
    const float d = length(mid), share = known(stage, g.player, i), size = std::min(drawnSize(d), Field::kClose);
    const Cast& cast = *t.cast;
    if (d > 4200 || share <= 0 || cast.travel == Travel::Rail || !m.sees(mid.x, mid.y, mid.z, 700)) return;
    const auto& bodies = field.bodies(i);
    int raisers = 0;                                            // where many drive together one cloud hides the next, and no more of the men than one alone
    for (size_t k = 0; k < cast.items.size(); ++k) raisers += (cast.items[k].role == Item::Fighting || cast.items[k].role == Item::Transport || cast.items[k].role == Item::Mount) && bodies[k].far > 55 * m.secs / 60;
    const float thick = std::clamp(21.0f / std::max(1.0f, float(raisers)), 0.14f, 1.0f) * (0.75f + 0.25f * ramp(900, 300, d));
    for (size_t k = 0; k < cast.items.size(); ++k) {
        const Item& it = cast.items[k];
        const Body& o = bodies[k];
        const bool vehicle = it.role == Item::Fighting;
        if (t.left(k, m.f) || it.model == Bicycle || !(vehicle || it.role == Item::Transport || (it.role == Item::Mount && k % 3 == 0)) || o.far <= 55 * m.secs / 60) continue;
        if (!visible(share, t.seed, uint32_t(k), it)) continue;
        const uint32_t h = whoIs(t.seed, k);
        float x, y, yaw;
        bool moving;
        field.at(i, k, m.f, size, x, y, yaw, moving);
        if (!moving) continue;
        // It hangs over the road where it was raised.
        const float far = o.far, gone = far * o.share(m.f), gap = (vehicle ? 3.0f : 3.4f) * std::exp2(std::floor(std::log2(size)));      // in steps, or every cloud would be another as the camera glides
        const double phase = double(o.gone + gone) / gap, whole = std::floor(phase);
        const float stirs = std::clamp(o.far / (o.dt * m.secs) / 5, vehicle && it.model != Motorcycle ? 0.42f : 0.12f, 1.0f);       // at a walk hoofs and wheels raise little, tracks a good deal; ours
        // Most on a dry road, less over stubble and ploughland, little where something green holds the ground. [ours]
        const float loose = o.led ? 1.35f : stage.field.land.cover(x, y) == map::Crop ? 0.95f : 0.45f;
        const int n = int(float(vehicle ? small_ ? 13 : 20 : it.role == Item::Transport ? small_ ? 12 : 18 : 7) * (vehicle ? 3.0f : 3.4f) * size / gap);
        float sx, sy, sh, qx, qy, qh;
        bool go;
        field.at(i, k, o.t0, size, sx, sy, sh, go);
        for (int q = 0; q < n; ++q) {
            const float back = float(double(q) + phase - whole) * gap + (it.role == Item::Mount ? 1.8f : 3.2f) * size, u = std::min(1.0f, back / (float(n) * gap + 3.2f * size));
            const uint32_t p = hashOf(h, uint32_t(int(whole) - q + 1000));
            if (back < gone) field.at(i, k, o.t0 + o.dt * (gone - back) / far, size, qx, qy, qh, go);
            else if (o.led) { const Spot e = Field::behind(t, o, back - gone, size); qx = e.x, qy = e.y; }          // from the beat before
            else qx = sx - std::cos(o.h0) * (back - gone), qy = sy - std::sin(o.h0) * (back - gone);
            Vec3 e = from(m, qx, qy, 0);
            const float strays = (1 + 2.4f * u) * size;
            e.x += wind_.x * u * 9 * size + (chance(p) - 0.5f) * strays, e.y += wind_.y * u * 9 * size + (chance(hashOf(p, 2)) - 0.5f) * strays, e.z += (0.3f + 0.2f * stirs + (1.6f + 2.2f * chance(hashOf(p, 5))) * std::sqrt(u) * stirs) * size;
            if (powder_ > dry_) puff(e, (1.0f + 1.8f * u) * size, 0.92f, 0.94f, 0.98f, 0.20f * powder_ * stirs * (1 - u) * ramp(0, 0.15f, u), p);
            else puff(e, (1.0f + 4.4f * std::sqrt(u)) * size * (it.model == Motorcycle || it.role == Item::Mount ? 0.55f : 1.0f), 0.76f, 0.69f, 0.55f, 0.44f * thick * loose * dry_ * stirs * (1 - u) * std::sqrt(1 - u) * ramp(0, 0.10f, u), p);
        }
    }
}

// Breath in the cold: of men and horses near enough to see it.
void Fire::cold(const app::Game& g, Stage& stage, int i) {
    if (stage.before->companies[size_t(i)].gone()) return;
    const Track& t = stage.field.tracks[size_t(i)];
    const Moment& m = stage.m;
    const auto [cx, cy] = stage.field.middle(i, m.f);
    const float share = known(stage, g.player, i);
    if (length(from(m, cx, cy, 0)) > 700 || share <= 0) return;
    const auto& bodies = stage.field.bodies(i);
    for (size_t k = 0; k < bodies.size(); ++k) {
        const Item& it = t.cast->items[k];
        const bool horse = it.model == Horse;
        if ((!man(it.model) && !horse) || t.left(k, m.f) || (bodies[k].hide1 && bodies[k].hide0) || !visible(share, t.seed, uint32_t(k), it)) continue;
        const uint32_t h = hashOf(t.seed, uint32_t(k), 77);
        const double turn = m.reel->now() / 3.4 + double(chance(h));
        const auto age = float(turn - std::floor(turn)) * 3.4f;             // one breath in three and a half seconds
        if (age > 1.5f) continue;
        float x, y, yaw;
        bool moving;
        Vec3 e = from(m, cx, cy, 0);
        const float size = drawnSize(length(e));
        stage.field.at(i, k, m.f, size, x, y, yaw, moving), e = from(m, x, y, 0);
        const float d = length(e);
        if (d > 260 || !m.sees(e.x, e.y, e.z, 5)) continue;
        const float tall = horse ? 1.75f : bodies[k].clip1 == Prone || bodies[k].clip1 == Hug ? 0.35f : bodies[k].clip1 == Kneel || bodies[k].clip1 == SitDown ? 1.05f : 1.6f, out = (horse ? 1.2f : 0.2f) + 0.35f * age;
        puff({e.x + std::cos(yaw) * out * size, e.y + std::sin(yaw) * out * size, e.z + (tall + 0.12f * age) * size}, (0.07f + 0.13f * age) * size * (horse ? 1.6f : 1.0f), 0.90f, 0.92f, 0.95f, 0.38f * chill_ * (1 - age / 1.5f) * ramp(260, 160, d), hashOf(h, uint32_t(int64_t(std::floor(turn)))));
    }
}

// In the dark, vehicles on the road show a slit of light if no enemy is near, and whoever rests has a fire or two.
void Fire::lights(const app::Game& g, Stage& stage, int i) {
    if (stage.before->companies[size_t(i)].gone()) return;
    const Track& t = stage.field.tracks[size_t(i)];
    const Moment& m = stage.m;
    const Stance& s = t.s[2];
    const auto [cx, cy] = stage.field.middle(i, m.f);
    const Vec3 mid = from(m, cx, cy, 0);
    if (length(mid) > 5000 || s.alert || t.quiet < 40 || t.cast->housed || known(stage, g.player, i) < 1 || !m.sees(mid.x, mid.y, mid.z, 700)) return;
    if (s.form == Column && s.moving) {
        const auto& bodies = stage.field.bodies(i);
        for (size_t k = 0; k < bodies.size(); ++k) {
            const Item& it = t.cast->items[k];
            if ((it.role != Item::Fighting && !(it.role == Item::Transport && t.cast->travel == Travel::Truck)) || t.left(k, m.f)) continue;
            float x, y, yaw;
            bool moving;
            const float size = drawnSize(length(mid));
            stage.field.at(i, k, m.f, size, x, y, yaw, moving);
            const float real = Field::drawnAs(t, k, m.f, size), c = std::cos(yaw), n = std::sin(yaw);
            const Vec3 e = from(m, x + c * 2.6f * real, y + n * 2.6f * real, 0.9f * real), pool = from(m, x + c * 6.5f * real, y + n * 6.5f * real, 0.15f);
            add(Flash, e, 0.35f * real, 0, 0.35f * dark_, hashOf(t.seed, uint32_t(k)));
            add(Ground, pool, 4.0f * real, rgba(1, 0.78f, 0.45f, 0.10f * dark_), 1, 0);
        }
    } else if (s.form == Rest && !s.moving && stage.now->companies[size_t(i)].men > 0) for (uint32_t q = 0; q < 2; ++q) {      // without a man in sight they are all indoors
        const uint32_t h = hashOf(t.seed, q, 78);
        const Vec3 e = from(m, s.mx + 26 * (chance(h) - 0.5f) - 14, s.my + 40 * (chance(hashOf(h, 1)) - 0.5f), 0.2f);
        const float d = length(e), size = std::min(drawnSize(d), 2.0f), flicker = 0.85f + 0.15f * std::sin(float(std::fmod(m.reel->now() * 9 + double(q) * 2, 6.2832)));
        if (d < 1500) flames(e, 0.45f * size, 0.5f, 2, h, m.reel->now());
        else add(Flash, e, 0.7f * size, 0, 0.6f * dark_, h);
        add(Ground, {e.x, e.y, e.z + 0.1f}, 6.5f * size, rgba(1, 0.55f, 0.22f, 0.28f * dark_ * flicker), 1, h);
    }
}

// At night whoever has the enemy before him sends up a white flare now and then: it climbs for two seconds, hangs on its parachute for twenty and sinks with the wind, and the ground below lies in its light. The battle
// knows nothing of them; they stand only over ground where somebody fires or lies under fire, and of those whom the player's side has not seen only over the men they fire at.
void Fire::flares(const app::Game& g, Stage& stage, int i) {
    const sim::Company& c = stage.now->companies[size_t(i)];
    if (c.gone() || c.men < 20 || (!c.fired && c.suppression < 150) || c.state == sim::State::Routed) return;
    const Track& t = stage.field.tracks[size_t(i)];
    const Moment& m = stage.m;
    if (t.cast->housed || known(stage, g.player, i) < 1) return;
    constexpr double kEvery = 44;                               // seconds on the screen, for each company
    const double clock = m.reel->now() + kEvery * double(chance(hashOf(t.seed, 5)));
    const auto turn = uint32_t(std::floor(clock / kEvery));
    const auto age = float(clock - double(turn) * kEvery);
    const uint32_t h = hashOf(t.seed, turn, 91);
    if (age > 24 || chance(hashOf(h, 1)) > 0.7f) return;
    const auto [cx, cy] = stage.field.middle(i, m.f);
    const float out = 90 + 130 * chance(hashOf(h, 2)), side = 160 * (chance(hashOf(h, 3)) - 0.5f), fx = float(c.faceX) / 1000, fy = float(c.faceY) / 1000;
    const float x = cx + fx * out - fy * side, y = cy + fy * out + fx * side;
    const Vec3 foot = from(m, x, y, 0);
    const float d = length(foot);
    if (d > 6000 || !m.sees(foot.x, foot.y, foot.z, 400)) return;
    const float climb = std::min(age / 2.0f, 1.0f), high = 95 * std::sqrt(climb) - std::max(0.0f, age - 2) * 2.6f, sway = 1.6f * std::sin(age * 1.3f);
    const float bright = age < 2 ? 0.25f : ramp(24, 21, age) * (0.86f + 0.14f * std::sin(age * 23 + 3 * std::sin(age * 7)));
    const Vec3 e{foot.x + wind_.x * age * 1.5f + sway, foot.y + wind_.y * age * 1.5f, foot.z + high};
    const float wide = std::max(0.9f, 2.2f * land_->frame.pixel * d);
    // A white point with a soft ring of light about it, not the star of a shot.
    add(Ground, e, (age < 2 ? 3.0f : 9.0f) * wide, rgba(0.90f, 0.95f, 1, 0.45f * bright * dark_), 1, h);
    add(Ground, e, (age < 2 ? 1.0f : 2.6f) * wide, rgba(1, 1, 1, 0.9f * bright), 1, h);
    add(Streak, {e.x, e.y, e.z - 0.5f * wide}, 0.85f * wide, rgba(0.95f, 0.98f, 1, 1), 9 * bright, h, {0, 0, wide});
    if (age > 0.8f) for (uint32_t q = 0; q < 5; ++q) {          // the thread of smoke above it
        const float u = float(q + 1) * 0.9f;
        puff({e.x + 0.5f * wind_.x * u - sway * 0.2f * float(q), e.y + 0.5f * wind_.y * u, e.z + 2.2f * u}, 0.7f + 0.45f * u, 0.95f, 0.95f, 0.92f, 0.16f * bright * (1 - float(q) / 6), hashOf(h, q, 4));
    }
    if (age > 1.2f) for (uint32_t q = 0; q < 7; ++q) {          // its light on the ground: a wide pool, brightest below it, of pieces that lie on the slope
        const float a = float(q) * 1.0472f, r = q ? 46.0f : 0.0f, px = x + wind_.x * age * 1.5f + std::cos(a) * r, py = y + wind_.y * age * 1.5f + std::sin(a) * r;
        add(Ground, from(m, px, py, 0.4f), q ? 52.0f : 60.0f, rgba(0.95f, 0.97f, 1.0f, (q ? 0.075f : 0.13f) * dark_ * bright), 1, h);
    }
}

bool Fire::visible(float share, uint32_t company, size_t item, const Item& it) {      // as in Figures: of a company half known, half is seen
    return share >= 1 || (share > 0 && share - 0.92f * chance(it.host >= 0 ? hashOf(company, uint32_t(it.host), 41) : hashOf(company, uint32_t(item), 41)) > 0.04f);
}

// Everything src/sound plays, at the same moment and from the same place: flash, smoke, tracer, strike.
void Fire::shots(const app::Game& g, Stage& stage) {
    [[maybe_unused]] Field& field = stage.field;
    const Moment& m = stage.m;
    using sound::Arm;
    for (const Volley& v : field.volleys) {
        const double start = v.from;
        if (m.reel->since(start) < 0 || m.reel->since(double(v.until) + 45) > double(kSmokeLife) + 1) continue;      // a shell may be in the air for 45 seconds
        for (size_t c = 0; c + 1 < v.first.size(); ++c) {
            if (v.first[c] == v.first[c + 1] || c >= field.tracks.size()) continue;
            const Track& t = field.tracks[c];
            const float share = known(stage, g.player, int(c));
            for (uint32_t q = v.first[c]; q < v.first[c + 1]; ++q) {
                const Round& r = v.shots[q];
                const sound::Shot& s = r.s;
                const double fired = start + double(s.at);
                const float age = float(m.reel->since(fired));  // seconds on screen
                if (age < 0 || (!s.kill && s.chance >= sound::share(m.reel->times(fired)))) continue;
                const auto since = float(m.reel->since(fired + double(s.flight)));        // it struck
                if (since > kSmokeLife) continue;
                const uint32_t h = hashOf(uint32_t(c), uint32_t(v.from), uint32_t(s.chance * 1.6e7f) + s.gun);
                const bool seen = share > 0 && r.item >= 0 && visible(share, t.seed, size_t(r.item), t.cast->items[size_t(r.item)]);
                if (age < 3.2f && m.people > 0.3f && !r.unseen) muzzle(r, t, m, age, h, seen);
                if (since < 2.2f && m.people > 0.3f) path(r, t, m, fired, h, seen);
                if (since >= 0 && since < kSmokeLife) strike(s, m, since, h);
            }
        }
    }
}

void Fire::muzzle(const Round& r, const Track& t, const Moment& m, float age, uint32_t h, bool seen) {
    using sound::Arm;
    const sound::Shot& s = r.s;
    const Vec3 base = from(m, s.x, s.y, 0);
    const float d = length(base);
    if (d > kFigureReach) return;
    const float size = r.item >= 0 ? Field::drawnAs(t, size_t(r.item), m.f, drawnSize(d)) : 1;
    const Vec3 at = from(m, s.x + r.ox * size, s.y + r.oy * size, r.up * size);
    if (!m.sees(at.x, at.y, at.z, 600)) return;
    const float ca = std::cos(r.aim), sa = std::sin(r.aim);
    const bool small = sound::small(s.arm), burst = s.rounds > 1;
    const float least = 1.6f * land_->frame.pixel * d;             // or nobody would see from 2 km who fires
    const float w = (s.arm == Arm::Gun105 ? 1.5f : s.arm == Arm::Gun75 ? 1.25f : s.arm == Arm::Gun75Short ? 1.1f : s.arm == Arm::Gun37 ? 0.9f : s.arm == Arm::Gun20 ? 0.55f : s.arm == Arm::Mortar ? 0.6f : 0.4f) * size;
    if (seen && small) {
        for (int q = 0; q < std::min<int>(s.rounds, 14); ++q) if (const float a = age - 0.075f * float(q); a >= 0 && a < 0.065f) add(Flash, at, std::max((burst ? 0.55f : 0.38f) * size, least * (burst ? 1.4f : 1.0f)) * (0.8f + 0.4f * chance(hashOf(h, uint32_t(q)))), 0, 0.8f, hashOf(h, uint32_t(q)));
        const float life = burst ? 1.7f : 0.9f;
        if (age < life) puff({at.x + wind_.x * age, at.y + wind_.y * age, at.z + 0.35f * age}, ((burst ? 0.32f : 0.22f) + 0.5f * age) * size, 0.77f, 0.76f, 0.72f, (burst ? 0.22f : 0.3f) * (1 - age / life), h);
    } else if (seen) {
        if (age < 0.09f) add(Flash, at, 1.25f * w, 0, 1.3f, h);
        if (age < 0.07f) add(Blaze, at, 0.8f * w, rgba(1, 1, 1, 0.9f), 1, h);
        if (age < 3) {
            const float u = age / 3, go = 2.2f * (1 - std::exp(-age * 3));
            for (uint32_t q = 0; q < 2; ++q) puff({at.x + ca * go * w * float(q + 1) * 0.7f + wind_.x * age, at.y + sa * go * w * float(q + 1) * 0.7f + wind_.y * age, at.z + 0.5f * age * float(q)}, (0.6f + 1.5f * std::sqrt(u)) * w, 0.80f, 0.79f, 0.75f, 0.5f * (1 - u), hashOf(h, q));
            if (s.arm >= Arm::Gun75Short) puff({at.x - ca * w, at.y - sa * w, at.z - r.up * size * 0.8f}, (1 + 2 * std::sqrt(u)) * w, 0.78f, 0.69f, 0.52f, 0.35f * (1 - u), hashOf(h, 7));
        }
    }
}

// Everything flies as src/physics has worked it out for its gun and range, by the game's clock, and lands when the battle says.
// One bullet in three is a tracer; a shell is seen as a glint, near its ends and at the top of its arc. Of somebody unseen only
// the last part of the way, for nobody shall learn from it where he stands.
void Fire::path(const Round& r, const Track& t, const Moment& m, double fired, uint32_t h, bool seen) {
    using sound::Arm;
    const sound::Shot& s = r.s;
    const bool small = sound::small(s.arm), burst = s.rounds > 1, direct = small ? burst || chance(h) < 0.2f : s.arm != Arm::Mortar && s.arm < Arm::Gun75;
    if (!direct && small) return;
    const Vec3 end = from(m, s.tx, s.ty, s.armour ? 0.6f + 1.2f * chance(hashOf(h, 13)) : small ? 1.2f * chance(hashOf(h, 13)) : 0.1f), rough = from(m, s.x, s.y, 1);
    const float near_ = std::min(length(end), length(rough)), off = length({(end.x + rough.x) / 2, (end.y + rough.y) / 2, (end.z + rough.z) / 2});
    if (std::min(near_, off) > kFigureReach) return;
    const float size = r.item >= 0 ? Field::drawnAs(t, size_t(r.item), m.f, drawnSize(length(rough))) : 1;
    const Vec3 at = from(m, s.x + r.ox * size, s.y + r.oy * size, r.up * size), way{end.x - at.x, end.y - at.y, end.z - at.z};
    const float far = std::hypot(way.x, way.y), stretch = float(m.reel->stretch(m.t)), gone = float(m.t - fired);
    if (far < 5) return;
    const float ux = way.x / far, uy = way.y / far;
    const physics::Flight f = physics::flightOf(s.arm, far);
    const float eye = std::min(0.024f * stretch, (small ? 17.0f : 26.0f) * s.flight / far);      // so long a thing in flight leaves its mark on the eye, seconds of the game; and never a line across the field
    auto streak = [&](Vec3 a, Vec3 b, float thick, float r_, float g_, float b_, float strength) {     // from tail to head
        const Vec3 mid{(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
        const float d = length(mid), wide = thick * std::sqrt(drawnSize(d)) / (land_->frame.pixel * std::max(d, 1.0f));
        if (d > kFigureReach || !m.sees(mid.x, mid.y, mid.z, length({b.x - a.x, b.y - a.y, b.z - a.z}))) return;
        // It is drawn a pixel wide at least; thinner ones fade instead.
        add(Streak, a, thick * std::sqrt(drawnSize(d)), rgba(r_, g_, b_, 1), strength * std::clamp(wide * 1.6f, 0.16f, 1.0f) * (1 - 0.85f * ramp(2500, 5500, d)), h, {b.x - a.x, b.y - a.y, b.z - a.z});
    };
    for (int q = 0; q < std::min<int>(small ? s.rounds : 1, 14); q += 3) {
        const float a = gone - 0.075f * stretch * float(q), over = a - s.flight;
        if (a < 0) break;
        const float jx = small ? (chance(hashOf(h, uint32_t(q), 3)) - 0.5f) * far * 0.012f : 0;
        if (over < 0 || over < eye) {
            const float head = std::min(a / s.flight, 1.0f), tail = std::max(0.0f, std::min((a - std::max(eye, 5 / f.end)) / s.flight, 1.0f));
            if (head - tail < 1e-4f || (!seen && tail < (direct ? 0.55f : 0.72f))) continue;
            // A long streak bends with the path.
            const int parts = (head - tail) * f.top > 1.5f ? 4 : 1;
            auto point = [&](float u) {
                const physics::Point p = physics::pointOf(s.arm, far, u);
                return Vec3{at.x + way.x * p.along - uy * jx * p.along, at.y + way.y * p.along + ux * jx * p.along, at.z + way.z * p.along + p.up};
            };
            Vec3 was = point(tail);
            for (int k = 1; k <= parts; ++k) {
                const Vec3 b = point(tail + (head - tail) * float(k) / float(parts));
                const float part = float(k) / float(parts);
                if (direct && !(s.arm == Arm::Gun75Short && !s.armour)) streak(was, b, small ? 0.05f : 0.09f, 1, small ? 0.62f : 0.75f, small ? 0.28f : 0.45f, (small ? 7.0f : 10.0f) * part);
                else streak(was, b, s.arm == Arm::Gun105 ? 0.10f : 0.075f, 1, 0.93f, 0.82f, 1.6f * part * (0.35f + (1 - dark_)));
                was = b;
            }
            continue;
        }
        // What glances off.
        const uint32_t p = hashOf(h, uint32_t(q), 71);
        if (s.kill || (s.armour ? small ? chance(p) > 0.35f : chance(p) > 0.75f : !physics::glances(s.arm, far, p))) continue;
        const float past = float(m.reel->since(fired + double(s.flight))) - 0.075f * float(q);          // on the screen: it is a flourish of its own
        physics::Bounce b, c;
        if (!physics::bounceOf(p, past, b) || !physics::bounceOf(p, std::max(0.0f, past - 0.045f), c)) continue;
        auto place = [&](const physics::Bounce& o) { return Vec3{end.x + ux * o.ahead - uy * o.side, end.y + uy * o.ahead + ux * o.side, end.z + 0.2f + o.up}; };
        streak(place(c), place(b), small ? 0.045f : 0.08f, 1, 0.55f, 0.25f, (small ? 5.0f : 7.0f) * std::max(0.0f, 1 - past / 1.6f));
    }
}

void Fire::strike(const sound::Shot& s, const Moment& m, float since, uint32_t h) {
    using sound::Arm;
    const Vec3 e = from(m, s.tx, s.ty, 0);
    const float d = length(e);
    if (d > reach || !m.sees(e.x, e.y, e.z, 120)) return;
    const float size = std::min(drawnSize(d), 3.2f);
    const bool small = sound::small(s.arm), solid = s.armour && s.arm != Arm::Gun75 && s.arm != Arm::Gun75Short && s.arm != Arm::Gun105 && s.arm != Arm::Mortar;
    if (small || solid) {
        if (d > 3500) return;
        if (s.armour) {                                         // it rings on the plate
            if (since < 0.08f) add(Flash, {e.x, e.y, e.z + 1.1f * size}, (small ? 0.25f : 0.9f) * size, 0, 0.9f, h);
            if (!small && since < 1.2f) puff({e.x, e.y, e.z + (1.1f + since) * size}, (0.4f + since) * size, 0.6f, 0.58f, 0.55f, 0.4f * (1 - since / 1.2f), h);
            return;
        }
        // Every round throws up its own spurt, in a long narrow patch along the line of fire, and the dust of them hangs a moment. [the patch is ours]
        const float fx = s.tx - s.x, fy = s.ty - s.y, far = std::max(1.0f, std::hypot(fx, fy)), ux = fx / far, uy = fy / far, deep = s.rounds > 1 ? 2.5f + 0.014f * far : 0.0f;
        const float wet = std::max(powder_, 1 - dry_);
        for (int q = 0; q < std::min<int>(s.rounds, small_ ? 6 : 14); ++q) if (const float a = since - 0.075f * float(q); a >= 0 && a < 1.6f) {
            const uint32_t p = hashOf(h, uint32_t(q), 17);
            const float along = (chance(p) + chance(hashOf(p, 2)) - 1) * deep, over = (chance(hashOf(p, 1)) + chance(hashOf(p, 3)) - 1) * deep * 0.22f;
            const Vec3 o = from(m, s.tx + ux * along - uy * over, s.ty + uy * along + ux * over, 0);
            const float tall = (small ? 0.75f : 1.8f) * (0.7f + 0.7f * chance(hashOf(p, 4)));
            if (a < 0.6f) add(Spray, o, tall * size * (0.6f + 0.7f * std::sqrt(a / 0.6f)), rgba(0.58f, 0.49f, 0.35f, (1 - a / 0.6f) * 0.95f), 0, p);
            if (a < 1.6f && wet < 0.9f) puff({o.x + wind_.x * a, o.y + wind_.y * a, o.z + (0.25f + 0.5f * a) * tall * size}, (0.35f + 0.45f * std::sqrt(a)) * tall * size, 0.74f, 0.66f, 0.50f, 0.34f * (1 - wet) * (1 - a / 1.6f), p);
        }
        return;
    }
    const float big = (s.arm == Arm::Gun105 ? 1.0f : s.arm == Arm::Gun75 ? 0.8f : s.arm == Arm::Gun20 ? 0.16f : s.arm == Arm::Gun37 ? 0.30f : 0.62f) * (0.8f + 0.4f * chance(h)) * size;
    if (!s.smoke) { blast(e, since, big, big < 0.4f * size ? 0.6f : 1, h); return; }
    for (uint32_t q = 0; q < 4; ++q) {                          // a smoke shell: a white cloud that stays low
        const uint32_t p = hashOf(h, q, 9);
        const float u = since / kSmokeLife, a = 6.28f * chance(p), out = (1 + 5 * (1 - std::exp(-since))) * big;
        puff({e.x + std::cos(a) * out + wind_.x * since, e.y + std::sin(a) * out + wind_.y * since, e.z + (1 + 1.6f * std::sqrt(since)) * big}, (1.5f + 4 * std::sqrt(u)) * big, 0.90f, 0.90f, 0.88f, 0.7f * (1 - u) * ramp(0, 0.03f, u), p);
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
        const Vec3 at{e.x + std::cos(a) * out + wind_.x * age * 1.4f, e.y + std::sin(a) * out + wind_.y * age * 1.4f, e.z + (0.8f + 1.3f * float(q) * (1 - std::exp(-age * 2)) + 0.5f * age) * s};
        const float dark = 0.36f + 0.26f * u + 0.05f * float(q % 3);
        puff(at, (1.3f + 3.0f * std::sqrt(u)) * s, dark * 1.08f, dark, dark * 0.84f, 0.75f * (1 - u) * ramp(0, 0.03f, u), p, age < 0.25f ? 0.5f * (1 - age * 4) : 0);
    }
    // What hangs over the place when the smoke has torn: dust, and haze of the powder, wide and thin.
    if (small > 0.8f && age > 0.6f) for (uint32_t q = 0; q < (small_ ? 2u : 3u); ++q) {
        const uint32_t p = hashOf(h, q, 14);
        const float life = 8 + 2.4f * chance(p), u = age / life;
        if (u >= 1) continue;
        const float a = 6.28f * chance(hashOf(p, 1)), out = (1.2f + 2.6f * std::sqrt(u)) * s, tone = 0.60f + 0.08f * chance(hashOf(p, 2));
        puff({e.x + std::cos(a) * out + wind_.x * age * 1.6f, e.y + std::sin(a) * out + wind_.y * age * 1.6f, e.z + (1.4f + 0.45f * age) * s}, (2.4f + 4.6f * std::sqrt(u)) * s, tone, tone * 0.94f, tone * 0.82f, 0.30f * dry_ * (1 - u) * ramp(0.05f, 0.2f, u), p);
    }
}

// The bombs of dive bombers: one of 250 kg from each, and four of 50 kg around it.
void Fire::raids(Field& field, const Moment& m) {
    for (const sound::Raid& r : field.raids) {
        if (r.state != sound::Raid::Hits) continue;
        const sound::Point c = r.aim(*m.reel);
        for (int k = 0; k < r.aircraft; ++k) {
            const float age = r.since(k, *m.reel);
            if (age < 0 || age > kSmokeLife * 1.6f) continue;
            const sound::Point t = r.target(k);
            const uint32_t h = hashOf(uint32_t(r.tick), uint32_t(k), 90);
            const Vec3 e = from(m, c.x + t.x, c.y + t.y, 0);
            const float d = length(e);
            if (d > reach || !m.sees(e.x, e.y, e.z, 200)) continue;
            const float s = std::min(drawnSize(d), 2.6f);
            blast(e, age, 2.7f * s, 1.6f, h);
            for (uint32_t q = 0; q < 4; ++q) {
                const sound::Point o = r.small(k, q);
                const float late = age - 0.08f * float(q + 1);
                if (late > 0 && late < kSmokeLife) blast(from(m, c.x + t.x + o.x, c.y + t.y + o.y, 0), late, 1.1f * s, 1, hashOf(h, q, 2));
            }
        }
    }
}

// Rising smoke from a fire on the ground. `left` runs from 1, burning well, to 0, dying; `age` in seconds on screen.
void Fire::plume(Vec3 e, float s, float age, float left, bool black, uint32_t hash, double clock) {
    const float every = (black ? 0.42f : 0.7f) * (small_ ? 1.5f : 1.0f), life = black ? 10 + 12 * left : 3.5f;
    const double turn = clock / every;
    const int64_t last = int64_t(std::floor(turn));
    for (int q = int(life / every); q >= 0; --q) {
        const float a = float(turn - double(last - q)) * every;
        if (a > age || a > life) continue;                      // from before it was hit
        const uint32_t p = hashOf(hash, uint32_t(last - q), 31);
        const float u = a / life, r = (chance(p) - 0.5f) * 0.9f;
        const float up = (black ? 1.7f : 1.2f) + (black ? 3.9f : 1.4f) * a * (1 - 0.42f * u);
        Vec3 at{e.x + (wind_.x * a * a * 0.11f + r * (0.4f + a * 0.4f)) * s, e.y + (wind_.y * a * a * 0.11f + (chance(hashOf(p, 1)) - 0.5f) * (0.4f + a * 0.4f)) * s, e.z + up * s};
        const float tone = black ? 0.10f + 0.24f * u + 0.16f * (1 - left) + 0.05f * chance(hashOf(p, 3)) : 0.50f + 0.15f * u;
        puff(at, (black ? 1.1f + 6.2f * std::pow(u, 0.8f) : 0.5f + 1.4f * u) * s, tone, tone * 0.98f, tone * 0.96f, (black ? 0.62f * (0.45f + 0.55f * left) : 0.35f) * ramp(1, 0.45f, u) * ramp(0, 0.05f, u), p, black && left > 0.45f ? 0.35f * ramp(0.05f, 0, u) : 0);
    }
}
void Fire::flames(Vec3 e, float s, float wide, int many, uint32_t hash, double clock) {      // each for a second or two, then another beside it
    for (uint32_t q = 0; q < uint32_t(many); ++q) {
        const float lasts = 1.1f + 1.2f * chance(hashOf(hash, q, 5));
        const double turn = clock / double(lasts) + double(chance(hashOf(hash, q, 6)));
        const uint32_t p = hashOf(hash, uint32_t(int64_t(std::floor(turn)) & 0xffffff), q);
        const float u = float(turn - std::floor(turn)), grow = std::sin(3.1416f * std::min(1.0f, 1.25f * u)) * 0.5f + 0.5f;
        add(Tongue, {e.x + (chance(p) - 0.5f) * wide * s, e.y + (chance(hashOf(p, 1)) - 0.5f) * wide * s, e.z - 0.3f * s + 0.5f * chance(hashOf(p, 2)) * s}, (0.9f + 0.9f * chance(hashOf(p, 3))) * grow * s, rgba(1, 1, 1, 1), ramp(0, 0.18f, u) * ramp(1, 0.75f, u), p);
    }
}

// What the battle has standing in the air: burning villages and smoke screens.
void Fire::air(const app::Game& g, Stage& stage) {
    [[maybe_unused]] Field& field = stage.field;
    const Moment& m = stage.m;
    const sim::Battle &a = *stage.before, &b = *stage.now;
    const double minute = stage.minutes();
    const double clock = m.reel->now();
    // The battle moves smoke once a minute, by all of it, in the first beat; here it drifts there until the minute ends.
    const int moved = b.beat ? b.tick + 1 : b.tick;
    const float togo = float(std::clamp(moved - minute, 0.0, 1.0));
    for (const sim::Smoke& o : b.smokes) {
        const float drift = o.fixed ? 0.0f : 1.0f, wx = drift * float(b.weather.windX), wy = drift * float(b.weather.windY);
        const bool old = std::any_of(a.smokes.begin(), a.smokes.end(), [&](const sim::Smoke& s) { auto at = [&](float k) { return std::fabs(float(s.x) - float(o.x) + k * wx) < 2 && std::fabs(float(s.y) - float(o.y) + k * wy) < 2; }; return s.until == o.until && s.radius == o.radius && (at(0) || at(1)); });
        const float x = float(o.x) - wx * togo, y = float(o.y) - wy * togo;
        const float in = old ? 1 : m.f, left = float(o.until - minute), r = float(o.radius);
        const Vec3 c = from(m, x, y, 0);
        const float d = length(c);
        if (d > reach || !m.sees(c.x, c.y, c.z, r * 3 + 150)) continue;
        const uint32_t h = hashOf(uint32_t(o.until), uint32_t(o.radius), uint32_t(o.fixed ? o.x * 7 + o.y : o.until * 3 + int(std::lround(double(o.y) - b.weather.windY * double(moved))) + int(std::lround(double(o.x) - b.weather.windX * double(moved)))));
        if (o.fixed) {                                          // houses on fire: flames out of the very houses, if somebody knows which
            std::vector<const app::Game::Ember*> houses;
            for (const auto& q : g.embers) if (q.kind == app::Game::Ember::House && std::hypot(q.x - m.ox - double(x), q.y - m.oy - double(y)) < double(r) + 40) houses.push_back(&q);
            const float s = 1.9f * std::sqrt(drawnSize(d)), k = in * ramp(0, 15, left);
            for (uint32_t q = 0; q < 4; ++q) {
                const uint32_t p = hashOf(h, q, 61);
                const float t = 6.28f * (float(q) + chance(p)) / 4, w = r * (0.15f + 0.45f * chance(hashOf(p, 1)));
                const app::Game::Ember* at = houses.empty() ? nullptr : houses[p % houses.size()];
                const Vec3 e = at ? from(m, float(at->x - m.ox), float(at->y - m.oy), at->up + 1) : from(m, x + std::cos(t) * w, y + std::sin(t) * w, 2.5f);
                plume(e, s * (0.75f + 0.5f * chance(hashOf(p, 2))), 100 * in, std::max(0.1f, 0.75f * k), true, p, clock + 10 * chance(p));
                if (left > 12 && d < 4000 && houses.empty()) flames(e, s * 0.62f, 3.2f, small_ ? 2 : 3, p, clock);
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
}

// Houses on fire, and the dust of what falls down: src/physics.
void Fire::embers(const app::Game& g, const Moment& m) {
    const double clock = m.reel->now();
    for (const auto& o : g.embers) {
        Moment here = m;
        here.ox = o.x, here.oy = o.y;
        const Vec3 e = from(here, 0, 0, o.up);
        const float d = length(e);
        if (d > reach || !m.sees(e.x, e.y, e.z, 200)) continue;
        if (o.kind == app::Game::Ember::Burst) { blast(e, o.age, o.size * std::min(drawnSize(d), 3.2f), 1, o.id); continue; }
        if (o.kind == app::Game::Ember::Dust) {
            for (uint32_t q = 0; q < (small_ ? 4u : 7u); ++q) {
                const uint32_t p = hashOf(o.id, q, 81);
                const float life = 4.0f + 8 * chance(p) * std::min(1.0f, o.size / 8), u = o.age / life;
                if (u >= 1) continue;
                const float a = 6.28f * chance(hashOf(p, 1)), out = o.size * (0.25f + 0.9f * (1 - std::exp(-o.age * 1.4f))) * (0.4f + 0.6f * chance(hashOf(p, 2)));
                puff({e.x + std::cos(a) * out + wind_.x * o.age, e.y + std::sin(a) * out + wind_.y * o.age, e.z + 0.5f * o.age * chance(hashOf(p, 3)) + 0.15f * o.size}, o.size * (0.30f + 0.55f * std::sqrt(u)), 0.66f, 0.60f, 0.50f, 0.62f * (1 - u) * ramp(0, 0.04f, u), p);
            }
            continue;
        }
        if (o.size < 3) {                                       // straw: a stook or a cock of hay burns low and quick, and smokes white
            plume(e, 0.55f * o.size, o.age, std::max(0.1f, o.strong), false, o.id, clock);
            if (o.strong > 0.15f && d < 1500) flames(e, 0.42f * o.size * (0.6f + 0.6f * o.strong), 1.6f, 2, o.id, clock);
            if (dark_ > 0.1f) add(Ground, {e.x, e.y, e.z - o.up + 0.3f}, 3.2f * o.size, rgba(1, 0.48f, 0.18f, 0.07f * dark_ * o.strong), 1, o.id);
            continue;
        }
        const float s = std::clamp(o.size / 9, 0.5f, 1.8f);
        for (uint32_t q = 0; q < (small_ ? 1u : 2u); ++q) {
            const uint32_t p = hashOf(o.id, q, 82);
            const Vec3 at{e.x + (chance(p) - 0.5f) * o.size * 0.5f, e.y + (chance(hashOf(p, 1)) - 0.5f) * o.size * 0.5f, e.z};
            plume(at, s * (0.8f + 0.5f * chance(hashOf(p, 2))), o.age, std::max(0.1f, o.strong), true, p, clock + 10 * chance(p));
            if (o.strong > 0.25f && d < 3000) flames({e.x, e.y, e.z - 0.2f * s}, s * (0.42f + 0.55f * o.strong), std::max(4.0f, 0.62f * o.size / (s * (0.42f + 0.55f * o.strong))), small_ ? 9 : 10, p, clock);        // all along the roof
        }
        if (dark_ > 0.1f) add(Ground, {e.x, e.y, e.z - o.up + 0.3f}, 4.6f * o.size, rgba(1, 0.46f, 0.17f, (0.085f + 0.015f * std::sin(float(std::fmod(clock * 9 + double(o.id % 64), 6.2832)))) * dark_ * o.strong), 1, o.id);
    }
}

void Fire::wrecks(const app::Game& g, Stage& stage) {
    [[maybe_unused]] Field& field = stage.field;
    const Moment& m = stage.m;
    const double minute = stage.minutes();
    const double clock = m.reel->now();
    for (const Fallen& o : field.fallen) {
        if ((o.kind != Fallen::Burnt && o.kind != Fallen::Broken) || o.born > minute) continue;
        if (!field.shows(o, g.player)) continue;
        const float old = float(minute - o.born), age = m.since(o.born), burns = o.kind == Fallen::Burnt ? 70 + 80 * chance(o.hash) : 9.0f;
        if (old > burns) continue;
        float x, y;
        const float s = Field::drawnAs(o, drawnSize(length(from(m, o.x, o.y, 0))));
        field.lies(o, s, x, y);
        Vec3 e = from(m, x, y, 0);
        const float d = length(e);
        if (d > reach || !m.sees(e.x, e.y, e.z, 260)) continue;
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

void Fire::begin(app::View& v) { list_.clear(), count = 0, small_ = v.gpu.small, land_ = &v.terrain, exag_ = v.terrain.frame.exag;
    const map::Sky& k = v.terrain.sky;
    const bool fair = v.terrain.fair;
    powder_ = fair ? 0 : ramp(2, 8, k.snow) * ramp(1.5f, -1, k.celsius), dry_ = fair ? 1 : ramp(0.21f, 0.09f, k.mud) * ramp(0.15f, 0, k.rain) * ramp(1, 0, k.snow);
    const float w = std::hypot(k.windX, k.windY), blow = fair || w < 0.5f ? 0 : std::clamp(0.22f * w, 0.35f, 2.2f) / w;     // metres a second on screen
    wind_ = blow > 0 ? Vec3{k.windX * blow, k.windY * blow, 0} : Vec3{0.85f, 0.35f, 0};
    dark_ = fair ? 0 : ramp(-0.03f, -0.12f, k.sun), chill_ = fair ? 0 : ramp(5, -3, k.celsius);
}
void Fire::add(app::View& v, const app::Game& g, Stage& stage) {
    if (v.camera.dist > reach) return;
    air(g, stage), wrecks(g, stage), shots(g, stage), raids(stage.field, stage.m);
    if (v.camera.dist < kFigureReach && stage.m.people > 0.3f) for (size_t i = 0; i < stage.field.tracks.size(); ++i) {
        dust(g, stage, int(i));
        if (chill_ > 0.05f && v.camera.dist < 500) cold(g, stage, int(i));
        if (dark_ > 0.05f) lights(g, stage, int(i));
        if (dark_ > 0.35f) flares(g, stage, int(i));
    }
}
void Fire::chimney(const Moment& m, float up, float size, bool moves, uint32_t hash, const std::function<void(double, float&, float&)>& at, double gone) {
    float x, y;
    if (moves) {
        const double gap = 6.5 * double(size), whole = std::floor(gone / gap);
        for (int q = 0; q < 34; ++q) {                          // a cloud for every so many metres, each the same as long as it is there
            const double back = gone - (whole - q) * gap;
            const float u = float(back / (34 * gap));
            at(back, x, y);
            const uint32_t h = hashOf(hash, uint32_t(int64_t(whole) - q));
            Vec3 e = from(m, x, y, up);
            e.x += wind_.x * u * 26 * size + (chance(h) - 0.5f) * (1 + 5 * u) * size, e.y += wind_.y * u * 26 * size + (chance(hashOf(h, 2)) - 0.5f) * (1 + 5 * u) * size, e.z += (1.5f + 13 * std::sqrt(u)) * size;
            const float grey = 0.42f + 0.38f * u + 0.10f * chance(hashOf(h, 3));
            puff(e, (1.0f + 8.5f * std::sqrt(u)) * size, grey, grey, grey * 1.02f, 0.62f * (1 - u) * (1 - u) * ramp(0, 0.02f, u), h);
        }
        return;
    }
    at(0, x, y);
    for (int q = 0; q < 6; ++q) {
        const double turn = m.reel->now() / 9 + double(q) / 6;
        const float u = float(turn - std::floor(turn));
        const uint32_t h = hashOf(hash, uint32_t(q), uint32_t(int64_t(turn)));
        Vec3 e = from(m, x, y, up);
        e.x += wind_.x * u * 7 * size, e.y += wind_.y * u * 7 * size, e.z += 9 * u * size;
        puff(e, (0.7f + 3.2f * u) * size, 0.66f, 0.66f, 0.67f, 0.34f * (1 - u) * ramp(0, 0.1f, u), h);
    }
}
void Fire::end(app::View& v, const std::vector<Figures::Mark>& marks) {
    if (list_.empty() && marks.empty()) return;
    // The land shrinks smoke out of sight at the end of its reach, and paint goes on from back to front.
    order_.clear();
    for (size_t i = 0; i < list_.size(); ++i) {
        Sprite& s = list_[i];
        const float d = length(s.at);
        order_.push_back({-d, uint32_t(i)});
        if (d > reach * 0.75f && s.kind != Streak) s.size *= std::max(0.0f, (reach - d) / (reach * 0.25f));
    }
    std::sort(order_.begin(), order_.end());
    sprites_ = v.gpu.alloc<Sprite>(list_.size() + marks.size() * 2);
    size_t at = 0;
    for (const Figures::Mark& k : marks) {
        if (k.dark > 0.01f) sprites_.map[at++] = {{k.x, k.y, k.z + 0.15f}, k.size, {0, 0, 0}, 0, k.ours ? rgba(0.075f, 0.105f, 0.165f, k.dark) : rgba(0.185f, 0.070f, 0.050f, k.dark), Ground, 0, 0};
        if (k.chosen) sprites_.map[at++] = {{k.x, k.y, k.z + 0.18f}, k.size * 1.12f, {0, 0, 0}, -1, rgba(0.93f, 0.93f, 0.86f, 0.80f), Ground, 0, 0};
    }
    for (size_t i = 0; i < order_.size(); ++i) sprites_.map[at++] = list_[order_[i].second];
    count = int(at);
}

void Fire::draw(app::View& v) {
    if (!count) return;
    v.gpu.use(pipeline_, {&sprites_.buffer}, {v.terrain.land()});
    v.gpu.draw(6, uint32_t(count), 0, sprites_.first);
}
}  // namespace units
