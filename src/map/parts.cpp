// Where the parts of bridges, works and airfields stand. The layouts are ours: right in kind and rough size, not plans of the real places.
#include "parts.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace map {

const PartType& partType(PartKind k) {
    static constexpr PartType t[] = {
        {"SpanSlab", 5, 6, 1}, {"SpanStone", 13, 6, 4}, {"SpanTimber", 6, 5, 1}, {"SpanGirder", 20, 6, 1.8f}, {"SpanTruss", 62, 7, 9}, {"SpanConcrete", 18, 8, 1.9f},
        {"RailSpanStone", 13, 5, 4}, {"RailSpanGirder", 20, 5, 1.8f}, {"RailSpanTruss", 62, 6, 9},
        {"PierStone", 1.8f, 7.6f, 6}, {"PierTimber", 0.3f, 5, 4}, {"AbutmentStone", 2.5f, 6.6f, 6}, {"AbutmentTimber", 2.5f, 5.6f, 4}, {"Charge", 1, 0.7f, 0.65f},
        {"Pontoon", 5, 7.6f, 1.1f}, {"PontoonRamp", 8, 3.6f, 0.3f},
        {"BlastFurnace", 38, 24, 36}, {"Stack", 4.8f, 4.8f, 50}, {"HallBay", 11, 40, 10}, {"Tank", 18, 18, 10}, {"Column", 4, 4, 24}, {"WindingTower", 32, 12, 32}, {"EngineHouse", 20, 13, 13}, {"Heap", 60, 60, 17}, {"Office", 16, 44, 17},
        {"Hangar", 44, 34, 10.6f}, {"ControlTower", 14, 12, 19}, {"Hut", 17, 7, 5}, {"FuelTank", 8, 8, 5}, {"Smoke", 1, 1, 1}};
    static_assert(std::size(t) == size_t(PartKind::kKinds));
    return t[size_t(k)];
}

namespace {
// A part of a wanted size.
Part sized(PartKind k, float x, float y, float z, float along, float across, float high) {
    const PartType& t = partType(k);
    Part p;
    p.kind = k, p.x = x, p.y = y, p.z = z, p.sx = along / t.x, p.sy = across / t.y, p.sz = high / t.z, p.along = along, p.across = across, p.high = high;
    return p;
}
}  // namespace

std::string Part::name() const {
    if (!known || known->model.empty()) return partType(kind).name;
    return kind < PartKind::PierStone ? known->model : "Pier" + (known->model.starts_with("Span") ? known->model.substr(4) : known->model);
}

