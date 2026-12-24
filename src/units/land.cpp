#include "land.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace units {
namespace {
const double kSide = map::tileSize(map::kThings);
constexpr float kTrunk = 0.35f;                                 // radius
}  // namespace

int64_t Land::key(double x, double y) { return int64_t(std::floor((x - map::kX0) / kSide)) << 32 | int64_t(std::floor((y - map::kY0) / kSide)); }
const Land::Tile* Land::tile(double x, double y) const {
    auto it = tiles_.find(key(x, y));
    return it == tiles_.end() ? nullptr : it->second.get();
}

std::shared_ptr<Land::Tile> Land::read(map::World& world, int64_t tx, int64_t ty, std::shared_ptr<const physics::Left> left, std::shared_ptr<const Tile> old) {
    auto out = std::make_shared<Tile>();
    const float side = float(kSide);
    if (old) out->things = old->things, out->cover = old->cover, out->look = old->look;
    else {
        auto t = std::make_unique<map::Tile>();
        world.drawn(map::kThings, uint32_t(tx), uint32_t(ty), *t);
        out->cover.resize(size_t(map::kCells) * map::kCells);
        for (int y = 0; y < map::kCells; ++y) for (int x = 0; x < map::kCells; ++x)
            out->cover[size_t(y) * map::kCells + size_t(x)] = uint8_t(map::plain(t->cover[(size_t(y + 1) * map::kCoverN + size_t(x) + 1) * 2] & 15));
        out->things = std::move(t->things), out->look = world.look(map::kX0 + (double(tx) + 0.5) * kSide, map::kY0 + (double(ty) + 0.5) * kSide);
    }
    out->left = std::move(left);
    std::vector<std::vector<std::pair<float, float>>> trees(size_t(kGrid) * kGrid);
    std::vector<std::vector<House>> houses(size_t(kBlocks) * kBlocks);
    for (const map::Thing& h : out->things) {
        if (out->left && std::binary_search(out->left->gone.begin(), out->left->gone.end(), physics::Left::Gone{h.x, h.y, h.kind})) continue;
        const float x = float(h.x) / 65535 * side, y = float(h.y) / 65535 * side;
        auto cell = [&](int n) { return size_t(std::min(n - 1, int(y / side * float(n)))) * size_t(n) + size_t(std::min(n - 1, int(x / side * float(n)))); };
        map::Footprint f = map::footprint(map::kindOf(h));
        if (map::kindOf(h) == map::Monument && map::markOf(h) < world.landmarks.size()) f = {world.landmarks[map::markOf(h)].length, world.landmarks[map::markOf(h)].depth};
        if (const map::ThingKind k = map::kindOf(h); f.x <= 0) {       // what has a trunk to stand behind; not fern, reeds, stooks that are carted off
            if (map::kindInfo(k).plant && k != map::Fern && k != map::Reed) trees[cell(kGrid)].push_back({x, y});
            continue;
        }
        const float s = float(h.scale) / 128, a = float(h.turn) * (6.28318f / 256);                   // as in shaders/things.vert
        houses[cell(kBlocks)].push_back({x, y, f.x * 0.5f * s + 0.4f, f.y * 0.5f * s + 0.4f, std::cos(a), std::sin(a), map::kindOf(h) == map::Wall, map::kindOf(h) == map::Bunker && !(h.state & 1)});
    }
    for (auto& c : trees) out->first.push_back(uint32_t(out->trees.size())), out->trees.insert(out->trees.end(), c.begin(), c.end());
    for (auto& c : houses) out->block.push_back(uint32_t(out->houses.size())), out->houses.insert(out->houses.end(), c.begin(), c.end());
    out->first.push_back(uint32_t(out->trees.size())), out->block.push_back(uint32_t(out->houses.size()));

    // The chart: whatever stands there writes itself into the metres around it.
    const int n = int(side) + 1 + 2 * kRim;
    out->space.assign(size_t(n) * size_t(n), int8_t(kFar * 16));
    auto stamp = [&](float x, float y, float reach, auto&& gap) {
        const int x0 = std::max(0, int(std::ceil(x - reach)) + kRim), x1 = std::min(n - 1, int(std::floor(x + reach)) + kRim), y0 = std::max(0, int(std::ceil(y - reach)) + kRim), y1 = std::min(n - 1, int(std::floor(y + reach)) + kRim);
        for (int j = y0; j <= y1; ++j) for (int i = x0; i <= x1; ++i) {
            int8_t& v = out->space[size_t(j) * size_t(n) + size_t(i)];
            v = std::min(v, int8_t(std::clamp(gap(float(i - kRim) - x, float(j - kRim) - y), -7.9f, kFar) * 16));
        }
    };
    for (const auto& [x, y] : out->trees) stamp(x, y, kFar + kTrunk, [](float dx, float dy) { return std::sqrt(dx * dx + dy * dy) - kTrunk; });
    for (const House& h : out->houses) stamp(h.x, h.y, kFar + h.l + h.w, [&](float dx, float dy) {
        const float a = std::fabs(dx * h.c + dy * h.s) - h.l, b = std::fabs(dy * h.c - dx * h.s) - h.w, p = std::max(a, 0.0f), q = std::max(b, 0.0f);
        return std::sqrt(p * p + q * q) + std::min(std::max(a, b), 0.0f);
    });
    if (out->left) ruin(*out);
    return out;
}

