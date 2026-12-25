#include "terrain.hpp"
#include "shapes.hpp"
#include <algorithm>
#include <cstring>
#include "terrain_vert.h"
#include "terrain_dug_vert.h"
#include "terrain_dug_shadow.h"
#include "terrain_frag.h"
#include "terrain_close_frag.h"
#include "terrain_mid_frag.h"
#include "terrain_far_frag.h"
#include "asia_frag.h"
#include "asia_close_frag.h"
#include "asia_mid_frag.h"
#include "asia_far_frag.h"
#include "things_vert.h"
#include "things_frag.h"
#include "full_vert.h"
#include "sky_frag.h"
#include "rain_frag.h"
#include "terrain_shadow.h"
#include "things_shadow.h"
using namespace map;

namespace {
constexpr int kGrid = 64;                       // squares along a tile
constexpr uint32_t kMesh = uint32_t(kGrid + 2) * (kGrid + 2) * 6;        // indices of a tile with its skirt
constexpr uint64_t onChart(int chart) { return uint64_t(chart) << 56; }        // a tile's key, above its level
void square(std::vector<uint32_t>& idx, int x, int y, int W) { const auto a = uint32_t(y * W + x), w = uint32_t(W); for (uint32_t i : {a, a + 1, a + w, a + 1, a + w + 1, a + w}) idx.push_back(i); }
}  // namespace

void Terrain::init(Gpu& gpu, World& world, Format colour, Format depth, int samples) {
    gpu_ = &gpu, world_ = &world, chart_ = world.chart, worlds_[chart_] = std::shared_ptr<World>(&world, [](World*) {});
    bridges_.init(gpu, worlds_[chart_]);
    // Fewer places for tiles on a card that takes fewer layers: they are read again more often when the camera turns back.
    slots_.resize(size_t(std::min<uint32_t>(kSlots, gpu.mostLayers)));
    auto layered = [&](uint32_t side, Format f) { return gpu.image({.width = side, .height = side, .layers = uint32_t(slots_.size()), .format = f, .array = true}); };
    auto square = [&](uint32_t side, Format f, uint32_t mips = 1) { return gpu.image({.width = side, .height = side, .mips = mips, .format = f}); };
    heights_ = layered(kHeightN, Format::R16), covers_ = layered(kCoverN, Format::RG8U), lines_ = layered(kCoverN, Format::RGBA8), marks_ = layered(kCoverN, Format::RG8U);
    skies_ = square(Weather::kSide, Format::RGBA8);
    things_ = gpu.buffer(uint64_t(kThingSlots) * kThingMax * sizeof(Thing));

    std::vector<ShapeVertex> shapes;
    makeShapes(shapes, mesh_);

    std::vector<uint32_t> idx;
    const int W = kGrid + 3;
    for (int b = 0; b < kBlocks * kBlocks; ++b) {           // the skirt goes with the blocks beside it
        block_[b] = uint32_t(idx.size());
        for (int y = 0; y + 1 < W; ++y) for (int x = 0; x + 1 < W; ++x)
            if (std::clamp(y - 1, 0, kGrid - 1) / (kGrid / kBlocks) == b / kBlocks && std::clamp(x - 1, 0, kGrid - 1) / (kGrid / kBlocks) == b % kBlocks) ::square(idx, x, y, W);
    }
    block_[kBlocks * kBlocks] = uint32_t(idx.size());
    indexCount_ = uint32_t(idx.size());
    // And coarser: every second, fourth and eighth corner of the same mesh, for land as smooth as that (Slot::off).
    wholes_[0] = {0, indexCount_};
    for (int k = 1; k < kCoarse; ++k) {
        std::vector<uint32_t> at{0};
        for (int i = 0; i <= kGrid; i += 1 << k) at.push_back(uint32_t(i + 1));
        at.push_back(uint32_t(W - 1));
        wholes_[k].first = uint32_t(idx.size());
        for (size_t y = 0; y + 1 < at.size(); ++y) for (size_t x = 0; x + 1 < at.size(); ++x) {
            const uint32_t a = at[y] * uint32_t(W) + at[x], e = at[y] * uint32_t(W) + at[x + 1], n = at[y + 1] * uint32_t(W) + at[x], z = at[y + 1] * uint32_t(W) + at[x + 1];
            for (uint32_t i : {a, e, n, e, z, n}) idx.push_back(i);
        }
        wholes_[k].count = uint32_t(idx.size()) - wholes_[k].first;
    }
    std::vector<uint32_t> pieces;
    for (int k = 0; k < 4; ++k) {
        pieceFirst_[k] = uint32_t(pieces.size());
        for (int y = 0; y < kPieces[k] + 2; ++y) for (int x = 0; x < kPieces[k] + 2; ++x) ::square(pieces, x, y, kPieces[k] + 3);
        pieceCount_[k] = uint32_t(pieces.size()) - pieceFirst_[k];
    }
    earth.init(gpu.small ? 512 : 1024);

    // Noise for the ground: 256 random knots a side, four texels to a knot, smoothly joined.
    constexpr int NK = 256, NS = NK * 4, NM = 11;
    std::vector<uint8_t> noise(size_t(NS) * NS);
    std::vector<float> knots(size_t(NK) * NK);
    uint32_t seed = 1;
    for (float& k : knots) seed = seed * 1664525u + 1013904223u, k = float(seed >> 8) / 16777216.0f;
    for (int y = 0; y < NS; ++y) for (int x = 0; x < NS; ++x) {
        float u = (float(x % 4) + 0.5f) / 4, v = (float(y % 4) + 0.5f) / 4;
        u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
        int i = x / 4, j = y / 4, i1 = (i + 1) % NK, j1 = (j + 1) % NK;
        float a = knots[size_t(j * NK + i)] * (1 - u) + knots[size_t(j * NK + i1)] * u, b = knots[size_t(j1 * NK + i)] * (1 - u) + knots[size_t(j1 * NK + i1)] * u;
        noise[size_t(y) * NS + size_t(x)] = uint8_t((a * (1 - v) + b * v) * 255);
    }
    std::vector<size_t> mipAt{0};
    for (int m = 1, n = NS / 2; m < NM; ++m, n /= 2) {
        size_t from = mipAt.back();
        mipAt.push_back(noise.size());
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
            auto at = [&](int i, int j) { return int(noise[from + size_t(j) * size_t(2 * n) + size_t(i)]); };
            noise.push_back(uint8_t((at(2 * x, 2 * y) + at(2 * x + 1, 2 * y) + at(2 * x, 2 * y + 1) + at(2 * x + 1, 2 * y + 1) + 2) / 4));
        }
    }
    noise_ = square(NS, Format::R8, NM);
    shadow_ = gpu.image({.width = kShadow, .height = kShadow, .format = Format::Depth, .target = true});

    // Everything that never changes.
    const size_t vb = shapes.size() * sizeof(ShapeVertex), ib = idx.size() * 4;
    meshes_ = gpu.buffer(vb), index_ = gpu.buffer(ib);
    gpu.write(meshes_, 0, shapes.data(), vb), gpu.write(index_, 0, idx.data(), ib);
    auto fill = [&](const Image& i, const void* data, uint32_t mip = 0) { const uint32_t n = i.width >> mip; gpu.write(i, {.mip = mip, .width = n, .height = n}, data, uint64_t(n) * n * bytesOf(i.format)); };
    pieceIndex_ = gpu.buffer(pieces.size() * 4), cutIndex_ = gpu.buffer(uint64_t(kCuts) * kMesh * 4);
    gpu.write(pieceIndex_, 0, pieces.data(), pieces.size() * 4);
    {
        const auto n = uint32_t(earth.side());
        digs_ = gpu.image({.width = n, .height = n, .layers = physics::Earth::kLevels, .format = Format::R16, .array = true}), soils_ = gpu.image({.width = n, .height = n, .layers = physics::Earth::kLevels, .format = Format::RGBA8, .array = true});
    }
    fill(skies_, std::vector<uint8_t>(4 * Weather::kSide * Weather::kSide).data());
    for (uint32_t m = 0; m < NM; ++m) fill(noise_, noise.data() + mipAt[m], m);

    sheet(world);
    globe.init(gpu, world, colour, depth, samples, sheets_[chart_].owners, noise_);
    colour_ = colour, depth_ = depth, samples_ = samples, grounds(chart_);
    PipelineInfo p{.vert = things_vert, .frag = things_frag, .buffers = 2, .textures = {land()}, .colour = colour, .depth = depth, .samples = samples};
    thing_ = gpu.pipeline(p);
    p.vert = full_vert, p.frag = sky_frag, p.buffers = 0, p.write = false, p.compare = Compare::Equal;   // only where nothing was drawn
    sky_ = gpu.pipeline(p);
    p.frag = rain_frag, p.blend = true, p.compare = Compare::Always;
    rain_ = gpu.pipeline(p);
    sunless_ = gpu.textures({&heights_, &digs_});
    PipelineInfo d{.vert = terrain_shadow, .buffers = 2, .textures = {sunless_}, .depth = Format::Depth, .compare = Compare::Less, .bias = 1.5f};
    groundShadow_ = gpu.pipeline(d);
    d.vert = terrain_dug_shadow, d.buffers = 3;
    dugShadow_ = gpu.pipeline(d), d.buffers = 2;
    d.vert = things_shadow, d.textures[0] = {};
    thingShadow_ = gpu.pipeline(d);

    std::fill(std::begin(thingOwner_), std::end(thingOwner_), -1);
    int n = std::clamp(int(std::thread::hardware_concurrency()) / 2 - 1, 1, 6);
    for (int i = 0; i < n; ++i) workers_.emplace_back([this] { work(); });
}