std::vector<Part> parts(const Bridge& b) {
    std::vector<Part> out;
    const bool rail = b.kind == CrossingKind::RailBridge || b.kind == CrossingKind::RailOverRoad, gone = b.state == BridgeState::Blown || b.state == BridgeState::Military;
    const bool timber = b.type == BridgeType::Timber, arch = b.type == BridgeType::StoneArch;
    const int n = std::max<int>(1, b.spans);
    const float L = b.length, W = b.width + (rail ? 0.4f : 1.0f), clear = std::max(0.8f, b.deck - b.below), span = L / float(n);
    const float thick = timber ? 0.5f : b.type == BridgeType::Truss ? 0.8f : 0.7f, foot = clear + 2.5f;
    const PartKind kind = !rail ? PartKind(int(PartKind::SpanSlab) + int(b.type)) : arch ? PartKind::RailSpanStone : b.type == BridgeType::Truss ? PartKind::RailSpanTruss : PartKind::RailSpanGirder;
    // How high a span is: an arch springs from near the water, the others grow with their length.
    const float high = arch ? std::min(clear * 0.85f, span * 0.42f) + thick : b.type == BridgeType::Truss ? std::clamp(span / 7.5f, 5.5f, 10.0f) : b.type == BridgeType::Girder || b.type == BridgeType::Concrete ? 0.8f + span * 0.05f : partType(kind).z;
    const int lost = gone ? std::max(1, n / 3) : 0, l0 = (n - lost) / 2, l1 = l0 + lost;           // the spans that are down
    auto dice = [&](int k) { return uint8_t(mix32(int32_t(b.id), int32_t(b.id >> 32), 100 + uint32_t(k)) >> 24); };
    for (int i = 0; i < n; ++i) {
        Part p = sized(kind, -L / 2 + span * (float(i) + 0.5f), 0, 0, span, W, high);
        p.variant = dice(i), p.state = i >= l0 && i < l1 ? PartState::Fallen : b.state == BridgeState::Damaged && i == n / 2 ? PartState::Holed : PartState::Whole;
        if (p.state == PartState::Fallen) p.z = -clear - 0.4f;  // z = 0 of a fallen span is the bed it lies on
        out.push_back(p);
    }
    for (int i = 1; i < n; ++i) {
        const bool stump = i > l0 && i < l1;
        const float x = -L / 2 + span * float(i);
        Part p = sized(timber ? PartKind::PierTimber : PartKind::PierStone, x, 0, stump ? -clear + 0.5f : -thick, timber ? 0.3f : b.type == BridgeType::Truss ? 3.4f : 1.8f, timber ? W : W + 1.6f, stump ? 3 : foot - thick);
        p.variant = dice(i + 100), p.state = stump ? PartState::Ruin : PartState::Whole;
        out.push_back(p);
        if (b.state == BridgeState::Prepared) for (float s : {-0.3f, 0.3f}) out.push_back(sized(PartKind::Charge, x, s * W, -thick, 1, 0.7f, 0.65f));
    }
    if (b.state == BridgeState::Prepared && n == 1) for (float u : {-0.3f, 0.3f}) for (float s : {-0.35f, 0.35f}) out.push_back(sized(PartKind::Charge, L * u, s * W, -thick, 1, 0.7f, 0.65f));
    for (float s : {-1.0f, 1.0f}) {
        Part p = sized(timber ? PartKind::AbutmentTimber : PartKind::AbutmentStone, s * L / 2, 0, 0, 2.5f, W + 0.6f, foot);
        p.turn = s < 0 ? 0 : 3.14159265f;
        out.push_back(p);
    }
    if (b.state == BridgeState::Military) {                     // planks on boats, a little downstream
        const float y = W / 2 + 9;
        const int m = std::max(2, int(std::lround(L / 5)));
        for (int i = 0; i < m; ++i) out.push_back(sized(PartKind::Pontoon, -L / 2 + L * (float(i) + 0.5f) / float(m), y, -clear, L / float(m), 7.6f, 1.1f));
        for (float s : {-1.0f, 1.0f}) { Part p = sized(PartKind::PontoonRamp, s * L / 2, y, -clear + 0.75f, 8, 3.6f, 0.3f); p.turn = s < 0 ? 0 : 3.14159265f; out.push_back(p); }
    }
    if (b.known) for (Part& p : out) if (p.kind <= PartKind::PierTimber) p.known = b.known;
    const float c = std::cos(b.turn), s = std::sin(b.turn);
    for (Part& p : out) { const float x = p.x; p.x = x * c - p.y * s, p.y = x * s + p.y * c, p.turn += b.turn; }
    return out;
}

void WorkYard::place(float& px, float& py) const {
    static constexpr float h = 0.70710678f, c[8] = {1, h, 0, -h, -1, -h, 0, h};
    const float u = mirrored ? -px : px, v = py, a = c[eighth & 7], b = c[(eighth + 6) & 7];
    px = x + u * a - v * b, py = y + u * b + v * a;
}

std::vector<WorkYard> plainYards(const Work& w) {
    std::vector<WorkYard> out;
    for (int k = 0; k < w.yards(); ++k) out.push_back({k & 1 ? 390.0f : 0.0f, k & 2 ? -270.0f : 0.0f});
    return out;
}

