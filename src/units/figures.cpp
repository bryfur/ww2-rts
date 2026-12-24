#include "figures.hpp"
#include "dig.hpp"
#include "looks.hpp"
#include "packed.hpp"
#include "rides.hpp"
#include "physics/flight.hpp"
#include <chrono>
#include <cstring>
#include <string>
#include "units_figure_vert.h"
#include "units_figure_frag.h"

namespace units {
namespace {
constexpr float kPi = 3.14159265f;
uint32_t snorm2(float x, float y) {
    auto q = [](float v) { return uint32_t(uint16_t(int16_t(std::clamp(v, -1.0f, 1.0f) * 32767))); };
    return q(x) | q(y) << 16;
}
uint32_t tintOf(float r, float g, float b, float grey = 0) {     // 1 leaves the colour as it is
    auto q = [](float v) { return uint32_t(std::clamp(v * 127.5f, 0.0f, 255.0f)); };
    return q(r) | q(g) << 8 | q(b) << 16 | q(grey * 2) << 24;
}
uint32_t shade(uint32_t hash, float by) { float k = 1 + (chance(hash) - 0.5f) * by; return tintOf(k, k, k * (1 + (chance(hashOf(hash, 9)) - 0.5f) * by * 0.5f)); }
// The cloth of a company comes from one bale, and every man has worn his own.
uint32_t cloth(uint32_t company, uint32_t man) {
    const float k = (0.93f + 0.14f * chance(hashOf(company, 51))) * (0.96f + 0.08f * chance(man)), warm = (chance(hashOf(company, 52)) - 0.5f) * 0.05f;
    return tintOf(k * (1 + warm), k, k * (1 - warm));
}
uint32_t coat(uint32_t hash) {                                  // horses: bay, chestnut, black, a few greys
    float r = chance(hash);
    return r < 0.45f ? tintOf(1, 1, 1) : r < 0.7f ? tintOf(1.22f, 1.06f, 0.92f, 0.15f) : r < 0.88f ? tintOf(0.55f, 0.55f, 0.6f, 0.3f) : tintOf(1.6f, 1.6f, 1.6f, 0.45f);
}
}  // namespace

Moment momentOf(const app::View& v, const app::Game& g) {
    Moment m;
    v.camera.eye(m.ex, m.ey, m.ez);
    m.ox = g.scene.x, m.oy = g.scene.y, m.f = g.between(), m.t = g.minutes() * 60;
    m.reel = &g.reel, m.hurry = float(std::max(1.0, g.speed * 60)) / drawnSize(float(v.camera.dist));
    const float* q = v.terrain.frame.viewProj.m;
    for (int i = 0; i < 4; ++i) {
        float w = q[i * 4 + 3], x = q[i * 4], y = q[i * 4 + 1];
        m.planes[0][i] = w + x, m.planes[1][i] = w - x, m.planes[2][i] = w + y, m.planes[3][i] = w - y, m.planes[4][i] = w;
    }
    return m;
}
float knows(const Stage& s, sim::Side player, int company) {
    const auto i = size_t(company);
    const sim::Company &a = s.before->companies[i], &b = s.now->companies[i];
    if (seeAll() || b.side == player) return 1000;
    if (s.fought) return float(a.seen) + float(b.seen - a.seen) * s.f;
    return i < s.eyes[0].size() && i < s.eyes[1].size() ? float(s.eyes[0][i]) + float(s.eyes[1][i] - s.eyes[0][i]) * s.f : 0;
}
float known(const Stage& s, sim::Side player, int company) { return std::clamp((knows(s, player, company) - 300) / 300, 0.0f, 1.0f); }

void Figures::init(app::View& v) {
    Gpu& gpu = v.gpu;
    usePack(v);
    const size_t vb = models_.vertices.size() * sizeof(Vertex), bb = models_.bones.size() * sizeof(Bone);
    mesh_ = gpu.buffer(vb), bones_ = gpu.buffer(bb);
    gpu.write(mesh_, 0, models_.vertices.data(), vb), gpu.write(bones_, 0, models_.bones.data(), bb);
    PipelineInfo p{.vert = units_figure_vert, .frag = units_figure_frag, .buffers = 3, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples};
    pipeline_ = gpu.pipeline(p);
    PipelineInfo d{.vert = units_figure_vert, .buffers = 3, .depth = Format::Depth, .compare = Compare::Less, .bias = 1.5f};
    shadow_ = gpu.pipeline(d);
}
void Figures::shutdown(Gpu& gpu) {
    gpu.destroy(mesh_), gpu.destroy(bones_), gpu.destroy(pipeline_), gpu.destroy(shadow_);
}

void Figures::add(Model m, float dist, const Figure& f) {
    const float tall = (man(m) ? 1.8f : horse(m) ? 2.2f : 3.5f) * f.scale / (dist * pixel_);         // pixels
    list_[m][tall < (man(m) || horse(m) ? 13.0f : 20.0f)].push_back(f);
}

void Figures::tread(Model m, const Figure& f, const Pose& p) const {
    using render::Trodden;
    const double x = ex_ + f.x, y = ey_ + f.y;
    const auto disc = [&](float r) { trodden_->press(x, y, r * f.scale, 0, 0, Trodden::Gone); };
    const auto wheels = [&](float apart, float wide, float ahead) {
        const float s = std::sin(f.yaw) * apart / 2 * f.scale, c = std::cos(f.yaw) * apart / 2 * f.scale;
        trodden_->press(x - s, y + c, wide / 2, ahead * f.scale, f.yaw, Trodden::Flat), trodden_->press(x + s, y - c, wide / 2, ahead * f.scale, f.yaw, Trodden::Flat);
    };
    if (m == Foxhole) return disc(1.0f);
    if (m == GunPit) return disc(2.7f);
    if (m == Crater) return disc(1.1f);
    if (p.burnt) return trodden_->press(x, y, 1.0f * f.scale, 1.6f * f.scale, f.yaw, Trodden::Gone);
    if (tracked(m) || m == HalfTrack) return wheels(1.9f, 0.40f, 1.5f);
    if (m == Motorcycle || horse(m)) return trodden_->press(x, y, 0.12f, 0.7f * f.scale, f.yaw, Trodden::Flat);
    if (gun(m) || (m >= Car222 && m < GermanTruck) || (m >= GermanTruck && m <= Kitchen && m != Bicycle)) wheels(1.5f, 0.24f, 1.4f);
}
// A thing with all that belongs to it. `up` leans the parts with the whole, to first order.
void Figures::show(Model m, float dist, Figure f, const Pose& p) {
    if (dist < render::Trodden::kNear) tread(m, f, p);
    if (packed(m, dist, f, p)) return;
    f.pose = frameOf(p.clip, p.phase);
    add(m, dist, f);
    if (man(m) || horse(m)) return;
    const float yaw = towed(m) ? f.yaw + kPi : f.yaw, c = std::cos(yaw), s = std::sin(yaw), nx = float(int16_t(f.up & 0xffff)) / 32767, ny = float(int16_t(f.up >> 16)) / 32767;
    auto part = [&](Vec3 at) {                                  // a place on it
        const float side = at.x * c - at.y * s, up = at.x * s + at.y * c;
        Figure u = f;
        u.x += (side + nx * at.z) * f.scale, u.y += (up + ny * at.z) * f.scale, u.z += (at.z - nx * side - ny * up) * f.scale;
        return u;
    };
    Mount on;
    for (int q = 0; turretOf(m, q, on); ++q) {
        Figure u = part(on.at);
        u.yaw = p.aims ? p.aim : yaw + (m == TrainGuns && q ? kPi : 0);
        if (p.thrown) u.up = snorm2(0.35f, 0.15f);
        add(on.turret, dist, u);
    }
    if (p.outside < 0 || m == PzCommand || m == Car222 || m == Wz34 || m == Ba10) return;
    const bool open = m != Tks && m != Tk3;
    const float up = !open ? 0.12f : turretOf(m, 0, on) ? on.at.z - (m == Pz4 ? 0.05f : 0.45f) : 0.35f;
    Figure u = part({m == Pz4 ? -0.52f : !open ? -0.3f : on.at.x - 0.15f, !open ? 0.25f : m == Pz4 ? 0 : on.at.y, up + (p.outside ? 0.1f : 0.0f)});
    u.pose = frameOf(p.outside ? Drive : Observe, 0.2f), u.up = 0, u.tint = tintOf(0.45f, 0.45f, 0.48f, 0.4f);
    add(bareOf(p.nation), dist, u);
}

void Figures::slope(const app::View& v, const Moment& m, float x, float y, float r, float& nx, float& ny) const {
    const float a = (ground(v, m, x + r, y) - ground(v, m, x - r, y)) / (2 * r), b = (ground(v, m, x, y + r) - ground(v, m, x, y - r)) / (2 * r), l = 1 / std::sqrt(1 + a * a + b * b);
    nx = -a * l, ny = -b * l;
}

// Where it is at f, a towed gun behind whatever draws it. Before the beat it came straight on; f may lie outside of 0..1.
physics::Pose Figures::poseOf(const Track& t, size_t k, float f, float size) const {
    const Body& o = t.bodies[k];
    const Item& it = t.cast->items[k];
    float x, y, yaw;
    bool moving;
    Field::at(t, k, std::clamp(f, 0.0f, 1.0f), size, x, y, yaw, moving);
    if (f < 0 || f > 1) {
        const float way = (f < 0 ? f * o.came : o.down > 0 || !moving ? 0 : (f - 1) * o.far / (o.dt * t.secs)) * t.secs;
        x += std::cos(yaw) * way, y += std::sin(yaw) * way;
    }
    physics::Pose p{x, y, yaw};
    if (o.march0 && o.march1 && towed(it.marching) && it.host >= 0 && !man(t.cast->items[size_t(it.host)].model)) {
        const auto h = size_t(it.host);
        const Item& by = t.cast->items[h];
        const physics::Pose hook = physics::hookOf(chassisOf(by.marching, by.look, whoIs(t.seed, h)), poseOf(t, h, f, size), size);
        p = physics::drawn(chassisOf(it.marching, it.look, whoIs(t.seed, k)), p, hook.x, hook.y, size);
    }
    return p;
}
void Figures::ride(const app::View& v, const Track& t, size_t k, const Moment& m, float size, float kick, float aim, bool fine, Body& o, Figure& f) const {
    const Item& it = t.cast->items[k];
    const Model model = o.march0 && o.march1 ? it.marching : it.model;
    const physics::Chassis& c = chassisOf(model, it.look, whoIs(t.seed, k));
    const float exag = v.terrain.frame.exag, stretch = float(m.reel->stretch(m.t)), beat = t.secs / stretch;         // seconds on screen
    const physics::Height ground_ = [&](float x, float y) { return ground(v, m, x, y) * exag; };
    physics::Push pushes[4];
    size_t n = 0;
    if (fine) for (const Body::Push& p : o.push) if (const float ago = m.f * beat - p.at / stretch; p.lasts > 0 && ago > 0 && ago < 6) pushes[n++] = {ago, p.lasts / stretch, std::clamp(p.pull * stretch * stretch / size, -3.5f, 3.5f), 0};
    physics::Kick blow{kick, 0, 0};
    if (kick < 4) {
        const physics::Gun& g = physics::gunOf(arm_[k]);
        const float hard = physics::kickOf(g.calibre, g.speed, g.kilos, c.tonnes), off = aim - f.yaw;
        blow.ahead = -hard * std::cos(off), blow.left = -hard * std::sin(off);
    }
    const physics::Ride r = physics::rideOf(c, [&](float ago) { return poseOf(t, k, m.f - ago / beat, size); }, size, ground_, {pushes, n}, {&blow, size_t(kick < 4)}, fine);
    o.z = r.stand.z / exag, o.nx = r.stand.nx / exag, o.ny = r.stand.ny / exag, o.rides = ridesOf(r);
    if (towed(model)) o.rides = render::Models::rides(0, -r.body.up, -r.body.roll, 0);
}

// Everybody in one company, or in a party on its own.
void Figures::draw(app::View& v, Field& field, const Moment& m, Track& t, uint32_t seed, float share) {
    const Stance &a = t.s[1], &b = t.s[2];
    const double stage_ = m.t / 60;                             // minutes, for what people do by the clock
    const float exag = v.terrain.frame.exag;
    const auto [cx, cy] = Field::middle(t, m.f);
    const float px = float(m.ox + cx - m.ex), py = float(m.oy + cy - m.ey), pz = ground(v, m, cx, cy) * exag - float(m.ez);
    const float reach = 330 + t.cast->column / 2 + std::max(a.side, b.side) * 2, d = std::sqrt(px * px + py * py + pz * pz);
    if (share <= 0 || m.people <= 0 || d - reach > kFigureReach || !m.sees(px, py, pz, reach + 60)) return;
    if (d < 3500) field.land.want(v.world, m.ox + cx, m.oy + cy);
    field.bodies(t, seed);
    if (t.held && m.f < 1) {                                    // as the last beat left them
        Moment last = m;
        last.f = 1;
        return draw(v, field, last, t, seed, share);
    }
    auto fade = [](float d) { return std::clamp((kFigureReach - d) / 2200, 0.0f, 1.0f); };
    const Cast& cast = *t.cast;
    const bool rail = cast.travel == Travel::Rail;
    // When each of them fires: the same shots that flash and are heard.
    shot_.assign(cast.items.size(), kNoShot), kick_.assign(cast.items.size(), kNoShot), at_.assign(cast.items.size(), 0.0f), lift_.assign(cast.items.size(), -1.0f), arm_.assign(cast.items.size(), sound::Arm::Gun37);
    if (const auto c = size_t(&t - field.tracks.data()); &t >= field.tracks.data() && c < field.tracks.size() && d - reach < 2500)
        for (size_t n = field.volleys.size(); n-- > 0;) {
            const Volley& w = field.volleys[n];
            if (m.reel->since(double(w.until)) > 5) break;
            if (c + 1 < w.first.size()) for (uint32_t q = w.first[c]; q < w.first[c + 1]; ++q) {
                const Round& r = w.shots[q];
                const double at = w.from + double(r.s.at);
                const auto age = float(m.reel->since(at));
                if (r.item < 0 || r.unseen || size_t(r.item) >= shot_.size() || age < -4 || age > 5 || (!r.s.kill && r.s.chance >= sound::share(m.reel->times(at)))) continue;
                if (float& s = shot_[size_t(r.item)]; std::fabs(age) < std::fabs(s)) s = age, at_[size_t(r.item)] = r.aim, lift_[size_t(r.item)] = r.lift;
                if (float& s = kick_[size_t(r.item)]; !sound::small(r.s.arm) && age >= 0 && age < s) s = age, arm_[size_t(r.item)] = r.s.arm;
            }
        }
    t.memory.resize(cast.items.size());
    static const uint16_t earth[] = {0, lookOf("scrape", ""), lookOf("foxhole", ""), lookOf("gun nest", ""), lookOf("gun pit", "")};
    const bool ours = lengthOf(earth[2]) > 0 && lengthOf(earth[4]) > 0;        // the file has holes with a floor; without them men stay on the ground
    const double began = m.t - double(m.f * m.secs);            // of the beat, game seconds
    auto hmg = [](Model m) { return m == GermanHmg || m == PolishHmg || m == SovietHmg; };
    static const uint16_t setMount = actOf("HmgSetMount");
    const bool cycles = cast.travel == Travel::Cycle;       // astride: Drive has its own seat, 0.75 m up; in the sidecar one sits as in a car
    const bool setsUp = gaitOf(setMount).there;            // the pack has these movements
    for (size_t k = 0; k < cast.items.size(); ++k) {
        if (t.left(k, m.f)) continue;
        const Item& it = cast.items[k];
        Body& o = t.bodies[k];
        if (o.hide0 && o.hide1 && it.ride < 0) continue;
        const uint32_t h = whoIs(seed, k);
        float seen = 1;
        if (share < 1) {
            seen = std::clamp((share - 0.92f * chance(it.host >= 0 ? hashOf(seed, uint32_t(it.host), 41) : h)) / 0.08f, 0.0f, 1.0f);
            if (seen <= 0) continue;
        }
        float x, y, yaw;
        bool moving;
        const float d0 = std::max(d - reach, std::min(d, hypotf(hypotf(float(m.ox + o.x0 + o.ox0 - m.ex), float(m.oy + o.y0 + o.oy0 - m.ey)), pz)));
        float size = drawnSize(d0);
        Field::at(t, k, m.f, size, x, y, yaw, moving), size = Field::drawnAs(t, k, m.f, size);
        const bool still = !moving, foot = man(it.model), wheels = !foot && !horse(it.model) && !rail;
        if (wheels && it.host >= 0 && o.march0 && o.march1) { const physics::Pose q = poseOf(t, k, m.f, size); x = q.x, y = q.y, yaw = q.yaw; }        // on its hook
        if (Memory& last = t.memory[k]; it.role == Item::Weapon) {
            if (moving) last.moved = true;
            else if (last.moved) last.moved = false, last.arrived = m.reel->now();
        }
        // Lorries and tractors: whoever has a seat one can look at is seen in it.
        const Post* sat = nullptr;
        size_t under = 0;
        if (it.ride >= 0 && foot && o.march0 && o.march1 && d0 < 900) {
            under = size_t(it.host);
            if (cast.items[under].role == Item::Weapon && cast.items[under].host >= 0) under = size_t(cast.items[under].host);
            if (!t.left(under, m.f)) {
                if (const auto& seats = seatsOf(cast.items[under].marching, cast.items[under].look, whoIs(seed, under)); size_t(it.ride) < seats.size()) sat = &seats[size_t(it.ride)];
                else if (cycles && !seats.empty()) continue;        // a machine without a sidecar
            }
        }
        if (!sat && (still ? (m.f <= o.t0 ? o.hide0 : o.hide1) : o.hideMove)) continue;
        // Five seconds on the screen for putting it together: until then its parts are in the men's hands. A shot does not wait for them.
        auto sets = [&](size_t gun) { const auto e = float(m.reel->now() - t.memory[gun].arrived); return hmg(cast.items[gun].model) && cast.items[gun].inside && b.form == Line && shot_[gun] > 1.5f && e < 5 && setsUp ? e / 5 : -1.0f; };
        if (still && it.role == Item::Weapon && sets(k) >= 0) continue;
        const float aim = turnBy(a.aim, b.aim, m.f) + (chance(hashOf(h, 3)) - 0.5f) * 0.12f;
        if (wheels) {                                           // while anything still moves it, in every picture
            const float d1 = std::sqrt(hypotf(float(m.ox + x - m.ex), float(m.oy + y - m.ey)) * hypotf(float(m.ox + x - m.ex), float(m.oy + y - m.ey)) + pz * pz);
            const bool fine = d1 < (v.gpu.small ? 260 : 900) * size, rocks = fine && (kick_[k] < 3 || std::any_of(std::begin(o.push), std::end(o.push), [&](auto& q) { return q.lasts > 0 && m.f * t.secs - q.at < (4 + q.lasts) * m.reel->stretch(m.t); }));
            if (moving || rocks || !o.placed || (uint32_t(frame_) + uint32_t(k)) % 12 == 0) {
                Figure q{};
                q.yaw = yaw;
                ride(v, t, k, m, size, kick_[k], it.role == Item::Weapon || a.alert || b.alert ? aim : yaw, fine, o, q), o.placed = !moving && !rocks;
            }
        } else if (moving || !o.placed || (uint32_t(frame_) + uint32_t(k)) % 12 == 0) {
            o.z = ground(v, m, x, y), o.placed = !moving;
            if (!foot) slope(v, m, x, y, 1.0f, o.nx, o.ny);
        }
        // Who sits in it, or on it, leans with it; not a gunner who rides a horse of his own far behind his gun.
        const bool aboard = foot && it.host >= 0 && it.hosted >> Column & 1 && o.march0 && o.march1 && it.seat != kClips && !horse(cast.items[size_t(it.host)].model) && !man(cast.items[size_t(it.host)].model) && !rail;
        if (aboard) {
            const Body& w = t.bodies[size_t(it.host)];
            const physics::Pose q = poseOf(t, size_t(it.host), m.f, size);
            o.nx = w.nx, o.ny = w.ny, o.z = w.z - (w.nx * (x - q.x) + w.ny * (y - q.y)) / std::sqrt(std::max(0.05f, 1 - w.nx * w.nx - w.ny * w.ny));
        }
        // On a cart: where its model says that one sits.
        float higher = 0;
        if (aboard && it.seat == Drive && (it.role == Item::Holder || it.place >= 0)) {
            size_t on = size_t(it.host);
            if (it.role == Item::Crew && cast.items[on].host >= 0) on = size_t(cast.items[on].host);       // the gun's crew sits on what draws it
            const Item& by = cast.items[on];
            const auto& seats = seatsOf(by.marching, by.look, whoIs(seed, on));
            const auto at = size_t(std::max<int>(0, it.place));
            if (at < seats.size()) {
                const physics::Pose q = poseOf(t, on, m.f, size);
                const float c = std::cos(q.yaw), s = std::sin(q.yaw);
                x = q.x + (c * seats[at].x - s * seats[at].y) * size, y = q.y + (s * seats[at].x + c * seats[at].y) * size, yaw = q.yaw + seats[at].yaw;
                static const uint16_t onSeat = actOf("SitSeat"), onLoad = actOf("SitWait.1");
                higher = seats[at].z - (it.walks == onSeat ? 0.0f : it.walks == onLoad ? 0.38f : 0.75f) * sizeOf(it.model, it.look, h);        // each movement has its own height of the seat
            } else if (it.place > 0 && (it.role == Item::Holder || !seats.empty())) continue;                  // it has no such place
        }
        if (sat) {
            const Body& w = t.bodies[under];
            const physics::Pose q = poseOf(t, under, m.f, size);
            const float c = std::cos(q.yaw), s = std::sin(q.yaw), sx = c * sat->x - s * sat->y, sy = s * sat->x + c * sat->y;
            x = q.x + sx * size, y = q.y + sy * size, yaw = q.yaw + sat->yaw, higher = sat->z - (cycles && it.ride < 2 ? 0.75f : 0.0f);
            o.nx = w.nx, o.ny = w.ny, o.z = w.z - (w.nx * sx + w.ny * sy) * size / std::sqrt(std::max(0.05f, 1 - w.nx * w.nx - w.ny * w.ny));
        }
        Figure f{float(m.ox + x - m.ex), float(m.oy + y - m.ey), o.z * exag - float(m.ez) + higher * size, yaw, 0, 0, size, 0};
        const float dist = std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z);
        f.scale *= seen * fade(dist) * std::clamp(m.people * 1.5f - 0.5f * chance(hashOf(h, 6)), 0.0f, 1.0f);
        if (f.scale < 0.05f || !m.sees(f.x, f.y, f.z, 60)) continue;
        // At an attack's pace on screen men run; a brisk walk would look like skating.
        const float rate = o.far / (o.dt * m.secs);             // metres a second
        const bool runs = moving && o.clipMove == Advance && rate * m.hurry > 2.3f;
        uint8_t clip = runs ? uint8_t(Run) : moving ? o.clipMove : m.f <= o.t0 || (o.t0 == 0 && o.clip0 == o.clip1) || (still && o.t0 == 0 && o.dt == 1 && m.f < chance(h)) ? o.clip0 : o.clip1;
        uint8_t act = NoAct;
        const bool foot_ = man(it.model);
        const bool idle = still && !a.moving && !b.moving && !a.alert && !b.alert && ((a.form == Rest && b.form == Rest) || (a.form == Column && b.form == Column && b.off > 0 && it.seat == kClips));
        if (idle && (man(it.model) || horse(it.model))) {
            const uint32_t squad = hashOf(seed, uint32_t(it.role) * 64 + uint32_t(it.index));
            const bool first = k > 0 && (cast.items[k - 1].role != it.role || cast.items[k - 1].index != it.index);
            act = pastime(it, h, squad, first && b.form == Rest && !cast.unarmed, o.grooms, stage_);
        } else if (still && b.form == Line && !b.alert && it.role == Item::Rifleman && b.dug > 60 && b.dug < 800 && !cast.unarmed && chance(hashOf(h, uint32_t(stage_ / 25), 23)) < 0.4f) act = Digs;
        else if (moving && it.role == Item::Crew && b.form == Line && it.host >= 0 && gun(cast.items[size_t(it.host)].model) && !b.fleeing) act = PullsGun;
        else if (moving && it.role == Item::Crew && it.index < 2 && b.form == Line && it.host >= 0 && cast.items[size_t(it.host)].inside && !man(cast.items[size_t(it.host)].model) && !b.fleeing && it.seat == kClips) act = Carries;
        else if (moving && o.crawls) act = Crawls;
        else if (moving && clip == Ride) act = rate < 1.9f ? NoAct : rate < 4.8f ? Trots : Gallops;
        if (act) clip = actIs(act).like;
        // Who has dug in is in his hole: a scrape after half an hour, a foxhole or a pit for the gun after an hour and a half. The
        // depths are those of the models (depths of the file, tools/assets/build/field.py): metres below the ground.
        enum { None, Scrape, Hole, Nest, Pit } hole = None;
        float sink = 0;
        bool cut = false;
        const float digs = float(a.dug) + float(b.dug - a.dug) * m.f;
        if (ours && still && b.form == Line && a.form == Line && !b.moving && digs > 100) {
            const Item& piece = it.role == Item::Crew && it.host >= 0 ? cast.items[size_t(it.host)] : it;
            if (it.role == Item::Rifleman || it.role == Item::Leader) {
                hole = digs > 300 ? Hole : Scrape;
                if (hole == Hole && act == Digs) sink = 0.45f;
                else if (hole == Hole) { const bool stands = b.suppression > 640 || chance(hashOf(h, 61)) < 0.45f; clip = b.suppression > 640 ? uint8_t(Kneel) : stands ? uint8_t(Stand) : uint8_t(Kneel), sink = stands ? 0.95f : 0.45f; }
            } else if (piece.role == Item::Weapon && digs > 300 && !piece.inside && gun(piece.model)) sink = 0.25f, hole = &piece == &it ? Pit : None;
            else if (piece.role == Item::Weapon && digs > 300 && hmg(piece.model) && (&piece == &it || it.index < 3)) sink = &piece == &it ? -0.24f : 0.60f, hole = &piece == &it ? Nest : None;
            if (foot_ && piece.role == Item::Weapon && sink > 0 && (clip == Prone || clip == Hug)) clip = Kneel;      // below the ground already: he ducks, and does not lie down
            // Where the ground itself is cut he stands on its bottom; nothing is laid upon it, and nobody has to be drawn lower.
            // Farther off the land is drawn too coarsely for a hole of one man; a trench can still be seen.
            const bool trench = it.trench && b.dug >= kLinked;
            cut = (hole != None || sink != 0) && (trench ? v.terrain.earth.at(m.ox + double(x), m.oy + double(y)) < -0.1f : dist < (v.gpu.small ? 80 : 150) && Digger::fine(v, m.ox + double(x), m.oy + double(y)));
            if (trench) hole = None;
            if (o.far > 0.6f && foot_) sink *= std::clamp(m.f <= o.t0 ? -float(m.reel->since(m.t - double(m.f * m.secs) + double(o.t0 * m.secs))) / 0.5f : float(m.reel->now() - t.memory[k].arrived) / 0.5f, 0.0f, 1.0f);       // in and out in half a second
        }
        // Who is on the roads without fighting has movements of his own.
        const bool attacked = b.suppression > 600 && a.form == Column && b.form == Column;
        static const uint16_t shelter = actOf("RunShelter"), withChild = actOf("CarryChild");
        static const uint16_t steers = actOf("DriveCar"), sitsIn = actOf("SitSeat");
        const uint16_t own_ = sat ? (sat->act ? sat->act : cycles && it.ride < 2 ? uint16_t(0) : it.ride ? sitsIn : steers) : !it.walks ? uint16_t(0) : it.seat != kClips ? (o.march0 && o.march1 ? it.walks : uint16_t(0)) : moving ? (attacked && it.hides != it.walks && it.walks != withChild ? shelter : it.walks) : attacked ? it.hides : it.waits;
        // A rider moves with his horse: by one number, the rider's.
        const uint32_t own = it.role == Item::Mount && o.march0 && o.march1 ? whoIs(seed, size_t(it.index)) : h;
        float phase = chance(own);
        // Legs and wheels go by the way made on the screen since the last picture.
        const float covered = o.share(m.f), made = (o.drive >= 0 && covered * o.far < t.drives[size_t(o.drive)].reverse ? -1.0f : 1.0f) * o.far * std::max(0.0f, covered - o.way) / size;
        o.way = covered, o.roll = std::fmod(o.roll + made, 4000.0f);
        if (moving && clip != Still) {
            struct Gait { float length, most; };        // metres in two steps, and at most so many a second: beyond that legs would only flicker
            const Gait gait = clip == Run ? Gait{2.3f, 2.1f} : clip == HorseWalk || (clip == Ride && !act) ? Gait{1.75f, 1.6f} : clip == HorseTrot || act == Trots ? Gait{2.6f, 1.9f} : clip == HorseGallop || act == Gallops ? Gait{4.6f, 2.3f} : act == PullsGun ? Gait{1.2f, 1.9f} : act == Carries ? Gait{1.4f, 2.0f} : act == Crawls ? Gait{0.7f, 0.9f} : Gait{1.55f, 1.9f};
            const float round = own_ ? gaitOf(own_).metres * sizeOf(it.model, it.look, h) : 0;       // the file knows how long his steps are
            o.stride = std::fmod(o.stride + std::min(made / (round > 0 ? round : gait.length), gait.most * v.dt), 1.0f), phase += o.stride;
        } else if (clip == Stand || clip == Observe || clip == HorseStand || clip == Load || clip == SitDown)
            phase += float(std::fmod(m.reel->now() * (clip == Load ? 0.55 : 0.12), 1.0));
        Model model = it.model;
        if (o.march0 && o.march1) model = it.marching;
        const bool towed = units::towed(model);
        if (towed) f.yaw += kPi;
        if (!foot) {                                    // wheels and tracks go round
            f.travel = o.roll * (towed ? -1.0f : rail && std::cos(o.hm - std::atan2(o.y1 - o.y0, o.x1 - o.x0)) < 0 ? -1.0f : 1.0f);
        }
        if (!foot || aboard || sat) f.up = snorm2(o.nx * exag, o.ny * exag);
        f.tint = horse(it.model) ? coat(h) : foot ? cloth(seed, h) : shade(h, 0.16f);
        // No two men stand alike: 4 % taller or shorter, and leaning by up to two degrees. Whoever rides is as large as his horse.
        if (foot && !(o.march0 && o.march1 && it.seat != kClips) && !o.grooms) {
            f.scale *= 0.96f + 0.08f * chance(hashOf(h, 53));
            if (clip == Stand || clip == March || clip == Advance || clip == Observe) f.up = snorm2((chance(hashOf(h, 54)) - 0.5f) * 0.07f, (chance(hashOf(h, 55)) - 0.5f) * 0.07f);
        }
        if (!foot && !horse(it.model) && !v.terrain.fair && v.terrain.sky.mud > 0.1f) f.tint = tintOf(1 + 0.16f * v.terrain.sky.mud, 1 - 0.02f * v.terrain.sky.mud, 1 - 0.24f * v.terrain.sky.mud, 0.35f * v.terrain.sky.mud);      // plastered
        // Turrets follow the target; the commander looks out unless somebody shoots at him.
        Pose p{clip, phase};
        static const std::vector<uint16_t> called = [] { std::vector<uint16_t> n(kActs, 0); for (int q = 1; q < kActs; ++q) n[size_t(q)] = actOf(actIs(uint8_t(q)).name); return n; }();
        p.act = called[act], p.who = h, p.look = it.rests && (it.role == Item::Team ? a.form != Column && b.form != Column : idle && act != Sentry) ? it.rests : it.look;      // a mule is unloaded where the company stays
        bool loads = it.index == 2;
        uint16_t named = 0;                                     // what he does at the shot, if his gun's model says it
        if (still && it.role == Item::Crew && b.form != Column && a.form != Column) {
            static const uint16_t sits = actOf("SitSeat");
            if (const auto& posts = crewPosts(cast.items[size_t(it.host)].model, cast.items[size_t(it.host)].look); size_t(it.index) < posts.size()) {
                const Post& post = posts[size_t(it.index)];
                if (std::any_of(posts.begin(), posts.end(), [](auto& q) { return q.loads; })) loads = post.loads;
                if (post.seat) p.act = b.alert && post.act ? post.act : sits, f.z += post.z * f.scale;       // his seat turns with the gun, and he with it
                else {
                    named = post.act;
                    if (!act && b.alert && b.suppression <= 550 && !loads && post.act) p.act = post.act;
                }
            }
        }
        if (own_) {
            // An arm in a sling belongs to one of the wounded, and he does not limp.
            static const uint16_t limps = actOf("Limp"), sling = actOf("WalkSling"), stands = actOf("StandSling"), easy = actOf("StandEasy"), queues = actOf("Queue");
            const bool slung = it.look && lookName(it.look).ends_with("Wounded") && variantOf(it.model, it.look, h) == 1;       // every army's second one
            p.act = slung && (own_ == limps || moving) ? sling : slung && (own_ == easy || own_ == queues) && gaitOf(stands).there ? stands : own_;
        }
        p.shot = shot_[k], p.memory = &t.memory[k];
        if (act == Carries && hmg(cast.items[size_t(it.host)].model)) p.holds = uint8_t(it.index + 1);
        if (foot && !p.act && it.seat == kClips) {
            // Down and up. The movements last about a second on the screen, whatever the clock does: he is up when he must run, and
            // throws himself down in the last strides (docs of a-men: GetUp runs from 52 % on, GoProne until 55 %).
            Memory& last = t.memory[k];
            if (moving) last.moved = true;
            else if (last.moved) last.moved = false, last.arrived = m.reel->now();
            auto low = [](uint8_t c) { return c == Prone || c == Hug; };
            auto does = [&](Act a, float at) { if (at >= 0 && at < 1) p.act = called[a], p.phase = at, p.timed = true; };
            const bool goes = o.far > 0.6f && !b.fleeing && !o.crawls;
            // Under fire they flinch, each when it is too close for him; the harder they are pressed the more often. A leader lifts his arm before they go.
            if (still && b.suppression > 150 && b.form == Line && std::fabs(p.shot) > 1.3f && it.role != Item::Crew) {
                const double turn = m.reel->now() / (4.5 + 5 * double(chance(hashOf(h, 91)))) + double(chance(hashOf(h, 92)));
                const float u = float(turn - std::floor(turn)) * (4.5f + 5 * chance(hashOf(h, 91)));
                if (chance(hashOf(h, uint32_t(int64_t(turn) & 0xffffff), 93)) < 0.25f + float(b.suppression) / 1400) {
                    if (low(clip)) does(Flinches, u / 1.7f);
                    else if (clip == Stand) does(Ducks, u / 1.5f);
                }
            }
            const auto set = goes ? float(m.reel->since(began + double(o.t0 * m.secs))) : -99.0f, end = goes && o.t0 + o.dt < 0.999f ? float(m.reel->since(began + double((o.t0 + o.dt) * m.secs))) : -99.0f;
            if (still && m.f > o.t0) {
                const auto e = float(m.reel->now() - last.arrived);
                if (low(clip)) does(GoesProne, 0.55f + e);
                else if (clip == Kneel) does(KneelsDown, e / 0.9f);
            } else if (still && set < 0) {
                if (low(clip)) does(GetsUp, (set + 0.57f) / 1.1f);
                else if (clip == Kneel) does(KneelsUp, (set + 0.9f) / 0.9f);
                if (it.leads && b.assault && set > -3.4f && set < -1.1f) does(Signals, (set + 3.4f) / 2.3f);
            } else if (moving && low(o.clip0) && o.t0 > 0 && set < 0.53f) does(GetsUp, (set + 0.57f) / 1.1f);
            else if (moving && low(o.clip1) && end > -0.55f) does(GoesProne, 0.55f + end);
        }
        if (still && !act && it.role == Item::Crew && b.form == Line && it.host >= 0) {      // each does his part at the moment of the shot
            const Item& piece = cast.items[size_t(it.host)];
            const float shot = shot_[size_t(it.host)], builds = it.index < 3 ? sets(size_t(it.host)) : -1;
            auto does = [&](Act a, float at, float until) { if (shot < 9 && at >= 0 && at < until) p.act = called[a], p.phase = at, p.timed = true; };
            // Between the shots they stay at it: the hands on the grips, the belt ready, the next bomb held.
            const int part = named ? -1 : hmg(piece.model) ? (it.index < 2 ? it.index ? FeedsHmg : FiresHmg : 0) : piece.model == Mortar || piece.model == Mortar50 ? (it.index == 0 ? LaysMortar : it.index == (piece.model == Mortar ? 2 : 1) ? DropsBomb : 0) : -1;
            const bool ducks = b.suppression > 550 && sink <= 0 && !cut;
            if (part > 0 && b.alert && !ducks) p.act = called[part], p.phase = part == DropsBomb ? 0.3f : 0.02f, p.timed = true;
            if (!part && b.alert && !ducks) p.clip = Kneel;
            // In the nest they kneel on its floor, half a metre lower than the gun: the movements are made for level ground.
            if (sink > 0 && hmg(piece.model)) p.act = 0, p.timed = false, p.clip = it.index < 2 ? Serve : Kneel;
            else if (const Gait own = gaitOf(named); named && own.kick >= 0) {       // the file says when in the movement the shot falls; of the machine gun's two bursts only the first is wanted
                const float u = own.kick + shot / std::max(0.5f, own.seconds);
                const bool gun = hmg(piece.model), now = shot < 9 && u >= 0 && u < (gun ? 0.5f : 1.0f);
                if (now || (gun && b.alert && !ducks)) p.act = named, p.phase = now ? u : 0.02f, p.timed = true;
                if (now && loads) p.holds = 3;
            } else if (named) {}
            else if (hmg(piece.model)) { if (it.index < 2) does(it.index ? FeedsHmg : FiresHmg, 0.05f + shot / 3, 0.5f); }
            else if (piece.model == Mortar || piece.model == Mortar50) { if (it.index == 0 || it.index == (piece.model == Mortar ? 2 : 1)) does(it.index ? DropsBomb : LaysMortar, 0.5f + shot / 4.6f, 1); }
            else if (loads) does(Loads, 0.52f + (shot + 1.6f) / 4, 1);          // the round is home a breath before
            if (builds >= 0) p.act = called[it.index == 0 ? SetsMount : it.index == 1 ? SetsGun : SetsBelt], p.phase = builds, p.timed = true;
        }
       
        // Kneel and Stand are a rifleman's, ready to fire. Whoever has no weapon kneels and stands as one does who waits.
        static const uint16_t easy = actOf("KneelEasy"), aims = actOf("Kneel.0"), stands = actOf("StandEasy");
        if (foot && !p.act && p.clip == Stand && it.seat == kClips && !(o.march0 && o.march1 && cast.travel != Travel::Foot) && bareAs(it.model) == it.model) p.act = stands;
        if (foot && (p.act == aims || (!p.act && p.clip == Kneel)) && bareAs(it.model) == it.model) p.act = easy;
        if (const float s = kick_[k]; s < 0.6f) p.recoil = s < 0.05f ? s / 0.05f : std::max(0.0f, 1 - (s - 0.05f) / 0.5f);
        p.aims = a.alert || b.alert, p.aim = aim;
        if (foot && (it.role == Item::Rifleman || it.role == Item::Leader)) {
            // He looks at whom he fires at. Chest and head turn by themselves, but not far; beyond that he shifts his feet, and
            // whoever lies shifts himself whole. The rates are ours, in radians a second on the screen.
            Memory& last = t.memory[k];
            const float to = p.aims && shot_[k] > -2 && shot_[k] < 1.2f ? at_[k] : aim, off = std::remainder(to - last.aim, 2 * kPi);
            last.aim = last.aims && p.aims ? last.aim + std::clamp(off, -3.5f * v.dt, 3.5f * v.dt) : to, last.aims = p.aims;
            const float side = p.aims && still && b.form == Line ? std::remainder(last.aim - yaw, 2 * kPi) : 0, most = p.clip == Prone || p.clip == Hug ? 0.12f : 0.5f;
            const float want = std::fabs(side) > most ? side - std::copysign(most, side) : 0;
            last.turned = moving ? 0 : last.turned + std::clamp(want - last.turned, -2.5f * v.dt, 2.5f * v.dt);
            p.aim = last.aim, f.yaw += last.turned;
        }
        if (it.role == Item::Weapon && !it.inside && b.form == Line) {        // laid for its next shot, five degrees a second; and left there after the last
            float& now = t.memory[k].lift;
            const float to = lift_[k] >= 0 ? lift_[k] : now >= 0 ? now : it.direct ? 0.0f : 0.17f;
            now = now < 0 ? to : now + std::clamp(to - now, -0.09f * v.dt, 0.09f * v.dt), p.lift = now;
        }
        p.nation = cast.nation, p.crew = cast.crew, p.rides = o.rides;
        if (it.role == Item::Fighting && !rail && b.suppression < 140 && dist < 1500) p.outside = chance(h) < 0.5f ? 0 : 1;
        if (t.number && it.role == Item::Fighting && dist < 260) p.number = t.number * 100 + (it.index / 5 % 9 + 1) * 10 + it.index % 5 + 1;
        if (!cut && (hole != None || sink != 0)) f.z -= v.terrain.earth.at(m.ox + double(x), m.oy + double(y)) * exag;      // the model with its dark floor lies on the land as it was, not in the hole
        const float ground_ = f.z;
        // From 120 m on they are made easier to see, wholly from 220 m: a quarter larger, a soft dark place under each, cloth darker on pale ground.
        // The owner chose it from pictures (22 December); the numbers are ours.
        if (const float afar = std::clamp((dist - 120) / 100, 0.0f, 1.0f); afar > 0 && (foot || horse(it.model))) {
            if (foot && !v.terrain.fair) {
                if (o.dark < 0 || (uint32_t(frame_) + uint32_t(k)) % 15 == 0) o.dark = v.terrain.sky.snow > 3 || field.land.pale(x, y, v.terrain.season) ? 1 : 0;
                const uint32_t cloth_ = f.tint;
                auto less = [&](int by) { return uint32_t(float(cloth_ >> by & 255) * (1 - 0.3f * afar * std::max(0.0f, o.dark))) << by; };
                f.tint = less(0) | less(8) | less(16) | (cloth_ & 0xff000000u);
            }
            f.scale *= 1 + 0.25f * afar;
        }
        if (const float under = 0.62f * std::clamp((dist - 90) / 110, 0.0f, 1.0f) * std::clamp((1700 - dist) / 700, 0.0f, 1.0f), wide = foot ? 1.05f : horse(it.model) ? 1.5f : it.role == Item::Fighting || it.role == Item::Transport ? 3.1f : it.role == Item::Weapon && !it.inside ? 1.8f : 0; (under > 0 || (chosen_ && dist < 2600)) && wide > 0 && !rail && !(o.hide0 && o.hide1))
            marks.push_back({f.x, f.y, ground_, wide * f.scale, under * (foot ? 1.0f : 0.7f), ours_, chosen_ && (foot || it.role == Item::Fighting || it.role == Item::Weapon)});
        if (dist < 900 && it.role == Item::Rifleman && foot) members.push_back({m.ox + double(x), m.oy + double(y), o.z, size, &t, it.index});
        f.z -= cut ? 0.0f : sink * f.scale, show(model, dist, f, p), f.z = ground_;
        // The holes themselves. Their models have the enemy at -y; they face the front, a gun's pit goes with the gun.
        if (hole && !cut && dist < 2600) {
            Figure u = f;
            const float to = hole == Pit || hole == Nest ? yaw : b.dir + (chance(hashOf(h, 4)) - 0.5f) * 0.3f;
            float gx, gy;                                       // its floor lies on the ground, and the ground slopes
            slope(v, m, x, y, hole == Pit ? 3.0f * size : 1.0f * size, gx, gy);
            u.yaw = to + kPi / 2, u.tint = shade(h, 0.2f), u.up = snorm2(gx * exag, gy * exag), u.z += 0.02f * f.scale, u.travel = 0;
            if (hole == Nest) u.x -= std::cos(to) * 0.62f * f.scale, u.y -= std::sin(to) * 0.62f * f.scale;
            Pose q;
            q.look = earth[hole], q.who = h;
            show(hole == Pit ? GunPit : Foxhole, dist, u, q);
        }
        const float dug = (digs - 200) / 450;
        if (dug > 0 && still && b.form == Line && (it.role == Item::Rifleman || it.role == Item::Leader || it.role == Item::Weapon) && dist < 2600) {
            const bool pit = it.role == Item::Weapon && it.model != Mortar && !it.inside;
            Figure u = f;
            u.yaw = b.dir + (chance(hashOf(h, 4)) - 0.5f) * 0.5f, u.scale *= std::min(1.0f, 0.55f + dug * 0.45f), u.tint = shade(h, 0.2f), u.up = 0;
            if (!ours) show(pit ? GunPit : Foxhole, dist, u, {});
            if (pit) {
                Figure q = f;
                q.x += (std::cos(yaw) * -3.6f - std::sin(yaw) * 1.9f) * f.scale, q.y += (std::sin(yaw) * -3.6f + std::cos(yaw) * 1.9f) * f.scale, q.tint = shade(h, 0.2f);
                show(Crates, dist, q, {});
            }
        }
    }
}

