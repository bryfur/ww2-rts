// Bridges: what kind stands where, how high, what it carries, and the banks that lead up to it.
//
// Real: where a road or railway crosses water or another line. Everything else about a single bridge is a rule of ours, by length,
// class, region: stone arches in the west and south, timber in the villages of the east and north, steel over great rivers.
// The loads are usual classes of the time, not records of the bridge.
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace map {
namespace {
// The chart above everything: no two bridges of the world have the same number.
uint64_t idOf(const Crossing& o, int chart) { return uint64_t(chart) << 49 | uint64_t(std::llround(o.x - east(chart) - kX0)) << 26 | uint64_t(std::llround(o.y - kY0)) << 3 | uint64_t(o.kind); }
bool isBridge(CrossingKind k) { return k == CrossingKind::RoadBridge || k == CrossingKind::RailBridge || k == CrossingKind::RoadOverRail || k == CrossingKind::RailOverRoad; }
// Height of the railway bed nearest to a point, if one runs there.
bool bedAt(const Chunk& c, double x, double y, float& z) {
    double best = 14;
    for (auto& l : c.lines) {
        if (l.kind != Rail || l.z.empty()) continue;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], dx = l.xy[2 * i + 2] - ax, dy = l.xy[2 * i + 3] - ay, m = dx * dx + dy * dy;
            const double k = m > 0 ? std::clamp(((x - ax) * dx + (y - ay) * dy) / m, 0.0, 1.0) : 0, d = std::hypot(x - ax - k * dx, y - ay - k * dy);
            if (d < best) best = d, z = float(l.z[i] + (l.z[i + 1] - l.z[i]) * k);
        }
    }
    return best < 14;
}
constexpr float kRoadClear = 5.6f, kRailClear = 4.4f;       // from rail to the road above it; from road to the rail above it, metres
}  // namespace

bool World::spanned(double x, double y, double ux, double uy) const {
    if (cover(x, y) == Water) return true;
    for (double k : {45.0, 70.0}) if (cover(x - uy * k, y + ux * k) == Water && cover(x + uy * k, y - ux * k) == Water) return true;
    return false;
}