std::vector<Part> parts(const Work& w, const std::vector<WorkYard>& yards, const std::function<float(float, float)>& ground) {
    std::vector<Part> out;
    if (w.built <= 0 || yards.empty()) return out;                               // not begun yet
    const uint32_t seed = mix32(int32_t(w.x), int32_t(w.y), 95);
    int throws = 0;
    auto dice = [&] { return unit32(mix32(int32_t(seed), throws++, 96)); };
    const float live = float(w.output) / 100, harm = float(w.damage) / 100;
    WorkYard at;
    auto put = [&](PartKind k, float x, float y, float along, float across, float high) -> Part& {
        at.place(x, y);
        Part p = sized(k, x, y, 0, along, across, high);
        p.turn = (float(at.eighth) / 4 + (at.mirrored ? 1.0f : 0.0f)) * 3.14159265f;
        p.z = ground(p.x, p.y), p.variant = uint8_t(dice() * 255);
        if (dice() < harm * 0.9f) p.state = PartState::Ruin;
        out.push_back(p);
        return out.back();
    };
    auto smoke = [&](Part from, float up, float wide, float dark) { from.kind = PartKind::Smoke, from.z += up, from.sx = wide, from.sy = dark, from.sz = 1, out.push_back(from); };
    auto stack = [&](float x, float y, float high, float r, float dark) { const Part p = put(PartKind::Stack, x, y, 2 * r, 2 * r, high); if (p.state == PartState::Whole && dice() < live) smoke(p, high + 1, r * 1.5f + 2, dark); };
    auto hall = [&](float x, float y, float l, float d, float h) { const int n = std::max(2, int(l / 11)); for (int i = 0; i < n; ++i) put(PartKind::HallBay, x - l / 2 + l * (float(i) + 0.5f) / float(n), y, l / float(n), d, h); };
    auto heap = [&](float x, float y, float r, float h) { put(PartKind::Heap, x, y, 2 * r, 2 * r, h).state = PartState::Whole; };
    const int size = std::clamp(int((2 + float(w.share) / 90) * (0.3f + 0.7f * w.built)), 1, 6), n = std::clamp(int(float(w.yards()) * w.built + 0.7f), 1, int(yards.size()));
    for (int yard = 0; yard < n; ++yard) {
        at = yards[size_t(yard)];
        switch (w.kind) {
        case Work::Steelworks:
            for (int i = 0; i < size; ++i) if (const Part p = put(PartKind::BlastFurnace, -150 + 42 * float(i), 60, 38, 24, 36); p.state == PartState::Whole && dice() < live) smoke(p, 34, 7, 0.45f);
            for (int i = 0; i < size; ++i) stack(-140 + 48 * float(i), 25, 52 + 14 * dice(), 2.4f, 0.75f);
            for (int i = 0; i < size; ++i) hall(-120 + 62 * float(i % 4), -25 - 48 * float(i / 4), 56, 40, 11);
            heap(130, 90, 34, 17), heap(165, 40, 26, 12);
            break;
        case Work::Mines: case Work::OreMines:
            for (int i = 0; i < std::min(3, size); ++i) put(PartKind::WindingTower, -90 + 85 * float(i), 10, 32, 12, 32), put(PartKind::EngineHouse, -54 + 85 * float(i), 10, 20, 13, 13);
            for (int i = 0; i < 2; ++i) stack(-60 + 90 * float(i), -35, 42 + 8 * dice(), 2.0f, 0.8f);
            hall(20, -55, 60, 26, 9), heap(120, -40, 48, w.kind == Work::Mines ? 34.0f : 20.0f), heap(-140, -60, 30, 15);
            break;
        case Work::Synthetic: case Work::Refinery: case Work::Buna: case Work::Powder:
            for (int i = 0; i < size * 3; ++i) { const float r = 8.5f + 3 * dice(); put(PartKind::Tank, -160 + 30 * float(i % 6), 70 + 30 * float(i / 6), 2 * r, 2 * r, 9 + 3 * dice()); }
            for (int i = 0; i < 4 + size * 2; ++i) { const float r = 1.6f + dice(); put(PartKind::Column, -70 + 13 * float(i % 8), 20 + 13 * float(i / 8), 2 * r, 2 * r, 16 + 16 * dice()); }
            if (w.kind != Work::Refinery) for (int i = 0; i < size; ++i) stack(60 + 26 * float(i), -10, 80 + 25 * dice(), 3.4f, 0.55f);
            else for (int i = 0; i < 3; ++i) stack(60 + 30 * float(i), 0, 45, 1.6f, 0.6f);
            for (int i = 0; i < size; ++i) hall(-130 + 72 * float(i % 4), -55 - 46 * float(i / 4), 62, 34, 10);
            break;
        default:
            for (int i = 0; i < size + 3; ++i) hall(-140 + 78 * float(i % 4), 60 - 58 * float(i / 4), 70, 48, 8 + 4 * dice());
            for (int i = 0; i < 1 + size / 2; ++i) stack(-100 + 70 * float(i), 96, 45 + 12 * dice(), 2.2f, 0.7f);
            put(PartKind::Office, 150, 10, 16, 44, 17);
        }
    }
    return out;
}

bool World::dry(double x, double y) const {
    if (cover(x, y) == Water || fromQuay(x, y, 60) < 40) return false;
    for (auto& l : rivers(x - 700, y - 700, x + 700, y + 700)) if (!(l.flags & kTunnel) && distance(l, x, y) < l.width / 2 + 4) return false;
    return true;
}