// Rubble and trunks: two charts of their own, what one can kneel behind, and which heap lies in which block.
void Land::ruin(Tile& t) {
    const physics::Left& l = *t.left;
    if (l.ruins.empty() && l.trunks.empty()) return;
    using physics::Heap;
    const float side = float(kSide), block = side / kBlocks;
    const int n = int(side) + 1 + 2 * kRim;
    t.rough.assign(size_t(n) * size_t(n), int8_t(kFar * 16)), t.stands = t.rough;
    auto stamp = [&](std::vector<int8_t>& to, float x, float y, float radius, bool deep) {       // deep: closed all round, so only the nearest places are its affair
        const float reach = deep ? 1 : kFar + radius;
        const int x0 = std::max(0, int(std::ceil(x - reach)) + kRim), x1 = std::min(n - 1, int(std::floor(x + reach)) + kRim), y0 = std::max(0, int(std::ceil(y - reach)) + kRim), y1 = std::min(n - 1, int(std::floor(y + reach)) + kRim);
        for (int j = y0; j <= y1; ++j) for (int i = x0; i <= x1; ++i) {
            const float dx = float(i - kRim) - x, dy = float(j - kRim) - y;
            int8_t& v = to[size_t(j) * size_t(n) + size_t(i)];
            v = std::min(v, int8_t(std::clamp(std::sqrt(dx * dx + dy * dy) - radius - (deep ? 0.5f : 0), -7.9f, kFar) * 16));
        }
    };
    std::vector<std::vector<Heap::Stub>> stubs(size_t(kBlocks) * kBlocks);
    auto kneel = [&](float x, float y) { if (x >= 0 && y >= 0 && x < side && y < side) stubs[size_t(y / block) * kBlocks + size_t(x / block)].push_back({x, y}); };
    for (uint32_t k = 0; k < l.ruins.size(); ++k) {
        const auto& r = l.ruins[k];
        const Heap& h = *r.heap;
        auto at = [&](float u, float v) { u *= r.scale, v *= r.scale; return std::pair{r.x + r.c * u - r.s * v, r.y + r.s * u + r.c * v}; };
        const float cell = Heap::kCell * r.scale;
        for (const float least : {Heap::kRough, Heap::kClosed}) {
            const int floor = int(least / r.scale / Heap::kStep);
            auto high = [&](int i, int j) { return i >= 0 && j >= 0 && i < h.w && j < h.h && h.top[size_t(j) * size_t(h.w) + size_t(i)] > floor; };
            for (int j = 0; j < h.h; ++j) for (int i = 0; i < h.w; ++i) if (high(i, j)) {
                const auto [x, y] = at(h.x0 + (float(i) + 0.5f) * Heap::kCell, h.y0 + (float(j) + 0.5f) * Heap::kCell);
                stamp(least == Heap::kRough ? t.rough : t.stands, x, y, cell * 0.56f, high(i - 1, j) && high(i + 1, j) && high(i, j - 1) && high(i, j + 1));
            }
        }
        for (const auto& s : h.stubs) { const auto [x, y] = at(s.x, s.y); kneel(x, y); }
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (float u : {h.x0, h.x0 + float(h.w) * Heap::kCell}) for (float v : {h.y0, h.y0 + float(h.h) * Heap::kCell}) { const auto [x, y] = at(u, v); x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y); }
        for (int j = std::max(0, int(y0 / block)); j <= std::min(kBlocks - 1, int(y1 / block)); ++j) for (int i = std::max(0, int(x0 / block)); i <= std::min(kBlocks - 1, int(x1 / block)); ++i) t.over.push_back({uint32_t(j * kBlocks + i), k});
    }
    for (const auto& r : l.trunks) for (float s = 0.5f; s < r.length * 0.7f; s += 1.0f) {        // the crown is no hindrance worth the name
        const float x = r.x + std::cos(r.turn) * s, y = r.y + std::sin(r.turn) * s;
        stamp(t.rough, x, y, kTrunk, false);
        if (int(s) % 2) kneel(x, y);
    }
    std::sort(t.over.begin(), t.over.end());
    for (auto& c : stubs) t.stub.push_back(uint32_t(t.stubs.size())), t.stubs.insert(t.stubs.end(), c.begin(), c.end());
    t.stub.push_back(uint32_t(t.stubs.size()));
}