// What a chart has of its own on the card: whose each kilometre is, the tints of the land, the colours of its countries.
// The ground's shader for one chart, cut to what can show at a distance: terrain_land.glsl.
void Terrain::grounds(int chart) {
    Ground& c = grounds_[chart ? 1 : 0];
    if (c.near) return;
    const bool rice = chart != 0;
    PipelineInfo p{.vert = terrain_vert, .frag = rice ? Shader(asia_close_frag) : Shader(terrain_close_frag), .buffers = 2, .textures = {land(), globe.near()}, .colour = colour_, .depth = depth_, .samples = samples_};
    c.near = gpu_->pipeline(p);
    p.vert = terrain_dug_vert, p.buffers = 3, c.nearDug = gpu_->pipeline(p);
    p.frag = rice ? Shader(asia_frag) : Shader(terrain_frag), c.dug = gpu_->pipeline(p);
    p.vert = terrain_vert, p.buffers = 2, c.ground[0] = gpu_->pipeline(p);
    p.blend = true, c.over[0] = c.over[1] = gpu_->pipeline(p);      // where the chart ends, and from high up: the globe is under it
    p.frag = rice ? Shader(asia_far_frag) : Shader(terrain_far_frag), c.over[2] = gpu_->pipeline(p);
    p.blend = false, c.ground[2] = gpu_->pipeline(p);
    p.frag = rice ? Shader(asia_mid_frag) : Shader(terrain_mid_frag), c.ground[1] = gpu_->pipeline(p);
}
void Terrain::sheet(World& world) {
    const int chart = world.chart;
    Sheet& s = sheets_[chart];
    const uint32_t side = std::max(1u, world.landSide);
    s.owners = gpu_->image({.width = world.ownerSide, .height = world.ownerSide, .format = Format::R8U}), s.lands = gpu_->image({.width = side, .height = side, .format = Format::RG8U}), s.countries = gpu_->buffer(256 * 16);
    std::vector<uint8_t> land(size_t(side) * side * 2, 0);
    for (size_t i = 0, n = world.land.size() / 2; i < n; ++i) land[2 * i] = world.land[i], land[2 * i + 1] = world.land[i + n];
    gpu_->write(s.owners, {.width = world.ownerSide, .height = world.ownerSide}, world.owner.data(), world.owner.size()), gpu_->write(s.lands, {.width = side, .height = side}, land.data(), land.size());
    s.set = gpu_->textures({&heights_, &covers_, &lines_, &s.owners, &noise_, &shadow_, &marks_, &s.lands, &skies_, &digs_, &soils_});       // as in shaders/land.glsl
    s.seen = world.ownerChanges();
    tables();
}

void Terrain::join(std::shared_ptr<World> world) {
    const int c = world->chart;
    { std::lock_guard l(mutex_); worlds_[c] = std::move(world); }
    if (chart_ == c) world_ = worlds_[c].get(), bridges_.on(worlds_[c]);
    if (sheets_[c].set) sheets_[c].seen = ~0u, tables();
}
void Terrain::plant(int chart, std::shared_ptr<const render::Planting> p) {
    std::lock_guard l(mutex_);
    if (!further_) further_ = std::move(p), planting_[chart] = further_.get();           // it stays: whoever reads tiles may be using it
}
void Terrain::turn(double x) {
    const int chart = map::chartOf(x);
    away_ = chart >= map::kCharts || !worlds_[chart];
    if (chart == chart_ || away_) return;
    chart_ = chart, world_ = worlds_[chart].get(), skyOf_ = nullptr;
    if (!sheets_[chart].set) sheet(*world_);
    grounds(chart);
    bridges_.on(worlds_[chart]);
}

void Terrain::own(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint8_t* cells, int chart) {
    if (!w || !h || !sheets_[chart].set) return;
    gpu_->write(sheets_[chart].owners, {.x = x, .y = y, .width = w, .height = h}, cells, uint64_t(w) * h);
}

void Terrain::lands(const std::vector<uint32_t>& colours) {
    if (colours == palette_) return;
    palette_ = colours, tables();
}
void Terrain::repaint() { tables(); }
void Terrain::blackout(const std::vector<uint8_t>& dark) {
    if (dark == dark_) return;
    dark_ = dark, tables();
}
void Terrain::tables() {
    for (int chart = 0; chart < map::kCharts; ++chart) if (worlds_[chart] && sheets_[chart].countries) {
        const World& w = *worlds_[chart];
        const bool known = !chart || w.numbered();                      // the war's numbers; else a further chart has its own
        float pal[256][4] = {};
        for (auto& c : w.countries) pal[c.id][0] = c.r / 255.0f, pal[c.id][1] = c.g / 255.0f, pal[c.id][2] = c.b / 255.0f;
        for (size_t i = 0; known && i < palette_.size() && i < 256; ++i) for (int k = 0; k < 3; ++k) pal[i][k] = float(palette_[i] >> 8 * k & 255) / 255.0f;
        for (size_t i = 0; i < 256; ++i) pal[i][3] = known && i < dark_.size() && dark_[i] ? 0.10f : 1.0f;
        gpu_->write(sheets_[chart].countries, 0, pal, sizeof pal);
    }
}

void Terrain::shutdown() {
    if (!gpu_) return;
    { std::lock_guard l(mutex_); stop_ = true; }
    wake_.notify_all();
    for (auto& t : workers_) t.join();
    workers_.clear();
    bridges_.shutdown(), globe.shutdown();
    for (auto* i : {&heights_, &covers_, &lines_, &marks_, &skies_, &noise_, &shadow_, &digs_, &soils_}) gpu_->destroy(*i);
    for (auto& s : sheets_) if (s.set) gpu_->destroy(s.set), gpu_->destroy(s.owners), gpu_->destroy(s.lands), gpu_->destroy(s.countries), s = {};
    for (auto* b : {&things_, &meshes_, &index_, &cutIndex_, &pieceIndex_}) gpu_->destroy(*b);
    for (auto& g : grounds_) { gpu_->destroy(g.near), gpu_->destroy(g.nearDug), gpu_->destroy(g.dug), gpu_->destroy(g.over[0]), gpu_->destroy(g.over[2]); for (auto& q : g.ground) gpu_->destroy(q); g = {}; }
    for (auto* q : {&thing_, &sky_, &rain_, &groundShadow_, &thingShadow_, &dugShadow_}) gpu_->destroy(*q);
    gpu_->destroy(sunless_);
    gpu_ = nullptr;
}