std::vector<WorkYard> World::yards(const Work& w) const {
    {
        std::lock_guard l(yardMutex_);
        if (auto it = yards_.find(w.id); it != yards_.end()) return it->second;
    }
    Work whole = w;
    whole.built = 1, whole.damage = whole.output = 0;
    const std::vector<Part> yard = parts(whole, {WorkYard{}}, [](float, float) { return 0.0f; });
    std::vector<Line> water = rivers(w.x - 3000, w.y - 3000, w.x + 3000, w.y + 3000);
    std::erase_if(water, [](const Line& l) { return (l.flags & kTunnel) != 0; });
    std::unordered_map<int64_t, bool> known;                    // by squares of 8 m
    auto land = [&](float x, float y) {
        const auto i = int64_t(std::floor(x / 8)), j = int64_t(std::floor(y / 8));
        const auto [it, fresh] = known.try_emplace(i * 65536 + j, false);
        if (fresh) {
            const double px = w.x + (double(i) + 0.5) * 8, py = w.y + (double(j) + 0.5) * 8;
            it->second = cover(px, py) != Water && fromQuay(px, py, 60) >= 40 && std::none_of(water.begin(), water.end(), [&](const Line& l) { return distance(l, px, py) < l.width / 2 + 10; });
        }
        return it->second;
    };
    // How many parts stand in water, but no more than `most`. The tiles draw a shore up to 12 m from where the cover has it.
    auto wet = [&](const WorkYard& y, int most) {
        int n = 0;
        for (auto& p : yard) {
            bool ok = true;
            for (int k = 0; k < 25 && ok; ++k) { float u = p.x + float(k % 5 - 2) * (p.along / 4 + 6), v = p.y + float(k / 5 - 2) * (p.across / 4 + 6); y.place(u, v), ok = land(u, v); }
            if (!ok && ++n >= most) break;
        }
        return n;
    };
    // Not on another yard, an old town, a building known by name or an airfield. What the tables put there is let be.
    auto room = [&](const WorkYard& y, const std::vector<WorkYard>& taken) {
        for (auto& o : taken) if (const float dx = std::fabs(o.x - y.x), dy = std::fabs(o.y - y.y); y.eighth || o.eighth ? std::hypot(dx, dy) < 400 : dx < 390 && dy < 270) return false;
        const double X = w.x + y.x, Y = w.y + y.y;
        for (auto& o : works) if (o.id != w.id && std::fabs(o.x - X) < 2000 && std::fabs(o.y - Y) < 2000) for (auto& q : plainYards(o)) if (std::hypot(o.x + q.x - X, o.y + q.y - Y) < 400) return false;
        for (auto& l : landmarks) if (!l.bridge && std::hypot(l.x - X, l.y - Y) < l.clear + 230) return false;
        for (auto& b : bases) if (!b.port && std::hypot(b.x - X, b.y - Y) < b.reach() + 230) return false;
        const Core* c = coreAt(coresIn(X - 1, Y - 1, X + 1, Y + 1), X, Y);
        return !c || (c->kind != Core::Old && c->kind != Core::Square);
    };
    static const std::vector<std::pair<int, int>> places = [] {  // from near to far, in steps of 50 m
        std::vector<std::pair<int, int>> v;
        for (int j = -36; j <= 36; ++j) for (int i = -36; i <= 36; ++i) if (i * i + j * j <= 36 * 36) v.push_back({i, j});
        std::sort(v.begin(), v.end(), [](auto a, auto b) { return std::tuple(a.first * a.first + a.second * a.second, a.second, a.first) < std::tuple(b.first * b.first + b.second * b.second, b.second, b.first); });
        return v;
    }();
    std::vector<WorkYard> out;
    for (WorkYard plain : plainYards(w)) {
        int least = wet(plain, 1000);
        const bool clear = std::none_of(out.begin(), out.end(), [&](auto& o) { return std::hypot(o.x - plain.x, o.y - plain.y) < 400 && (o.eighth || std::fabs(o.x - plain.x) < 390) && (o.eighth || std::fabs(o.y - plain.y) < 270); });
        WorkYard best = plain;
        if (!clear) least = 1000;
        for (auto [i, j] : places) {
            if (!least) break;
            WorkYard y{plain.x + float(i) * 50, plain.y + float(j) * 50};
            if (!room(y, out)) continue;
            for (int k = 0; k < 16 && least; ++k) {
                y.eighth = uint8_t(k / 2), y.mirrored = k & 1;
                if (y.eighth && !room(y, out)) break;
                if (const int n = wet(y, least); n < least) least = n, best = y;
            }
        }
        out.push_back(best);
    }
    std::lock_guard l(yardMutex_);
    return yards_.try_emplace(w.id, std::move(out)).first->second;
}

std::vector<Part> parts(const Base& f, const std::function<float(float, float)>& ground) {
    std::vector<Part> out;
    if (f.port) return out;
    auto put = [&](PartKind k, float x, float y) { Part p = sized(k, x, y, ground(x, y), partType(k).x, partType(k).y, partType(k).z); p.variant = uint8_t(mix32(int32_t(f.x) + int32_t(x), int32_t(f.y) + int32_t(y), 99) >> 24), out.push_back(p); };
    const float edge = f.reach() * 0.74f;
    const int sheds = f.size * 2;
    for (int i = 0; i < sheds; ++i) put(PartKind::Hangar, (float(i) - float(sheds - 1) / 2) * 58, edge - 4.2f * std::fabs(float(i) - float(sheds - 1) / 2));
    put(PartKind::ControlTower, float(sheds) * 29 + 26, edge - 30);
    for (int i = 0; i < 2 + f.size; ++i) put(PartKind::Hut, -float(sheds) * 29 - 30 - 22 * float(i % 3), edge + 6 - 16 * float(i / 3));
    for (float x : {0.0f, 11.0f}) put(PartKind::FuelTank, -float(sheds) * 29 - 40 + x, edge - 46);
    return out;
}

}  // namespace map