Bridge World::shape(const Chunk& c, const Crossing& o) const {
    Bridge b;
    b.id = idOf(o, chart), b.kind = o.kind, b.cls = o.cls, b.x = o.x, b.y = o.y, b.turn = o.turn, b.width = o.width, b.opened = o.opened;
    const double ux = std::cos(o.turn), uy = std::sin(o.turn);
    double from = -o.length / 2, to = o.length / 2;
    const bool rail = o.kind == CrossingKind::RailBridge || o.kind == CrossingKind::RailOverRoad;
    const bool wet = o.kind == CrossingKind::RoadBridge || o.kind == CrossingKind::RailBridge;
    if (wet && o.length > 20 && spanned(o.x, o.y, ux, uy)) {                      // a river the land cover sees: from bank to bank
        for (int side : {-1, 1}) {
            double s = 0;
            while (s < o.length * 1.5 + 60 && spanned(o.x + ux * s * side, o.y + uy * s * side, ux, uy)) s += 8;
            (side < 0 ? from : to) = side * (s + 5);
        }
    }
    b.length = float(to - from), b.x += ux * (from + to) / 2, b.y += uy * (from + to) / 2;
    const float ha = height(b.x - ux * b.length / 2, b.y - uy * b.length / 2), hb = height(b.x + ux * b.length / 2, b.y + uy * b.length / 2);
    const float ground = std::max(std::min(ha, hb), std::max(ha, hb) - 4);
    float bed = 0;
    const bool hasBed = (rail || o.kind == CrossingKind::RoadOverRail) && bedAt(c, o.x, o.y, bed);
    if (wet) {
        const float river = std::max(1.5f, b.length - 3);
        b.below = height(o.x, o.y) - (river < 25 ? std::min(3.0f, 0.5f + 0.35f * std::sqrt(river)) : 0);        // as deep as shapeLand digs
        const float clear = b.length < 7 ? 0.9f : b.length < 25 ? 2.4f : b.length < 70 ? 4 : b.length < 160 ? 6 : 8;
        b.deck = std::max(ground + 0.3f, b.below + clear);
        if (rail && hasBed) b.deck = std::max(bed, b.below + clear * 0.6f);
    } else if (o.kind == CrossingKind::RoadOverRail) {
        b.below = hasBed ? bed : ground, b.deck = b.below + kRoadClear, b.length = std::max(b.length, 13.0f);
    } else b.deck = hasBed ? bed : ground + 1, b.below = b.deck - kRailClear, b.length = std::max(b.length, 7.0f);

    const Style style = look(b.x, b.y).style();
    const float dice = unit32(mix32(int32_t(o.x), int32_t(o.y), 91)), L = b.length;
    const bool masons = style == Style::French || style == Style::British || style == Style::South || style == Style::German || style == Style::Alpine;
    const bool poor = style == Style::Polish || style == Style::Russian || style == Style::North;
    if (rail) b.type = L < 16 ? BridgeType::Girder : L < 60 && masons && dice < 0.5f ? BridgeType::StoneArch : L < 45 ? BridgeType::Girder : BridgeType::Truss;
    else if (o.cls == uint8_t(RoadClass::Highway)) b.type = BridgeType::Concrete;
    else if (o.cls == uint8_t(RoadClass::Track) && !(masons && dice < 0.4f)) b.type = L < 5 ? BridgeType::Slab : BridgeType::Timber;
    else if (L < 6) b.type = BridgeType::Slab;
    else if (poor && o.cls >= uint8_t(RoadClass::Secondary) && L < 160 && dice < (o.cls == uint8_t(RoadClass::Secondary) ? 0.45f : 0.8f)) b.type = BridgeType::Timber;
    else if (L < 45) b.type = masons && dice < 0.62f ? BridgeType::StoneArch : dice < 0.8f ? BridgeType::Girder : BridgeType::Concrete;
    else if (L < 260 && (style == Style::French || style == Style::South || style == Style::British) && dice < 0.5f) b.type = BridgeType::StoneArch;
    else b.type = o.cls <= uint8_t(RoadClass::Secondary) || L > 120 ? BridgeType::Truss : BridgeType::Girder;
    static constexpr float kSpan[] = {99, 13, 6, 20, 62, 18}, kLoad[] = {16, 24, 6, 20, 24, 40};         // metres; tonnes
    b.spans = uint8_t(std::clamp(int(std::lround(L / kSpan[int(b.type)])), 1, 60));
    if (wet) for (const auto* list : {&landmarks, &spans_}) for (auto& k : *list) if (!b.known && k.bridge && (b.length > 100 || list == &spans_ || k.whole()) && rail == (list == &spans_ && k.depth > 0) && std::hypot(k.x - b.x, k.y - b.y) < (k.whole() ? 45.0f : std::max(200.0f, k.length / 2))) {
        b.known = &k, b.spans = uint8_t(std::clamp(k.spans, 1, 60)), b.type = k.whole() ? BridgeType::StoneArch : BridgeType::Truss;
        // Its length and middle are known, the road says where across: the table's middle, moved onto the road's line.
        const double along = (k.x - b.x) * ux + (k.y - b.y) * uy;
        b.x += ux * along, b.y += uy * along, b.length = k.length;
        if (list == &spans_ && k.height > 0) b.type = BridgeType::Timber;
        if (list == &spans_ && k.clear > 0) b.deck = k.clear;
        else b.deck = std::max(b.deck, std::max(height(b.x - ux * b.length / 2, b.y - uy * b.length / 2), height(b.x + ux * b.length / 2, b.y + uy * b.length / 2)) - 1);
        break;
    }
    b.tonnes = rail ? 80 : kLoad[int(b.type)] + (b.type == BridgeType::Timber && o.cls <= uint8_t(RoadClass::Secondary) ? 4.0f : 0.0f);
    return b;
}