void Terrain::work() {
    for (;;) {
        uint64_t key;
        std::unique_ptr<Tile> t;
        std::shared_ptr<World> of;
        const render::Planting* sorts = nullptr;
        {
            std::unique_lock l(mutex_);
            wake_.wait(l, [&] { return stop_ || (!queue_.empty() && done_.size() < 48); });
            if (stop_) return;
            key = queue_.back().second, queue_.pop_back(), of = worlds_[key >> 56], sorts = planting_[key >> 56];
            busy_.push_back(key);
            if (!spare_.empty()) t = std::move(spare_.back()), spare_.pop_back();
        }
        if (!t) t = std::make_unique<Tile>();
        const auto level = int(key >> 48 & 255);
        const auto x = uint32_t(key & 0xffffff), y = uint32_t(key >> 24 & 0xffffff);
        const uint32_t made = of->changes(level, x, y);     // before it is read: what changes meanwhile makes it anew
        of->drawn(level, x, y, *t);
        render::Planted planted;
        if (sorts && !t->things.empty()) sorts->sort(*t, planted);
        std::lock_guard l(mutex_);
        done_.push_back({made, key, std::move(t), std::move(planted)});
        busy_.erase(std::find(busy_.begin(), busy_.end(), key));
    }
}

static bool rim(double x, double y) {                                   // where share() of shaders/globe.glsl is less than 1
    double lon, lat;
    map::ball::lonLat(map::ball::fromChart(x, y), lon, lat);
    return map::chartOf(x) ? map::ball::within(x, y, lon, lat) < map::ball::kFade : !map::ball::inner(lon, lat);
}
// Does the picture show land beyond the chart, or its fading rim?
bool Terrain::beyond(const Camera& cam, double aspect) {
    double x, y;
    for (double sx : {-1.0, 0.0, 1.0}) for (double sy : {-1.0, 0.0, 1.0}) {
        if (!cam.pick(sx, sy, aspect, x, y) || std::hypot(x - cam.x, y - cam.y) > cam.dist * 40 + 60000) {         // the sky, or land that far off
            double d[3];
            cam.ray(sx, sy, aspect, d);
            const double l = std::hypot(d[0], d[1]) + 1e-9, far = cam.dist * 40 + 60000;
            x = cam.x + d[0] / l * far, y = cam.y + d[1] / l * far;
        }
        if (rim(x, y)) return true;
    }
    return false;
}
bool Terrain::outside(float x0, float y0, float x1, float y1, float z0, float z1) const {
    for (auto& p : planes_)
        if (p[0] * (p[0] > 0 ? x1 : x0) + p[1] * (p[1] > 0 ? y1 : y0) + p[2] * (p[2] > 0 ? z1 : z0) + p[3] < 0) return true;
    return false;
}
float Terrain::distance(float x0, float y0, float x1, float y1, float z0, float z1) const {
    float dx = std::max({x0, -x1, 0.0f}), dy = std::max({y0, -y1, 0.0f}), dz = std::max({z0, -z1, 0.0f});
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void Terrain::want(int level, uint32_t x, uint32_t y, float dist) {
    wanted_.push_back({dist / float(tileSize(level)), onChart(chart_) | key(level, x, y)});
}

void Terrain::visit(int level, uint32_t x, uint32_t y, int parent) {
    int s = resident_.at(onChart(chart_) | key(level, x, y));
    Slot& t = slots_[size_t(s)];
    t.used = tick_;
    if (t.made != world_->changes(level, x, y)) want(level, x, y, 1e6f), ++pending_;        // everything else comes first
    const double size = tileSize(level);
    const auto x0 = float(world_->left + x * size - camX_), y0 = float(kY0 + y * size - camY_);
    const float x1 = x0 + float(size), y1 = y0 + float(size), ex = frame.exag;
    const float z0 = t.lo * ex - float(camZ_) - 20, z1 = t.hi * ex - float(camZ_) + 30;
    const float beside = level <= kThings ? 90.0f : 0.0f;       // what stands on it may be large: a monastery on its hill, a tower of a hundred metres
    if (outside(x0 - beside, y0 - beside, x1 + beside, y1 + beside, z0, z1 + beside)) return;
    const float dist = distance(x0, y0, x1, y1, z0, z1);
    const float fade = std::clamp(float((now_ - t.born) / 0.35), 0.0f, 1.0f);
    if (fade < 1) ++fading_;
    const bool town = level == kThings && parent >= 0 && slots_[size_t(parent)].town;
    if (level == kThings && t.things >= 0) thingDraws_.push_back({s, x0, y0, float(size), fade, dist, z0, z1, town ? houses_ : reach_[kThings]});

    if (level < kFinest && dist < (level + 1 == kThings && t.town ? houses_ : reach_[level + 1]) && !t.sea) {
        bool ready = true, need[4];
        for (uint32_t k = 0; k < 4; ++k) {
            uint32_t cx = x * 2 + (k & 1), cy = y * 2 + (k >> 1);
            const float h = float(size) / 2, u0 = x0 + (k & 1 ? h : 0), v0 = y0 + (k & 2 ? h : 0);
            need[k] = !outside(u0, v0, u0 + h, v0 + h, z0, z1);
            auto it = resident_.find(onChart(chart_) | key(level + 1, cx, cy));
            if (it != resident_.end() && slots_[size_t(it->second)].bare && slots_[size_t(it->second)].used + 3 <= tick_) slots_[size_t(it->second)] = Slot{}, resident_.erase(it), it = resident_.end();
            if (it != resident_.end()) { slots_[size_t(it->second)].used = tick_; continue; }
            float d = distance(u0, v0, u0 + h, v0 + h, z0, z1);
            want(level + 1, cx, cy, need[k] ? d : d + float(size) * 4);         // out of sight comes last
            if (need[k]) ready = false, ++pending_;
        }
        if (ready) {
            for (uint32_t k = 0; k < 4; ++k)
                if (need[k]) visit(level + 1, x * 2 + (k & 1), y * 2 + (k >> 1), s);
            return;
        }
    }
    Drawn d{};
    d.origin[0] = x0, d.origin[1] = y0, d.size = float(size), d.reach = town ? houses_ : reach_[level];
    d.world[0] = int32_t(world_->left + x * size), d.world[1] = int32_t(kY0 + y * size);
    d.layer = uint32_t(s), d.parent = uint32_t(parent < 0 ? s : parent);
    d.parentOffset[0] = 0.5f * float(x & 1), d.parentOffset[1] = 0.5f * float(y & 1);
    d.fade = fade, d.level = uint32_t(level);
    if (level > 7) if (const auto* c = world_->cityLook(world_->left + (x + 0.5) * size, kY0 + (y + 0.5) * size, size / 2); c && c->slate) d.roofs[0] = c->tile | c->share << 24, d.roofs[1] = c->slate, d.roofs[2] = c->wall, d.roofs[3] = 1;
    const float least = dist * frame.pixel;                         // the narrowest pixel in it, metres
    d.roofs[3] |= uint32_t(least > 20.1f ? 2 : least > 2.82f ? 1 : 0) << 1;
    // The mesh as coarse as the eye allows. The card works on pixels by fours, so those along the edges of a triangle are paid for twice; where the squares are eight pixels wide that is half of all.
    // The light comes from the heights' texture, whatever the mesh: what a coarser one changes is where on the screen a point lies, by kAstray at the worst place of a tile.
    const float aside = std::hypot(std::max(std::fabs(x0), std::fabs(x1)), std::max(std::fabs(y0), std::fabs(y1))), below = std::max(float(camZ_) - t.hi * ex, 1.0f);
    const float room = kAstray[level > kThings ? 0 : level == kThings ? 1 : 2] * std::max(dist, 1.0f) * frame.pixel * std::hypot(aside, below) / aside / ex;
    int k = 0;
    while (k + 1 < kCoarse && t.off[k] < room && size / kGrid * (2 << k) <= 520) ++k;
    // Land less steep than the sun stands high throws no shadow: it need not be drawn into the sun's map, where it would fill the whole sheet.
    const float low = frame.sun.z / std::max(std::hypot(frame.sun.x, frame.sun.y), 1e-3f);
    d.roofs[3] |= uint32_t(k) << 4 | uint32_t(std::max(t.steep, parent < 0 ? 0.0f : slots_[size_t(parent)].steep) * ex > 0.95f * low) << 8;
    drawn_.push_back(d);
}

void Terrain::upload(double time) {
    std::vector<Gone> take;
    {
        std::lock_guard l(mutex_);
        while (!done_.empty() && take.size() < 14) take.push_back(std::move(done_.front())), done_.pop_front();
    }
    stats.uploads = int(take.size());
    if (take.empty()) return;
    for (auto& g : take) {
        if (const auto it = resident_.find(g.key); it != resident_.end()) {     // here already: something on it has changed
            if (slots_[size_t(it->second)].made != g.made) fill(it->second, g);
            continue;
        }
        // The slot unused for longest; never one from this frame or the one still being drawn.
        int s = 0;
        for (int i = 1; i < int(slots_.size()); ++i) if (slots_[size_t(i)].used < slots_[size_t(s)].used) s = i;
        Slot& t = slots_[size_t(s)];
        if (t.used && t.used + 3 > tick_) break;
        if (t.key != ~0ull) resident_.erase(t.key);
        if (t.things >= 0) thingOwner_[t.things] = -1;
        t = Slot{};
        t.key = g.key, t.used = tick_, t.born = time;
        resident_[g.key] = s;
        fill(s, g);
    }
    std::lock_guard l(mutex_);
    for (auto& g : take) if (spare_.size() < 48) spare_.push_back(std::move(g.tile));
    wake_.notify_all();
}

void Terrain::fill(int s, Gone& g) {
    Slot& t = slots_[size_t(s)];
    size_t built = 0;
    if (int(g.key >> 48 & 255) == kThings - 1) for (size_t i = 0; i < std::size(g.tile->cover); i += 2) built += plain(g.tile->cover[i] & 15) == Built;
    t.town = built * 12 > std::size(g.tile->cover) / 2;
    t.made = g.made, t.sea = g.tile->sea, t.lo = g.tile->lo, t.hi = g.tile->hi;
    for (int y = 0; y < kSide; ++y) for (int x = 0; x < kSide; ++x)
        t.ground[y * kSide + x] = g.tile->height[(y * 4 + 1) * kHeightN + x * 4 + 1] * kHeightScale + kHeightBase;
    // How far the land leaves a mesh of every second, fourth or eighth corner.
    for (int k = 1; k < kCoarse; ++k) {
        const int n = 1 << k;
        float most = 0;
        for (int y = 0; y < kGrid; y += n) for (int x = 0; x < kGrid; x += n) {
            const float *c = t.ground + y * kSide + x, a = c[0], e = c[n], w = c[n * kSide], z = c[n * kSide + n];
            for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) {
                const float p = float(i) / float(n), q = float(j) / float(n);
                most = std::max(most, std::fabs(c[j * kSide + i] - (i + j <= n ? a + (e - a) * p + (w - a) * q : z + (w - z) * (1 - p) + (e - z) * (1 - q))));
            }
        }
        t.off[k - 1] = most;
    }
    t.steep = 0;
    for (int y = 0; y < kGrid; ++y) for (int x = 0; x < kGrid; ++x) {
        const float *c = t.ground + y * kSide + x, a = c[0], e = c[1], w = c[kSide], z = c[kSide + 1];
        t.steep = std::max({t.steep, std::hypot(e - a, w - a), std::hypot(z - w, z - e)});
    }
    t.steep *= float(kGrid / tileSize(int(g.key >> 48 & 255)));
    auto copy = [&](const Image& im, const void* p, size_t bytes, uint32_t side) { gpu_->write(im, {.layer = uint32_t(s), .width = side, .height = side}, p, bytes); };
    copy(heights_, g.tile->height, sizeof g.tile->height, kHeightN);
    copy(covers_, g.tile->cover, sizeof g.tile->cover, kCoverN);
    copy(lines_, g.tile->lines, sizeof g.tile->lines, kCoverN);
    copy(marks_, g.tile->marks, sizeof g.tile->marks, kCoverN);
    if (g.tile->things.empty()) std::fill(std::begin(t.count), std::end(t.count), 0u), t.planted = {};
    else {
        int f = t.things;
        for (int i = 0; t.things < 0 && i < kThingSlots; ++i) {
            if (thingOwner_[i] < 0) { f = i; break; }
            uint64_t u = slots_[size_t(thingOwner_[i])].used;
            if (u + 3 <= tick_ && (f < 0 || u < slots_[size_t(thingOwner_[f])].used)) f = i;
        }
        if (f >= 0) {
            if (thingOwner_[f] >= 0 && thingOwner_[f] != s) {         // whoever gives up his houses and trees is loaded again when he comes back into sight
                Slot& o = slots_[size_t(thingOwner_[f])];
                resident_.erase(o.key), o = Slot{};
            }
            thingOwner_[f] = s, t.things = f;
            if (worn && !(g.key >> 56)) t.kept = g.tile->things, worn(uint32_t(g.key & 0xffffff), uint32_t(g.key >> 24 & 0xffffff), g.tile->things), t.shown = g.tile->things;
            size_t bytes = std::min<size_t>(g.tile->things.size(), kThingMax) * sizeof(Thing);
            gpu_->write(things_, uint64_t(f) * kThingMax * sizeof(Thing), g.tile->things.data(), bytes);
            std::copy(std::begin(g.tile->count), std::end(g.tile->count), t.count);
            t.planted = std::move(g.planted);
        } else t.bare = true;                       // no room for them now
    }
}