float Land::heap(float x, float y) const {
    if (!ruined_) return 0;
    const double wx = ox + x - map::kX0, wy = oy + y - map::kY0;
    const auto tx = int64_t(std::floor(wx / kSide)), ty = int64_t(std::floor(wy / kSide));
    if (tx < 0 || ty < 0) return 0;
    const Tile* t = near(tx << 32 | ty);
    if (!t || t->over.empty()) return 0;
    const float u = float(wx - double(tx) * kSide), v = float(wy - double(ty) * kSide), block = float(kSide) / kBlocks;
    const auto c = uint32_t(std::min(kBlocks - 1, int(v / block)) * kBlocks + std::min(kBlocks - 1, int(u / block)));
    float most = 0;
    for (auto it = std::lower_bound(t->over.begin(), t->over.end(), std::pair{c, 0u}); it != t->over.end() && it->first == c; ++it) {
        const auto& r = t->left->ruins[it->second];
        const float dx = (u - r.x) / r.scale, dy = (v - r.y) / r.scale;
        most = std::max(most, r.heap->at(dx * r.c + dy * r.s, dy * r.c - dx * r.s) * r.scale);
    }
    return most;
}

float Land::space(float x, float y, float cap, bool tracks) const {
    cap = lot(ox + x, oy + y, cap);
    const float free = chart(x, y, cap, &Tile::space);
    if (!ruined_) return free;
    const float over = chart(x, y, cap, &Tile::rough);
    // For tracks 1.7 m: enough to pass (physics::plan wants 0.8 of half a width), too little to be chosen where there is another way [set so].
    return tracks ? std::min({free, chart(x, y, cap, &Tile::stands), std::max(over, 1.7f)}) : std::min(free, over);
}
float Land::chart(float x, float y, float cap, std::vector<int8_t> Tile::*of) const {
    const double wx = ox + x - map::kX0, wy = oy + y - map::kY0;
    const auto tx = int64_t(std::floor(wx / kSide)), ty = int64_t(std::floor(wy / kSide));
    const int n = int(kSide) + 1 + 2 * kRim;
    float best = std::min(cap, kFar);
    auto ask = [&](int64_t i, int64_t j) {
        if (i < 0 || j < 0) return;
        if (!near(i << 32 | j) || (nearest_->*of).empty()) return;
        const float u = float(wx - double(i) * kSide) + kRim, v = float(wy - double(j) * kSide) + kRim;
        if (u < 0 || v < 0 || u >= float(n - 1) || v >= float(n - 1)) return;
        const int a = int(u), b = int(v);
        const int8_t* p = &(nearest_->*of)[size_t(b) * size_t(n) + size_t(a)];
        const float s = u - float(a), t = v - float(b), low = float(p[0]) + (float(p[1]) - float(p[0])) * s, high = float(p[n]) + (float(p[n + 1]) - float(p[n])) * s;
        best = std::min(best, (low + (high - low) * t) / 16);
    };
    // What stands beyond a tile's edge is in the neighbour's chart.
    const float u = float(wx - double(tx) * kSide), v = float(wy - double(ty) * kSide), side = float(kSide);
    const int left = u < kRim ? -1 : 0, right = u > side - kRim ? 1 : 0, down = v < kRim ? -1 : 0, up = v > side - kRim ? 1 : 0;
    for (int j = down; j <= up; ++j) for (int i = left; i <= right; ++i) if (i || j) ask(tx + i, ty + j);
    ask(tx, ty);
    return best;
}

