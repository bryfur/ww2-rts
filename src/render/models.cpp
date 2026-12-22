#include "models.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <thread>
#include "models_vert.h"
#include "models_frag.h"
#include "models_cut_frag.h"
#include "models_shade_frag.h"
#include "models_contact_vert.h"
#include "models_things_vert.h"
#include "models_contact_frag.h"

namespace render {
namespace {
struct Shape { float lo[3], ext[3]; uint32_t kind, part, bones, pose; float foot[6]; };        // matches Shape in shaders/models.glsl; bones 0: made of parts
const float kPixel1080 = 2 * std::tan(float(Camera::kFov) / 2) / 1080;
}  // namespace

bool Models::init(Gpu& gpu, const std::string& file, Textures land, Format colour, Format depth, int samples, int skip, std::string& error) {
    if (!gpu.bc7) return error = "this graphics card cannot read the textures of the models (BC7): the simple shapes stay", false;
    if (!pack_.open(file, error)) return false;
    if (pack_.pages > gpu.mostLayers) return error = "this graphics card cannot take that many pages of textures: the simple shapes stay", pack_.close(), false;
    skip = std::clamp(skip, 0, int(pack_.mips) - 1);
    gpu_ = &gpu;
    const uint32_t side = pack_.side >> skip, mips = pack_.mips - uint32_t(skip);
    base_ = gpu.image({.width = side, .height = side, .layers = pack_.pages, .mips = mips, .format = Format::Bc7S, .array = true});
    surface_ = gpu.image({.width = side, .height = side, .layers = pack_.pages, .mips = mips, .format = Format::Bc7, .array = true});

    std::vector<Shape> shapes;
    for (auto& m : pack_.models) {
        Shape s{{m.lo[0], m.lo[1], m.lo[2]}, {m.ext[0], m.ext[1], m.ext[2]}, m.kind, m.part, 0, 0, {m.foot[0], m.foot[1], m.foot[2], m.foot[3], m.foot[4], m.foot[5]}};
        if (m.skeleton != 0xffff) s.bones = pack_.skeletons[m.skeleton].bones, s.pose = pack_.skeletons[m.skeleton].pose;
        shapes.push_back(s);
    }
    std::atomic<bool> good = true;
    auto table = [&](const void* data, size_t bytes) { Buffer b = gpu.buffer(std::max<size_t>(bytes, 16)); gpu.write(b, 0, data, bytes); return b; };
    auto large = [&](Pack::Large l) {
        std::vector<uint8_t> own((pack_.size(l) + 3) / 4 * 4);
        good = good && (own.empty() || pack_.read(l, 0, own.data()));
        return table(own.data(), own.size());
    };
    vertices_ = large(Pack::Vertices), indices_ = large(Pack::Indices), poses_ = large(Pack::Poses);
    shapes_ = table(shapes.data(), shapes.size() * sizeof(Shape)), levels_ = table(pack_.levels.data(), pack_.levels.size() * sizeof(Pack::Level)), parts_ = table(pack_.parts.data(), pack_.parts.size() * sizeof(Pack::Part));

    // The pages, a few at a time, by several threads.
    const uint64_t room = pack_.pageBytes();
    const uint32_t both = pack_.pages * 2, some = std::min(both, 16u);
    std::vector<uint8_t> pages(room * some);
    for (uint32_t from = 0; from < both && good; from += some) {
        const uint32_t n = std::min(some, both - from);
        std::atomic<uint32_t> next = 0;
        auto work = [&] { for (uint32_t k; (k = next++) < n;) if (!pack_.read((from + k) & 1 ? Pack::Surface : Pack::Base, (from + k) / 2, pages.data() + room * k)) good = false; };
        std::vector<std::thread> crew;
        for (uint32_t i = 1; i < std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u); ++i) crew.emplace_back(work);
        work();
        for (auto& t : crew) t.join();
        for (uint32_t k = 0; k < n && good; ++k) {
            const uint8_t* at = pages.data() + room * k;
            for (uint32_t m = 0; m < pack_.mips; ++m) {
                const uint32_t w = pack_.side >> m;
                if (int(m) >= skip) gpu.write((from + k) & 1 ? surface_ : base_, {.layer = (from + k) / 2, .mip = m - uint32_t(skip), .width = w, .height = w}, at, uint64_t(w) * w);
                at += uint64_t(w) * w;
            }
        }
    }
    if (!good) { error = file + ": damaged", shutdown(); return false; }