void Terrain::reworn(uint64_t tile) {
    const auto it = resident_.find(key(kThings, uint32_t(tile), uint32_t(tile >> 32)));
    if (it == resident_.end() || !worn) return;
    Slot& t = slots_[size_t(it->second)];
    if (t.things < 0 || t.kept.empty()) return;
    std::vector<Thing> now = t.kept;
    worn(uint32_t(tile), uint32_t(tile >> 32), now);
    const size_t n = std::min<size_t>(now.size(), size_t(kThingMax));
    for (size_t i = 0; i < n; ++i) if (std::memcmp(&now[i], &t.shown[i], sizeof(Thing))) gpu_->write(things_, (uint64_t(t.things) * kThingMax + i) * sizeof(Thing), &now[i], sizeof(Thing));
    t.shown = std::move(now);
}

bool Terrain::under(double x, double y, Under& u) const {
    const int chart = map::chartOf(x);
    const double left = kX0 + map::east(chart);
    for (int l = kFinest; l >= 0; --l) {
        const double s = tileSize(l), i = std::floor((x - left) / s), j = std::floor((y - kY0) / s);
        if (i < 0 || j < 0 || i >= (1 << l) || j >= (1 << l)) return false;
        if (auto it = resident_.find(onChart(chart) | key(l, uint32_t(i), uint32_t(j))); it != resident_.end()) return u = {uint32_t(it->second), left + i * s, kY0 + j * s, float(s)}, true;
    }
    return false;
}

bool Terrain::standing(double x, double y) const {
    const auto X = float(x - camX_), Y = float(y - camY_);
    return planting_[0] && models_->here() && std::any_of(thingDraws_.begin(), thingDraws_.end(), [&](const ThingDraw& d) { return X >= d.x && Y >= d.y && X < d.x + d.size && Y < d.y + d.size && d.dist <= d.reach; });
}
float Terrain::groundAt(double x, double y) const { return landAt(x, y) + earth.at(x, y); }
float Terrain::landAt(double x, double y) const {
    const int chart = map::chartOf(x);
    const double left = kX0 + map::east(chart);
    for (int l = kFinest; l >= 0; --l) {
        double u = (x - left) / tileSize(l), v = (y - kY0) / tileSize(l);
        if (u < 0 || v < 0 || u >= (1 << l) || v >= (1 << l)) return 0;
        auto it = resident_.find(onChart(chart) | key(l, uint32_t(u), uint32_t(v)));
        if (it == resident_.end()) continue;
        // On the triangle that is drawn there: each square is cut from its south-east to its north-west corner.
        const float* c = slots_[size_t(it->second)].ground;
        const double fx = (u - std::floor(u)) * kGrid, fy = (v - std::floor(v)) * kGrid;
        const int i = std::min(kGrid - 1, int(fx)), j = std::min(kGrid - 1, int(fy));
        const auto p = float(fx - i), q = float(fy - j);
        const float a = c[j * kSide + i], e = c[j * kSide + i + 1], n = c[(j + 1) * kSide + i], z = c[(j + 1) * kSide + i + 1];
        return p + q <= 1 ? a + (e - a) * p + (n - a) * q : z + (n - z) * (1 - p) + (e - z) * (1 - q);
    }
    return 0;
}