std::shared_ptr<const physics::Left> Land::leftOf(int64_t k) const {
    if (!left || left->empty()) return nullptr;
    const auto it = left->find(uint64_t(k & 0xffffffff) << 32 | uint64_t(k >> 32));
    return it == left->end() ? nullptr : it->second;
}
int Land::seen(float x, float y) const {
    int n = tiles();
    if (fell_.empty()) return n;
    const double wx = ox + x - map::kX0, wy = oy + y - map::kY0;
    const auto i = int64_t(std::floor(wx / 128)), j = int64_t(std::floor(wy / 128));
    for (int64_t b = j - 2; b <= j + 2; ++b) for (int64_t a = i - 2; a <= i + 2; ++a) if (const auto it = fell_.find(a << 32 | b); it != fell_.end()) n += it->second;
    return n;
}
void Land::taken(int64_t key, std::shared_ptr<Tile> t) {
    near_ = -1;
    auto& here = tiles_[key];
    if (!here) ++read_;
    // Where something has fallen since, or stands again in another war. A tile seen for the first time counts by itself.
    if (here) {
        static const std::vector<physics::Left::Gone> none;
        const auto &a = here->left ? here->left->gone : none, &b = t->left ? t->left->gone : none;
        std::vector<physics::Left::Gone> other;
        std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(other));
        std::vector<int64_t> squares;
        for (const auto& g : other) {
            const double x = (double(key >> 32) + g.x / 65535.0) * kSide, y = (double(key & 0xffffffff) + g.y / 65535.0) * kSide;
            squares.push_back(int64_t(x / 128) << 32 | int64_t(y / 128));
        }
        std::sort(squares.begin(), squares.end()), squares.erase(std::unique(squares.begin(), squares.end()), squares.end());
        for (const int64_t s : squares) ++fell_[s];
    }
    here = t;
    ruined_ |= !t->rough.empty();
    for (const House& h : t->houses) widest_ = std::max(widest_, std::sqrt(h.l * h.l + h.w * h.w));
}
void Land::load(map::World& world, double x, double y) {
    const int64_t k = key(x, y);
    if (!tiles_.count(k)) asked_[k] = 0, taken(k, read(world, k >> 32, k & 0xffffffff, leftOf(k), nullptr));
}
// A tile takes some 1.5 MB: of those nobody has stood near for a minute only the latest are kept.
void Land::drop(double now) {
    if (tiles_.size() < kKept) return;
    std::vector<std::pair<double, int64_t>> old;
    for (auto& [k, at] : asked_) if (now - at > 60 && tiles_.count(k)) old.push_back({at, k});
    std::sort(old.begin(), old.end());
    for (size_t i = 0; i < old.size() && tiles_.size() >= kKept; ++i) tiles_.erase(old[i].second), asked_.erase(old[i].second);
    near_ = -1, nearest_ = nullptr;
}
void Land::want(map::World& world, double x, double y) {
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (busy_.valid()) {
        if (busy_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        taken(coming_, busy_.get());
    }
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        const double wx = x + i * 400, wy = y + j * 400;                // whatever a company spreads over
        if (wx < map::kX0 || wy < map::kY0 || wx >= map::kX0 + map::kRoot || wy >= map::kY0 + map::kRoot) continue;
        const int64_t k = key(wx, wy);
        auto [at, fresh] = asked_.try_emplace(k, now);
        at->second = now;
        if (!fresh) continue;
        drop(now);
        coming_ = k;
        busy_ = std::async(std::launch::async, [&world, k, l = leftOf(k)] { return read(world, k >> 32, k & 0xffffffff, l, nullptr); });
        return;
    }
    if (left && (!left->empty() || ruined_)) for (int q = 0; q < 9; ++q) {
        const int64_t k = key(x + (q % 3 - 1) * 400, y + (q / 3 - 1) * 400);
        const auto it = tiles_.find(k);
        if (it == tiles_.end()) continue;
        auto l = leftOf(k);
        if (l == it->second->left) continue;
        coming_ = k;
        busy_ = std::async(std::launch::async, [&world, k, l, old = std::shared_ptr<const Tile>(it->second)] { return read(world, k >> 32, k & 0xffffffff, l, old); });
        return;
    }
}

