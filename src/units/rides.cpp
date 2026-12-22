#include "rides.hpp"
#include "models.hpp"
#include <unordered_map>

namespace units {
uint32_t leanOf(float nx, float ny) {
    auto q = [](float v) { return uint32_t(uint16_t(int16_t(std::clamp(v, -1.0f, 1.0f) * 32767))); };
    return q(nx) | q(ny) << 16;
}

const physics::Chassis& chassisOf(const render::Pack& p, int id, bool folded) {
    static std::unordered_map<int, physics::Chassis> all;
    static const render::Pack* of = nullptr;
    if (of != &p) all.clear(), of = &p;
    auto [it, fresh] = all.try_emplace(id * 2 + folded);
    physics::Chassis& c = it->second;
    if (!fresh) return c;
    const auto& m = p.models[size_t(id)];
    const float long_ = m.foot[3] - m.foot[0], wide = m.foot[4] - m.foot[1], tall = m.foot[5];
    render::Pack::Feet b;
    if (p.feet(id, b)) c.front = std::max(b.front, b.rear + 0.3f), c.rear = b.rear, c.half = b.half, c.tracks = b.tracks, c.steers = b.steers;
    else c.front = m.foot[3] * 0.7f, c.rear = m.foot[0] * 0.7f, c.half = wide * 0.4f;
        c.wide = wide / 2, c.ahead = m.foot[3], c.behind = m.foot[0], c.tall = tall;
    float at[3];
    c.hitch = p.place(id, "tow", {}, at, nullptr) || p.place(id, "hitch", {.stow = folded ? 1.0f : 0.0f}, at, nullptr) ? at[0] : folded ? -std::max(1.5f, long_ * 0.6f) : m.foot[0];
    // On two wheels: level by its trail, which lies on the ground behind it, or hangs on the hook in front.
    if (m.kind == render::Pack::Gun && c.front - c.rear < 0.6f) { if (folded) c.front = std::fabs(c.hitch), c.rear = 0; else c.front = 0.2f, c.rear = std::min(m.foot[0] * 0.9f, -0.6f); }
    // How heavy, by its size: a tank of 1939 is nearly half full of steel and men, a lorry an eighth. About right for what we know the weight of.
    c.tonnes = std::max(0.4f, long_ * wide * tall * (c.tracks ? c.steers ? 0.3f : 0.42f : m.kind == render::Pack::Gun ? 0.12f : 0.13f));
    c.beat = c.tracks ? std::clamp(1.35f - 0.02f * c.tonnes, 0.8f, 1.3f) : 1.6f, c.calm = c.tracks ? 0.28f : 0.24f;
    return c;
}

physics::Chassis chassisOf(int m) {
    physics::Chassis c;
    auto is = [&](float front, float half, bool tracks, float tonnes) { c.front = front, c.rear = -front, c.half = half, c.tracks = tracks, c.steers = !tracks, c.tonnes = tonnes, c.wide = half + 0.2f, c.ahead = front + 0.6f, c.behind = -front - 0.6f, c.hitch = -front - 0.7f; };
    switch (m) {
    case Pz1: case Tks: case Tk3: case T37: is(1.2f, 0.85f, true, 4.5f); break;
    case Pz2: case Pz35: case Pz38: case Tp7: case VickersTwin: case Vickers47: case T26: case PzCommand: is(1.5f, 0.95f, true, 9); break;
    case Pz3: case Pz4: case Bt7: is(1.8f, 1.2f, true, 17); break;
    case T28: is(2.6f, 1.25f, true, 28); break;
    case HalfTrack: is(2.0f, 0.8f, true, 6), c.steers = true; break;
    case Motorcycle: case Bicycle: is(0.6f, 0.3f, false, 0.4f); break;
    default: if (gun(Model(m))) is(0.2f, 0.75f, false, 1.2f), c.steers = false, c.hitch = -2.6f, c.front = towed(Model(m)) ? 2.6f : 0.2f, c.rear = towed(Model(m)) ? 0 : -2; else is(1.6f, 0.8f, false, 4);
    }
    c.beat = c.tracks ? 1.1f : 1.6f;
    return c;
}
}  // namespace units