// The light of the hour. Close up, night is night, if a bright one: it has to be played in. From high up it is always day.
void Terrain::light(const Camera& cam, double dt) {
    auto mix = [](Vec3 a, Vec3 b, float k) { return Vec3{a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k}; };
    auto step = [](float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); };
    auto times = [](Vec3 a, float k) { return Vec3{a.x * k, a.y * k, a.z * k}; };
    const float s = 1 / std::sqrt(0.62f * 0.62f + 0.42f * 0.42f + 0.62f * 0.62f);
    frame.sun = {-0.62f * s, -0.42f * s, 0.62f * s};                                    // afternoon, from the south-west
    frame.sunlit = {1.35f, 1.22f, 1.0f}, frame.skylit = {0.32f, 0.38f, 0.46f}, frame.zenith = {0.17f, 0.33f, 0.62f}, frame.horizon = {0.62f, 0.70f, 0.78f};
    frame.tint = going ? 3.0f : palette_.empty() ? tint : 1.7f;
    frame.fog = float(32000 + cam.dist * 28), frame.snow = frame.wet = frame.cloud = frame.rain = 0, frame.season = season, frame.wind[0] = 5, frame.wind[1] = -2;
    frame.eye[0] = float(std::fmod(camX_ + physics::Earth::kShift, 65536)), frame.eye[1] = float(std::fmod(camY_ + physics::Earth::kShift, 65536));
    frame.mist = mist.much * (1 - step(9000, 26000, float(cam.dist))), frame.mistZ = float(mist.floor * cam.exaggeration() - camZ_), frame.mistDeep = float(mist.deep * cam.exaggeration());
    frame.night[0] = frame.night[1] = 0, frame.margin = margin;
    if (fair) return;
    const float map_ = step(28000, 260000, float(cam.dist));                            // 1: a map, lit like one
    const float up = sky.sun, day = step(-0.14f, 0.06f, up), low = 1 - step(0.02f, 0.45f, up), cloud = sky.cloud * (1 - map_);
    // The sun from where it stands, but no lower than 7 degrees, or shadows would run off the map. At night the moon, in the south.
    const float h = std::max(up, 0.12f), night = 1 - step(-0.16f, -0.08f, up);
    Vec3 sun{std::cos(h) * std::sin(sky.sunTurn), std::cos(h) * std::cos(sky.sunTurn), std::sin(h)};
    if (night > 0.5f) sun = {0.35f, -0.55f, 0.76f};
    frame.sun = map_ > 0.5f ? frame.sun : sun;
    const bool rises = std::sin(sky.sunTurn) > 0;                                       // a morning is pale and clear, an evening gold
    const Vec3 warm = mix(mix({1.35f, 1.22f, 1.0f}, {1.44f, 1.31f, 1.09f}, step(0.45f, 0.75f, up)), rises ? Vec3{1.32f, 0.92f, 0.62f} : Vec3{1.40f, 0.78f, 0.38f}, low), moon{0.165f, 0.215f, 0.330f};
    Vec3 direct = mix(times(moon, 1 - 0.45f * cloud), times(warm, day * (1 - 0.88f * cloud * cloud)), day);
    Vec3 ambient = mix({0.100f, 0.136f, 0.225f}, mix({0.32f, 0.38f, 0.46f}, {0.36f, 0.38f, 0.41f}, cloud), day);
    // From the air a night is as bright as eyes that are used to it see it: one must tell street, roof, park and river. Down among the men it stays dark.
    if (const float eyes = 1 + 0.55f * (1 - day) * step(450, 1800, float(cam.dist)); eyes > 1) direct = times(direct, eyes), ambient = times(ambient, eyes);
    ambient = times(ambient, 1 - 0.22f * cloud * day);
    ambient = mix(ambient, {0.19f, 0.235f, 0.34f}, low * day * (1 - cloud) * 0.75f);      // a low sun leaves the sky to light the shadows, and that is blue
    Vec3 over = mix({0.022f, 0.034f, 0.080f}, mix({0.17f, 0.33f, 0.62f}, {0.44f, 0.47f, 0.51f}, cloud), day);
    Vec3 far_ = mix({0.058f, 0.084f, 0.145f}, mix(mix({0.62f, 0.70f, 0.78f}, {0.55f, 0.50f, 0.48f}, low * (1 - cloud)), {0.52f, 0.55f, 0.58f}, cloud), day);
    ambient = times(ambient, 1 - 0.13f * step(0.45f, 0.75f, up) * (1 - cloud));          // hard light at noon
    if (const float glare = step(1, 12, sky.snow) * day * (1 - 0.7f * cloud); glare > 0) direct = times(direct, 1 - 0.34f * glare), ambient = times(ambient, 1 - 0.12f * glare);        // over snow in the sun the eye closes a little, or there would be nothing but white
    frame.sunlit = mix(direct, frame.sunlit, map_), frame.skylit = mix(ambient, frame.skylit, map_), frame.zenith = mix(over, frame.zenith, map_), frame.horizon = mix(far_, frame.horizon, map_);
    frame.night[0] = (1 - day) * (1 - map_), frame.night[1] = (1 - step(-0.05f, 0.10f, up)) * (1 - 0.6f * map_);      // lamps burn until the sun is up
    frame.cloud = cloud, frame.snow = sky.snow * (1 - map_);
    frame.wind[0] = sky.windX, frame.wind[1] = sky.windY;
    frame.rain = (sky.snowing() ? -1.0f : 1.0f) * sky.rain * (1 - map_);
    frame.wet = std::clamp(sky.snowing() ? 0.0f : sky.rain * 1.5f, 0.0f, 1.0f) * (1 - map_);
    frame.fog *= 1 + (hazy * (1 - 0.35f * low * day) - 1) * (1 - map_);
    frame.fog *= 1 - 0.72f * std::min(1.0f, sky.rain / 2.5f) * (1 - map_);
    // On a still, clear morning mist lies in the hollows until the sun has some strength. Thin: what the battle says of sight is another matter (units.cpp).
    if (hazy == 1 && rises && cam.dist < 11000) {
        const float dawn = step(-0.12f, -0.02f, up) * (1 - step(0.20f, 0.40f, up)) * (1 - step(4, 8, std::hypot(sky.windX, sky.windY))) * (1 - step(0.5f, 0.9f, cloud)) * (1 - std::min(1.0f, sky.rain * 2));
        if (dawn > 0) {
            float low_ = 1e9f, sum = 0;                                                 // the lower ground round about, by whole squares so that it does not wander with the camera
            const double cx = std::floor(cam.x / 700) * 700, cy = std::floor(cam.y / 700) * 700;
            for (int k = 0; k < 25; ++k) { const float h = groundAt(cx + (k % 5 - 2) * 700, cy + (k / 5 - 2) * 700); sum += h / 25, low_ = std::min(low_, h); }
            const float floor = low_ + 0.25f * (sum - low_);
            hollow_ = hollow_ < -400 || std::fabs(hollow_ - floor) > 60 ? floor : hollow_ + (floor - hollow_) * std::min(1.0f, float(dt) * 0.6f);
            frame.mistZ = mist.much > 0 ? frame.mistZ : float(hollow_ * cam.exaggeration() - camZ_), frame.mistDeep = mist.much > 0 ? frame.mistDeep : 11 * float(cam.exaggeration());
            frame.mist = std::max(frame.mist, 0.17f * dawn * (1 - step(3500, 11000, float(cam.dist))));
        }
    }
    // Over a battlefield the air has depth: from dust and smoke of the day, and thicker while the sun is low and the ground still damp.
    if (hazy == 1) frame.fog *= 1 - (0.42f + 0.28f * low * day) * (1 - step(2500, 14000, float(cam.dist)));
    auto under = [&](Vec3& a, Vec3 k) { a = {a.x * (1 + (k.x - 1) * (1 - map_)), a.y * (1 + (k.y - 1) * (1 - map_)), a.z * (1 + (k.z - 1) * (1 - map_))}; };
    under(frame.sunlit, cast.sun), under(frame.skylit, cast.sky), under(frame.horizon, cast.far_), under(frame.zenith, cast.above);
    // Clouds go with the wind, faster than on the ground, and faster still than real so that one sees it.
    for (int i = 0; i < 2; ++i) drift_[i] = std::fmod(drift_[i] + (i ? sky.windY : sky.windX) * dt * 6 + 65536, 65536), frame.drift[i] = float(drift_[i]);
}

