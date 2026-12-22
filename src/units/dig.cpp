#include "dig.hpp"
#include "packed.hpp"
#include "render/terrain.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace units {
namespace {
constexpr double kReach = 700;                                  // metres from the point looked at
constexpr uint64_t kOurs = 1ull << 62, kLeft = 1ull << 61;      // owners' numbers: physics has those below 1 << 52
}  // namespace

bool Digger::fine(const app::View& v, double x, double y) {
    const physics::Earth& e = v.terrain.earth;
    return v.camera.dist < 9000 && std::max(std::fabs(x - e.middle(0, 0)), std::fabs(y - e.middle(0, 1))) < double(e.good(0)) - 4;
}
void Digger::begin(app::View&) { ++frame_, count = 0; }

void Digger::draw(app::View& v, Field& field, const Moment& m, Track& t, uint64_t key) {
    static const bool flat = std::getenv("WW2_FLAT");         // leaves the ground uncut: to see what the holes cost
    if (flat) return;
    const Stance &a = t.s[1], &b = t.s[2];
    if (std::hypot(m.ox + double(b.x) - v.camera.x, m.oy + double(b.y) - v.camera.y) > kReach) return;
    const uint64_t owner = kOurs | (key & (kLeft - 1));
    Site& s = sites_[owner];
    s.seen = frame_, s.x = m.ox + double(b.x), s.y = m.oy + double(b.y);
    if (b.form != Line || b.moving || a.moving || b.dug <= 100) {
        // It goes: what it dug remains, under a number of its own.
        if (!s.digs.empty()) { Site& old = sites_[kOurs | kLeft | ++serial_]; old = s, old.left = true, v.terrain.earth.set(kOurs | kLeft | serial_, s.digs), v.terrain.earth.set(owner, {}), s.digs.clear(); }
        return;
    }
    const Works& works = field.worksOf(t);
    if (s.cached == t.cached && s.turn == t.worksTurn) { count += int(s.digs.size()); return; }
    s.cached = t.cached, s.turn = t.worksTurn;
    std::vector<physics::Dig> digs;
    const Cast& c = *t.cast;
    const float deep = std::clamp(float(b.dug / 25 * 25 - 300) / 300, 0.0f, 1.0f);        // by steps, or every minute would be another hole
    for (size_t k = 0; k < c.items.size() && k < t.bodies.size(); ++k) {
        const Item& it = c.items[k];
        const Body& o = t.bodies[k];
        const uint32_t id = whoIs(t.seed, k);
        const double x = m.ox + double(o.x1 + o.ox1), y = m.oy + double(o.y1 + o.oy1);
        if (it.role == Item::Rifleman || it.role == Item::Leader) {
            if (it.trench && b.dug >= kLinked) continue;        // he stands in the trench
            const float to = b.dir + (chance(hashOf(id, 4)) - 0.5f) * 0.3f;
            if (b.dug > 300) digs.push_back({x, y, 0, 0, 0.44f, 0.45f + 0.5f * deep, 0.16f + 0.14f * deep, 1, 1, 0, id});
            else digs.push_back({x - 0.35 * double(std::cos(to)), y - 0.35 * double(std::sin(to)), 0.55f * std::cos(to), 0.55f * std::sin(to), 0.40f, 0.16f, 0.14f, 0.4f, 0.9f, 0, id});       // where one lies
        } else if (it.role == Item::Weapon && b.dug > 300) {
            const double cy = std::cos(o.h1), sy = std::sin(o.h1);
            const bool hmg = it.model == GermanHmg || it.model == PolishHmg || it.model == SovietHmg;
            if (hmg) digs.push_back({x - 0.95 * cy, y - 0.95 * sy, 0, 0, 0.98f, 0.35f + 0.3f * deep, 0.26f, 1, 1, 0, id});       // for the crew, behind the gun: that stands on its edge
            else if (!it.inside) digs.push_back({x - 0.5 * cy, y - 0.5 * sy, 0, 0, 2.7f, 0.2f + 0.2f * deep, 0.42f, 0.8f, 1, 0, id});
            else digs.push_back({x - 0.4 * cy, y - 0.4 * sy, 0, 0, 1.25f, 0.4f + 0.3f * deep, 0.25f, 1, 1, 0, id});              // a mortar and the two who serve it
        }
    }
    for (size_t q = 0; q < works.ditches.size(); ++q) {
        const Ditch& d = works.ditches[q];
        for (size_t k = 1; k < d.at.size(); ++k) {
            const Spot &p = d.at[k - 1], &n = d.at[k];
            digs.push_back({m.ox + double(p.x + n.x) / 2, m.oy + double(p.y + n.y) / 2, (n.x - p.x) / 2, (n.y - p.y) / 2, d.half, d.depth, 0.18f + 0.26f * d.depth, 1, 1, 0, hashOf(t.seed, uint32_t(q * 4096 + k), 77)});
        }
    }
    s.digs = std::move(digs), count += int(s.digs.size());
    v.terrain.earth.set(owner, s.digs);
}