bool Land::pale(float x, float y, float month) const {
    const Tile* t = cover(x, y) == map::Crop ? tile(ox + x, oy + y) : nullptr;
    if (!t) return false;
    const map::Field f = map::fieldAt(ox + x, oy + y, t->look.layout());
    const map::Tilth w = map::tilth(f.id, t->look.style());
    const float m = month + w.shift;
    return f.edge > 0.6f && w.crop <= map::Crop_::SummerCorn && m >= w.cut && m < std::min(w.plough, w.skimmed);
}
int Land::cover(float x, float y) const {
    const double wx = ox + x, wy = oy + y;
    const Tile* t = tile(wx, wy);
    if (!t) return map::Grass;
    const double u = (wx - map::kX0) / kSide, v = (wy - map::kY0) / kSide;
    const int i = std::min(map::kCells - 1, int((u - std::floor(u)) * map::kCells)), j = std::min(map::kCells - 1, int((v - std::floor(v)) * map::kCells));
    return t->cover[size_t(j) * map::kCells + size_t(i)];
}

void Land::parked(const std::vector<Lot>& all) {
    if (all == lots_) return;
    std::vector<int64_t> squares;                               // where something has come or gone
    const auto note = [&](const Lot& a) { squares.push_back(int64_t((a.x - map::kX0) / 128) << 32 | int64_t((a.y - map::kY0) / 128)); };
    for (const Lot& a : all) if (std::find(lots_.begin(), lots_.end(), a) == lots_.end()) note(a);
    for (const Lot& a : lots_) if (std::find(all.begin(), all.end(), a) == all.end()) note(a);
    std::sort(squares.begin(), squares.end()), squares.erase(std::unique(squares.begin(), squares.end()), squares.end());
    for (const int64_t q : squares) ++fell_[q];
    lots_ = all, lotsAt_.clear();
    for (uint32_t k = 0; k < lots_.size(); ++k) {
        const Lot& a = lots_[k];
        const double r = std::hypot(a.l, a.w) + 5;
        for (int64_t j = int64_t((a.y - r - map::kY0) / 16); j <= int64_t((a.y + r - map::kY0) / 16); ++j) for (int64_t i = int64_t((a.x - r - map::kX0) / 16); i <= int64_t((a.x + r - map::kX0) / 16); ++i) lotsAt_[i << 32 | j].push_back(k);
    }
}
float Land::lot(double wx, double wy, float cap) const {
    if (lotsAt_.empty()) return cap;
    const auto it = lotsAt_.find(int64_t((wx - map::kX0) / 16) << 32 | int64_t((wy - map::kY0) / 16));
    if (it != lotsAt_.end()) for (const uint32_t k : it->second) {
        const Lot& h = lots_[k];
        const float dx = float(wx - h.x), dy = float(wy - h.y), c = std::cos(h.turn), s = std::sin(h.turn);
        const float a = std::fabs(dx * c + dy * s) - h.l, b = std::fabs(dy * c - dx * s) - h.w, p = std::max(a, 0.0f), q = std::max(b, 0.0f);
        cap = std::min(cap, std::sqrt(p * p + q * q) + std::min(std::max(a, b), 0.0f));
    }
    return cap;
}
float Land::clearance(float x, float y, float cap) const {
    cap = lot(ox + x, oy + y, cap);
    const double wx = ox + x - map::kX0, wy = oy + y - map::kY0;
    float best = cap;
    // Most places are free, and the chart says so many times quicker; it is right to some 0.2 m.
    if (cap + 0.5f < kFar && has(x, y)) if (chart(x, y, kFar, &Tile::space) > cap + 0.5f && (!ruined_ || chart(x, y, kFar, &Tile::stands) > cap + 0.5f)) return cap;
    // Cells are counted over the whole map, so that a tile's edge is nothing special. Asked some ten thousand times for a company in a wood.
    auto cells = [&](int n, float reach, auto&& f) {
        const double per = n / kSide;
        const auto x0 = int64_t(std::floor((wx - reach) * per)), x1 = int64_t(std::floor((wx + reach) * per)), y0 = int64_t(std::floor((wy - reach) * per)), y1 = int64_t(std::floor((wy + reach) * per));
        for (int64_t j = std::max<int64_t>(y0, 0); j <= y1; ++j) for (int64_t i = std::max<int64_t>(x0, 0); i <= x1; ++i) {
            const int64_t tx = i / n, ty = j / n, k = tx << 32 | ty;
            if (near(k)) f(*nearest_, size_t(j - ty * n) * size_t(n) + size_t(i - tx * n), float(wx - double(tx) * kSide), float(wy - double(ty) * kSide));
        }
    };
    float least = (cap + kTrunk) * (cap + kTrunk);
    cells(kGrid, cap + kTrunk, [&](const Tile& t, size_t c, float u, float v) {
        for (uint32_t k = t.first[c]; k < t.first[c + 1]; ++k) { const float dx = u - t.trees[k].first, dy = v - t.trees[k].second; least = std::min(least, dx * dx + dy * dy); }
    });
    best = std::min(best, std::sqrt(least) - kTrunk);
    cells(kBlocks, cap + widest_, [&](const Tile& t, size_t c, float u, float v) {
        for (uint32_t k = t.block[c]; k < t.block[c + 1]; ++k) {
            const House& h = t.houses[k];
            const float dx = u - h.x, dy = v - h.y, a = std::fabs(dx * h.c + dy * h.s) - h.l, b = std::fabs(dy * h.c - dx * h.s) - h.w, p = std::max(a, 0.0f), q = std::max(b, 0.0f);
            best = std::min(best, std::sqrt(p * p + q * q) + std::min(std::max(a, b), 0.0f));
        }
    });
    if (ruined_) if (const float c = chart(x, y, kFar, &Tile::stands); c < kFar) best = std::min(best, c);
    return best;
}