void Terrain::skies(const Weather& w, double hours) {
    const auto hour = int64_t(std::floor(hours));
    if (!w.ready() || (hour == skyHour_ && &w == skyOf_)) return;
    skyHour_ = hour, skyOf_ = &w;
    constexpr int N = Weather::kSide;
    std::vector<uint8_t> pixels(size_t(N) * N * 4);
    auto byte = [](float v) { return uint8_t(std::clamp(v * 255, 0.0f, 255.0f)); };
    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
        const Sky s = w.broad(double(hour), world_->left + (x + 0.5) * kRoot / N, kY0 + (y + 0.5) * kRoot / N);
        uint8_t* o = pixels.data() + (y * N + x) * 4;
        o[0] = byte(s.snow / 60), o[1] = byte(s.mud), o[2] = byte(s.ice / 40), o[3] = byte(s.rain / 4);
    }
    gpu_->write(skies_, {.width = uint32_t(N), .height = uint32_t(N)}, pixels.data(), pixels.size());
}

void Terrain::prepare(const Camera& cam, float width, float height, float share, double time, double dt) {
    turn(cam.x);
    ++tick_, now_ = time;
    cam.eye(camX_, camY_, camZ_);
    cam.matrices(width / height, frame.viewProj, frame.invViewProj);
    double ex = cam.exaggeration();
    frame.exag = float(ex), frame.camZ = float(camZ_), frame.time = float(std::fmod(time, 3600.0));
    frame.screen[0] = width * share, frame.screen[1] = height * share;
    frame.pixel = float(Camera::pixel(height * share)), frame.dist = float(cam.dist);
    light(cam, dt);
    // A level is good until its cells grow past about 1.4 pixels of the screen: nothing may jump when the share changes.
    for (int l = 0; l <= kFinest + 1; ++l) reach_[l] = float(tileSize(l) / kCells / (1.4 * Camera::pixel(height)));
    frame.reach13 = reach_[kThings], houses_ = std::max(reach_[kThings], std::min(kHouses, reach_[kThings - 1] * 0.92f));

    // The shadow map: a square around what the camera looks at, in steps of whole texels so shadows don't crawl.
    frame.shade = std::clamp(float((9000 - cam.dist) / 3000), 0.0f, 1.0f) * (1 - 0.9f * frame.cloud);
    {
        const Vec3 u = frame.sun;                                                       // towards the sun
        const float l = std::sqrt(u.x * u.x + u.y * u.y);
        const Vec3 r{-u.y / l, u.x / l, 0}, v{-u.z * r.y, u.z * r.x, u.x * r.y - u.y * r.x};    // across, and up the map
        const double R = std::clamp(cam.dist * 1.9, 130.0, 9000.0), texel = 2 * R / kShadow, deep = R * 2 + 3000;
        const double cx = cam.x + std::sin(cam.yaw) * R * 0.45, cy = cam.y + std::cos(cam.yaw) * R * 0.45, cz = cam.ground;
        auto snap = [&](Vec3 a) { return std::floor((cx * a.x + cy * a.y + cz * a.z) / texel) * texel - (camX_ * a.x + camY_ * a.y + camZ_ * a.z); };
        const double a = snap(r), b = snap(v), c = (cx - camX_) * u.x + (cy - camY_) * u.y + (cz - camZ_) * u.z;
        auto& q = frame.sunView.m;
        const float rr[3] = {r.x, r.y, r.z}, vv[3] = {v.x, v.y, v.z}, uu[3] = {u.x, u.y, u.z};
        for (int i = 0; i < 3; ++i) q[i * 4] = float(rr[i] / R), q[i * 4 + 1] = float(vv[i] / R), q[i * 4 + 2] = float(-uu[i] / (2 * deep)), q[i * 4 + 3] = 0;
        q[12] = float(-a / R), q[13] = float(-b / R), q[14] = float(0.5 + c / (2 * deep)), q[15] = 1;
        frame.shadeTexel = float(texel);
    }

    // Frustum planes: left, right, top, bottom, near.
    const float* m = frame.viewProj.m;
    for (int i = 0; i < 4; ++i) {
        float w = m[i * 4 + 3], x = m[i * 4], y = m[i * 4 + 1];
        planes_[0][i] = w + x, planes_[1][i] = w - x, planes_[2][i] = w + y, planes_[3][i] = w - y, planes_[4][i] = w;
    }
    if (const uint32_t now = world_->ownerChanges(); now != sheets_[chart_].seen) {     // land has changed hands in peace: the tint at once; the tiles with their borders have numbers of their own
        auto [from, to] = chart_ && now == sheets_[chart_].seen + 1 ? world_->changedRows() : std::pair(0u, world_->ownerSide);
        sheets_[chart_].seen = now;
        for (uint32_t y = from; y < to; y += 512) own(0, y, world_->ownerSide, std::min(512u, to - y), world_->owner.data() + size_t(y) * world_->ownerSide, chart_);
    }
    upload(time);
    drawn_.clear(), thingDraws_.clear(), wanted_.clear();
    pending_ = fading_ = 0;
    // The globe is drawn wherever the picture may go beyond the chart; over it the chart fades as one rises.
    globe.prepare(cam, width, height, frame.season, std::max(palette_.empty() ? tint : 1.7f, 1.0f * float(Camera::ease(std::log(5.4e6), std::log(1.0e7), std::log(cam.dist)))), !palette_.empty());
    const double flat = cam.flat();
    frame.globe[0] = globe.begun() ? float((1 - Camera::ease(std::log(5.3e6), std::log(6.3e6), std::log(cam.dist))) * (flat >= 1) * Camera::shown) : 1.0f;
    if (globe.schemed() || away_) frame.globe[0] = 0;                            // one sheet in one scheme of colours: the chart knows countries only, not whose colony a land is
    frame.globe[1] = !globe.begun() ? 0.0f : frame.globe[0] < 1 || beyond(cam, width / height) ? 2.0f : 1.0f;      // 1: the chart fills the picture, and has only its sea from there
    frame.globe[2] = std::max({globe.least(0), globe.least(1), globe.least(2)}), frame.globe[3] = float(1 - flat);
    frame.sheet[0] = float(map::ball::southern ? map::ball::kSouth : 34), frame.sheet[1] = float(map::ball::southern ? map::ball::kSouthWest : -25), frame.sheet[2] = float(map::chartOf(cam.x)), frame.sheet[3] = 0;
    if (map::chartOf(cam.x)) { double lon, lat; map::ball::lonLat(map::ball::fromChart(cam.x, cam.y), lon, lat), frame.sheet[3] = float(1 - Camera::ease(24, 31, lat)); }
    if (globe.begun()) frame.margin = 0;                               // the map does not end in a frame: the world goes on
    const bool comes = (Camera::held < 1 || Camera::shown < 1) && cam.dist < 6.3e6 && !away_;                 // the camera changes to this chart: what it will show is fetched
    if (frame.globe[0] <= 0 && !comes) {}                               // nothing of the chart is seen: what it has stays at hand
    else if (resident_.count(onChart(chart_) | key(0, 0, 0))) visit(0, 0, 0, -1);
    else want(0, 0, 0, 0), ++pending_;
    if (frame.globe[0] <= 0) drawn_.clear(), thingDraws_.clear();
    {
        std::lock_guard l(mutex_);
        auto have = [&](uint64_t k) {
            return std::find(busy_.begin(), busy_.end(), k) != busy_.end() ||
                   std::any_of(done_.begin(), done_.end(), [&](const Gone& g) { return g.key == k; });
        };
        queue_.clear();
        for (auto& w : wanted_) if (!have(w.second)) queue_.push_back(w);
        // Coarse levels first, so something is always there, then the nearest.
        std::sort(queue_.begin(), queue_.end(), [](auto& a, auto& b) {
            int la = int(a.second >> 48 & 255), lb = int(b.second >> 48 & 255);
            return la != lb ? la > lb : a.first > b.first;
        });
    }
    wake_.notify_all();
    std::sort(drawn_.begin(), drawn_.end(), [](const Drawn& a, const Drawn& b) { return a.level > b.level; });      // near ones first
    dig(cam);
    rim_ = 0;
    if (frame.globe[1] > 1) {
        auto fades = [&](const Drawn& d) {
            if (frame.globe[0] < 1) return true;
            for (int k = 0; k < 9; ++k) if (rim(d.world[0] + double(d.size) * (k % 3) / 2, d.world[1] + double(d.size) * (k / 3) / 2)) return true;
            return false;
        };
        rim_ = uint32_t(drawn_.end() - std::stable_partition(drawn_.begin() + long(cut_.size()), drawn_.end(), [&](const Drawn& d) { return !fades(d); }));
        // Of such a tile the blocks wholly on the chart hide the globe, so that nothing is worked out twice, and those wholly beyond it need not be drawn.
        inner_.clear(), outer_.clear();
        for (uint32_t i = 0; i < rim_; ++i) {
            const Drawn& d = drawn_[drawn_.size() - rim_ + i];
            constexpr int N = kBlocks + 1;
            double lon[N * N], lat[N * N], in[N * N];
            for (int k = 0; k < N * N; ++k) {
                const double x = d.world[0] + double(d.size) * (k % N) / kBlocks, y = d.world[1] + double(d.size) * (k / N) / kBlocks;
                map::ball::lonLat(map::ball::fromChart(x, y), lon[k], lat[k]), in[k] = chart_ ? map::ball::within(x, y, lon[k], lat[k]) : 0;
            }
            for (int b = 0; b < kBlocks * kBlocks; ++b) {
                const int at = b / kBlocks * N + b % kBlocks, four[4] = {at, at + 1, at + N, at + N + 1};
                double w = 1e9, e = -1e9, s = 1e9, n = -1e9;
                for (int q : four) w = std::min(w, lon[q]), e = std::max(e, lon[q]), s = std::min(s, lat[q]), n = std::max(n, lat[q]);
                const double bow = d.size / kBlocks > 60000 ? 0.4 : 0.05;                   // between the corners a parallel bends
                const auto [least, most] = std::minmax({in[at], in[at + 1], in[at + N], in[at + N + 1]});
                if (chart_ ? most < -1.0e5 * bow : e < -25 - bow || w > 60 + bow || n < (map::ball::southern ? map::ball::kSouth : 34) - bow || s > 72 + bow) continue;
                auto& runs = frame.globe[0] >= 1 && (chart_ ? least > map::ball::kFade + 1.0e5 * bow : map::ball::inner(w - bow, s - bow) && map::ball::inner(e + bow, n + bow)) ? inner_ : outer_;
                if (!runs.empty() && runs.back().tile == i && runs.back().first + runs.back().count == block_[b]) runs.back().count += block_[b + 1] - block_[b];
                else runs.push_back({i, block_[b], block_[b + 1] - block_[b]});
            }
        }
    }
    stats.tiles = int(drawn_.size()), stats.resident = int(resident_.size()), stats.pending = pending_;
    gpu_->frameBlock(&frame, sizeof frame);
    bridges_.prepare(cam.x, cam.y, cam.dist);
}