void Digger::wire(app::View& v, Stage& stage, int company, Figures& f) {
    Field& field = stage.field;
    const Moment& m = stage.m;
    Track& t = field.tracks[size_t(company)];
    if (t.works.wire.empty() || t.s[2].form != Line || t.s[2].moving) return;
    const uint16_t look = named("Wire_1", "", 0);
    if (!look) return;
    // Whoever of the other side is near enough to come through.
    const float cd = std::cos(t.s[2].dir), sd = std::sin(t.s[2].dir);
    static thread_local std::vector<Spot> men;
    men.clear();
    const auto& all = stage.now->companies;
    for (size_t i = 0; i < all.size() && i < field.tracks.size(); ++i) {
        if (all[i].side == all[size_t(company)].side || all[i].gone()) continue;
        const Track& o = field.tracks[i];
        const float dx = o.s[2].x - t.s[2].x, dy = o.s[2].y - t.s[2].y, ahead = cd * dx + sd * dy, left = cd * dy - sd * dx;
        if (std::fabs(left) > 320 || ahead > 300 || ahead < -300) continue;
        for (size_t k = 0; k < o.bodies.size(); ++k) if (!o.left(k, m.f)) {
            float x, y, h;
            bool go;
            Field::at(o, k, m.f, 1, x, y, h, go), men.push_back({x, y});
        }
        // Nobody has looked at them until now, and they are past it: some lanes there must be.
        if (o.bodies.empty() && ahead < 60) for (int k = -4; k <= 4; ++k) men.push_back({t.s[2].x + cd * 80 - sd * (left + 26.0f * float(k)), t.s[2].y + sd * 80 + cd * (left + 26.0f * float(k))});
    }
    const double now = m.reel->now();
    const float exag = v.terrain.frame.exag;
    for (size_t q = 0; q < t.works.wire.size(); ++q) for (size_t k = 1; k < t.works.wire[q].size(); ++k) {
        const Spot &a = t.works.wire[q][k - 1], &b = t.works.wire[q][k];
        const double x = m.ox + double(a.x + b.x) / 2, y = m.oy + double(a.y + b.y) / 2;
        const float za = v.terrain.groundAt(m.ox + double(a.x), m.oy + double(a.y)), zb = v.terrain.groundAt(m.ox + double(b.x), m.oy + double(b.y)), l = std::hypot(b.x - a.x, b.y - a.y), yaw = std::atan2(b.y - a.y, b.x - a.x), rise = (zb - za) * exag / l;
        Figures::Figure o{float(x - m.ex), float(y - m.ey), (za + zb) / 2 * exag - float(m.ez), yaw, 0, 0, l / 5, 0x00808080};
        const uint64_t place = uint64_t(int64_t(x * 2)) << 32 ^ uint64_t(int64_t(y * 2));
        auto it = cut_.find(place);
        if (it == cut_.end()) for (const Spot& q : men) {
            const float dx = q.x - (a.x + b.x) / 2, dy = q.y - (a.y + b.y) / 2, along = std::cos(yaw) * dx + std::sin(yaw) * dy, over = std::cos(yaw) * dy - std::sin(yaw) * dx, ahead = cd * dx + sd * dy;
            if (std::fabs(along) < l / 2 + 0.6f && (std::fabs(over) < 4 || (ahead < 0 && ahead > -36 && std::fabs(over) < 36))) { it = cut_.emplace(place, now).first; break; }
        }
        const float d = std::hypot(o.x, o.y, o.z);
        if (d > 2500 || !m.sees(o.x, o.y, o.z, 10)) continue;
        o.up = uint32_t(uint16_t(int16_t(std::clamp(-rise * std::cos(yaw), -1.0f, 1.0f) * 32767))) | uint32_t(uint16_t(int16_t(std::clamp(-rise * std::sin(yaw), -1.0f, 1.0f) * 32767))) << 16;
        if (it != cut_.end()) {                                 // it goes over, the way they went, and lies there
            const float u = float(std::clamp((now - it->second) / 0.9, 0.0, 1.0)), lean = 0.985f * u * u, side = std::cos(yaw) * sd - std::sin(yaw) * cd > 0 ? 1.0f : -1.0f;
            const float ux = std::sin(yaw) * side * lean, uy = -std::cos(yaw) * side * lean;
            o.up = uint32_t(uint16_t(int16_t(std::clamp(ux, -1.0f, 1.0f) * 32767))) | uint32_t(uint16_t(int16_t(std::clamp(uy, -1.0f, 1.0f) * 32767))) << 16;
        }
        Figures::Pose p;
        p.look = look, p.who = hashOf(t.seed, uint32_t(q * 64 + k), 78);
        f.show(Crates, d, o, p);
    }
}

void Digger::end(app::View& v) {
    if (cut_.size() > 4000) cut_.clear();
    size_t old = 0;
    for (auto& e : sites_) old += e.second.left;
    for (auto it = sites_.begin(); it != sites_.end();) {
        const Site& s = it->second;
        const bool away = std::hypot(s.x - v.camera.x, s.y - v.camera.y) > kReach * 1.3, gone = s.left ? away || old > 60 : s.seen < frame_ - 2;
        if (gone) { old -= s.left, v.terrain.earth.set(it->first, {}), it = sites_.erase(it); } else ++it;
    }
}
}  // namespace units
