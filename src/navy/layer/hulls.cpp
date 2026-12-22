#include "hulls.hpp"
#include "campaign/campaign.hpp"
#include <cmath>
#include <cstring>
#include "navy_sea_frag.h"
#include "navy_sea_vert.h"
#include "navy_spray_frag.h"
#include "navy_spray_vert.h"

namespace navy {
namespace {
using units::chance, units::hashOf;
constexpr float kPi_ = 3.14159265f;
float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
float wrap(float a) { return a - 2 * kPi_ * std::round(a / (2 * kPi_)); }
float length(Vec3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
uint32_t snorm(float f) { return uint32_t(uint16_t(int16_t(std::clamp(f, -1.0f, 1.0f) * 32767))); }
uint32_t rgba(float r, float g, float b, float a) {
    auto q = [](float v) { return uint32_t(std::clamp(v, 0.0f, 1.0f) * 255 + 0.5f); };
    return q(r) | q(g) << 8 | q(b) << 16 | q(a) << 24;
}
// Half a ship's breadth on the water, of one whose model does not say: at 12 places from stem to stern, as shares.
constexpr float kLine[12] = {0, 0.03f, 0.14f, 0.36f, 0.66f, 0.93f, 1, 0.99f, 0.93f, 0.80f, 0.62f, 0.30f};
constexpr float kSmoke = 14, kFoam = 26, kColumn = 7.5f;        // seconds on the screen: powder smoke, foam where a shell fell, the column itself
}  // namespace

void Hulls::init(app::View& v) {
    PipelineInfo p{.vert = navy_sea_vert, .frag = navy_sea_frag, .buffers = 2, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples, .write = false, .blend = true};
    sea_ = v.gpu.pipeline(p);
    PipelineInfo s{.vert = navy_spray_vert, .frag = navy_spray_frag, .buffers = 1, .colour = v.colour, .depth = v.depth, .samples = v.samples, .write = false, .blend = true};
    spray_ = v.gpu.pipeline(s);
    fire_.init(v), fire_.reach = 32000;
}
void Hulls::shutdown(Gpu& gpu) { gpu.destroy(sea_), gpu.destroy(spray_), fire_.shutdown(gpu); }

Vec3 Hulls::Seen::of(Vec3 p) const {
    const float x = p.x * size, y = p.y * size, z = p.z * size;
    // As the model stands: leaning to port by list and roll, bow up by trim. Small angles, but for a ship going down.
    const float z1 = z - y * std::sin(list + roll) + x * std::sin(trim), x1 = x * std::cos(trim) - z * std::sin(trim), y1 = y * std::cos(list + roll) + z * std::sin(list + roll);
    return {at.x + c * x1 - s * y1, at.y + s * x1 + c * y1, at.z + z1};
}
void Hulls::Seen::was(double metres, float& x, float& y) const {
    int k = 0;
    while (k + 2 < kSteps && double(back[k + 1]) < metres) ++k;
    const double u = std::clamp((metres - double(back[k])) / std::max(0.01, double(back[k + 1] - back[k])), 0.0, 1.0);
    x = float(lag[k][0] + (lag[k + 1][0] - lag[k][0]) * u), y = float(lag[k][1] + (lag[k + 1][1] - lag[k][1]) * u);
}

const Hulls::Look& Hulls::lookOf(app::View& v, int model, const std::string& name) {
    auto [it, fresh] = looks_.try_emplace(model);
    Look& k = it->second;
    if (!fresh) return k;
    const render::Pack& p = v.models.pack();
    const auto& m = p.models[size_t(model)];
    k.length = std::max(m.foot[3], -m.foot[0]) * 2, k.half = (m.foot[4] - m.foot[1]) * 0.46f, k.high = m.foot[5];
    int lines = 0;
    for (uint32_t i = 0; i < m.places; ++i) {
        const auto& q = p.places[m.place + i];
        const char* n = p.text(q.name);
        int line = -1;
        if (std::sscanf(n, "line_%d", &line) == 1 && line >= 0 && line < 12) {
            k.line[line] = q.at[1], ++lines;
            if (line == 0) k.length = q.at[0] * 2;
        } else if (!std::strncmp(n, "light", 5)) k.lights.push_back({q.at[0], q.at[1], q.at[2]});
        else if (!std::strncmp(n, "smoke", 5)) k.funnels.push_back({q.at[0], q.at[1], q.at[2]});
        else if (!std::strncmp(n, "muzzle", 6)) {
            int turret = q.part;
            while (turret >= 0 && p.parts[m.part + uint32_t(turret)].moves != render::Pack::Turret) turret = p.parts[m.part + uint32_t(turret)].parent;
            const float rest = std::atan2(q.ahead[1], q.ahead[0]);
            Muzzle z{n, {q.at[0], q.at[1], q.at[2]}, rest, -0.6f, 0.6f, 0, turret, false};
            if (turret >= 0) { const auto& t = p.parts[m.part + uint32_t(turret)]; z.least = t.least, z.most = t.most, z.length = std::hypot(q.at[0] - t.pivot[0], q.at[1] - t.pivot[1]); }
            k.muzzles.push_back(std::move(z));
        }
    }
    if (lines == 12) k.half = *std::max_element(k.line, k.line + 12);
    else for (int i = 0; i < 12; ++i) k.line[i] = kLine[i] * k.half;
    float longest = 0;
    for (auto& z : k.muzzles) longest = std::max(longest, z.length);
    for (auto& z : k.muzzles) z.main = z.length > longest * 0.75f;
    k.side = std::clamp(k.length * 0.028f + 1.2f, 1.0f, 8.0f);
    k.sunk = v.models.find(name + "_sunk"), k.capsized = v.models.find(name + "_side"), k.broken = v.models.find(name + "_broken");
    if (k.capsized >= 0) { const auto& w = p.models[size_t(k.capsized)]; k.falls = w.foot[4] > -w.foot[1] ? 1 : -1; }
    return k;
}

// Her guns at this second: laid on what the next salvo is meant for, or the last one was; between them they go round. They are trained in time
// before the first and go back some time after the last.
Hulls::Laid Hulls::lay(const Navy& n, const std::vector<int>& salvoes, int calibre, int range, double x0, double y0, float heading, double t) const {
    Laid o;
    const Salvo *last = nullptr, *next = nullptr;
    double at0 = 0, at1 = 0;                                    // seconds of the hour laid out, below zero for the one before
    for (int i : salvoes) {
        const Salvo& s = fired(n, i);
        const double second = s.second - (i < 0 ? 3600 : 0);
        if (s.what != Salvo::Gun || s.calibre != calibre) continue;
        if (second <= t) last = &s, at0 = second;
        else { next = &s, at1 = second; break; }
    }
    auto bearing = [&](const Salvo& s, float& far) {
        double x = s.x.x, y = s.x.y;
        if (s.at >= 0) { const Pose p = n.at(s.at, t); x = p.x, y = p.y; }
        far = float(std::hypot(x - x0, y - y0));
        return wrap(float(std::atan2(y - y0, x - x0)) - heading);
    };
    const float in = next ? 1 - ramp(12, 60, float(at1 - t)) : 0, out = last ? 1 - ramp(420, 500, float(t - at0)) : 0;     // a ship before a coast fires every few minutes, and keeps her guns on it
    o.ready = last && next && at1 - at0 < 900 ? 1 : std::max(in, out);
    if (o.ready <= 0) return o;
    float a = 0, b = 0, fa = 0, fb = 0;
    if (last) a = bearing(*last, fa);
    if (next) b = bearing(*next, fb);
    const float go = !last ? 1 : !next ? 0 : ramp(3, std::clamp(float(at1 - at0) * 0.8f, 3.5f, 40.0f), float(t - at0));
    o.aim = last && next ? wrap(a + wrap(b - a) * go) : last ? a : b;
    o.pitch = 0.015f + 0.5f * std::pow(std::min((fa + (fb - fa) * go) / float(std::max(4000, range)), 1.0f), 1.6f);
    if (last) {
        const float age = float(m_.reel->since(n.hour * 3600.0 + at0));
        o.kick = age < 0 ? 0 : age < 0.07f ? age / 0.07f : std::exp(-(age - 0.07f) * 2.4f);
    }
    return o;
}

// Haze and fog at sea, as far as the ships themselves can see in it. It lies on the water and a little way into the land behind the shore.
void Hulls::mist(app::View& v, const Navy& n) {
    auto& m = v.terrain.mist;
    m.much = 0;
    const Water& w = n.book->water;
    const double x = (v.camera.x - map::kX0) / Water::kSquare - 0.5, y = (v.camera.y - map::kY0) / Water::kSquare - 0.5, x0 = std::floor(x), y0 = std::floor(y);
    float wet = 0;
    for (int k = 0; k < 4; ++k) if (w.sea(w.at({int32_t(map::kX0 + (x0 + (k & 1) + 0.5) * Water::kSquare), int32_t(map::kY0 + (y0 + (k >> 1) + 0.5) * Water::kSquare)}))) wet += float((k & 1 ? x - x0 : 1 - x + x0) * (k & 2 ? y - y0 : 1 - y + y0));
    if (wet <= 0) return;
    const float seen = n.seen(v.camera.x, v.camera.y, second_);
    m.floor = 0, m.deep = 45, m.much = 0.48f * std::pow(std::clamp((10000 - seen) / 8500, 0.0f, 1.0f), 2.6f) * std::min(1.0f, wet * 2);
}

// The guns of a battery stand where the lists have them, or in a row along the shore, and look out to sea.
Pose Hulls::pit(const Navy& n, const Battery& b, int gun) const {
    double sx = 0, sy = 0;
    const Water& w = n.book->water;
    for (int y = -3; y <= 3; ++y) for (int x = -3; x <= 3; ++x) if ((x || y) && w.sea(w.at({b.at.x + x * Water::kSquare, b.at.y + y * Water::kSquare}))) sx += x / double(x * x + y * y), sy += y / double(x * x + y * y);
    const double front = b.facing >= 0 ? kPi_ / 2 - b.facing * kPi_ / 180 : sx || sy ? std::atan2(sy, sx) : 0;
    if (size_t(gun) < b.pits.size()) return {double(b.pits[size_t(gun)].x), double(b.pits[size_t(gun)].y), float(front), 0, true};
    const double along = (gun - (b.guns.number - 1) * 0.5) * (b.guns.calibre > 180 ? 60 : b.guns.calibre > 130 ? 45 : 28), back = gun & 1 ? 0 : -6;
    return {b.at.x - std::sin(front) * along + std::cos(front) * back, b.at.y + std::cos(front) * along + std::sin(front) * back, float(front), 0, true};
}
// No tree stands on a gun or close before it: the wood was felled there.
void Hulls::fell(app::View& v, const Navy& n) {
    std::unordered_map<uint64_t, std::vector<Pose>> now;
    constexpr double kAhead = 55;
    const double size = map::tileSize(map::kThings);
    for (const Battery& b : n.batteries) for (int gun = 0; gun < std::min<int>(b.guns.number, 8); ++gun) {
        const Pose p = pit(n, b, gun);
        std::unordered_set<uint64_t> tiles;
        for (int k = 0; k < 4; ++k) tiles.insert(uint64_t(std::floor((p.y + (k & 2 ? kAhead : -kAhead) - map::kY0) / size)) << 32 | uint64_t(std::floor((p.x + (k & 1 ? kAhead : -kAhead) - map::kX0) / size)));
        for (uint64_t t : tiles) now[t].push_back(p);
    }
    std::swap(felled_, now);
    if (!std::exchange(fells_, true)) v.terrain.worn = [this, before = v.terrain.worn](uint32_t x, uint32_t y, std::vector<map::Thing>& things) {
        if (before) before(x, y, things);
        const auto f = felled_.find(uint64_t(y) << 32 | x);
        if (f == felled_.end()) return;
        const double side = map::tileSize(map::kThings);
        for (map::Thing& t : things) if (map::kindInfo(map::kindOf(t)).plant) for (const Pose& p : f->second) {
            const double dx = map::kX0 + (x + t.x / 65536.0) * side - p.x, dy = map::kY0 + (y + t.y / 65536.0) * side - p.y, far = std::hypot(dx, dy);
            if (far < 15 || (far < kAhead && std::abs(wrap(float(std::atan2(dy, dx)) - p.heading)) < 0.7f)) t.scale = 0;
        }
    };
    for (auto* l : {&now, &felled_}) for (auto& [t, p] : *l) v.terrain.reworn(t);
}
void Hulls::batteries(app::View& v, const Navy& n) {
    if (std::exchange(shore_, n.batteries.size()) != n.batteries.size()) fell(v, n);
    for (size_t k = 0; k < n.batteries.size(); ++k) {
        const Battery& b = n.batteries[k];
        const double far = std::hypot(b.at.x - m_.ex, b.at.y - m_.ey);
        if (far > 9000 || b.guns.number <= 0) continue;
        const bool heavy = b.guns.calibre > 180;
        const int model = v.models.find(heavy ? "CoastGunHeavy" : "CoastGun");
        if (model < 0) return;
        const int whole = (b.guns.number * b.left + 999) / 1000;
        for (int gun = 0; gun < std::min<int>(b.guns.number, 8); ++gun) {
            const Pose p = pit(n, b, gun);
            const Laid l = gun < whole && !b.given && n.ships.size() + k < by_.size() ? lay(n, by_[n.ships.size() + k], b.guns.calibre, b.guns.range, p.x, p.y, p.heading, second_) : Laid{};
            render::Models::Instance i;
            i.at = {float(p.x - m_.ex), float(p.y - m_.ey), land_->groundAt(p.x, p.y) * land_->frame.exag + 0.3f - float(m_.ez)};
            i.yaw = p.heading, i.scale = std::clamp(float(b.guns.calibre) / (heavy ? 280 : 152), 0.62f, 1.1f), i.model = uint32_t(model), i.burnt = gun < whole ? 0 : 200;
            i.aim = int16_t(l.aim / kPi_ * 32767), i.pitch = int16_t(l.pitch / kPi_ * 32767), i.stow = uint8_t((1 - l.ready) * 255 + 0.5f), i.recoil = uint8_t(l.kick * 255);
            if (m_.sees(i.at.x, i.at.y, i.at.z, 20)) v.models.add(i, length(i.at));
        }
    }
}

// The water about her, and behind her as far as one can tell that a ship went there.
void Hulls::water(const Seen& q) {
    if (q.far > 45000) return;
    const Look& k = *q.k;
    Hull h{};
    h.at = {q.at.x, q.at.y, float(-m_.ez)}, h.heading = q.o->heading, h.length = k.length * q.size, h.half = k.half * q.size, h.speed = q.speed;
    h.seed = chance(q.hash), h.side = k.side * q.size, h.house = k.high * 0.35f * q.size, h.foam = 1, h.sunk = q.o->sunk;
    for (int i = 0; i < 12; ++i) h.line[i] = k.line[i] * q.size * (1 - 0.6f * q.o->sunk);
    hulls_.push_back(h);
    for (int i = 0; i < kSteps; ++i) {
        const float s = q.back[i] + h.length / 2;
        const float by = h.half * (1 + 1.6f * q.o->sunk) + 26 * q.size, arms = std::min(0.38f * std::max(s, 0.0f) + h.half + 8, 1.7f * h.length + h.half), far = ramp(5 * h.length, 9 * h.length, s);
        const float wide = h.speed < 0.7f ? by : std::max(arms * (1 - far) + (h.half * 3 + 10) * far, by * (1 - ramp(h.length, 2 * h.length, s)));
        ways_.push_back({float(q.lag[i][0]), float(q.lag[i][1]), q.back[i], wide});
    }
}

// Smoke that left her at a place some time ago, hangs where she was then, and goes with the wind. One cloud after another by the game's clock; the
// older they are the fewer: every second one is left out when it has twice the age.
void Hulls::smoke(const Seen& q, Vec3 from, float radius, float dark, float thick, float life, uint32_t hash) {
    if (thick < 0.01f) return;
    const float vx = q.c * q.speed - wind_[0], vy = q.s * q.speed - wind_[1], rel = std::max(1.5f, std::hypot(vx, vy)), every = std::max(0.25f, radius * 0.75f / rel), young = every * 10;
    const float x0 = from.x * q.size, y0 = from.y * q.size, z0 = q.of(from).z;
    for (int o = 0; o < 8; ++o) {
        const float a0 = o ? young * float(1 << (o - 1)) : 0, a1 = young * float(1 << o);
        if (a0 >= life) break;
        const double step = double(every) * (1 << o);
        for (auto i = int64_t(std::floor((now_ - double(a0)) / step)); ; --i) {
            const auto age = float(now_ - double(i) * step);
            if (age >= std::min(a1, life)) break;
            if (age < a0) continue;
            const float u = age / life, goes = (i & 1) ? 1 - ramp(a0 + (a1 - a0) * 0.6f, a1, age) : 1;      // the next age has no place for it
            const uint32_t h = hashOf(hash, uint32_t(i << o), 5);
            float x, y;
            q.was(double(age * q.speed), x, y);
            const float grow = std::sqrt(age), wob = radius * 0.35f * grow, lift = 11 * (1 - std::exp(-age / 7)) + 0.35f * age;
            const float r = (radius * (0.9f + 0.85f * grow) + 0.10f * age) * (1 + 0.35f * u * float(o > 2));
            const Vec3 e{x + q.c * x0 - q.s * y0 + wind_[0] * age * 0.92f + (chance(h) - 0.5f) * wob, y + q.s * x0 + q.c * y0 + wind_[1] * age * 0.92f + (chance(hashOf(h, 1)) - 0.5f) * wob, z0 + (lift + (chance(hashOf(h, 2)) - 0.4f) * 0.25f * wob) * q.size};
            if (!m_.sees(e.x, e.y, e.z, r * 2)) continue;
            const float tone = dark + 0.22f * u + 0.06f * chance(hashOf(h, 3));
            fire_.puff(e, r, tone * 1.02f, tone, tone * 0.97f, thick * goes * (1 - u) * (1 - u) * ramp(0, 0.6f, age), h);
        }
    }
}

void Hulls::funnels(const Seen& q) {
    if (q.far > 26000 || q.o->sunk > 0.5f || q.k->funnels.empty()) return;
    const Kind kind = q.ship->kind;
    const bool coal = kind == Kind::Merchant || kind == Kind::Auxiliary || kind == Kind::CoastShip || kind == Kind::Minesweeper || kind == Kind::Escort || (kind == Kind::Battleship && q.ship->tons < 16000);
    const float full = std::clamp(q.speed / 14, 0.0f, 1.0f), wants = 0.35f + 0.65f * full * full;
    const float thick = q.speed > 0.5f ? (coal ? 0.42f : 0.17f) * wants : q.ready > 0 ? (coal ? 0.26f : 0.10f) : coal ? 0.13f : 0.03f;
    const float radius = std::clamp(q.k->length * 0.0145f, 0.4f, 2.6f);
    for (size_t i = 0; i < std::min<size_t>(q.k->funnels.size(), 4); ++i)
        smoke(q, q.k->funnels[i], radius * q.size, coal ? 0.20f : 0.42f, thick * (i % 2 ? 0.7f : 1.0f) * (1 - q.o->sunk), q.speed > 0.5f ? (coal ? 85.0f : 45.0f) : (coal ? 40.0f : 18.0f), hashOf(q.hash, uint32_t(i), 3));
}

// Where she burns: one to three seats of fire, always the same for a ship.
void Hulls::fires(const Seen& q) {
    if (q.far > 30000 || q.o->fire <= 0.01f) return;
    for (uint32_t k = 0; k < 3; ++k) {
        const uint32_t h = hashOf(q.hash, k, 9);
        const float much = std::clamp(q.o->fire * 3 - float(k), 0.0f, 1.0f) * (1 - ramp(0.55f, 0.95f, q.o->sunk));
        if (much < 0.02f) break;
        const Vec3 at{((float(k) + 0.2f + 0.6f * chance(h)) / 3 - 0.5f) * 0.62f * q.k->length, (chance(hashOf(h, 1)) - 0.5f) * q.k->half * 0.8f, q.k->side + 2 + 4 * chance(hashOf(h, 2))};
        const float r = std::clamp(q.k->half * 0.28f, 0.8f, 3.2f);
        smoke(q, at, r * q.size, 0.07f, 0.62f * (0.35f + 0.65f * much), 110, h);
        const Vec3 e = q.of(at);
        if (!m_.sees(e.x, e.y, e.z, 30)) continue;
        if (q.far < 9000) fire_.flames(e, r * 1.15f * q.size * (0.4f + 0.6f * much), 4.0f, 3 + int(8 * much), h, m_.reel->now());
        else fire_.add(units::Fire::Flash, e, 5 * q.size * much, 0, 0.7f, h);
        if (fire_.dark() > 0.1f) fire_.add(units::Fire::Ground, {q.at.x, q.at.y, float(-m_.ez) + 0.4f}, 6 * q.k->half * q.size, rgba(1, 0.5f, 0.2f, 0.22f * fire_.dark() * much), 1, h);
    }
}

void Hulls::splash(Vec3 at, float high, float wide, float age, uint32_t h) {
    const float d = length(at);
    if (d > fire_.reach || !m_.sees(at.x, at.y, at.z, high * 1.5f)) return;
    const float life = kColumn * std::sqrt(std::max(high, 6.0f) / 55), u = age / life;
    if (u < 1) {                                                // thrown up in the first third
        const float up = u < 0.3f ? 1 - (1 - u / 0.3f) * (1 - u / 0.3f) : 1 - 0.55f * ramp(0.35f, 1, u);
        const float lean = 0.10f * (chance(h) - 0.5f), drift = ramp(0.3f, 1, u) * 0.16f;
        splashes_.push_back({at, high * std::max(up, 0.05f), wide * (0.75f + 0.6f * u), u, chance(hashOf(h, 1)), Column, {lean + wind_[0] / std::max(blow_, 1.0f) * drift, lean + wind_[1] / std::max(blow_, 1.0f) * drift, 0}, 0.95f});
    }
    if (age < kFoam) splashes_.push_back({at, 0, wide * (0.8f + 1.9f * std::sqrt(std::min(age / 6, 1.0f))), age / kFoam, chance(h), Foam, {0, 0, 0}, 0.72f * ramp(0, 0.5f, age) * (1 - ramp(0.5f * kFoam, kFoam, age))});
}

Pose Hulls::then(const Navy& n, int ship, double second) {
    if (second >= 0) return n.at(ship, second);
    const Pose a = n.at(ship, 0), b = n.at(ship, 1);
    const double speed = std::hypot(b.x - a.x, b.y - a.y);
    return a.moored || speed < 0.2 ? a : n.astern(ship, 0, -second * speed);
}

// Muzzle flash and powder smoke, from where she was when she fired.
void Hulls::broadside(app::Game& g, const Salvo& s, double second, int number, float age) {
    const Navy& n = g.war->sea;
    const uint32_t h = hashOf(uint32_t(number), uint32_t(s.second), 71);
    const float k = float(s.calibre) / 280;
    struct Shot { Vec3 at; float x, y, z; };
    Shot shots[16];
    int many = 0;
    if (s.by >= 0) {
        const Seen* q = find(s.by);
        if (!q) return;
        const Pose p = then(n, s.by, second);
        Seen was = *q;
        was.at = {float(p.x - m_.ex), float(p.y - m_.ey), q->at.z}, was.c = std::cos(p.heading), was.s = std::sin(p.heading);
        double x = s.x.x, y = s.x.y;
        if (s.at >= 0) { const Pose o = then(n, s.at, second); x = o.x, y = o.y; }
        const float aim = wrap(float(std::atan2(y - p.y, x - p.x)) - p.heading);
        const auto& type = n.book->classes[size_t(q->ship->type)];
        const bool main = s.calibre == type.guns.calibre;
        const Muzzle* bears[24];
        int can = 0;
        for (const Muzzle& z : q->k->muzzles) if (const float off = wrap(aim - z.rest); z.main == main && z.turret >= 0 && can < 24 && off >= z.least && off <= z.most) bears[can++] = &z;
        const int fire = std::min({can, main ? int(s.shots) : 5, 16});
        for (int i = 0; i < fire; ++i) {                        // half a broadside: a gun from each turret
            float at[3], ahead[3];
            if (!pack_->place(q->o->model, bears[(i * can + number % can) / fire % can]->name, {aim, q->pitch, 0, 0, 0}, at, ahead)) continue;
            shots[many++] = {was.of({at[0], at[1], at[2]}), was.c * ahead[0] - was.s * ahead[1], was.s * ahead[0] + was.c * ahead[1], ahead[2]};
        }
        if (!many) for (int i = 0; i < std::min<int>(main ? 2 : 4, s.shots); ++i) {        // from her side: guns in casemates, or a model that does not know them
            const float x0 = q->k->length * (0.18f - 0.085f * float(i)) + 2 * (chance(hashOf(h, uint32_t(i))) - 0.5f), side = aim > 0 ? 1.0f : -1.0f;
            shots[many++] = {was.of({x0, side * q->k->half * 1.05f, q->k->side * 0.8f}), std::cos(aim + p.heading), std::sin(aim + p.heading), 0.08f};
        }

    } else if (s.by <= -2 && size_t(-2 - s.by) < n.batteries.size()) {
        const Battery& b = n.batteries[size_t(-2 - s.by)];
        const float barrel = std::clamp(float(b.guns.calibre) / (b.guns.calibre > 180 ? 280 : 152), 0.62f, 1.1f) * (b.guns.calibre > 180 ? 11.7f : 8.1f);
        for (int i = 0; i < std::min<int>({s.shots, b.guns.number, 8}); ++i) {
            const Pose p = pit(n, b, i);
            double x = s.x.x, y = s.x.y;
            if (s.at >= 0) { const Pose o = then(n, s.at, second); x = o.x, y = o.y; }
            const double d = std::max(1.0, std::hypot(x - p.x, y - p.y)), up = 0.15 + 0.4 * std::min(1.0, d / std::max(4000, b.guns.range));
            const auto ux = float((x - p.x) / d), uy = float((y - p.y) / d), out = barrel * float(std::cos(up));
            shots[many++] = {{float(p.x - m_.ex) + ux * out, float(p.y - m_.ey) + uy * out, land_->groundAt(p.x, p.y) * land_->frame.exag + 2 + barrel * float(std::sin(up)) - float(m_.ez)}, ux * float(std::cos(up)), uy * float(std::cos(up)), float(std::sin(up))};
        }
    }
    const float size = std::max(k, 0.12f), cal = size * (many && length(shots[0].at) > 4000 ? 1.5f : 1.0f);
    for (int i = 0; i < many; ++i) {
        const Shot& o = shots[i];
        const uint32_t p = hashOf(h, uint32_t(i), 72);
        const float a = age - 0.22f * chance(p);
        if (a < 0 || !m_.sees(o.at.x, o.at.y, o.at.z, 120 * size)) continue;
        if (a < 0.13f) {
            const float reach = 7 * cal, on = 1 - a / 0.13f;
            fire_.add(units::Fire::Flash, {o.at.x + o.x * reach * 0.6f, o.at.y + o.y * reach * 0.6f, o.at.z + o.z * reach * 0.6f}, 14 * cal, 0, 1.5f * on, p);
            fire_.add(units::Fire::Blaze, {o.at.x + o.x * reach, o.at.y + o.y * reach, o.at.z + o.z * reach}, (7 + 30 * a) * cal, rgba(1, 1, 1, 1), 1 - a * 4, p);
            fire_.add(units::Fire::Blaze, {o.at.x + o.x * reach * 0.3f, o.at.y + o.y * reach * 0.3f, o.at.z + o.z * reach * 0.3f}, (4 + 14 * a) * cal, rgba(1, 1, 1, 1), 1 - a * 3, hashOf(p, 1));
        }
        if (a < 0.3f) fire_.add(units::Fire::Ground, {o.at.x + o.x * 20 * size, o.at.y + o.y * 20 * size, float(-m_.ez) + 1.6f}, 75 * size, rgba(1, 0.68f, 0.32f, (0.10f + 0.5f * fire_.dark()) * (1 - a / 0.3f)), 1, p);
        const float life = kSmoke * (0.5f + 0.5f * std::min(k, 1.0f));
        for (uint32_t c = 0; c < (k > 0.45f ? 6u : 3u); ++c) {  // brown, blown out along the barrel, then with the wind
            const uint32_t w = hashOf(p, c, 73);
            const float last = life * (0.6f + 0.4f * chance(w)), u = a / last;
            if (u >= 1) continue;
            const float out = (8 + 11 * float(c)) * size * (1 - std::exp(-a * 2.6f)), r = (3.2f + 1.2f * float(c) + 13 * std::sqrt(u)) * size, wob = 7 * size * u;
            const Vec3 e{o.at.x + o.x * out + wind_[0] * a + (chance(hashOf(w, 1)) - 0.5f) * wob, o.at.y + o.y * out + wind_[1] * a + (chance(hashOf(w, 2)) - 0.5f) * wob, o.at.z + o.z * out + 0.5f * a + (chance(hashOf(w, 3)) - 0.3f) * wob};
            const float tone = 0.50f + 0.12f * u + 0.06f * chance(hashOf(w, 4));
            fire_.puff(e, r, tone * 1.05f, tone * 0.98f, tone * 0.86f, 0.62f * (1 - u) * (1 - 0.5f * u) * ramp(0, 0.05f, a), w, a < 0.3f ? 0.35f * (1 - a / 0.3f) : 0);
        }
    }
}

// What comes down: columns of water beside the ships, or earth on the land; and what hits.
void Hulls::falls(app::View& v, app::Game& g, const Salvo& s, double second, int number, float since) {
    const Navy& n = g.war->sea;
    const uint32_t h = hashOf(uint32_t(number), uint32_t(s.second), 74);
    double bx = s.x.x, by = s.x.y - 1000;                       // from where
    if (s.by >= 0) { const Pose p = then(n, s.by, second); bx = p.x, by = p.y; }
    else if (s.by <= -2 && size_t(-2 - s.by) < n.batteries.size()) bx = n.batteries[size_t(-2 - s.by)].at.x, by = n.batteries[size_t(-2 - s.by)].at.y;
    double dx = s.x.x - bx, dy = s.x.y - by;
    const double d = std::max(1.0, std::hypot(dx, dy));
    dx /= d, dy /= d;
    const float cal = float(s.calibre);
    const bool bomb = s.what == Salvo::Bomb, charge = s.what == Salvo::Charge, torpedo = s.what == Salvo::Torpedo;
    const float high = charge ? 24.0f : bomb ? 48.0f : torpedo ? 58.0f : std::max(3.0f, 0.205f * cal), wide = charge ? 11.0f : bomb || torpedo ? 12.0f : std::max(0.9f, 0.032f * cal);
    const float heavy = bomb ? 2.4f : torpedo ? 3.2f : 1.15f * std::pow(cal / 105, 1.25f);       // against a 105 mm shell
    const int hits = std::min<int>(s.hits, 4), misses = std::min(torpedo ? 0 : s.shots - s.hits, 12);
    for (int i = 0; i < misses; ++i) {
        const uint32_t p = hashOf(h, uint32_t(i), 75);
        const float late = since - (charge ? 1.6f * float(i) + chance(p) : 0.7f * chance(p));
        if (late < 0) continue;
        const float along = (chance(hashOf(p, 1)) + chance(hashOf(p, 2)) - 1) * (charge ? 40.0f : 25.0f + float(d) * 0.007f), aside = (chance(hashOf(p, 3)) - 0.5f) * (charge ? 90.0f : 26.0f + float(d) * 0.001f);
        const double x = s.x.x + dx * double(along) - dy * double(aside), y = s.x.y + dy * double(along) + dx * double(aside);
        if (std::hypot(x - m_.ex, y - m_.ey) > double(fire_.reach)) continue;
        const float up = v.terrain.groundAt(x, y);
        const Vec3 e{float(x - m_.ex), float(y - m_.ey), up * v.terrain.frame.exag - float(m_.ez)};
        if (up < 0.35f) splash({e.x, e.y, float(-m_.ez)}, high * (0.8f + 0.4f * chance(hashOf(p, 4))), wide * (0.85f + 0.3f * chance(hashOf(p, 5))), late, p);
        else if (late < 12 && m_.sees(e.x, e.y, e.z, 150)) fire_.blast(e, late, heavy, 1.5f + 0.2f * heavy, p);
    }
    for (int i = 0; i < hits; ++i) {
        const uint32_t p = hashOf(h, uint32_t(i), 76);
        const float late = since - 0.5f * chance(p);
        if (late < 0) continue;
        if (s.at < 0) {
            const float up = v.terrain.groundAt(s.x.x, s.x.y);
            fire_.blast({float(s.x.x - m_.ex), float(s.x.y - m_.ey), up * v.terrain.frame.exag - float(m_.ez)}, late, heavy, 1.5f, p);
            continue;
        }
        const Seen* q = find(s.at);
        if (!q) continue;
        const float side = -dx * double(-q->s) - dy * double(q->c) > 0 ? 1.0f : -1.0f;      // the one towards who fired
        if (torpedo) {
            const Vec3 e = q->of({(chance(hashOf(p, 1)) - 0.5f) * 0.6f * q->k->length, side * (q->k->half + 2), 0});
            splash({e.x, e.y, float(-m_.ez)}, high * (0.9f + 0.3f * chance(p)), wide, late, p);
            continue;
        }
        const Vec3 e = q->of({(chance(hashOf(p, 1)) - 0.5f) * 0.7f * q->k->length, side * q->k->half * chance(hashOf(p, 2)), q->k->side * (0.6f + 1.6f * chance(hashOf(p, 3)))});
        if (late < 12 && m_.sees(e.x, e.y, e.z, 80)) fire_.blast(e, late, heavy * 0.8f, 1.3f, p);
    }
}

void Hulls::salvo(app::View& v, app::Game& g, const Salvo& s, int number, bool past) {
    const Navy& n = g.war->sea;
    const double second = s.second - (past ? 3600 : 0), lands = second + s.flight / 10.0, hour = n.hour * 3600.0;
    if (second > second_) return;
    const float age = float(m_.reel->since(hour + second)), since = float(m_.reel->since(hour + lands));
    if (s.what == Salvo::Gun && age < kSmoke + 1) broadside(g, s, second, number, age);
    if (since >= 0 && since < kFoam + 12) falls(v, g, s, second, number, since);
    if (s.what == Salvo::Torpedo && s.by >= 0 && second_ < lands + 40) {
        const Pose p = then(n, s.by, second);
        const float k = std::min(1.0f, float((second_ - second) / std::max(1.0, s.flight / 10.0))), gone = ramp(40, 0, float(second_ - lands));
        for (int i = 0; i < std::min<int>(s.shots, 5); ++i) {
            const double fan = s.shots > 1 ? (i - (s.shots - 1) * 0.5) * 0.028 : 0, c = std::cos(fan), w = std::sin(fan), dx = (s.x.x - p.x) * c - (s.x.y - p.y) * w, dy = (s.x.x - p.x) * w + (s.x.y - p.y) * c;
            const double far = std::max(1.0, std::hypot(dx, dy));
            const float from = std::max(0.0f, k - float(900 / far));
            const Vec3 a{float(p.x + dx * double(from) - m_.ex), float(p.y + dy * double(from) - m_.ey), float(-m_.ez)};
            if (length(a) < 16000) splashes_.push_back({a, 0, 1.3f, 0, chance(uint32_t(i)), Track, {float(dx * double(k - from)), float(dy * double(k - from)), 0}, 0.55f * gone});
        }
    }
}

// How she lies in the end: torn open below she breaks or rolls over, shot or bombed she settles upright; whoever has no such wreck takes another.
int Hulls::wreckOf(const Look& k, Cause c, uint32_t hash) const {
    const bool torn = c == Cause::Torpedo || c == Cause::Mine, half = hash >> 8 & 1;
    const int order[3] = {torn ? half ? k.broken : k.capsized : c == Cause::Scuttled && half ? k.capsized : k.sunk, torn ? half ? k.capsized : k.broken : k.capsized, torn ? k.sunk : k.broken};
    for (int i : order) if (i >= 0) return i;
    return -1;
}

void Hulls::lamp(Vec3 at, float size, Vec3 colour, float strength) {
    if (strength > 0.01f && m_.sees(at.x, at.y, at.z, size * 3)) splashes_.push_back({at, 0, size, 0, 0, Lamp, colour, strength});
}

// In the dark a ship that fires at another near by keeps her searchlights on her. Whoever is at peace carries the lights of the sea, and has some behind her portholes.
// What lies farther off, or on the shore, is lit by star shell: one every half minute, hanging over the target on its parachute. Worked out before
// the ships, for the light falls on them.
void Hulls::lights(const Navy& n) {
    beams_.clear(), stars_.clear();
    if (fire_.dark() < 0.15f) return;
    for (size_t who = 0; who < std::min(by_.size(), n.ships.size()); ++who) for (int i : by_[who]) {
        const Salvo& s = fired(n, i);
        const double second = s.second - (i < 0 ? 3600 : 0);
        if (s.what != Salvo::Gun || second > second_ + 8 || second < second_ - 45) continue;
        double x = s.x.x, y = s.x.y;
        if (s.at >= 0) { const Pose p = n.at(s.at, second_); x = p.x, y = p.y; }
        const Pose from = n.at(int(who), second_);
        const Vec3 to{float(x - m_.ex), float(y - m_.ey), -float(m_.ez)};
        if (length(to) > 30000) break;
        const double range = std::hypot(x - from.x, y - from.y);
        if (s.at >= 0 && range < 7000) beams_.push_back({int(who), s.at, {float(from.x - x), float(from.y - y), 14}, to});
        if (s.calibre >= 90 && (s.at < 0 || range >= 5000)) for (int k = 0; k < 3; ++k) {
            const double turn = std::floor(now_ / 30) - k;
            const uint32_t h = hashOf(hashOf(uint32_t(who), 312), uint32_t(int64_t(turn)), 22);
            const auto a = float(now_ - turn * 30) - 6 * chance(hashOf(h, 21));
            if (a < 0 || a > 55) continue;                      // it burns for most of a minute
            stars_.push_back({{to.x + 260 * (chance(h) - 0.5f) + wind_[0] * a, to.y + 260 * (chance(hashOf(h, 1)) - 0.5f) + wind_[1] * a, to.z + 330 - 4.2f * a}, ramp(0, 0.8f, a) * ramp(55, 48, a) * (0.85f + 0.15f * std::sin(a * 23)), h});
        }
        break;
    }
}
void Hulls::stars() {
    for (const Star& t : stars_) {
        const Vec3 e = t.at;
        lamp(e, 3, {1, 0.96f, 0.84f}, 2.0f * t.on);
        const float land = land_->groundAt(m_.ex + double(e.x), m_.ey + double(e.y)), sea = -float(m_.ez);
        fire_.add(units::Fire::Ground, {e.x, e.y, sea + (land > 0.5f ? land + 14 : 1.5f)}, land > 0.5f ? 350 : 620, rgba(0.78f, 0.86f, 0.80f, (land > 0.5f ? 0.022f : 0.055f) * fire_.dark() * t.on), 1, t.hash);
        for (uint32_t c = 0; c < 6; ++c) fire_.puff({e.x - wind_[0] * 0.8f * float(c), e.y - wind_[1] * 0.8f * float(c), e.z + 5 + 7 * float(c)}, 2.5f + 1.6f * float(c), 0.75f, 0.74f, 0.70f, 0.16f * t.on * (1 - float(c) / 6), hashOf(t.hash, c, 23));
    }
}
// What falls on a ship of all that, and of the flash of her own guns.
uint32_t Hulls::thrown(const Seen& q) const {
    const float dark = fire_.dark();
    if (dark < 0.15f) return 0;
    using I = render::Models::Instance;
    uint32_t beam = 0;
    for (const Beam_& b : beams_) if (b.at == q.o->key) { beam = I::thrown(b.from, dark * std::clamp(1.15f - std::hypot(b.from.x, b.from.y) / 14000, 0.4f, 1.0f)); break; }
    float most = 0;
    Vec3 from{0, 0, 1};
    for (const Star& t : stars_) {
        const Vec3 d{t.at.x - q.at.x, t.at.y - q.at.y, t.at.z - q.at.z};
        if (const float s = t.on * std::min(1.0f, 160000 / std::max(1.0f, d.x * d.x + d.y * d.y + d.z * d.z)); s > most) most = s, from = d;
    }
    if (q.kick > 0.75f && (q.kick - 0.6f) * 2.5f > most) most = (q.kick - 0.6f) * 2.5f, from = {std::cos(q.aim + q.o->heading), std::sin(q.aim + q.o->heading), 0.35f};
    return beam | I::thrown(from, most * dark) << 16;
}

void Hulls::night(app::Game& g, const Seen& q) {
    const float dark = fire_.dark();
    if (dark < 0.15f || q.far > 40000) return;
    const Navy& n = g.war->sea;
    if (!q.wreck) for (const Beam_& b : beams_) if (b.by == q.o->key) {
        const Vec3 to{b.to.x, b.to.y, b.to.z + 6}, from = q.of(q.k->lights.empty() ? Vec3{q.k->length * 0.05f, 0, q.k->high * 0.55f} : q.k->lights[size_t(q.hash) % q.k->lights.size()]);
        const float range = std::hypot(to.x - q.at.x, to.y - q.at.y), wave = 0.004f * std::sin(float(std::fmod(now_, 3600.0)) * 0.7f) * range, reach = std::min(1.25f, 9000 / std::max(range, 1.0f));
        const Vec3 way{to.x - from.x - q.s * wave, to.y - from.y + q.c * wave, to.z - from.z};
        splashes_.push_back({from, 0.028f * range * reach, 0.9f, 0, 0, Beam, {way.x * reach, way.y * reach, way.z * reach}, 0.55f * dark});
        lamp(from, 2.2f, {1, 0.97f, 0.88f}, 1.4f);
        fire_.add(units::Fire::Ground, {to.x, to.y, float(-m_.ez) + 1.5f}, 0.03f * range + 25, rgba(0.85f, 0.92f, 0.86f, 0.13f * dark), 1, q.hash);
    }
    if (g.war->war(q.o->nation) || q.o->sunk > 0) return;
    if (const int k = q.ship->squadron; q.o->key >= 0 && k >= 0) if (const Order o = n.squadrons[size_t(k)].task.order; o != Order::Stay && o != Order::Train) return;       // on her way to something: dark
    const float up = q.k->high * 0.62f;
    lamp(q.of({q.k->length * 0.18f, 0, up}), 1.2f, {1, 0.95f, 0.8f}, 0.8f * dark);
    if (q.far > 9000) return;
    lamp(q.of({q.k->length * 0.12f, q.k->half, q.k->side + 3}), 0.8f, {1, 0.12f, 0.08f}, 0.7f * dark), lamp(q.of({q.k->length * 0.12f, -q.k->half, q.k->side + 3}), 0.8f, {0.1f, 1, 0.35f}, 0.6f * dark);
    lamp(q.of({-q.k->length * 0.49f, 0, q.k->side + 1.5f}), 0.7f, {1, 0.95f, 0.8f}, 0.6f * dark);
    if (q.far < 4000) for (uint32_t i = 0; i < 14; ++i) if (const uint32_t h = hashOf(q.hash, i, 24); chance(h) < 0.6f)
        lamp(q.of({(float(i / 2) / 6 - 0.55f) * 0.6f * q.k->length, (i & 1 ? 1.0f : -1.0f) * q.k->half * 0.97f, q.k->side * 0.75f}), 0.35f, {1, 0.78f, 0.45f}, 0.5f * dark);
}

// Two of a squadron talk by lamp now and then, by day and at dusk: twenty seconds of long and short out of every few minutes, first one, then the other.
void Hulls::signals(app::Game& g, const Seen& q) {
    if (q.o->key < 0 || q.far > 14000 || q.o->sunk > 0 || fire_.dark() > 0.7f || q.o->moored) return;
    const int squadron = q.ship->squadron;
    if (squadron < 0) return;
    const auto& ships = g.war->sea.squadrons[size_t(squadron)].ships;
    if (ships.size() < 2) return;
    const double turn = now_ / 22;
    const auto slot = int64_t(std::floor(turn));
    const uint32_t h = hashOf(uint32_t(squadron), uint32_t(slot / 2), 25);
    if (chance(h) > 0.16f) return;
    const size_t a = h % ships.size(), b = (a + 1 + hashOf(h, 3) % (ships.size() - 1)) % ships.size();
    if (ships[slot & 1 ? b : a] != q.o->key) return;
    const double beat = now_ * 5;                               // a short one is a fifth of a second
    const uint32_t w = hashOf(h, uint32_t(int64_t(std::floor(beat / 4))), 26);
    const int in = int(int64_t(std::floor(beat)) & 3);
    const bool on = w & 1 ? in < 3 : w & 2 ? in == 0 || in == 2 : in == 0;
    if (!on || std::fmod(turn, 1.0) > 0.92) return;
    const Seen* to = find(ships[slot & 1 ? a : b]);
    const float side = to ? (to->at.x - q.at.x) * -q.s + (to->at.y - q.at.y) * q.c > 0 ? 1.0f : -1.0f : 1.0f;
    lamp(q.of({q.k->length * 0.13f, side * q.k->half * 0.55f, q.k->high * 0.60f}), 1.0f, {0.95f, 0.97f, 1}, 2.2f);       // on the wing of the bridge, high enough to be seen over it
}

void Hulls::update(app::View& v, app::Game& g) {
    seen_.clear(), torn_.clear(), hulls_.clear(), ways_.clear(), splashes_.clear();
    if (!g.war || !g.war->sea) return;
    const Navy& n = g.war->sea;
    m_ = units::momentOf(v, g), pack_ = &v.models.pack(), land_ = &v.terrain;
    now_ = g.minutes() * 60, second_ = std::clamp(now_ - n.hour * 3600.0, 0.0, 3599.9);
    fire_.begin(v);
    const map::Sky& sky = v.terrain.sky;
    wind_[0] = v.terrain.fair ? 3.2f : sky.windX, wind_[1] = v.terrain.fair ? 1.4f : sky.windY, blow_ = std::hypot(wind_[0], wind_[1]);
    if (blow_ < 1) wind_[0] += 0.9f, wind_[1] += 0.4f;
    if (hour_ != n.hour || many_ != n.salvoes.size() || past_ != n.before.salvoes.size() || by_.size() != n.ships.size() + n.batteries.size()) {
        hour_ = n.hour, many_ = n.salvoes.size(), past_ = n.before.salvoes.size(), by_.assign(n.ships.size() + n.batteries.size(), {});
        auto of = [&](int by) -> std::vector<int>* { const size_t i = by >= 0 ? size_t(by) : by <= -2 ? n.ships.size() + size_t(-2 - by) : by_.size(); return i < by_.size() ? &by_[i] : nullptr; };
        if (std::getenv("WW2_SALVOES")) for (const Salvo& s : n.salvoes) printf("salvo %d s %d: %d mm x %d (%d hit) by %s at %d, flight %.1f\n", n.hour, s.second, s.calibre, s.shots, s.hits, s.by >= 0 ? n.ships[size_t(s.by)].name.c_str() : "?", s.at, s.flight / 10.0);
        for (size_t i = 0; i < n.before.salvoes.size(); ++i) if (auto* l = of(n.before.salvoes[i].by); l && n.before.salvoes[i].second > 2700) l->push_back(~int(i));
        for (size_t i = 0; i < n.salvoes.size(); ++i) if (auto* l = of(n.salvoes[i].by)) l->push_back(int(i));
    }
    static const char* const follow = std::getenv("WW2_FOLLOW");       // for pictures: the camera stays with the ship of this name
    if (follow) for (size_t i = 0; i < n.ships.size(); ++i) if (n.ships[i].name == follow && n.there(int(i))) { const Pose p = n.at(int(i), second_); v.camera.x = p.x, v.camera.y = p.y; if (static int k = 0; ++k % 60 == 0) printf("follow %s: second %.1f, %.1f m/s, %.1f times\n", follow, second_, p.speed, g.speed * 60); break; }
    mist(v, n);
    lights(n);
    for (const app::Vessel& o : g.vessels) {
        if (o.model < 0) continue;
        static const Ship trader = [] { Ship t; t.kind = Kind::Merchant; return t; }();      // merchants are no ships of the navy's: they only have a course and a speed
        const bool known = o.key >= 0 && size_t(o.key) < n.ships.size();
        const Ship& ship = known ? n.ships[size_t(o.key)] : trader;
        Seen q{};
        q.speed = o.speed;
        if (known && !o.moored && !ship.gone() && q.speed < 0.5f) { const Pose a = n.at(o.key, std::max(0.0, second_ - 1)), b = n.at(o.key, second_ + 1); q.speed = float(std::hypot(b.x - a.x, b.y - a.y) / 2); }     // where two legs of her way meet it says none
        q.o = &o, q.ship = &ship, q.k = &lookOf(v, o.model, v.models.pack().text(v.models.pack().models[size_t(o.model)].name));
        q.c = std::cos(o.heading), q.s = std::sin(o.heading), q.size = o.size, q.hash = known ? hashOf(uint32_t(o.key), 311) : hashOf(uint32_t(std::hash<std::string>{}(o.name)), 312);
        q.at = {float(o.x - m_.ex), float(o.y - m_.ey), float(-m_.ez)}, q.far = length(q.at);
        q.speed *= 1 - std::min(1.0f, o.sunk * 4);
        // The sea moves her, small ones more; hardly in a harbour.
        const float sea = (o.moored ? 0.12f : 1.0f) * std::min(blow_, 16.0f) / 16 * std::clamp(70 / q.k->length, 0.25f, 1.6f) * (1 - o.sunk), beat = 6.2832f / std::clamp(4 + q.k->length * 0.05f, 4.0f, 14.0f);
        const auto clock = float(std::fmod(v.time, 3600.0));
        q.roll = 0.13f * sea * std::sin(clock * beat + q.hash % 7), q.trim = 0.035f * sea * std::sin(clock * beat * 1.27f + q.hash % 5) + 0.006f * std::min(q.speed / 12, 1.3f);
        q.sink = 0.5f * sea * std::sin(clock * beat * 0.83f + q.hash % 11), q.list = o.list;
        int model = o.model;
        if (o.sunk > 0) {                                       // in deep water she goes down by one end, or rolls over; in a harbour until she sits on the bottom
            const float end = q.hash & 1 ? 1.0f : -1.0f, u = o.sunk;
            const int as = wreckOf(*q.k, ship.cause, q.hash);
            if (as >= 0 && as == q.k->broken) {                 // it tears her in two at once
                model = as, q.wreck = true, q.list = 0, q.roll *= 0.3f;
                const float age = float(m_.reel->since(now_ - double(u) * 900));
                if (u < 1 && age < 14) torn_.push_back({q.at, age, q.hash, q.k->length, q.c, q.s});
            } else if (as >= 0 && as == q.k->capsized) q.list = float(q.k->falls) * (0.10f * ramp(0, 0.3f, u) + 1.35f * ramp(0.25f, 0.95f, u)) * (ship.shallow ? 1.0f : 1.0f - 0.2f * u);
            if (ship.shallow) {
                q.sink = q.wreck ? 0 : -u * std::min(5.0f, q.k->side), q.trim += q.wreck ? 0 : end * 0.02f * u;
                if (u >= 1 && as >= 0) model = as, q.wreck = true, q.sink = q.trim = q.list = q.roll = 0;
            } else q.sink = -(q.k->high + 12) * u * u * (0.35f + 0.65f * u) - 1.5f * u, q.trim += end * 0.55f * ramp(0.25f, 1, u);
        }
        q.at.z += q.sink * q.size;
        const float half = q.k->length * q.size / 2, wake = std::clamp(q.speed * 170, half * 1.2f, 2600.0f);
        for (int i = 0; i < kSteps; ++i) {
            const float ahead = 14 + (o.sunk > 0 ? half * 0.4f : 0), back = i < 9 ? -half - ahead + (2 * half + ahead) * float(i) / 8 : half + wake * std::pow(float(i - 8) / float(kSteps - 9), 1.7f);
            q.back[i] = back;
            if (i < 9 || !known || q.speed < 0.5f) q.lag[i][0] = double(q.at.x - q.c * back), q.lag[i][1] = double(q.at.y - q.s * back);
            else {
                const Pose p = n.astern(o.key, second_, double(back));
                const double in = double(ramp(half, half * 2.2f, back));        // she herself is stiff, where her way bends
                q.lag[i][0] = (p.x - m_.ex) * in + double(q.at.x - q.c * back) * (1 - in), q.lag[i][1] = (p.y - m_.ey) * in + double(q.at.y - q.s * back) * (1 - in);
            }
        }
        if (known && !ship.gone() && size_t(o.key) < by_.size()) {
            const Guns& guns = n.book->classes[size_t(ship.type)].guns;
            const Laid l = lay(n, by_[size_t(o.key)], guns.calibre, guns.range, o.x, o.y, o.heading, second_);
            q.aim = l.aim, q.pitch = l.pitch, q.ready = l.ready, q.kick = l.kick;
        }
        render::Models::Instance i;
        i.at = q.at, i.yaw = o.heading, i.scale = o.size;
        if (q.wreck) q.ready = q.kick = 0;
        const float port = std::sin(std::clamp(q.list + q.roll, -1.35f, 1.35f)), bow = std::sin(q.trim) * std::cos(std::clamp(q.list, -1.35f, 1.35f));
        i.up = snorm(-q.s * port - q.c * bow) | snorm(q.c * port - q.s * bow) << 16;
        const bool torn = o.sunk > 0 && (ship.cause == Cause::Torpedo || ship.cause == Cause::Mine || ship.cause == Cause::Scuttled);       // no fire has gone over her
        i.burnt = q.wreck ? 0 : uint8_t(std::clamp(o.harm * 1.5f - 0.5f, 0.0f, 1.0f) * (torn ? 0.12f : 0.55f) * 255);
        i.aim = int16_t(q.aim / kPi_ * 32767), i.pitch = int16_t(q.pitch / kPi_ * 32767), i.stow = uint8_t((1 - q.ready) * 255 + 0.5f), i.recoil = uint8_t(q.kick * 255);
        i.pose2 = thrown(q);
        i.roll = float(std::fmod(now_ * std::min(q.speed, 12.0f) * 1.2, 6.2831853)), i.model = uint32_t(model);
        v.models.add(i, q.far / std::clamp(q.k->length / 32, 1.0f, 5.0f));      // levels of detail are made for things as large as a lorry
        seen_.push_back(q);
    }
    for (const Seen& q : seen_) if (m_.sees(q.at.x, q.at.y, q.at.z, 2800)) {
        water(q), funnels(q), fires(q), night(g, q), signals(g, q);
    }
    stars(), batteries(v, n);
    for (const Torn& t : torn_) {                               // a magazine, or the boilers
        const Vec3 e{t.at.x + t.c * t.length * 0.24f, t.at.y + t.s * t.length * 0.24f, float(-m_.ez) + 3};
        fire_.blast(e, t.age, t.length * 0.055f, 2.6f, t.hash), splash({e.x, e.y, float(-m_.ez)}, 0.45f * t.length + 15, 0.10f * t.length, t.age, hashOf(t.hash, 5));
    }
    if (v.camera.dist < fire_.reach && g.speed * 60 < 400) {
        for (size_t i = 0; i < n.before.salvoes.size(); ++i) if (second_ < 1800) salvo(v, g, n.before.salvoes[i], int(i), true);
        for (size_t i = 0; i < n.salvoes.size(); ++i) salvo(v, g, n.salvoes[i], int(i), false);
    }
    if (!hulls_.empty()) {
        hullsAt_ = v.gpu.alloc<Hull>(hulls_.size()), std::copy(hulls_.begin(), hulls_.end(), hullsAt_.map);
        waysAt_ = v.gpu.alloc<Way>(ways_.size()), std::copy(ways_.begin(), ways_.end(), waysAt_.map);
    }
    if (!splashes_.empty()) {
        std::sort(splashes_.begin(), splashes_.end(), [](const Splash& a, const Splash& b) { auto rank = [](uint32_t k) { return k == Column ? 1 : k >= Beam ? 2 : 0; }; return rank(a.kind) != rank(b.kind) ? rank(a.kind) < rank(b.kind) : length(a.at) > length(b.at); });
        splashesAt_ = v.gpu.alloc<Splash>(splashes_.size()), std::copy(splashes_.begin(), splashes_.end(), splashesAt_.map);
    }
    fire_.end(v, {});
}
void Hulls::draw(app::View& v, app::Game&) {
    if (!hulls_.empty()) {
        struct { uint32_t hull, way; } c{hullsAt_.first, waysAt_.first};
        v.gpu.use(sea_, {&hullsAt_.buffer, &waysAt_.buffer}, {v.terrain.land()}), v.gpu.constants(c);
        v.gpu.draw(6 * (kSteps - 1), uint32_t(hulls_.size()), 0, hullsAt_.first);
    }
    if (!splashes_.empty()) v.gpu.use(spray_, {&splashesAt_.buffer}), v.gpu.draw(6, uint32_t(splashes_.size()), 0, splashesAt_.first);
    fire_.draw(v);                                              // also when no ship is near: a battery on the shore fires alone
}
}  // namespace navy