void Terrain::drawThings(const Pipeline& p, Textures land, float farthest) {
    if (thingDraws_.empty()) return;
    gpu_->use(p, {&things_, &meshes_}, {land});
    const bool bare = planting_[chart_] && !models_->here();                // over a slow line the models' shapes come later than the land: until then the simple ones stand in their places
    for (auto& d : thingDraws_) {
        Slot& t = slots_[size_t(d.slot)];
        if (d.dist > std::min(farthest, d.reach)) continue;
        int lod = d.dist > frame.reach13 * 0.16f;
        const struct { float x, y, size, fade, reach; } push{d.x, d.y, d.size, d.fade, d.reach};
        gpu_->constants(push);
        const auto from = uint32_t(t.things) * uint32_t(kThingMax);
        uint32_t first = 0;
        for (int k = 0; k < kThingKinds; ++k) {
            if (t.count[k] && (d.dist < frame.reach13 || !kindInfo(ThingKind(k)).plant)) gpu_->draw(mesh_[k][lod].count, t.count[k], mesh_[k][lod].first, from + first);
            first += t.count[k];
        }
        stats.things += int(first);
        if (bare) for (auto& g : t.planted.groups) if (const ShapeRange& m = mesh_[g.kind][lod]; m.count) gpu_->draw(m.count, g.at[render::Planted::kSquares], m.first, from + g.first);
    }
    if (!planting_[chart_] || bare) return;
    plots_.clear();
    for (auto& d : thingDraws_) if (const Slot& t = slots_[size_t(d.slot)]; d.dist <= std::min(farthest, d.reach))
        plots_.push_back({uint32_t(t.things) * uint32_t(kThingMax), &t.planted, d.x, d.y, d.size, d.fade, d.z0, d.z1, d.reach});
    float light[4][4];
    const float* m = frame.sunView.m;
    for (int i = 0; i < 4; ++i) {
        const float w = i == 3 ? 1.0f : 0.0f, x = m[i * 4], y = m[i * 4 + 1];
        light[0][i] = w + x, light[1][i] = w - x, light[2][i] = w + y, light[3][i] = w - y;
    }
    const float slope = std::sqrt(frame.sun.x * frame.sun.x + frame.sun.y * frame.sun.y) / std::max(frame.sun.z, 0.05f);
    models_->things({things_, this->land(), planes_, farthest, frame.reach13, p.handle == thingShadow_.handle, light, 15 + 20 * std::min(slope, 9.0f), frame.sheet[3] > 0.8f || (frame.season > 5.1f && frame.season < 10.8f)}, plots_);
}

// Which squares of the mesh near the camera have holes, and in how many pieces each of them is drawn; and the sheets for the shaders.
void Terrain::dig(const Camera& cam) {
    // From higher up nobody sees any of it.
    if (static const bool off = std::getenv("WW2_NO_DIGS") != nullptr; cam.dist > 9000 || off) { for (auto& e : frame.earth) e[0] = e[1] = e[2] = 0, e[3] = 1; cut_.clear(); for (auto& s : squares_) s.clear(); return; }
    earth.look(cam.x, cam.y);
    earth.work(patient ? 1e9 : 1.0, patient ? 320 : 64);         // 6 KB each to the graphics card, and in a browser two calls through another process
    const auto n = uint32_t(earth.side()), block = uint32_t(physics::Earth::kBlock);
    std::vector<uint16_t> h(size_t(block) * block);
    std::vector<uint32_t> c(size_t(block) * block);
    for (const auto& f : earth.fresh()) {
        for (uint32_t y = 0; y < block; ++y) {
            const size_t row = (size_t(f.y) + y) * n + size_t(f.x);
            std::memcpy(&h[size_t(y) * block], &earth.heights(f.level)[row], block * 2), std::memcpy(&c[size_t(y) * block], &earth.skin(f.level)[row], block * 4);
        }
        const ::Part p{.layer = uint32_t(f.level), .x = uint32_t(f.x), .y = uint32_t(f.y), .width = block, .height = block};
        gpu_->write(digs_, p, h.data(), h.size() * 2), gpu_->write(soils_, p, c.data(), c.size() * 4);
    }
    for (int l = 0; l < physics::Earth::kLevels; ++l) {
        float* e = frame.earth[l];
        e[0] = float(earth.middle(l, 0) - camX_), e[1] = float(earth.middle(l, 1) - camY_), e[2] = earth.empty(l) ? 0 : earth.good(l), e[3] = float(n) * physics::Earth::kCell[l];
    }
    cut_.clear();
    for (auto& s : squares_) s.clear();
    const float far = gpu_->small ? 320 : 560;
    if (cam.dist > double(far) * 1.6) return;
    std::vector<int> which;
    for (size_t i = 0; i < drawn_.size() && drawn_[i].level == uint32_t(kFinest); ++i) {
        const Drawn& d = drawn_[i];
        const uint64_t key = slots_[d.layer].key;
        const auto* holes = earth.quads(uint32_t(key & 0xffffff), uint32_t(key >> 24 & 0xffffff));
        const float z0 = slots_[d.layer].lo * frame.exag - float(camZ_), z1 = slots_[d.layer].hi * frame.exag - float(camZ_);
        if (!holes || distance(d.origin[0], d.origin[1], d.origin[0] + d.size, d.origin[1] + d.size, z0, z1) > far) continue;
        // The place it had, or the one unused for longest.
        int at = 0;
        for (int k = 0; k < kCuts; ++k) { if (cuts_[k].key == key) { at = k; break; } if (cuts_[k].used < cuts_[at].used) at = k; }
        Cut& t = cuts_[at];
        if (t.key != key && t.used == tick_) break;             // more than there is room for: the rest stays flat
        uint8_t pieces[64];
        const float g = d.size / 8;
        for (int k = 0; k < 64; ++k) {
            const float x = d.origin[0] + g * float(k % 8), y = d.origin[1] + g * float(k / 8), q = distance(x, y, x + g, y + g, z0, z1);
            pieces[k] = uint8_t(q < far * 0.125f ? 1 : q < far * 0.25f ? 2 : q < far * 0.5f ? 3 : q < far ? 4 : 0);
        }
        const bool same = t.key == key && t.changes == earth.changes() && std::equal(pieces, pieces + 64, t.pieces, [](uint8_t a, uint8_t b) { return !a == !b; });
        std::copy(pieces, pieces + 64, t.pieces);
        t.key = key, t.used = tick_;
        if (!same) {
            t.changes = earth.changes(), t.squares.clear();
            std::vector<uint32_t> idx;
            idx.reserve(kMesh);
            for (int y = 0; y < kGrid + 2; ++y) for (int x = 0; x < kGrid + 2; ++x) {
                const bool inside = x > 0 && y > 0 && x <= kGrid && y <= kGrid;
                if (inside && pieces[(y - 1) / 8 * 8 + (x - 1) / 8] && (*holes)[size_t(y - 1) * kGrid + size_t(x - 1)]) t.squares.push_back(uint16_t((y - 1) * kGrid + x - 1));
                else ::square(idx, x, y, kGrid + 3);
            }
            t.count = uint32_t(idx.size());
            gpu_->write(cutIndex_, uint64_t(at) * kMesh * 4, idx.data(), idx.size() * 4);
        }
        if (!t.squares.empty()) which.push_back(int(i)), cut_.push_back(at);
    }
    // They come first among those drawn.
    for (size_t k = 0; k < which.size(); ++k) {
        std::swap(drawn_[k], drawn_[size_t(which[k])]);
        const Cut& t = cuts_[cut_[k]];
        for (const uint16_t q : t.squares) {
            const uint32_t x = q % kGrid, y = q / kGrid;
            const int sort = t.pieces[y / 8 * 8 + x / 8] - 1;
            squares_[sort].push_back(uint32_t(k) | x << 12 | y << 18 | uint32_t(kPieces[sort]) << 24);
        }
    }
}