void Land::settle(float& x, float& y, float room, bool wade) const {
    if (!has(x, y)) return;
    auto good = [&](float u, float v) { return (wade || !water(u, v)) && clearance(u, v, room) >= room && (room < 1 || rubble(u, v, room) >= room); };
    if (good(x, y)) return;
    const bool wet = !wade && water(x, y);
    float bx = x, by = y, most = -99;
    for (int k = 1; k <= (wet ? 60 : 24); ++k) {
        const float r = wet ? float(k) * 2.5f : float(k) * std::max(0.35f, room * 0.3f);
        const int n = std::min(28, 8 + k * 2);
        for (int q = 0; q < n; ++q) {
            const float a = 6.28318f * (float(q) + 0.5f * float(k % 2)) / float(n), u = x + std::cos(a) * r, v = y + std::sin(a) * r;
            if (good(u, v)) { x = u, y = v; return; }
            if (wade || !water(u, v)) if (float c = clearance(u, v, room) - 0.05f * r; c > most) most = c, bx = u, by = v;
        }
    }
    x = bx, y = by;                                             // no such place near by: the best there is
}

bool Land::edge(float& x, float& y, float dir) const {
    if (!has(x, y)) return false;
    const float c = std::cos(dir), s = std::sin(dir);
    auto trees = [&](float a) { return wood(x + c * a, y + s * a); };
    float best = 99;
    for (float a = -42; a <= 42; a += 3)                        // trees, then 20 m without
        if (std::fabs(a) < std::fabs(best) && trees(a) && trees(a - 4) && !trees(a + 3) && !trees(a + 9) && !trees(a + 15) && !trees(a + 20)) best = a;
    if (best > 90) return false;
    x += c * (best - 1.5f), y += s * (best - 1.5f);
    return true;
}