std::shared_ptr<const std::vector<Bridge>> World::chunkBridges(int64_t x, int64_t y) const {
    const uint64_t k = uint64_t(x) << 32 | uint64_t(uint32_t(y));
    {
        std::lock_guard lock(bridgeMutex_);
        if (auto it = bridgeCache_.find(k); it != bridgeCache_.end()) return it->second;
    }
    auto c = chunk(kNetLevels[0], x, y);
    auto out = std::make_shared<std::vector<Bridge>>();
    for (auto& o : c->crossings) if (isBridge(o.kind)) out->push_back(shape(*c, o));
    // A bridge drawn as several pieces of road gives several crossings, and each then reaches from bank to bank: the longest stands for all.
    std::vector<Bridge>& all = *out;
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.length > b.length; });
    for (size_t i = 0; i < all.size() && all[i].length > 40; ++i) {
        const double ux = std::cos(all[i].turn), uy = std::sin(all[i].turn);
        for (size_t j = all.size(); --j > i;) if (all[j].kind == all[i].kind) {
            const double dx = all[j].x - all[i].x, dy = all[j].y - all[i].y, turn = std::fabs(std::remainder(double(all[j].turn) - all[i].turn, 3.14159265358979));
            if (std::fabs(dx * uy - dy * ux) < 14 + 0.15 * all[j].length && std::fabs(dx * ux + dy * uy) < (all[i].length + all[j].length) * 0.4 && turn < 0.4) all.erase(all.begin() + ptrdiff_t(j));
        }
    }
    std::lock_guard lock(bridgeMutex_);
    if (bridgeCache_.size() > 4000) bridgeCache_.clear();
    bridgeCache_[k] = out;
    return out;
}

std::vector<Bridge> World::bridges(double x0, double y0, double x1, double y1, float shortest, int day) const {
    std::vector<Bridge> out;
    const uint8_t open = quarter(day);
    if (!net_.count) return out;
    const double side = tileSize(kNetLevels[0]);
    for (auto y = int64_t(std::floor((y0 - kY0) / side)); y <= int64_t(std::floor((y1 - kY0) / side)); ++y)
        for (auto x = int64_t(std::floor((x0 - left) / side)); x <= int64_t(std::floor((x1 - left) / side)); ++x)
            for (const auto held = chunkBridges(x, y); auto& b : *held) if (b.length >= shortest && b.opened <= open && b.x >= x0 && b.x <= x1 && b.y >= y0 && b.y <= y1) out.push_back(b);
    std::lock_guard lock(bridgeMutex_);
    if (!bridgeStates_.empty()) for (auto& b : out) if (auto it = bridgeStates_.find(b.id); it != bridgeStates_.end()) b.state = it->second;
    return out;
}

bool World::bridge(uint64_t id, Bridge& out) const {
    const double x = left + double(id >> 26 & 0x7fffff), y = kY0 + double(id >> 3 & 0x7fffff), side = tileSize(kNetLevels[0]);
    if (!net_.count || int(id >> 49) != chart) return false;
    // The id is rounded to a metre, so right at the edge of a square the bridge may be in the next one.
    for (auto j = int64_t(std::floor((y - 1 - kY0) / side)); j <= int64_t(std::floor((y + 1 - kY0) / side)); ++j)
        for (auto i = int64_t(std::floor((x - 1 - left) / side)); i <= int64_t(std::floor((x + 1 - left) / side)); ++i)
            for (const auto held = chunkBridges(i, j); auto& b : *held) if (b.id == id) {
                out = b;
                std::lock_guard lock(bridgeMutex_);
                if (auto it = bridgeStates_.find(id); it != bridgeStates_.end()) out.state = it->second;
                return true;
            }
    return false;
}
void World::setBridge(uint64_t id, BridgeState s) {
    std::lock_guard lock(bridgeMutex_);
    if (s == BridgeState::Whole ? !bridgeStates_.erase(id) : !(std::exchange(bridgeStates_[id], s) != s)) return;
    ++bridgeChanges_;
}
void World::setWork(size_t i, int output, int damage) {
    std::lock_guard lock(bridgeMutex_);
    if (i >= works.size()) return;
    const auto o = uint8_t(std::clamp(output, 0, 100)), d = uint8_t(std::clamp(damage, 0, 100));
    if (works[i].output / 10 != o / 10 || works[i].damage / 10 != d / 10) ++bridgeChanges_;     // the picture only shows tenths
    works[i].output = o, works[i].damage = d;
}
std::vector<std::pair<uint64_t, BridgeState>> World::bridgeStates() const {
    std::lock_guard lock(bridgeMutex_);
    return {bridgeStates_.begin(), bridgeStates_.end()};
}
void World::setBridgeStates(const std::vector<std::pair<uint64_t, BridgeState>>& all) {
    std::lock_guard lock(bridgeMutex_);
    bridgeStates_.clear();
    for (auto& [id, s] : all) if (s != BridgeState::Whole) bridgeStates_[id] = s;
    ++bridgeChanges_;
}

