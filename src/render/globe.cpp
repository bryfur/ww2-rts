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

void Globe::start(const std::string& file) {
    if (std::getenv("WW2_NO_GLOBE")) return;
    there_ = map_.open(file);
    for (const char* n : kNames) there_ = there_ && std::any_of(map_.pictures.begin(), map_.pictures.end(), [&](auto& p) { return p.name == n; });
    Camera::world = there_;
}

void Globe::init(Gpu& gpu, const map::World& world, Format colour, Format depth, int samples, const Image& owners, const Image& noise) {
    gpu_ = &gpu, world_ = &world;
    auto of = [&](int k) { for (auto& p : map_.pictures) if (p.name == kNames[k]) return p; return map::Globe::Picture{kNames[k], 1, 1, k == 0 || k == 3 ? 4u : k == 4 ? 2u : 1u, 1, 1}; };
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
    // The same state has the same colour here and on the chart; its colonies are paler.
    for (auto& r : map_.realms) if (r.holder[1]) for (auto& c : world.countries) {
        const auto& top = map_.realms[r.holder[1]];
        if (c.name != top.name[0] && c.name != top.name[1]) continue;
        const uint32_t own = 0xff000000u | uint32_t(c.b) << 16 | uint32_t(c.g) << 8 | c.r;
        const bool itself = &top == &r;
        if (!itself && (r.kind[1] == "puppet" || r.kind[1] == "warlord" || r.kind[1] == "rebel")) break;
        r.colour = 0xff000000u;
        const int paper[3] = {214, 204, 180};
        for (int i = 0; i < 3; ++i) { const int v = int(own >> 8 * i & 255); r.colour |= uint32_t(itself ? v : v + (paper[i] - v) * 42 / 100) << 8 * i; }
        break;
    }
    colours();
    for (auto& c : map_.chunks) for (int k = 0; k < 6; ++k) if (map_.pictures[c.picture].name == kNames[k] && c.level >= uint32_t(skip_[k])) ++wanted_;
    thread_ = std::thread([this] { work(); });
}