Land::Shelter Land::shelter(float& x, float& y, float dir, float reach, std::vector<std::pair<float, float>>& taken) const {
    const double wx = ox + x, wy = oy + y;
    const Tile* t = tile(wx, wy);
    if (!t) return None;
    const float c = std::cos(dir), s = std::sin(dir), u = float(std::fmod(wx - map::kX0, kSide)), v = float(std::fmod(wy - map::kY0, kSide)), cell = float(kSide) / kBlocks;
    float best = reach, bx = 0, by = 0;
    Shelter what = None;
    const int i0 = std::max(0, int((u - reach - 14) / cell)), i1 = std::min(kBlocks - 1, int((u + reach + 14) / cell)), j0 = std::max(0, int((v - reach - 14) / cell)), j1 = std::min(kBlocks - 1, int((v + reach + 14) / cell));
    for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) for (uint32_t k = t->block[size_t(j * kBlocks + i)]; k < t->block[size_t(j * kBlocks + i) + 1]; ++k) {
        const House& h = t->houses[k];
        if (std::hypot(h.x - u, h.y - v) > reach + h.l + h.w) continue;
        auto offer = [&](float px, float py, Shelter kind) {
            const float d = std::hypot(px - u, py - v);
            if (d >= best) return;
            const float gx = x + px - u, gy = y + py - v;
            for (auto& q : taken) if (std::hypot(q.first - gx, q.second - gy) < 1.0f) return;
            if (water(gx, gy) || clearance(gx, gy, 0.5f) < 0.45f) return;
            best = d, bx = gx, by = gy, what = kind;
        };
        if (h.low) {
            for (int q = -1; q <= 1; ++q) { const float a = float(q) * h.l * 0.6f; offer(h.x + h.c * a - c * 1.3f, h.y + h.s * a - s * 1.3f, Wall); }
            continue;
        }
        // The two corners that stick out furthest to either side of the enemy's view; three men behind each.
        for (float side : {-1.0f, 1.0f}) {
            float most = -1e9f, kx = 0, ky = 0;
            for (float a : {-h.l, h.l}) for (float b : {-h.w, h.w}) {
                const float px = h.c * a - h.s * b, py = h.s * a + h.c * b, across = (-s * px + c * py) * side + (c * px + s * py) * 0.05f;
                if (across > most) most = across, kx = px, ky = py;
            }
            for (int q = 0; q < 3; ++q) offer(h.x + kx - s * side * 0.55f - c * (0.5f + 1.2f * float(q)), h.y + ky + c * side * 0.55f - s * (0.5f + 1.2f * float(q)), Corner);
        }
    }
    // A stump of a wall or a trunk that lies there: a man kneels a step behind it.
    if (!t->stubs.empty()) for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) for (uint32_t k = t->stub[size_t(j * kBlocks + i)]; k < t->stub[size_t(j * kBlocks + i) + 1]; ++k) {
        const float px = t->stubs[k].x - c * 0.9f, py = t->stubs[k].y - s * 0.9f, d = std::hypot(px - u, py - v), gx = x + px - u, gy = y + py - v;
        if (d >= best || std::any_of(taken.begin(), taken.end(), [&](auto& q) { return std::hypot(q.first - gx, q.second - gy) < 1.0f; }) || water(gx, gy) || clearance(gx, gy, 0.5f) < 0.45f) continue;
        best = d, bx = gx, by = gy, what = Wall;
    }
    if (what) x = bx, y = by, taken.push_back({x, y});
    return what;
}

