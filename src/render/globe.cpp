#include "globe.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "globe_vert.h"
#include "globe_frag.h"
#include "globe_line_vert.h"
#include "globe_line_frag.h"

namespace render {
namespace {
const char* const kNames[6] = {"ground", "coast", "shade", "cover", "area", "snow"};
}

void Globe::start(const std::string& file, map::World& world) {
    if (std::getenv("WW2_NO_GLOBE")) return;
    if (world.globe) shared_ = world.globe;
    else shared_ = std::make_shared<map::Globe>(), shared_->open(file);
    there_ = !shared_->pictures.empty();
    for (const char* n : kNames) there_ = there_ && std::any_of(shared_->pictures.begin(), shared_->pictures.end(), [&](auto& p) { return p.name == n; });
    Camera::world = there_;
    if (!there_) return;
    for (auto& c : world.countries) for (auto& r : shared_->realms) if (c.name == r.name[0] || c.name == r.name[1]) { c.r = uint8_t(r.colour), c.g = uint8_t(r.colour >> 8), c.b = uint8_t(r.colour >> 16); break; }
}

void Globe::init(Gpu& gpu, const map::World& world, Format colour, Format depth, int samples, const Image& owners, const Image& noise) {
    gpu_ = &gpu, world_ = &world;
    auto of = [&](int k) { for (auto& p : shared_->pictures) if (p.name == kNames[k]) return p; return map::Globe::Picture{kNames[k], 1, 1, k == 0 || k == 3 ? 4u : k == 4 ? 2u : 1u, 1, 1}; };
    for (int k = 0; k < 6; ++k) {
        const auto p = of(k);
        if (gpu.small && k != 2 && p.levels > 2) skip_[k] = 1;          // a small card keeps the relief fine and the rest at half
        const Format f = p.channels == 4 ? Format::RGBA8 : p.channels == 2 ? Format::RG8U : Format::R8;
        pictures_[k] = gpu.image({.width = p.width >> skip_[k], .height = p.height >> skip_[k], .layers = p.layers, .mips = p.levels - uint32_t(skip_[k]), .format = f, .array = k == 5});
        least_[size_t(k)] = there_ ? int(p.levels) : 0;
    }
    near_ = gpu.textures({&pictures_[0], &pictures_[1], &pictures_[2]});
    if (!there_) {
        const uint32_t none = 0;
        for (auto& p : pictures_) gpu.write(p, {.width = 1, .height = 1}, &none, bytesOf(p.format));
        return;
    }
    rows_.resize(6);
    for (int k = 0; k < 6; ++k) rows_[size_t(k)].assign(of(k).levels, 0);
    set_ = gpu.textures({&pictures_[0], &pictures_[1], &pictures_[2], &pictures_[3], &pictures_[4], &pictures_[5], &owners, &noise});
    // Rings round the point looked at, the outermost first: what lies behind the ball is painted over by what lies before it.
    std::vector<uint32_t> idx;
    for (int j = kRings - 1; j-- > 0;) for (int k = 0; k < kRound; ++k) {
        const auto a = uint32_t(j * (kRound + 1) + k), b = a + uint32_t(kRound + 1);
        for (uint32_t i : {a, b, a + 1, a + 1, b, b + 1}) idx.push_back(i);
    }
    indexCount_ = uint32_t(idx.size());
    index_ = gpu.buffer(idx.size() * 4), gpu.write(index_, 0, idx.data(), idx.size() * 4);
    areas_ = gpu.buffer(65536 * 8);
    PipelineInfo p{.vert = globe_vert, .frag = globe_frag, .buffers = 3, .textures = {set_}, .colour = colour, .depth = depth, .samples = samples};
    plane_ = gpu.pipeline(p);                           // flat it lies behind whatever is there; round it covers itself, in the order of its rings
    p.compare = Compare::Always, ball_ = gpu.pipeline(p);
    line_ = gpu.pipeline({.vert = globe_line_vert, .frag = globe_line_frag, .buffers = 2, .colour = colour, .depth = depth, .samples = samples, .write = false, .blend = true, .compare = Compare::Greater});
    colours();
    for (auto& c : shared_->chunks) for (int k = 0; k < 6; ++k) if (shared_->pictures[c.picture].name == kNames[k] && c.level >= uint32_t(skip_[k])) ++wanted_;
    thread_ = std::thread([this] { work(); });
}

void Globe::work() {
    for (uint32_t i = 0; i < shared_->chunks.size() && !stop_; ++i) {
        const auto& c = shared_->chunks[i];
        int k = 0;
        while (k < 6 && shared_->pictures[c.picture].name != kNames[k]) ++k;
        if (k == 6 || c.level < uint32_t(skip_[k])) continue;
        map::later = shared_->pictures[c.picture].width >> c.level > 2048;       // the fine ones are for whoever has time
        Come t{i, {}};
        if (!shared_->read(c, t.bytes)) { fprintf(stderr, "world.globe is damaged\n"), lost_ = true; return; }
        std::unique_lock l(mutex_);
        wake_.wait(l, [&] { return stop_ || come_.size() < 12; });
        come_.push_back(std::move(t));
    }
}

void Globe::shutdown() {
    if (!gpu_) return;
    { std::lock_guard l(mutex_); stop_ = true; }
    wake_.notify_all();
    if (thread_.joinable()) thread_.join();
    for (auto& p : pictures_) gpu_->destroy(p);
    for (auto* b : {&areas_, &pieces_, &index_}) if (*b) gpu_->destroy(*b);
    for (auto* p : {&ball_, &plane_, &line_}) if (*p) gpu_->destroy(*p);
    if (set_) gpu_->destroy(set_);
    gpu_->destroy(near_);
    gpu_ = nullptr;
}

void Globe::setEra(int era) {
    if (era == era_ || !there_) return;
    era_ = era, shared_->era = era, seen_ = ~0u;
    colours();
}

void Globe::scheme(const std::vector<uint32_t>& byRealm, bool alone) {
    alone_ = alone;
    if (!there_ || byRealm == scheme_) return;
    scheme_ = byRealm;
    colours();
}

void Globe::taken(const std::vector<std::pair<uint16_t, uint16_t>>& now) {
    if (!there_ || now == taken_) return;
    taken_ = now, holds_.assign(now.empty() ? 0 : shared_->areas.size(), 0), seen_ = ~0u;
    for (auto [a, r] : now) if (a < holds_.size() && r < shared_->realms.size()) holds_[a] = r;
    colours();
}

void Globe::colours() {
    std::vector<uint32_t> c(65536 * 2, 0);
    for (size_t i = 1; i < shared_->areas.size(); ++i) {
        const auto& a = shared_->areas[i];
        c[2 * i] = shared_->realms[a.owner[era_]].colour, c[2 * i + 1] = shared_->realms[holder(uint16_t(i))].colour;
        // A government its occupier has set up wears his stripes all over; so does a land without a colour of its own.
        if (const auto& r = shared_->realms[a.owner[era_]]; r.kind[era_] == "puppet" && r.under[era_] && !changed(uint16_t(i))) c[2 * i + 1] = shared_->realms[r.under[era_]].colour;
    }
    if (scheme_.size() == shared_->realms.size()) for (size_t i = 1; i < shared_->areas.size(); ++i) c[2 * i] = scheme_[shared_->areas[i].owner[era_]], c[2 * i + 1] = scheme_[holder(uint16_t(i))];
    // The first byte says whom the chart calls the owner of such land: the country itself, or whoever holds it.
    for (size_t i = 1; i < shared_->areas.size(); ++i) {
        const auto& r = shared_->realms[shared_->areas[i].owner[era_]];
        uint32_t id = 255;
        for (const map::Realm* o : {static_cast<const map::Realm*>(&shared_->realms[r.holder[era_]]), static_cast<const map::Realm*>(&r)}) for (auto& k : world_->countries) if (k.name == o->name[0] || k.name == o->name[1]) id = k.id;
        c[2 * i] = c[2 * i] ? (c[2 * i] & 0xffffff) | id << 24 : 0, c[2 * i + 1] = c[2 * i + 1] ? (c[2 * i + 1] & 0xffffff) | uint32_t(holder(uint16_t(i)) != shared_->areas[i].owner[era_]) << 24 : 0;       // the second whether somebody else stands there
    }
    c[0] = c[1] = 0;
    gpu_->write(areas_, 0, c.data(), c.size() * 4);
}

// Borders between lands of different owners, those of the chart from the chart; and the rivers.
void Globe::lines() {
    namespace b = map::ball;
    struct Way { std::vector<b::Dir> at; uint32_t kind; };
    std::vector<Way> ways;
    auto inside = [](double lon, double lat) { return b::charted(lon, lat); };
    auto walk = [&](const map::Globe::Line& l, uint32_t kind, bool all) {
        ways.push_back({{}, kind});
        for (uint32_t i = 0; i < l.count; ++i) {
            const double lon = shared_->points[2 * (l.first + i)] * 1e-6, lat = shared_->points[2 * (l.first + i) + 1] * 1e-6;
            if (all || !inside(lon, lat)) ways.back().at.push_back(b::at(lon, lat));
            else if (!ways.back().at.empty()) ways.back().at.push_back(b::at(lon, lat)), ways.push_back({{}, kind});
        }
    };
    const uint16_t japan = shared_->realm("JP");
    for (auto& l : shared_->borders) {
        const auto &one = shared_->areas[l.one], &other = shared_->areas[l.other];
        const uint16_t here = holder(l.one), there = holder(l.other);
        if (one.owner[era_] == other.owner[era_] && here == there) continue;
        const bool same = one.owner[era_] && other.owner[era_] && shared_->realms[one.owner[era_]].holder[era_] == shared_->realms[other.owner[era_]].holder[era_] && here != japan && there != japan;
        walk(l, same, false);
    }
    for (auto& l : shared_->rivers) walk(l, 2u + l.one, true);
    world_->borders([&](double x0, double y0, double x1, double y1) { ways.push_back({{b::fromChart(x0, y0), b::fromChart(x1, y1)}, 0}); });

    std::vector<Piece> all;
    for (int coarse = 0; coarse < 2; ++coarse) {
        std::vector<std::vector<Piece>> of(size_t(kWide * kHigh * kKinds));
        auto put = [&](b::Dir p, b::Dir q, uint32_t kind) {
            double lon, lat;
            b::lonLat(b::unit(p + q), lon, lat);
            const int x = std::clamp(int((lon + 180) / 20), 0, kWide - 1), y = std::clamp(int((lat + 90) / 20), 0, kHigh - 1);
            of[size_t((y * kWide + x) * kKinds) + std::min(kind, uint32_t(kKinds - 1))].push_back({{float(p.x), float(p.y), float(p.z)}, {float(q.x), float(q.y), float(q.z)}, kind});
        };
        std::vector<std::pair<size_t, size_t>> open;
        for (auto& w : ways) {
            if (w.at.size() < 2 || (coarse && w.kind > 5)) continue;
            if (!coarse) { for (size_t i = 1; i < w.at.size(); ++i) put(w.at[i - 1], w.at[i], w.kind); continue; }
            // Douglas and Peucker: only the corners that stand out by more than eight kilometres.
            for (open.assign(1, {0, w.at.size() - 1}); !open.empty();) {
                const auto [i, k] = open.back();
                open.pop_back();
                const b::Dir d = w.at[k] - w.at[i];
                const double len = b::dot(d, d);
                double most = 0;
                size_t at = i;
                for (size_t m = i + 1; m < k; ++m) {
                    const b::Dir v = w.at[m] - w.at[i], o = v - d * (len > 0 ? std::clamp(b::dot(v, d) / len, 0.0, 1.0) : 0.0);
                    if (const double q = b::dot(o, o); q > most) most = q, at = m;
                }
                if (most > (8000 / b::kR) * (8000 / b::kR)) open.push_back({i, at}), open.push_back({at, k});
                else put(w.at[i], w.at[k], w.kind);
            }
        }
        auto& squares = squares_[coarse];
        squares.assign(size_t(kWide * kHigh), {});
        for (size_t s = 0; s < squares.size(); ++s) {
            squares[s].mid = b::at(double(s % kWide) * 20 - 170, double(s / kWide) * 20 - 80);
            for (size_t k = 0; k < size_t(kKinds); ++k) squares[s].from[k] = uint32_t(all.size()), all.insert(all.end(), of[s * kKinds + k].begin(), of[s * kKinds + k].end());
            squares[s].from[kKinds] = uint32_t(all.size());
        }
    }
    if (pieces_) gpu_->destroy(pieces_);
    pieces_ = gpu_->buffer(std::max<size_t>(all.size(), 1) * sizeof(Piece));
    gpu_->write(pieces_, 0, all.data(), all.size() * sizeof(Piece));
}

// The colours of the land in a month, 1 to 13 as Terrain::season: those of shaders/terrain.frag, far from the ground.
void Globe::inks(float month) {
    using V = Vec3;
    auto step = [](float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); };
    auto mix = [](V a, V b, float k) { return V{a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k}; };
    for (int half = 0; half < 2; ++half) {
        float m = month + 6 * float(half);
        if (m >= 13) m -= 12;
        const float dead = std::clamp(1 - step(3.6f, 5.0f, m) + step(10.5f, 12.0f, m), 0.0f, 1.0f), fresh = step(4.3f, 5.2f, m) * (1 - step(6.0f, 7.3f, m));
        const float leaves = m < 7 ? step(4.3f, 5.3f, m) : 1 - step(10.6f, 11.5f, m), turned = step(9.6f, 10.7f, m);
        const float gold = step(6.4f, 7.4f, m) * (1 - step(10.0f, 11.0f, m)), sprout = step(3.8f, 5.0f, m) * (1 - gold);
        const V leafy = mix({0.24f, 0.215f, 0.185f}, mix({0.25f, 0.31f, 0.14f}, {0.39f, 0.275f, 0.115f}, turned * 0.75f), leaves), bare = mix({0.44f, 0.38f, 0.27f}, {0.42f, 0.45f, 0.22f}, std::max(sprout, 0.25f));
        const V ink[10] = {mix(mix({0.425f, 0.450f, 0.235f}, {0.45f, 0.42f, 0.28f}, dead * 0.75f), {0.36f, 0.47f, 0.17f}, fresh * 0.6f),        // grass
            mix({0.560f, 0.505f, 0.320f}, {0.42f, 0.45f, 0.24f}, dead * 0.75f), {0.36f, 0.44f, 0.18f}, {0.46f, 0.44f, 0.31f},                      // in dry land, in the rain forest's, on high mountains
            leafy, {0.175f, 0.245f, 0.140f}, {0.165f, 0.265f, 0.115f},                                                                             // woods: leaves, needles, rain forest
            mix(bare, {0.545f, 0.495f, 0.310f}, gold), mix(bare, {0.600f, 0.515f, 0.345f}, gold), {0.485f, 0.465f, 0.430f}};                      // corn, corn in dry land, rock
        for (int k = 0; k < 10; ++k) {
            float* o = now_.ink[half * 10 + k];
            const float thin = k >= 4 && k <= 6 ? 0.95f : 1;
            o[0] = std::pow(ink[k].x, 2.2f) * thin, o[1] = std::pow(ink[k].y, 2.2f) * thin, o[2] = std::pow(ink[k].z, 2.2f) * thin, o[3] = 0;
        }
    }
}