void Figures::aircraft(app::View& v, Field& field, const Moment& m) {
    // The battle does not say yet which squadron flies: for every air force the type one would most likely have seen over a battlefield. [ours]
    static const struct { const char *nation, *type; } usual[] = {
        {"Germany", "Ju 87"}, {"Poland", "PZL.23"}, {"Soviet Union", "SB"}, {"France", "Potez 63"}, {"United Kingdom", "Battle I"}, {"Italy", "SM.79"}, {"Italy", "CR.32"}, {"Spain", "R-5"}, {"Slovakia", "Š-328"},
        {"Czechoslovakia", "Š-328"}, {"Austria", "CR.32"}, {"Romania", "PZL.23"}, {"Hungary", "CR.32"}, {"Finland", "Blenheim I"}, {"Yugoslavia", "Blenheim I"}, {"Netherlands", "Fokker G"}, {"Greece", "Potez 63"}, {"Belgium", "Battle I"},
        {"", "Battle I"}, {"", "Potez 63"}};                    // of two the first there is a model of; without a name: anybody else's
    const int day = int(std::floor(m.t / 86400));
    for (const sound::Raid& r : field.raids) {
        const std::string& whose = field.lands[r.side == sim::Side::Germany ? 0 : 1];
        const char* type = "";
        Pose flown;
        for (const bool any : {false, true}) for (auto& u : usual) if (!flown.look && u.nation == (any ? std::string() : whose)) type = u.type, flown.look = named(type, whose, day);
        const bool dives = !std::strcmp(type, "Ju 87");
        for (int k = 0; k < r.aircraft; ++k) {
            const float t = r.since(k, *m.reel);
            if (t < sound::kComes || t > sound::kGone) continue;
            const sound::Plane p = sound::planeAt(t, dives && r.state != sound::Raid::Nothing);
            const sound::Point at = r.over(k, *m.reel);
            const float h = chance(hashOf(uint32_t(r.tick), uint32_t(k), 89)), yaw = r.dir, cy = std::cos(yaw), sy = std::sin(yaw);
            const float x = at.x + cy * p.ahead, y = at.y + sy * p.ahead, base = ground(v, m, at.x, at.y) * v.terrain.frame.exag - float(m.ez);
            Figure f{float(m.ox + x - m.ex), float(m.oy + y - m.ey), base + p.up, yaw, 0, frameOf(Still, 0), 1, tintOf(1, 1, 1), float(std::fmod(m.reel->now() * 40, 6.2832 * 100))};
            const float d = std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z), roll = t > 1 ? 0.5f * std::sin(std::min(t - 1, 6.28f) * 0.5f) * (h < 0.5f ? 1 : -1) : 0;
            if (d > kSkyReach || !m.sees(f.x, f.y, f.z, 60)) continue;
            f.scale = r.there(k, *m.reel) * std::min(drawnSize(d), 2.4f) * std::clamp((kSkyReach - d) / 3000, 0.0f, 1.0f) * std::clamp((t - sound::kComes) / 2, 0.0f, 1.0f) * std::clamp((sound::kGone - t) / 3, 0.0f, 1.0f);
            const float su = std::sin(p.pitch) * std::cos(roll), sr = std::sin(roll);
            f.up = snorm2(cy * su - sy * sr, sy * su + cy * sr);
            flown.who = hashOf(uint32_t(r.tick), uint32_t(k), 90), show(Ju87, d, f, flown);
            // The bomb, from the aircraft to the ground: let go low in the dive, or level from 760 m and carried along under the aircraft.
            const float falls = dives ? 1.4f : 12.45f;
            if (r.state != sound::Raid::Hits || t < -falls || t > 0) continue;
            const sound::Plane from = sound::planeAt(-falls, dives);
            const float u = (t + falls) / falls, ahead = from.ahead * (1 - u), up = from.up * (1 - (dives ? u * (0.75f + 0.25f * u) : u * u));
            Figure b = f;
            b.x = float(m.ox + at.x + cy * ahead - m.ex), b.y = float(m.oy + at.y + sy * ahead - m.ey), b.z = base + up, b.scale = f.scale * 1.4f, b.up = snorm2(cy * 0.92f, sy * 0.92f);
            show(Bomb, d, b, {});
        }
    }
}