    set_ = gpu.textures({&base_, &surface_});
    PipelineInfo p{.vert = models_vert, .frag = models_frag, .buffers = 6, .textures = {land, set_}, .colour = colour, .depth = depth, .samples = samples};
    solid_ = gpu.pipeline(p);
    p.frag = models_cut_frag;
    cut_ = gpu.pipeline(p);
    PipelineInfo g = p;
    g.vert = models_contact_vert, g.frag = models_contact_frag, g.write = false, g.blend = true;
    contact_ = gpu.pipeline(g);
    PipelineInfo d{.vert = models_vert, .buffers = 6, .textures = {{}, set_}, .depth = Format::Depth, .compare = Compare::Less, .bias = 1.5f};
    solidShadow_ = gpu.pipeline(d);
    d.frag = models_shade_frag;
    cutShadow_ = gpu.pipeline(d);
    p.vert = d.vert = models_things_vert;
    thing_[0][1] = gpu.pipeline(p), thing_[1][1] = gpu.pipeline(d);
    p.frag = models_frag, d.frag = {};
    thing_[0][0] = gpu.pipeline(p), thing_[1][0] = gpu.pipeline(d);
    count_.resize(pack_.models.size() * 4);
    return true;
}

void Models::shutdown() {
    if (!gpu_) return;
    for (auto* b : {&vertices_, &indices_, &shapes_, &levels_, &parts_, &poses_}) gpu_->destroy(*b);
    for (auto* i : {&base_, &surface_}) gpu_->destroy(*i);
    for (auto* p : {&solid_, &cut_, &solidShadow_, &cutShadow_, &contact_, &thing_[0][0], &thing_[0][1], &thing_[1][0], &thing_[1][1]}) gpu_->destroy(*p);
    gpu_->destroy(set_);
    gpu_ = nullptr;
    list_.clear(), key_.clear(), count_.clear(), batches_.clear(), pack_.close();
}

uint32_t Models::step(int clip, float phase) const {
    if (clip < 0) return 0;
    const Pack::Clip& c = pack_.clips[size_t(clip)];
    const float f = c.loop ? (phase - std::floor(phase)) * float(c.count) : std::clamp(phase, 0.0f, 1.0f) * float(c.count - 1);
    const uint32_t a = std::min(uint32_t(f), c.count - 1), b = c.loop ? (a + 1) % c.count : std::min(a + 1, c.count - 1);
    return (c.first + a) | (c.first + b) << 12 | uint32_t(std::clamp(f - float(a), 0.0f, 1.0f) * 255) << 24;
}

void Models::begin(float pixel) {
    list_.clear(), key_.clear(), batches_.clear(), stats = {};
    std::fill(count_.begin(), count_.end(), 0u);
    far_ = pixel / kPixel1080 / fine;
}
void Models::add(const Instance& i, float dist) {
    const Pack::Model& m = pack_.models[i.model];
    const float d = dist * far_ / std::max(i.scale, 0.05f);
    const uint32_t level = std::min(uint32_t(d > kReach[0]) + uint32_t(d > kReach[1]) + uint32_t(d > kReach[2]), m.levels - 1u), key = i.model * 4 + level;
    list_.push_back(i), key_.push_back(key), ++count_[key];
}
void Models::end() {
    if (list_.empty()) return;
    const auto s = gpu_->alloc<Instance>(list_.size());
    instances_ = s.buffer;
    std::vector<uint32_t> at(count_.size());
    uint32_t n = 0;
    for (size_t k = 0; k < count_.size(); ++k) {
        at[k] = n;
        if (count_[k]) {
            batches_.push_back({uint32_t(k / 4), uint32_t(k % 4), s.first + n, count_[k]});
            stats.triangles += int(pack_.levels[pack_.models[k / 4].level + k % 4].indices / 3 * count_[k]);
        }
        n += count_[k];
    }
    for (size_t i = 0; i < list_.size(); ++i) s.map[at[key_[i]]++] = list_[i];
    stats.things = int(list_.size()), stats.draws = int(batches_.size());
}

// The bindings of shaders/models.glsl. In the sun's pass `land` is empty: the shadow map may not be bound while it is drawn.
void Models::use(const Pipeline& p, const Buffer& instances, Textures land) const {
    gpu_->use(p, {&instances, &vertices_, &shapes_, &levels_, &parts_, &poses_}, {land, set_});
}

void Models::draw(Textures land, bool sun) {
    if (batches_.empty()) return;
    if (sun) land = {};
    gpu_->indices(indices_, true);
    struct { uint32_t level, sun; } push{0, sun};
    if (!sun) {                                                         // the ground first, dark under what stands on it
        use(contact_, instances_, land);
        gpu_->constants(push);
        for (const Batch& b : batches_) {
            const auto kind = pack_.models[b.model].kind;
            if (b.level < 2 && kind != Pack::Aircraft && kind != Pack::House && kind != Pack::Tree) gpu_->draw(6, b.count, 0, b.first);
        }
    }
    for (int holes = 0; holes < 2; ++holes) {
        bool bound = false;
        for (const Batch& b : batches_) {
            const Pack::Model& m = pack_.models[b.model];
            push.level = m.level + std::min(b.level + uint32_t(sun), m.levels - 1u);        // a shadow is taken from the next coarser level
            const Pack::Level& l = pack_.levels[push.level];
            const uint32_t count = holes ? l.indices - l.solid : l.solid;
            if (!count) continue;
            if (!bound) use(sun ? holes ? cutShadow_ : solidShadow_ : holes ? cut_ : solid_, instances_, land), bound = true;
            gpu_->constants(push);
            gpu_->drawIndexed(count, b.count, l.index + (holes ? l.solid : 0), l.vertex, b.first);
        }
    }
}