void Globe::prepare(const Camera& cam, float w, float h, float month, float wash, bool special) {
    if (!there_) return;
    std::vector<Come> take;
    {
        std::lock_guard l(mutex_);
        for (size_t bytes = 0; !come_.empty() && bytes < (ready_ ? 3u << 20 : 24u << 20);) bytes += come_.front().bytes.size(), take.push_back(std::move(come_.front())), come_.pop_front();
    }
    wake_.notify_all();
    for (auto& t : take) {
        const auto& c = shared_->chunks[t.chunk];
        const auto& p = shared_->pictures[c.picture];
        int k = 0;
        while (p.name != kNames[k]) ++k;
        const uint32_t wide = p.width >> c.level, high = p.height >> c.level;
        if (p.layers > 1) for (uint32_t l = 0; l < c.rows / high; ++l) gpu_->write(pictures_[k], {.layer = c.row / high + l, .width = wide, .height = high}, t.bytes.data() + size_t(l) * high * wide * p.channels, uint64_t(high) * wide * p.channels);
        else gpu_->write(pictures_[k], {.mip = c.level - uint32_t(skip_[k]), .y = c.row, .width = wide, .height = c.rows}, t.bytes.data(), t.bytes.size());
        if (k == 4) {
            if (shared_->area.empty()) shared_->area.resize(size_t(p.width) * p.height * p.channels);
            std::memcpy(shared_->area.data() + size_t(c.row) * wide * p.channels, t.bytes.data(), t.bytes.size());
        }
        if (k == 1 && wide == 2048) {
            if (shared_->shore.empty()) shared_->shore.resize(size_t(wide) * high);
            std::memcpy(shared_->shore.data() + size_t(c.row) * wide, t.bytes.data(), t.bytes.size());
        }
        auto& rows = rows_[size_t(k)];
        rows[c.level] += c.rows;
        for (int& l = least_[size_t(k)]; l > 0 && rows[size_t(l - 1)] >= p.layers * (p.height >> (l - 1));) --l;
        ++done_;
    }
    ready_ = true;
    for (int k = 0; k < 6; ++k) ready_ = ready_ && least_[size_t(k)] <= (k < 4 ? 3 : 0);       // whose land it is, whole; the rest may still be coarse
    if (!ready_) return;
    if (seen_ != world_->ownerChanges()) seen_ = world_->ownerChanges(), lines();

    inks(month);
    const Bend b(cam);
    auto four = [](float* o, map::ball::Dir d, double w_) { o[0] = float(d.x), o[1] = float(d.y), o[2] = float(d.z), o[3] = float(w_); };
    four(now_.c, b.c, b.x - map::east(b.chart)), four(now_.e, b.e, b.y), four(now_.n, b.n, b.flat);
    for (int i = 0; i < 2; ++i) now_.turn[i] = float(b.turn[i]), now_.turn[2 + i] = float(b.lean[i]);
    for (int i = 0; i < 3; ++i) now_.eye[i] = float(b.eye[i]);
    now_.eye[3] = float(std::clamp(cam.dist * 0.02 / map::ball::kR, 1e-6, 0.05));
    for (int k = 0; k < 4; ++k) now_.least[k] = float(std::max(0, least_[size_t(k)] - skip_[k]));
    now_.look[0] = wash, now_.look[1] = month, now_.look[2] = float(cam.dist * Camera::pixel(h)), now_.look[3] = special;
    // To the horizon of the ball; over flat land as far as the corners of the picture, or to where the haze has swallowed it.
    reach_ = b.flat < 1 ? std::acos(map::ball::kR / (map::ball::kR + std::max(b.eye[2], 0.0))) + 0.3 * b.flat : cam.pitch() > 1.2 ? cam.dist * 0.45 * std::hypot(1.0, double(w) / h) / map::ball::kR : (cam.dist * 90 + 100000) / map::ball::kR;
}

void Globe::draw(const Buffer& countries) {
    if (!ready_) return;
    auto s = gpu_->alloc<Ball>(1);
    *s.map = now_;
    gpu_->use(now_.n[3] >= 1 ? plane_ : ball_, {&s.buffer, &countries, &areas_}, {set_});
    gpu_->constants(s.first);
    gpu_->indices(index_);
    gpu_->drawIndexed(indexCount_);
    // Rivers as far as they are still to be seen: as in shaders/globe_line.vert.
    int kinds = 2;
    while (kinds < kKinds && 26000.0f * std::exp2(-0.85f * float(kinds - 2)) > now_.look[2]) ++kinds;
    gpu_->use(line_, {&s.buffer, &pieces_});
    gpu_->constants(s.first);
    const map::ball::Dir c{now_.c[0], now_.c[1], now_.c[2]};
    const double least = reach_ + 0.26 < 3.1 ? std::cos(reach_ + 0.26) : -1;        // half a square's diagonal is 15 degrees
    for (auto& q : squares_[now_.look[2] > 4200]) if (q.from[kinds] > q.from[0] && map::ball::dot(q.mid, c) > least) gpu_->draw(6, q.from[kinds] - q.from[0], 0, q.from[0]);
}

}  // namespace render