// Round the section that is pointed at, and what it is and does.
void Figures::outline(app::View& v, const app::Game& g, const std::vector<std::unique_ptr<Stage>>& stages) const {
    const float px = g.pointX, py = g.pointY;
    if (members.empty() || px < 0) return;
    const Member* best = nullptr;
    float least = 60 * v.scale;
    for (auto& m : members) if (float x, y; v.project(m.x, m.y, double(m.z) + 0.9 * double(m.size), x, y)) if (const float d = hypotf(x - px, y - py); d < least) least = d, best = &m;
    if (!best) return;
    struct Corner { double x, y; float z; };
    std::vector<Corner> all, hull;
    int men = 0;
    for (auto& m : members) if (m.of == best->of && m.squad == best->squad) {
        ++men;
        for (int k = 0; k < 10; ++k) { const double a = k * 0.6283185, r = 1.5 * double(m.size); all.push_back({m.x + std::cos(a) * r, m.y + std::sin(a) * r, m.z}); }
    }
    std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return std::pair{a.x, a.y} < std::pair{b.x, b.y}; });
    for (int side = 0; side < 2; ++side) {
        const size_t from = hull.size();
        for (auto& c : all) {
            while (hull.size() >= from + 2) { auto &a = hull[hull.size() - 2], &b = hull.back(); if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0) break; hull.pop_back(); }
            hull.push_back(c);
        }
        hull.pop_back(), std::reverse(all.begin(), all.end());
    }
    float x0 = 0, y0 = 0, low = 0, middle = 0;
    for (size_t k = 0; k <= hull.size(); ++k) {
        float x, y;
        const Corner& c = hull[k % hull.size()];
        if (!v.project(c.x, c.y, double(c.z) + 0.05, x, y)) return;
        if (k) v.text.line(x0, y0, x, y, 3.4f * v.scale, 0x50101010u), v.text.line(x0, y0, x, y, 1.6f * v.scale, 0xe8f2f6f8u);
        x0 = x, y0 = y, low = k ? std::max(low, y) : y, middle += k ? x / float(hull.size()) : 0;
    }
    std::string words;
    for (auto& s : stages) for (size_t i = 0; i < s->field.tracks.size(); ++i) if (&s->field.tracks[i] == best->of) words = s->now->companies[i].side == g.player || s->now->companies[i].seen >= 600 || g.everything ? s->now->companies[i].name : "The enemy";
    const Stance& s = best->of->s[2];
    words += ", " + std::to_string(best->squad + 1) + ". section: " + std::to_string(men) + (men == 1 ? " man, " : " men, ") + (s.fleeing ? "running away" : s.suppression > 550 ? "pinned down" : s.assault && s.moving ? "attacking" : s.form == Column && s.moving ? "on the march" : s.moving ? "advancing" : s.form == Rest ? "at rest" : s.firing ? "firing" : s.dug > 300 ? "dug in" : "waiting");
    const float S = v.scale;                                    // as the names under the counters
    Text::Style t{14 * S, 0xfff0f4f6u};
    const float w = v.text.width(words, t), x = middle - w / 2, y = low + 20 * S;
    v.text.box(x - 7 * S, y - 13.5f * S, x + w + 7 * S, y + 5 * S, 0xc8201c18u), v.text.add(x, y, words, t);
}