// Roads climb to their bridges on banks of earth, dip under railways and rise to level crossings.
void World::approaches(double X, double Y, double cell, const std::vector<std::shared_ptr<const Chunk>>& near, int64_t cx0, int64_t cy0, int64_t cx1, int64_t cy1, Tile& t) const {
    struct Ramp { double x, y; float z, flat, grade; bool up, down; };
    std::vector<Ramp> ramps;
    const double size = cell * kCells, far = 170;
    auto close = [&](double x, double y) { return x > X - far && y > Y - far && x < X + size + far && y < Y + size + far; };
    for (auto y = cy0; y <= cy1; ++y) for (auto x = cx0; x <= cx1; ++x)
        for (const auto held = chunkBridges(x, y); auto& b : *held) {
            if (!stands(b.opened)) continue;
            if (b.kind == CrossingKind::RailBridge || !close(b.x, b.y)) {
                // A long bridge may have its end here though its middle is far away.
                if (b.kind == CrossingKind::RailBridge || b.length < 2 * far || !(std::hypot(b.x - X, b.y - Y) < b.length + size * 1.5 + far)) continue;
            }
            if (b.kind == CrossingKind::RailOverRoad) ramps.push_back({b.x, b.y, b.below, 5, 0.07f, false, true});
            else ramps.push_back({b.x, b.y, b.deck, b.length / 2 - 0.5f, 0.055f, true, false});
        }
    for (auto& c : near) for (auto& o : c->crossings) {
        float z;
        if (o.kind == CrossingKind::Level && close(o.x, o.y) && bedAt(*c, o.x, o.y, z)) ramps.push_back({o.x, o.y, z, 4.5f, 0.07f, true, true});
    }
    if (ramps.empty()) return;
    for (auto& c : near) for (auto& l : c->lines) {
        if (l.kind != Road || l.flags & kTunnel) continue;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], bx = l.xy[2 * i + 2], by = l.xy[2 * i + 3];
            if (std::max(ax, bx) < X - 20 || std::max(ay, by) < Y - 20 || std::min(ax, bx) > X + size + 20 || std::min(ay, by) > Y + size + 20) continue;
            for (auto& r : ramps) {
                const double dx = bx - ax, dy = by - ay, m = dx * dx + dy * dy, k = m > 0 ? std::clamp(((r.x - ax) * dx + (r.y - ay) * dy) / m, 0.0, 1.0) : 0;
                if (std::hypot(ax + k * dx - r.x, ay + k * dy - r.y) > r.flat + 130) continue;
                const float half = l.width / 2 + 1.2f, wide = half + 11;
                // Height samples of the tile near this piece.
                const int u0 = std::max(0, int((std::min(ax, bx) - wide - X) / cell) + 1), u1 = std::min(kHeightN - 1, int((std::max(ax, bx) + wide - X) / cell) + 2);
                const int v0 = std::max(0, int((std::min(ay, by) - wide - Y) / cell) + 1), v1 = std::min(kHeightN - 1, int((std::max(ay, by) + wide - Y) / cell) + 2);
                for (int v = v0; v <= v1; ++v) for (int u = u0; u <= u1; ++u) {
                    const double x = X + (u - 1) * cell, y = Y + (v - 1) * cell, q = m > 0 ? std::clamp(((x - ax) * dx + (y - ay) * dy) / m, 0.0, 1.0) : 0;
                    const auto e = float(std::hypot(x - ax - q * dx, y - ay - q * dy)), d = float(std::hypot(x - r.x, y - r.y));
                    if (e > wide || d > r.flat + 130 || (r.up && !r.down && d < r.flat)) continue;
                    uint16_t& h = t.height[size_t(v) * kHeightN + size_t(u)];
                    if ((t.cover[(size_t(std::min(v, kCoverN - 1)) * kCoverN + size_t(std::min(u, kCoverN - 1))) * 2] & 15) == Water) continue;
                    const float side = std::max(0.0f, e - half) * 0.6f, along = std::max(0.0f, d - r.flat) * r.grade, now = float(h) * kHeightScale + kHeightBase;
                    float z = now;
                    if (r.up) z = std::max(z, r.z - along - side);
                    if (r.down) z = std::min(z, r.z + along + side);
                    if (z != now) h = uint16_t(std::clamp((z - kHeightBase) / kHeightScale + 0.5f, 0.0f, 65535.0f));
                }
            }
        }
    }
}

}  // namespace map