void Globe::work() {
    for (uint32_t i = 0; i < map_.chunks.size() && !stop_; ++i) {
        const auto& c = map_.chunks[i];
        int k = 0;
        while (k < 6 && map_.pictures[c.picture].name != kNames[k]) ++k;
        if (k == 6 || c.level < uint32_t(skip_[k])) continue;
        map::later = map_.pictures[c.picture].width >> c.level > 2048;       // the fine ones are for whoever has time
        Come t{i, {}};
        if (!map_.read(c, t.bytes)) { fprintf(stderr, "world.globe is damaged\n"), lost_ = true; return; }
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
    era_ = era, map_.era = era, seen_ = ~0u;
    colours();
}

void Globe::colours() {
    std::vector<uint32_t> c(65536 * 2, 0);
    for (size_t i = 1; i < map_.areas.size(); ++i) {
        const auto& a = map_.areas[i];
        c[2 * i] = map_.realms[a.owner[era_]].colour, c[2 * i + 1] = map_.realms[a.holder[era_]].colour;
        // A government its occupier has set up wears his stripes all over; so does a land without a colour of its own.
        if (const auto& r = map_.realms[a.owner[era_]]; r.kind[era_] == "puppet" && r.under[era_]) c[2 * i + 1] = map_.realms[r.under[era_]].colour;
    }
    c[0] = c[1] = 0;
    gpu_->write(areas_, 0, c.data(), c.size() * 4);
}

// Borders between lands of different owners, those of the chart from the chart; then the rivers, the great ones first.
void Globe::lines() {
    namespace b = map::ball;
    std::vector<Piece> all;
    auto put = [&](b::Dir p, b::Dir q, uint32_t kind) { all.push_back({{float(p.x), float(p.y), float(p.z)}, {float(q.x), float(q.y), float(q.z)}, kind}); };
    auto inside = [](double lon, double lat) { return lon > -25 && lon < 60 && lat > 34 && lat < 72; };
    for (uint32_t kind = 0; kind < 2; ++kind) {
        for (auto& l : map_.borders) {
            const auto &one = map_.areas[l.one], &other = map_.areas[l.other];
            if (one.owner[era_] == other.owner[era_] && one.holder[era_] == other.holder[era_]) continue;
            const bool same = one.owner[era_] && other.owner[era_] && map_.realms[one.owner[era_]].holder[era_] == map_.realms[other.owner[era_]].holder[era_] && one.holder[era_] != map_.realm("JP") && other.holder[era_] != map_.realm("JP");
            if (same != (kind == 1)) continue;
            b::Dir last;
            for (uint32_t i = 0; i < l.count; ++i) {
                const double lon = map_.points[2 * (l.first + i)] * 1e-6, lat = map_.points[2 * (l.first + i) + 1] * 1e-6;
                const b::Dir p = b::at(lon, lat);
                if (i && !inside(lon, lat)) put(last, p, kind);
                last = p;
            }
        }
        if (!kind) world_->borders([&](double x0, double y0, double x1, double y1) { put(b::fromChart(x0, y0), b::fromChart(x1, y1), 0); });
    }
    rank_.assign(1, uint32_t(all.size()));
    for (uint16_t rank = 0; rank <= 7; ++rank) {
        for (auto& l : map_.rivers) if (l.one == rank) for (uint32_t i = 1; i < l.count; ++i) {
            const int32_t* q = &map_.points[2 * (l.first + i - 1)];
            put(b::at(q[0] * 1e-6, q[1] * 1e-6), b::at(q[2] * 1e-6, q[3] * 1e-6), 2u + rank);
        }
        rank_.push_back(uint32_t(all.size()));
    }
    if (pieces_) gpu_->destroy(pieces_);
    pieces_ = gpu_->buffer(std::max<size_t>(all.size(), 1) * sizeof(Piece));
    gpu_->write(pieces_, 0, all.data(), all.size() * sizeof(Piece));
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
        const auto& c = map_.chunks[t.chunk];
        const auto& p = map_.pictures[c.picture];
        int k = 0;
        while (p.name != kNames[k]) ++k;
        const uint32_t wide = p.width >> c.level, high = p.height >> c.level;
        if (p.layers > 1) for (uint32_t l = 0; l < c.rows / high; ++l) gpu_->write(pictures_[k], {.layer = c.row / high + l, .width = wide, .height = high}, t.bytes.data() + size_t(l) * high * wide * p.channels, uint64_t(high) * wide * p.channels);
        else gpu_->write(pictures_[k], {.mip = c.level - uint32_t(skip_[k]), .y = c.row, .width = wide, .height = c.rows}, t.bytes.data(), t.bytes.size());
        if (k == 4) {
            if (map_.area.empty()) map_.area.resize(size_t(p.width) * p.height * p.channels);
            std::memcpy(map_.area.data() + size_t(c.row) * wide * p.channels, t.bytes.data(), t.bytes.size());
        }
        auto& rows = rows_[size_t(k)];
        rows[c.level] += c.rows;
        for (int& l = least_[size_t(k)]; l > 0 && rows[size_t(l - 1)] >= p.layers * (p.height >> (l - 1));) --l;
        ++done_;
    }
    ready_ = true;
    for (int k = 0; k < 6; ++k) ready_ = ready_ && least_[size_t(k)] <= std::max(3, skip_[k]);
    if (!ready_) return;
    if (seen_ != world_->ownerChanges()) seen_ = world_->ownerChanges(), lines();

    const Bend b(cam);
    auto four = [](float* o, map::ball::Dir d, double w_) { o[0] = float(d.x), o[1] = float(d.y), o[2] = float(d.z), o[3] = float(w_); };
    four(now_.c, b.c, b.x), four(now_.e, b.e, b.y), four(now_.n, b.n, b.flat);
    for (int i = 0; i < 2; ++i) now_.turn[i] = float(b.turn[i]), now_.turn[2 + i] = float(b.lean[i]);
    for (int i = 0; i < 3; ++i) now_.eye[i] = float(b.eye[i]);
    now_.eye[3] = float(std::clamp(cam.dist * 0.02 / map::ball::kR, 1e-6, 0.05));
    for (int k = 0; k < 4; ++k) now_.least[k] = float(std::max(0, least_[size_t(k)] - skip_[k]));
    now_.look[0] = wash, now_.look[1] = month, now_.look[2] = float(cam.dist * Camera::pixel(h)), now_.look[3] = special;
    (void)w;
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
    size_t rank = 0;
    while (rank < 8 && 26000.0f * std::exp2(-0.85f * float(rank)) > now_.look[2]) ++rank;
    gpu_->use(line_, {&s.buffer, &pieces_});
    gpu_->constants(s.first);
    gpu_->draw(6, rank_[rank]);
}

}  // namespace render