void Figures::begin(app::View& v, const Moment& m) {
    for (auto& l : list_) l[0].clear(), l[1].clear();
    batches_.clear(), marks.clear(), members.clear(), count = 0, ++frame_;
    pixel_ = float(Camera::pixel(v.h)), clock_ = m.reel ? m.reel->now() : v.time;
    trodden_ = &v.terrain.trodden, ex_ = m.ex, ey_ = m.ey;
    static const bool review = std::getenv("WW2_PARADE");
    if (review_ = review; review) parade(v, m);
}
void Figures::add(app::View& v, const app::Game& g, Stage& stage) {
    if (review_) return;
    Field& field = stage.field;
    const Moment& m = stage.m;
    if (v.camera.dist < kFigureReach * 1.6) {
        const float exag = v.terrain.frame.exag;
        auto fade = [](float d) { return std::clamp((kFigureReach - d) / 2200, 0.0f, 1.0f); };
        // Whoever is seen for the first time has to be drawn up first, a third of a millisecond each: the nearest first, and the others in the next pictures.
        static thread_local std::vector<std::pair<float, size_t>> fresh;
        fresh.clear();
        auto one = [&](size_t i) { ours_ = stage.now->companies[i].side == g.player, chosen_ = stage.open && !g.veiled && std::find(g.selected.begin(), g.selected.end(), int(i)) != g.selected.end(), draw(v, field, m, field.tracks[i], field.tracks[i].seed, known(stage, g.player, int(i))); };
        for (size_t i = 0; i < field.tracks.size(); ++i) if (!stage.before->companies[i].gone()) {
            const auto& c = stage.now->companies[i];
            if (field.tracks[i].cached >= 0) one(i);
            else fresh.push_back({hypotf(float(m.ox + c.x / 10.0 - m.ex), float(m.oy + c.y / 10.0 - m.ey)), i});
        }
        std::sort(fresh.begin(), fresh.end());
        for (const auto began = std::chrono::steady_clock::now(); auto& [d, i] : fresh) if (one(i); std::chrono::steady_clock::now() - began > std::chrono::milliseconds(6)) break;
        for (Party& p : field.parties) {                        // of the enemy's, those who pass near somebody of ours
            const Spot at = Field::middle(p.t, m.f);
            const auto near = [&](const sim::Company& c) { return c.side == g.player && !c.gone() && hypotf(float(c.x) / 10 - at.x, float(c.y) / 10 - at.y) < 700; };
            ours_ = p.side == g.player, chosen_ = false;
            if (p.side == g.player || seeAll() || std::any_of(stage.now->companies.begin(), stage.now->companies.end(), near)) draw(v, field, m, p.t, p.id, 1);
        }

        // The dead and the wrecks.
        const double minute = stage.minutes();
        for (Fallen& o : field.fallen) {
            if (o.born > minute || !field.shows(o, g.player)) continue;
            Figure f{float(m.ox + o.x - m.ex), float(m.oy + o.y - m.ey), 0, o.heading, 0, 0, 1, 0};
            float d = hypotf(f.x, f.y), x, y;
            if (d > kFigureReach) continue;
            if (!o.settled && field.land.has(o.x + o.ox, o.y + o.oy)) {       // it fell before the trees here were known
                float u = o.x + o.ox, w = o.y + o.oy;
                field.land.settle(u, w, o.kind == Fallen::Man ? 0.5f : o.kind == Fallen::Beast ? 0.9f : 2.2f, false);
                o.x = u - o.ox, o.y = w - o.oy, o.settled = true, o.placed = -100;
            }
            const float size = Field::drawnAs(o, drawnSize(d));
            field.lies(o, size, x, y);
            f.x = float(m.ox + x - m.ex), f.y = float(m.oy + y - m.ey);
            if (frame_ - o.placed > 20) {
                o.z = ground(v, m, x, y), o.placed = frame_ - int(o.hash % 10);
                slope(v, m, x, y, o.kind == Fallen::Man ? 0.8f : 2.4f, o.nx, o.ny);
            }
            f.z = o.z * exag - float(m.ez), d = hypotf(d, f.z);
            if (d > kFigureReach || !m.sees(f.x, f.y, f.z, 15)) continue;
            f.scale = size * fade(d), f.up = snorm2(o.nx * exag, o.ny * exag);
            const float age = m.since(o.born);               // seconds on screen
            if ((o.px != 0 || o.py != 0) && age < kThrown) {        // still on his way there
                const float k = 1 - std::max(age, 0.0f) / kThrown, far = hypotf(o.px, o.py);
                f.x -= o.px * k * k, f.y -= o.py * k * k, f.z += far * k * (1 - k) * exag;
            }
            const bool burnt = o.kind == Fallen::Burnt;
            const float hot = burnt ? std::clamp(age / 3, 0.0f, 1.0f) : 0;
            f.tint = burnt ? tintOf(1 - 0.66f * hot, 1 - 0.70f * hot, 1 - 0.72f * hot, 0.7f * hot) : o.kind == Fallen::Broken ? tintOf(0.82f, 0.80f, 0.78f, 0.1f) : o.kind == Fallen::Beast ? coat(o.hash) : shade(o.hash, 0.25f);
            if (o.kind == Fallen::Gun) f.tint = tintOf(0.6f, 0.58f, 0.55f, 0.3f), f.up = snorm2(o.nx + 0.28f * (chance(o.hash) - 0.5f), o.ny + 0.4f);
            Pose p{o.clip, o.clip == Still ? 0 : std::min(0.97f, age / 1.1f * 0.75f)};
            p.who = o.who, p.look = o.look, p.aims = true, p.aim = o.aim, p.burnt = burnt, p.thrown = burnt && o.hash % 4 == 0, p.flung = age - 0.15f;
            show(o.model, d, f, p);
        }
    }

    aircraft(v, field, m);
}