void Models::things(const ThingView& v, std::span<const ThingTile> tiles) {
    // Trees are many and thin, so they change sooner than houses.
    static constexpr float kTree[3] = {70, 220, 700}, kHouse[3] = {110, 350, 1200};
    constexpr int N = Planted::kSide;
    runs_.clear();
    for (size_t k = 0; k < tiles.size(); ++k) {
        const ThingTile& t = tiles[k];
        if (!t.plan || t.plan->groups.empty()) continue;
        const float cell = t.size / N, dz = std::max({t.z0, -t.z1, 0.0f});
        auto apart = [&](float x0, float y0, float s) { const float dx = std::max({x0, -x0 - s, 0.0f}), dy = std::max({y0, -y0 - s, 0.0f}); return std::sqrt(dx * dx + dy * dy + dz * dz); };
        // Beyond the last change of level a tile is one draw for each of its models; nearer it goes by squares.
        const bool whole = apart(t.x, t.y, t.size) * far_ > kHouse[2];
        float d[Planted::kSquares];
        if (!whole) for (uint32_t q = 0; q < uint32_t(Planted::kSquares); ++q) {
            uint32_t i, j;
            Planting::corner(q, i, j);
            const float x = t.x + float(i) * cell, y = t.y + float(j) * cell;
            d[q] = apart(x, y, cell);
            if (d[q] > v.farthest) { d[q] = -1; continue; }
            auto beyond = [&](const float* a, float by) { return a[0] * (a[0] > 0 ? x + cell + by : x - by) + a[1] * (a[1] > 0 ? y + cell + by : y - by) + a[2] * (a[2] > 0 ? t.z1 : t.z0) + a[3] < 0; };
            for (int p = 0; p < 5 && d[q] >= 0; ++p) if (beyond(v.planes[p], v.sun ? v.shadow : 15)) d[q] = -1;       // out of sight, and its shadow too
            for (int p = 0; v.sun && p < 4 && d[q] >= 0; ++p) if (beyond(v.light[p], 15)) d[q] = -1;
        }
        for (const Planted::Group& g : t.plan->groups) {
            const Pack::Model& m = pack_.models[g.model];
            if (whole) { runs_.push_back({uint32_t(k), g.model, m.levels - 1u, g.first, g.at[Planted::kSquares], g.fit}); continue; }
            const float* reach = m.kind == Pack::Tree ? kTree : kHouse;
            int open = -1;                                              // the level of the run being gathered
            uint32_t from = 0;
            auto close = [&](uint32_t to) { if (open >= 0 && g.at[to] > g.at[from]) runs_.push_back({uint32_t(k), g.model, uint32_t(open), g.first + g.at[from], uint32_t(g.at[to] - g.at[from]), g.fit}); };
            for (uint32_t q = 0; q < uint32_t(Planted::kSquares); ++q) {
                if (g.at[q + 1] == g.at[q]) continue;                   // nothing of it here: the run goes on
                int level = -1;
                if (d[q] >= 0) { const float e = d[q] * far_; level = int(e > reach[0]) + int(e > reach[1]) + int(e > reach[2]), level = std::min(level + (v.sun ? level && m.kind == Pack::Tree ? 2 : 1 : 0), int(m.levels) - 1); }
                if (level != open) close(q), open = level, from = q;
            }
            close(Planted::kSquares);
        }
    }
    if (runs_.empty()) return;
    gpu_->indices(indices_, true);
    struct { uint32_t level, sun; float x, y, size, fade, fit; uint32_t model; } push{0, v.sun, 0, 0, 0, 0, 1, 0};
    for (int holes = 0; holes < 2; ++holes) {
        bool bound = false;
        for (const Run& r : runs_) {
            const Pack::Level& l = pack_.levels[pack_.models[r.model].level + r.level];
            const uint32_t count = holes ? l.indices - l.solid : l.solid;
            if (!count) continue;
            if (!bound) use(thing_[v.sun][holes], v.things, v.sun ? Textures{} : v.land), bound = true;
            const ThingTile& t = tiles[r.tile];
            push.x = t.x, push.y = t.y, push.size = t.size, push.fade = t.fade, push.level = pack_.models[r.model].level + r.level, push.model = r.model, push.fit = r.fit;
            gpu_->constants(push);
            gpu_->drawIndexed(count, r.count, l.index + (holes ? l.solid : 0), l.vertex, t.first + r.first);
            stats.mapTriangles += int(count / 3 * r.count), ++stats.mapDraws;
        }
    }
}
}  // namespace render