void Terrain::drawGround(bool sun, Textures land, int finerThan, int part) {
    const Ground& g = grounds_[chart_ ? 1 : 0];
    const auto cutOf = [](const Drawn& d) { return d.roofs[3] >> 1 & 3u; };
    uint32_t n = 0;                                                     // tiles are sorted, finest first
    const auto whole = uint32_t(drawn_.size()) - rim_;
    if (const auto& runs = part == 2 ? outer_ : inner_; part && !runs.empty()) {
        auto s = gpu_->alloc<Drawn>(rim_);
        std::memcpy(s.map, drawn_.data() + whole, rim_ * sizeof(Drawn));
        const void* bound = nullptr;
        gpu_->indices(index_);
        for (auto& r : runs) {
            const Pipeline& q = (part == 2 ? g.over : g.ground)[cutOf(drawn_[whole + r.tile])];
            if (q.handle != bound) gpu_->use(q, {&s.buffer, &sheets_[chart_].countries}, {land, globe.near()}), bound = q.handle;
            gpu_->drawIndexed(r.count, 1, r.first, 0, s.first + r.tile);
        }
    }
    if (part == 2) return;
    while (n < (part ? whole : drawn_.size()) && int(drawn_[n].level) > finerThan) ++n;
    if (!n) return;
    auto s = gpu_->alloc<Drawn>(n);
    std::memcpy(s.map, drawn_.data(), n * sizeof(Drawn));
    const auto cuts = uint32_t(cut_.size());
    const Textures round = sun ? Textures{} : globe.near();
    // The finest tiles go by the shorter shader, where no pixel in them can be three metres wide: docs/map.md.
    uint32_t close = 0;
    if (!sun && frame.margin < 0.5f && (reach_[kFinest] + 1.5f * float(tileSize(kFinest))) * frame.pixel < 3) while (close < n && drawn_[close].level >= uint32_t(kFinest)) ++close;
    const Buffer& countries = sheets_[chart_].countries;
    const auto use = [&](const Pipeline& q) { if (round) gpu_->use(q, {&s.buffer, &countries}, {land, round}); else gpu_->use(q, {&s.buffer, &countries}, {land}); };
    gpu_->indices(index_);
    // The tiles behind the cut ones, by the shader that is enough for them, and in each by the coarseness of the mesh; near ones first.
    for (uint32_t k = 0, at = cuts; k < 4; ++k) {
        const uint32_t from = k ? close : 0, to = k ? n : close, start = at;
        for (uint32_t c = 0; c < uint32_t(kCoarse); ++c) {
            const uint32_t first = at;
            for (uint32_t i = std::max(from, cuts); i < to; ++i) if ((!sun || drawn_[i].roofs[3] >> 8) && (!k || (sun ? k == 1 : cutOf(drawn_[i]) == k - 1)) && (drawn_[i].roofs[3] >> 4 & 3u) == c) s.map[at++] = drawn_[i];
            if (at == first) continue;
            if (first == start) use(sun ? groundShadow_ : k ? g.ground[k - 1] : g.near);
            gpu_->drawIndexed(wholes_[c].count, at - first, wholes_[c].first, 0, s.first + first);
        }
    }
    if (!cuts) return;
    use(sun ? groundShadow_ : close >= cuts ? g.near : g.ground[0]);
    gpu_->indices(cutIndex_);
    for (uint32_t k = 0; k < cuts; ++k) if (const Cut& t = cuts_[cut_[k]]; t.count) gpu_->drawIndexed(t.count, 1, uint32_t(cut_[k]) * kMesh, 0, s.first + k);
    const Pipeline& holes = sun ? dugShadow_ : close >= cuts ? g.nearDug : g.dug;
    for (int k = 0; k < 4; ++k) if (!squares_[k].empty()) {
        auto q = gpu_->alloc<uint32_t>(squares_[k].size());
        std::memcpy(q.map, squares_[k].data(), squares_[k].size() * 4);
        if (round) gpu_->use(holes, {&s.buffer, &countries, &q.buffer}, {land, round});
        else gpu_->use(holes, {&s.buffer, &countries, &q.buffer}, {land});
        gpu_->constants(s.first);
        gpu_->indices(pieceIndex_);
        gpu_->drawIndexed(pieceCount_[k], uint32_t(squares_[k].size()), pieceFirst_[k], 0, q.first);
    }
}

void Terrain::shadows(const std::function<void()>& more) {
    std::sort(thingDraws_.begin(), thingDraws_.end(), [](auto& a, auto& b) { return a.dist < b.dist; });
    if (frame.shade <= 0) return;
    gpu_->pass({.depth = &shadow_, .far = 1, .keepDepth = true});
    drawThings(thingShadow_, {}, frame.shadeTexel * kShadow);
    bridges_.draw(thingShadow_, {}, camX_, camY_, frame.shadeTexel * kShadow);
    drawGround(true, sunless_, 10);
    if (more) more();
    gpu_->endPass();
}

void Terrain::draw(const std::function<void()>& more) {
    stats.things = 0;
    drawThings(thing_, land(), 1e9f);
    bridges_.draw(thing_, land(), camX_, camY_, 16000);
    if (frame.globe[1] > 1) {                                           // the globe where the chart does not hide it, then the chart's rim fading into it
        if (frame.globe[0] > 0) drawGround(false, land(), -1, 1);          // first the chart where it lies whole
        globe.draw(sheets_[0].countries);
        if (frame.globe[0] > 0) drawGround(false, land(), -1, 2);
    } else drawGround(false, land(), -1);
    gpu_->use(sky_, {}, {land()});
    gpu_->draw(3);
    if (more) more();                                                   // after the sky, so that smoke can stand against it
    const float heavy = std::min(1.0f, std::fabs(frame.rain) / 2.0f) * std::clamp(2 - frame.dist / 2500, 0.0f, 1.0f);
    if (heavy > 0.09f) {                                                // under 0.2 mm an hour it is a drizzle that nobody sees fall
        // How the wind leans it, seen from where the camera looks.
        const float* m = frame.viewProj.m;
        const float right = m[0] * sky.windX + m[4] * sky.windY, l = std::sqrt(m[0] * m[0] + m[4] * m[4]) + 1e-9f;
        const struct { float strength, lean; } push{heavy, std::clamp(right / l / (sky.snowing() ? 3.0f : 14.0f), -0.8f, 0.8f)};
        gpu_->use(rain_, {}, {land()});
        gpu_->constants(push);
        gpu_->draw(3);
    }
}