void Figures::end(app::View& v) {
    size_t n = 0;
    for (auto& l : list_) n += l[0].size() + l[1].size();
    count = int(n);
    if (!n) return;
    auto s = v.gpu.alloc<Figure>(n);
    figures_ = s.buffer;
    uint32_t at = 0;
    for (int k = 0; k < kModels; ++k) for (int far = 0; far < 2; ++far) {
        auto& l = list_[k][far];
        if (l.empty()) continue;
        std::memcpy(s.map + at, l.data(), l.size() * sizeof(Figure));
        batches_.push_back({models_.range[k][far].first, models_.range[k][far].count, s.first + at, uint32_t(l.size())});
        at += uint32_t(l.size());
    }
}

void Figures::draw(app::View& v, bool sun) {
    if (batches_.empty()) return;
    const uint32_t light = sun;
    v.gpu.use(sun ? shadow_ : pipeline_, {&figures_, &mesh_, &bones_}, {sun ? Textures{} : v.terrain.land()});
    v.gpu.constants(light);
    for (auto& b : batches_) v.gpu.draw(b.vertices, b.count, b.vertex, b.first);
}

void Figures::parade(app::View& v, const Moment& m) {
    auto put = [&](Model k, uint8_t clip, float phase, float x, float y, float yaw, float up = 0) {
        double wx = v.camera.x + x, wy = v.camera.y + y;
        Figure f{float(wx - m.ex), float(wy - m.ey), v.terrain.groundAt(wx, wy) * v.terrain.frame.exag - float(m.ez) + up, yaw, 0, frameOf(clip, phase), 1, tintOf(1, 1, 1), float(v.time)};
        const float d = std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z);
        Pose p{clip, phase};
        p.aims = true, p.aim = yaw + 0.4f;
        show(k, d, f, p);
    };
    const float a = -2.2f;
    // WW2_PARADE=Germany:1936-06-10: whatever data/units/looks.tsv has for that country on that day.
    static const std::string whose = std::getenv("WW2_PARADE");
    if (const size_t e = whose.find(':'); e != std::string::npos) {
        int men = 0, things = 0;
        float left = 0, row = 0;
        for (const uint16_t l : looksOf(whose.substr(0, e), dayOf(whose.substr(e + 1)))) {
            const bool lives = livesOf(l);
            const float length = lengthOf(l);
            if (!length) continue;                              // not in the file
            if (length > 12) continue;                          // aircraft and trains have their own places
            if (!lives && left + length > 50) left = 0, row += 6;
            for (uint32_t k = 0; k < (lives ? 3u : 1u); ++k) {
                const float x = lives ? (float(men % 24) - 11.5f) * 1.25f : left + length / 2 - 25, y = lives ? 2 - float(men / 24) * 2.6f : 7 + row;
                lives ? ++men : ++things;
                const double wx = v.camera.x + double(x), wy = v.camera.y + double(y);
                Figure f{float(wx - m.ex), float(wy - m.ey), v.terrain.groundAt(wx, wy) * v.terrain.frame.exag - float(m.ez), lives ? -1.57f : a, 0, 0, 1, 0x00808080};
                Pose p{uint8_t(lives ? Stand : Still), 0.1f * float(k)};
                p.look = l, p.who = hashOf(uint32_t(l), k * 7 + 1), p.nation = whose[0] == 'P' ? Polish : whose[0] == 'S' ? Soviet : German;
                show(lives ? GermanRifle : Crates, std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z), f, p);
            }
            if (!lives) left += length + 1.5f;
        }
        return;
    }
    static const bool more = std::string(std::getenv("WW2_PARADE")) == "2";
    if (more) {                                                 // the armies to come
        const Model men[] = {GermanRifle, PolishRifle, UhlanRifle, SovietRifle, SovietRiderRifle};
        const uint8_t clips[] = {Stand, March, Kneel, Prone};
        for (int i = 0; i < 5; ++i) for (int k = 0; k < 4; ++k) put(men[i], clips[k], 0.2f, (float(i) - 2) * 7 + (float(k) - 1.5f) * 1.6f, -4, a);
        for (int i = 0; i < 3; ++i) put(Horse, HorseTrot, 0.3f * float(i), -14 + float(i) * 4, -0.5f, a), put(i == 1 ? SovietRiderRifle : i ? GermanRifle : UhlanRifle, Ride, 0.3f * float(i), -14 + float(i) * 4, -0.5f, a);
        for (int i = 0; i < 2; ++i) put(Bicycle, Still, 0, 1 + float(i) * 3, -0.5f, a), put(i ? PolishRifle : GermanRifle, Pedal, 0.3f * float(i), 1 + float(i) * 3, -0.5f, a);
        put(SovietHmg, Still, 0, 9, -0.5f, a), put(Mortar50, Still, 0, 12, -0.5f, a), put(Mortar, Still, 0, 14, -0.5f, a);
        const Model v[] = {Pz3, Pz35, Pz38, Tk3, Tp7, VickersTwin, Vickers47, T26, Bt7, T28, T37, Ba10};
        for (int i = 0; i < 12; ++i) put(v[i], Still, 0, (float(i % 6) - 2.5f) * 7.5f, 5 + float(i / 6) * 7.5f, a);
        const Model t[] = {HalfTrack, PolishTruck, SovietTruck, Wagon, Kitchen};
        for (int i = 0; i < 5; ++i) put(t[i], Still, 0, (float(i) - 2) * 8, 21, a);
        int i = 0;
        for (int g = At45; g <= Flak76Tow; g += 2) if (g != Field75 && g != Howitzer105) put(Model(g), Still, 0, (float(i % 8) - 3.5f) * 7, 29 + float(i / 8) * 8, a), ++i;
        return;
    }
    int n = 0;
    for (uint8_t c = Stand; c <= FallSide; ++c, ++n) {
        put(GermanRifle, c, c >= FallBack_ ? 0.9f : 0.15f, (float(n) - 7.5f) * 2.2f, -4, a), put(PolishRifle, c, c >= FallBack_ ? 0.9f : 0.35f, (float(n) - 7.5f) * 2.2f, -1.5f, a);
    }
    n = 0;
    for (uint8_t c = HorseStand; c <= HorseFall; ++c, ++n) {
        put(Horse, c, c == HorseFall ? 0.9f : 0.3f, (float(n) - 2) * 4, 2.5f, a);
        if (c != HorseFall) put(PolishRifle, Ride, 0.3f, (float(n) - 2) * 4, 2.5f, a);
    }
    put(GermanLmg, Prone, 0, 12, 2.5f, a), put(PolishLmg, Prone, 0, 14.5f, 2.5f, a), put(GermanHmg, Still, 0, -12, 2.5f, a), put(GermanBare, Serve, 0, -11.2f, 3.2f, a), put(PolishHmg, Still, 0, -15, 2.5f, a), put(Mortar, Still, 0, -18, 2.5f, a);
    put(Foxhole, Still, 0, 17, 2.5f, a), put(PolishRifle, Prone, 0, 17, 2.5f, a);
    const Model v1[] = {Pz1, Pz2, Pz4, PzCommand, Car222, Tks, Wz34, GermanTruck, Motorcycle}, v2[] = {Pak36, Bofors37, Field75, Howitzer105, Pak36Tow, Field75Tow, Howitzer105Tow, Limber, PolishCart};
    for (int i = 0; i < 9; ++i) put(v1[i], Still, 0, float(i - 4) * 6, 9, a), put(v2[i], Still, 0, float(i - 4) * 6, 16, a);
    put(GunPit, Still, 0, -24, 16, a), put(Crater, Still, 0, 26, 3, 0), put(Crates, Still, 0, 24, 5, 0), put(ArmsStack, Still, 0, 22, 3, 0);
    put(Ju87, Still, 0, -30, 26, a, 5), put(Bomb, Still, 0, -20, 22, a);
    for (int i = 0; i < 6; ++i) put(i ? PolishBare : GermanRifle, i ? Captive : Advance, 0.17f * float(i), -22 + float(i / 2) * 1.4f, float(i % 2) - 8, a);
    const Model tr[] = {TrainFlat, TrainGuns, TrainAssault, TrainEngine};
    for (int i = 0; i < 4; ++i) put(tr[i], Still, 0, (float(i) - 1.5f) * 12, 24, 0);
}
}  // namespace units