template <class F> void Land::around(float x, float y, float reach, F&& f) const {
    for (int tj = -1; tj <= 1; ++tj) for (int ti = -1; ti <= 1; ++ti) {
        const double wx = ox + x + ti * double(reach), wy = oy + y + tj * double(reach);
        const double cx = map::kX0 + std::floor((wx - map::kX0) / kSide) * kSide, cy = map::kY0 + std::floor((wy - map::kY0) / kSide) * kSide;
        // each tile once: only from the corner of the square that is in it first
        bool again = false;
        for (int q = 0; q < (tj + 1) * 3 + ti + 1; ++q) again |= key(ox + x + (q % 3 - 1) * double(reach), oy + y + (q / 3 - 1) * double(reach)) == key(wx, wy);
        const Tile* t = again ? nullptr : tile(wx, wy);
        if (t) for (const House& h : t->houses) {
            const float hx = float(cx + double(h.x) - ox), hy = float(cy + double(h.y) - oy), d = std::hypot(hx - x, hy - y);
            if (d <= reach) f(h, hx, hy, d);
        }
    }
}
std::vector<std::pair<float, float>> Land::bunkers(float x, float y, float reach, size_t most) const {
    std::vector<std::pair<float, std::pair<float, float>>> found;
    around(x, y, reach, [&](const House& h, float hx, float hy, float d) { if (h.bunker) found.push_back({d, {hx, hy}}); });
    std::sort(found.begin(), found.end());
    std::vector<std::pair<float, float>> out;
    for (auto& [d, q] : found) if (out.size() < most) out.push_back(q);
    return out;
}
std::vector<Land::Yard> Land::yards(float x, float y, float reach, size_t most) const {
    std::vector<std::pair<float, Yard>> found;
    around(x, y, reach, [&](const House& h, float hx, float hy, float d) {
        if (h.low) return;
        const float side = (int(hx) + int(hy)) % 2 ? 1.0f : -1.0f, off = h.w + 4.2f;      // to one side of its long wall
        found.push_back({d, {hx - h.s * off * side, hy + h.c * off * side, std::atan2(h.s, h.c)}});
    });
    std::sort(found.begin(), found.end(), [](auto& a, auto& b) { return a.first < b.first; });
    std::vector<Yard> out;
    for (auto& [d, q] : found) {
        if (out.size() >= most) break;
        if (!water(q.x, q.y) && clearance(q.x, q.y, 2.0f) >= 1.6f && rubble(q.x, q.y, 2) >= 1.6f && std::none_of(out.begin(), out.end(), [&](const Yard& o) { return std::hypot(o.x - q.x, o.y - q.y) < 7; })) out.push_back(q);
    }
    return out;
}

bool Land::route(float x0, float y0, float x1, float y1, float room, std::vector<float>& out, bool tracks, float part) const {
    const float dx = x1 - x0, dy = y1 - y0, len = std::hypot(dx, dy);
    if (len < 1 || !has(x0, y0)) return false;
    const bool wide = room > 1;                                 // men slip through where the chart is too coarse
    auto gap = [&](float x, float y) { return wide ? space(x, y, room, tracks) : clearance(x, y, room); };
    const float step = std::max(1.0f, room * 0.9f), nx = -dy / len, ny = dx / len;
    const int n = std::clamp(int(len / step), 2, 400), last = part >= 1 ? n : std::clamp(int(float(n) * part + 12 / step) + 1, 2, n);        // whoever goes only a part of the way now looks no further: he looks again from there
    bool clear = true, house = false;
    for (int i = 1; i < last && !(house && !clear); ++i) {
        const float u = float(i) / float(n), c = gap(x0 + dx * u, y0 + dy * u);
        clear &= c >= room, house |= c < -0.2f;                 // only a house has an inside worth the name
    }
    if (clear) return false;
    // The cheapest line of offsets: off the straight way as little as can be, bending gently, never through anything.
    const float apart = std::max(0.4f, room * 0.45f);
    const int half = std::min(24, int((house ? 15.0f : room * 3.5f) / apart)), m = 2 * half + 1;
    static thread_local std::vector<float> cost, next;
    static thread_local std::vector<int8_t> from;
    cost.assign(size_t(m), 1e9f), cost[size_t(half)] = 0, from.assign(size_t(m) * size_t(last + 1), 0);
    for (int i = 1; i <= last; ++i) {
        next.assign(size_t(m), 1e9f);
        const float u = float(i) / float(n);
        for (int k = 0; k < m; ++k) {
            if (i == last && k != half) continue;
            const float off = float(k - half) * apart, c = i == last ? room : gap(x0 + dx * u + nx * off, y0 + dy * u + ny * off);
            const float here = std::fabs(off) * 0.04f + std::max(0.0f, room - c) * 9;
            for (int d = -2; d <= 2; ++d) {
                const int q = k + d;
                if (q < 0 || q >= m) continue;
                const float v = cost[size_t(q)] + here + float(d * d) * 0.12f;
                if (v < next[size_t(k)]) next[size_t(k)] = v, from[size_t(i) * size_t(m) + size_t(k)] = int8_t(d);
            }
        }
        cost.swap(next);
    }
    out.assign(size_t(n) + 1, 0);
    for (int i = last, k = half; i >= 0; --i) out[size_t(i)] = float(k - half) * apart, k = i ? k + from[size_t(i) * size_t(m) + size_t(k)] : k;
    out[0] = 0;
    return true;
}
}  // namespace units
