#include "terrain.hpp"
#include "shapes.hpp"
#include <algorithm>
#include <cstring>
#include "terrain_vert.h"
#include "terrain_frag.h"
#include "things_vert.h"
#include "things_frag.h"
#include "full_vert.h"
#include "sky_frag.h"
#include "rain_frag.h"
#include "terrain_shadow.h"
#include "things_shadow.h"
using namespace map;

namespace {
constexpr int kGrid = 64;
}  // namespace

void Terrain::init(Gpu& gpu, World& world, VkFormat colour, VkFormat depth, VkSampleCountFlagBits samples) {
    gpu_ = &gpu, world_ = &world;
    bridges_.init(gpu, world);
    constexpr auto usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    heights_ = gpu.image(kHeightN, kHeightN, kSlots, VK_FORMAT_R16_UNORM, usage, VK_SAMPLE_COUNT_1_BIT, true);
    covers_ = gpu.image(kCoverN, kCoverN, kSlots, VK_FORMAT_R8G8_UINT, usage, VK_SAMPLE_COUNT_1_BIT, true);
    lines_ = gpu.image(kCoverN, kCoverN, kSlots, VK_FORMAT_R8G8B8A8_UNORM, usage, VK_SAMPLE_COUNT_1_BIT, true);
    marks_ = gpu.image(kCoverN, kCoverN, kSlots, VK_FORMAT_R8G8_UINT, usage, VK_SAMPLE_COUNT_1_BIT, true);
    owners_ = gpu.image(world.ownerSide, world.ownerSide, 1, VK_FORMAT_R8_UINT, usage);
    const uint32_t landSide = std::max(1u, world.landSide);
    skies_ = gpu.image(Weather::kSide, Weather::kSide, 1, VK_FORMAT_R8G8B8A8_UNORM, usage);
    lands_ = gpu.image(landSide, landSide, 1, VK_FORMAT_R8G8_UINT, usage);
    std::vector<uint8_t> land(size_t(landSide) * landSide * 2, 0);
    for (size_t i = 0, n = world.land.size() / 2; i < n; ++i) land[2 * i] = world.land[i], land[2 * i + 1] = world.land[i + n];
    things_ = gpu.buffer(VkDeviceSize(kThingSlots) * kThingMax * sizeof(Thing), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);

    std::vector<ShapeVertex> shapes;
    makeShapes(shapes, mesh_);

    std::vector<uint32_t> idx;
    const int W = kGrid + 3;
    for (int y = 0; y + 1 < W; ++y)
        for (int x = 0; x + 1 < W; ++x) {
            uint32_t a = uint32_t(y * W + x);
            for (uint32_t i : {a, a + 1, a + W, a + 1, a + W + 1, a + W}) idx.push_back(i);
        }
    indexCount_ = uint32_t(idx.size());
    float pal[256][4] = {};
    for (auto& c : world.countries) pal[c.id][0] = c.r / 255.0f, pal[c.id][1] = c.g / 255.0f, pal[c.id][2] = c.b / 255.0f;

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
    noise_ = gpu.image(NS, NS, 1, VK_FORMAT_R8_UNORM, usage, VK_SAMPLE_COUNT_1_BIT, false, NM);

    shadow_ = gpu.image(kShadow, kShadow, 1, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);

    // One staging buffer for everything that never changes.
    size_t vb = shapes.size() * sizeof(ShapeVertex), ib = idx.size() * 4, ob = world.owner.size();
    meshes_ = gpu.buffer(vb, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    index_ = gpu.buffer(ib, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    countries_ = gpu.buffer(sizeof pal, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    Buffer s = gpu.buffer(vb + ib + sizeof pal + ob + noise.size() + land.size() + 64 + 4 * Weather::kSide * Weather::kSide, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    size_t oi = vb, op = oi + ib, oo = (op + sizeof pal + 15) / 16 * 16, on = oo + ob, ol = (on + noise.size() + 15) / 16 * 16;
    std::memcpy(s.map, shapes.data(), vb), std::memcpy(s.map + oi, idx.data(), ib), std::memcpy(s.map + op, pal, sizeof pal), std::memcpy(s.map + oo, world.owner.data(), ob), std::memcpy(s.map + on, noise.data(), noise.size()), std::memcpy(s.map + ol, land.data(), land.size());
    const size_t os = (ol + land.size() + 15) / 16 * 16;
    std::memset(s.map + os, 0, 4 * Weather::kSide * Weather::kSide);
    gpu.now([&](VkCommandBuffer c) {
        for (auto* i : {&heights_, &covers_, &lines_, &marks_, &lands_, &skies_, &owners_, &noise_, &shadow_}) gpu.toGeneral(*i);
        VkBufferCopy r1{0, 0, vb}, r2{oi, 0, ib}, r3{op, 0, sizeof pal};
        vkCmdCopyBuffer(c, s.handle, meshes_.handle, 1, &r1), vkCmdCopyBuffer(c, s.handle, index_.handle, 1, &r2), vkCmdCopyBuffer(c, s.handle, countries_.handle, 1, &r3);
        VkBufferImageCopy r{};
        r.bufferOffset = oo, r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, r.imageExtent = {world.ownerSide, world.ownerSide, 1};
        vkCmdCopyBufferToImage(c, s.handle, owners_.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
        r.bufferOffset = ol, r.imageExtent = {landSide, landSide, 1};
        vkCmdCopyBufferToImage(c, s.handle, lands_.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
        r.bufferOffset = os, r.imageExtent = {uint32_t(Weather::kSide), uint32_t(Weather::kSide), 1};
        vkCmdCopyBufferToImage(c, s.handle, skies_.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
        for (int m = 0; m < NM; ++m) {
            r.bufferOffset = on + mipAt[size_t(m)], r.imageSubresource.mipLevel = uint32_t(m), r.imageExtent = {uint32_t(NS >> m), uint32_t(NS >> m), 1};
            vkCmdCopyBufferToImage(c, s.handle, noise_.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
        }
    });
    gpu.destroy(s);

    setLayout_ = gpu.setLayout(10);
    set_ = gpu.set(setLayout_);
    gpu.write(set_, 0, heights_, Gpu::Nearest), gpu.write(set_, 1, heights_, Gpu::Linear), gpu.write(set_, 2, covers_, Gpu::Nearest);
    gpu.write(set_, 3, lines_, Gpu::Linear), gpu.write(set_, 4, owners_, Gpu::Nearest), gpu.write(set_, 5, noise_, Gpu::Repeat), gpu.write(set_, 6, shadow_, Gpu::Compare), gpu.write(set_, 7, marks_, Gpu::Nearest), gpu.write(set_, 8, lands_, Gpu::Nearest), gpu.write(set_, 9, skies_, Gpu::Linear);
    groundLayout_ = gpu.layout(16, setLayout_);
    thingLayout_ = gpu.layout(40, setLayout_);
    PipelineInfo p{terrain_vert, terrain_frag, groundLayout_, colour, depth, samples};
    ground_ = gpu.pipeline(p);
    p.vert = things_vert, p.frag = things_frag, p.layout = thingLayout_;
    thing_ = gpu.pipeline(p);
    p.vert = full_vert, p.frag = sky_frag, p.write = false, p.compare = VK_COMPARE_OP_EQUAL;   // only where nothing was drawn
    sky_ = gpu.pipeline(p);
    p.frag = rain_frag, p.blend = true, p.compare = VK_COMPARE_OP_ALWAYS;
    rain_ = gpu.pipeline(p);
    PipelineInfo d{terrain_shadow, {}, groundLayout_, VK_FORMAT_UNDEFINED, VK_FORMAT_D32_SFLOAT};
    d.compare = VK_COMPARE_OP_LESS_OR_EQUAL, d.bias = 1.5f;
    groundShadow_ = gpu.pipeline(d);
    d.vert = things_shadow, d.layout = thingLayout_;
    thingShadow_ = gpu.pipeline(d);

    slots_.resize(kSlots);
    std::fill(std::begin(thingOwner_), std::end(thingOwner_), -1);
    int n = std::clamp(int(std::thread::hardware_concurrency()) / 2 - 1, 1, 6);
    for (int i = 0; i < n; ++i) workers_.emplace_back([this] { work(); });
}

void Terrain::own(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint8_t* cells) {
    if (!w || !h) return;
    Slice s = gpu_->alloc(VkDeviceSize(w) * h);
    std::memcpy(s.map, cells, size_t(w) * h);
    VkBufferImageCopy r{};
    r.bufferOffset = s.offset, r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    r.imageOffset = {int32_t(x), int32_t(y), 0}, r.imageExtent = {w, h, 1};
    gpu_->barrier(VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkCmdCopyBufferToImage(gpu_->cmd, s.buffer, owners_.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
    gpu_->barrier(VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
}

void Terrain::shutdown() {
    if (!gpu_) return;
    { std::lock_guard l(mutex_); stop_ = true; }
    wake_.notify_all();
    for (auto& t : workers_) t.join();
    workers_.clear();
    gpu_->waitIdle();
    bridges_.shutdown();
    for (auto* i : {&heights_, &covers_, &lines_, &marks_, &lands_, &skies_, &owners_, &noise_, &shadow_}) gpu_->destroy(*i);
    for (auto* b : {&things_, &meshes_, &countries_, &index_}) gpu_->destroy(*b);
    for (auto p : {ground_, thing_, sky_, rain_, groundShadow_, thingShadow_}) vkDestroyPipeline(gpu_->device, p, nullptr);
    for (auto l : {groundLayout_, thingLayout_}) vkDestroyPipelineLayout(gpu_->device, l, nullptr);
    vkDestroyDescriptorSetLayout(gpu_->device, setLayout_, nullptr);
    gpu_ = nullptr;
}

void Terrain::work() {
    for (;;) {
        uint64_t key;
        std::unique_ptr<Tile> t;
        {
            std::unique_lock l(mutex_);
            wake_.wait(l, [&] { return stop_ || (!queue_.empty() && done_.size() < 48); });
            if (stop_) return;
            key = queue_.back().second, queue_.pop_back();
            busy_.push_back(key);
            if (!spare_.empty()) t = std::move(spare_.back()), spare_.pop_back();
        }
        if (!t) t = std::make_unique<Tile>();
        world_->load(int(key >> 48), uint32_t(key & 0xffffff), uint32_t(key >> 24 & 0xffffff), *t);
        render::Planted planted;
        if (planting_ && !t->things.empty()) planting_->sort(*t, planted);
        std::lock_guard l(mutex_);
        done_.push_back({key, std::move(t), std::move(planted)});
        busy_.erase(std::find(busy_.begin(), busy_.end(), key));
    }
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
    wanted_.push_back({dist / float(tileSize(level)), key(level, x, y)});
}

void Terrain::visit(int level, uint32_t x, uint32_t y, int parent) {
    int s = resident_.at(key(level, x, y));
    Slot& t = slots_[size_t(s)];
    t.used = tick_;
    const double size = tileSize(level);
    const auto x0 = float(kX0 + x * size - camX_), y0 = float(kY0 + y * size - camY_);
    const float x1 = x0 + float(size), y1 = y0 + float(size), ex = frame.exag;
    const float z0 = t.lo * ex - float(camZ_) - 20, z1 = t.hi * ex - float(camZ_) + 30;
    if (outside(x0, y0, x1, y1, z0, z1)) return;
    const float dist = distance(x0, y0, x1, y1, z0, z1);
    const float fade = std::clamp(float((now_ - t.born) / 0.35), 0.0f, 1.0f);
    if (fade < 1) ++fading_;
    if (level == kThings && t.things >= 0) thingDraws_.push_back({s, x0, y0, float(size), fade, dist, z0, z1});

    if (level < kFinest && dist < reach_[level + 1] && !t.sea) {
        bool ready = true, need[4];
        for (uint32_t k = 0; k < 4; ++k) {
            uint32_t cx = x * 2 + (k & 1), cy = y * 2 + (k >> 1);
            const float h = float(size) / 2, u0 = x0 + (k & 1 ? h : 0), v0 = y0 + (k & 2 ? h : 0);
            need[k] = !outside(u0, v0, u0 + h, v0 + h, z0, z1);
            auto it = resident_.find(key(level + 1, cx, cy));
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
    d.origin[0] = x0, d.origin[1] = y0, d.size = float(size), d.reach = reach_[level];
    d.world[0] = int32_t(kX0 + x * size), d.world[1] = int32_t(kY0 + y * size);
    d.layer = uint32_t(s), d.parent = uint32_t(parent < 0 ? s : parent);
    d.parentOffset[0] = 0.5f * float(x & 1), d.parentOffset[1] = 0.5f * float(y & 1);
    d.fade = fade, d.level = uint32_t(level);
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
    gpu_->barrier(VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_MEMORY_READ_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    for (auto& g : take) {
        if (resident_.count(g.key)) continue;
        // The slot unused for longest; never one from this frame or the one still being drawn.
        int s = 0;
        for (int i = 1; i < kSlots; ++i) if (slots_[size_t(i)].used < slots_[size_t(s)].used) s = i;
        Slot& t = slots_[size_t(s)];
        if (t.used && t.used + 3 > tick_) break;
        if (t.key != ~0ull) resident_.erase(t.key);
        if (t.things >= 0) thingOwner_[t.things] = -1;
        t = Slot{};
        t.key = g.key, t.used = tick_, t.born = time, t.sea = g.tile->sea, t.lo = g.tile->lo, t.hi = g.tile->hi;
        for (int y = 0; y <= 32; ++y) for (int x = 0; x <= 32; ++x)
            t.coarse[y * 33 + x] = g.tile->height[(y * 8 + 1) * kHeightN + x * 8 + 1] * kHeightScale + kHeightBase;
        resident_[g.key] = s;
        auto copy = [&](const Image& im, const void* p, size_t bytes, uint32_t side) {
            Slice m = gpu_->alloc(bytes);
            std::memcpy(m.map, p, bytes);
            VkBufferImageCopy r{};
            r.bufferOffset = m.offset, r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, uint32_t(s), 1}, r.imageExtent = {side, side, 1};
            vkCmdCopyBufferToImage(gpu_->cmd, m.buffer, im.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
        };
        copy(heights_, g.tile->height, sizeof g.tile->height, kHeightN);
        copy(covers_, g.tile->cover, sizeof g.tile->cover, kCoverN);
        copy(lines_, g.tile->lines, sizeof g.tile->lines, kCoverN);
        copy(marks_, g.tile->marks, sizeof g.tile->marks, kCoverN);
        if (!g.tile->things.empty()) {
            int f = -1;
            for (int i = 0; i < kThingSlots; ++i) {
                if (thingOwner_[i] < 0) { f = i; break; }
                uint64_t u = slots_[size_t(thingOwner_[i])].used;
                if (u + 3 <= tick_ && (f < 0 || u < slots_[size_t(thingOwner_[f])].used)) f = i;
            }
            if (f >= 0) {
                if (thingOwner_[f] >= 0) slots_[size_t(thingOwner_[f])].things = -1;
                thingOwner_[f] = s, t.things = f;
                size_t bytes = std::min<size_t>(g.tile->things.size(), kThingMax) * sizeof(Thing);
                Slice m = gpu_->alloc(bytes);
                std::memcpy(m.map, g.tile->things.data(), bytes);
                VkBufferCopy r{m.offset, VkDeviceSize(f) * kThingMax * sizeof(Thing), bytes};
                vkCmdCopyBuffer(gpu_->cmd, m.buffer, things_.handle, 1, &r);
                std::copy(std::begin(g.tile->count), std::end(g.tile->count), t.count);
                t.planted = std::move(g.planted);
            }
        }
    }
    gpu_->barrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
    std::lock_guard l(mutex_);
    for (auto& g : take) if (spare_.size() < 48) spare_.push_back(std::move(g.tile));
    wake_.notify_all();
}

float Terrain::groundAt(double x, double y) const {
    for (int l = kFinest; l >= 0; --l) {
        double u = (x - kX0) / tileSize(l), v = (y - kY0) / tileSize(l);
        if (u < 0 || v < 0 || u >= (1 << l) || v >= (1 << l)) return 0;
        auto it = resident_.find(key(l, uint32_t(u), uint32_t(v)));
        if (it == resident_.end()) continue;
        const float* c = slots_[size_t(it->second)].coarse;
        double fx = (u - std::floor(u)) * 32, fy = (v - std::floor(v)) * 32;
        int i = std::min(31, int(fx)), j = std::min(31, int(fy));
        fx -= i, fy -= j;
        return float((c[j * 33 + i] * (1 - fx) + c[j * 33 + i + 1] * fx) * (1 - fy) + (c[(j + 1) * 33 + i] * (1 - fx) + c[(j + 1) * 33 + i + 1] * fx) * fy);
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
    frame.fog = float(32000 + cam.dist * 28), frame.snow = frame.wet = frame.cloud = frame.rain = 0, frame.season = season;
    frame.eye[0] = float(std::fmod(camX_ + 4194304, 65536)), frame.eye[1] = float(std::fmod(camY_ + 4194304, 65536));
    frame.mist = mist.much * (1 - step(9000, 26000, float(cam.dist))), frame.mistZ = float(mist.floor * cam.exaggeration() - camZ_), frame.mistDeep = float(mist.deep * cam.exaggeration());
    if (fair) return;
    const float map_ = step(40000, 300000, float(cam.dist));                            // 1: a map, lit like one
    const float up = sky.sun, day = step(-0.14f, 0.06f, up), low = 1 - step(0.02f, 0.45f, up), cloud = sky.cloud * (1 - map_);
    // The sun from where it stands, but no lower than 7 degrees, or shadows would run off the map. At night the moon, in the south.
    const float h = std::max(up, 0.12f), night = 1 - step(-0.16f, -0.08f, up);
    Vec3 sun{std::cos(h) * std::sin(sky.sunTurn), std::cos(h) * std::cos(sky.sunTurn), std::sin(h)};
    if (night > 0.5f) sun = {0.35f, -0.55f, 0.76f};
    frame.sun = map_ > 0.5f ? frame.sun : sun;
    const Vec3 warm = mix({1.35f, 1.22f, 1.0f}, {1.35f, 0.80f, 0.42f}, low), moon{0.075f, 0.095f, 0.14f};
    Vec3 direct = mix(times(moon, 1 - 0.7f * cloud), times(warm, day * (1 - 0.88f * cloud * cloud)), day);
    Vec3 ambient = mix({0.050f, 0.066f, 0.105f}, mix({0.32f, 0.38f, 0.46f}, {0.36f, 0.38f, 0.41f}, cloud), day);
    ambient = times(ambient, 1 - 0.22f * cloud * day);
    Vec3 over = mix({0.012f, 0.018f, 0.040f}, mix({0.17f, 0.33f, 0.62f}, {0.44f, 0.47f, 0.51f}, cloud), day);
    Vec3 far_ = mix({0.030f, 0.042f, 0.070f}, mix(mix({0.62f, 0.70f, 0.78f}, {0.86f, 0.62f, 0.42f}, low * (1 - cloud)), {0.52f, 0.55f, 0.58f}, cloud), day);
    frame.sunlit = mix(direct, frame.sunlit, map_), frame.skylit = mix(ambient, frame.skylit, map_), frame.zenith = mix(over, frame.zenith, map_), frame.horizon = mix(far_, frame.horizon, map_);
    frame.cloud = cloud, frame.snow = sky.snow * (1 - map_);
    frame.rain = (sky.snowing() ? -1.0f : 1.0f) * sky.rain * (1 - map_);
    frame.wet = std::clamp(sky.snowing() ? 0.0f : sky.rain * 1.5f, 0.0f, 1.0f) * (1 - map_);
    frame.fog *= 1 - 0.72f * std::min(1.0f, sky.rain / 2.5f) * (1 - map_);
    // Clouds go with the wind, faster than on the ground, and faster still than real so that one sees it.
    for (int i = 0; i < 2; ++i) drift_[i] = std::fmod(drift_[i] + (i ? sky.windY : sky.windX) * dt * 6 + 65536, 65536), frame.drift[i] = float(drift_[i]);
}

void Terrain::skies(const Weather& w, double hours) {
    const auto hour = int64_t(std::floor(hours));
    if (!w.ready() || hour == skyHour_) return;
    skyHour_ = hour;
    constexpr int N = Weather::kSide;
    Slice m = gpu_->alloc(size_t(N) * N * 4);
    auto byte = [](float v) { return uint8_t(std::clamp(v * 255, 0.0f, 255.0f)); };
    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
        const Sky s = w.at(double(hour), kX0 + (x + 0.5) * kRoot / N, kY0 + (y + 0.5) * kRoot / N);
        uint8_t* o = m.map + (y * N + x) * 4;
        o[0] = byte(s.snow / 60), o[1] = byte(s.mud), o[2] = byte(s.ice / 40), o[3] = byte(s.rain / 4);
    }
    VkBufferImageCopy r{};
    r.bufferOffset = m.offset, r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, r.imageExtent = {uint32_t(N), uint32_t(N), 1};
    gpu_->barrier(VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_MEMORY_READ_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkCmdCopyBufferToImage(gpu_->cmd, m.buffer, skies_.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
    gpu_->barrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
}

void Terrain::prepare(const Camera& cam, float aspect, float height, double time, double dt) {
    ++tick_, now_ = time;
    cam.eye(camX_, camY_, camZ_);
    cam.matrices(aspect, frame.viewProj, frame.invViewProj);
    double ex = cam.exaggeration();
    frame.exag = float(ex), frame.camZ = float(camZ_), frame.time = float(std::fmod(time, 3600.0));
    frame.screen[0] = height * aspect, frame.screen[1] = height;
    frame.pixel = float(2 * std::tan(Camera::kFov / 2) / height), frame.dist = float(cam.dist);
    light(cam, dt);
    frame.countries = countries_.address;
    // A level is good until its cells grow past about 1.4 pixels.
    for (int l = 0; l <= kFinest + 1; ++l) reach_[l] = float(tileSize(l) / kCells / (1.4 * frame.pixel));
    frame.reach13 = reach_[kThings];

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
    upload(time);
    drawn_.clear(), thingDraws_.clear(), wanted_.clear();
    pending_ = fading_ = 0;
    if (resident_.count(key(0, 0, 0))) visit(0, 0, 0, -1);
    else want(0, 0, 0, 0), ++pending_;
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
            int la = int(a.second >> 48), lb = int(b.second >> 48);
            return la != lb ? la > lb : a.first > b.first;
        });
    }
    wake_.notify_all();
    std::sort(drawn_.begin(), drawn_.end(), [](const Drawn& a, const Drawn& b) { return a.level > b.level; });      // near ones first
    stats.tiles = int(drawn_.size()), stats.resident = int(resident_.size()), stats.pending = pending_;
    Slice f = gpu_->alloc(sizeof frame);
    std::memcpy(f.map, &frame, sizeof frame);
    frameAddress = f.address;
    bridges_.prepare(cam.x, cam.y, cam.dist);
}

void Terrain::bind(VkPipeline p, VkPipelineLayout l) {
    vkCmdBindPipeline(gpu_->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
    vkCmdBindDescriptorSets(gpu_->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, l, 0, 1, &set_, 0, nullptr);
}

void Terrain::drawThings(VkPipeline p, float farthest) {
    VkCommandBuffer c = gpu_->cmd;
    if (thingDraws_.empty()) return;
    bind(p, thingLayout_);
    for (auto& d : thingDraws_) {
        Slot& t = slots_[size_t(d.slot)];
        if (d.dist > farthest) continue;
        int lod = d.dist > frame.reach13 * 0.16f;
        struct { VkDeviceAddress frame, things, mesh; float x, y, size, fade; } push{
            frameAddress, things_.address + VkDeviceSize(t.things) * kThingMax * sizeof(Thing), meshes_.address, d.x, d.y, d.size, d.fade};
        vkCmdPushConstants(c, thingLayout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
        uint32_t first = 0;
        for (int k = 0; k < kThingKinds; ++k) {
            if (t.count[k]) vkCmdDraw(c, mesh_[k][lod].count, t.count[k], mesh_[k][lod].first, first);
            first += t.count[k];
        }
        stats.things += int(first);
    }
    if (!planting_) return;
    plots_.clear();
    for (auto& d : thingDraws_) if (const Slot& t = slots_[size_t(d.slot)]; d.dist <= farthest)
        plots_.push_back({things_.address + VkDeviceSize(t.things) * kThingMax * sizeof(Thing), &t.planted, d.x, d.y, d.size, d.fade, d.z0, d.z1});
    models_->things({frameAddress, set_, planes_, farthest, p == thingShadow_}, plots_);
}

void Terrain::drawGround(VkPipeline p, int finerThan) {
    VkCommandBuffer c = gpu_->cmd;
    uint32_t n = 0;                                                     // tiles are sorted, finest first
    while (n < drawn_.size() && int(drawn_[n].level) > finerThan) ++n;
    if (!n) return;
    Slice s = gpu_->alloc(n * sizeof(Drawn));
    std::memcpy(s.map, drawn_.data(), n * sizeof(Drawn));
    VkDeviceAddress push[2] = {frameAddress, s.address};
    bind(p, groundLayout_);
    vkCmdPushConstants(c, groundLayout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, push);
    vkCmdBindIndexBuffer(c, index_.handle, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(c, indexCount_, n, 0, 0, 0);
}

void Terrain::shadows(const std::function<void()>& more) {
    std::sort(thingDraws_.begin(), thingDraws_.end(), [](auto& a, auto& b) { return a.dist < b.dist; });
    if (frame.shade <= 0) return;
    VkCommandBuffer c = gpu_->cmd;
    gpu_->toGeneral(shadow_);
    VkRenderingAttachmentInfo dep{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    dep.imageView = shadow_.view, dep.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
    dep.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, dep.storeOp = VK_ATTACHMENT_STORE_OP_STORE, dep.clearValue.depthStencil.depth = 1;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {kShadow, kShadow}}, ri.layerCount = 1, ri.pDepthAttachment = &dep;
    VkViewport vp{0, 0, float(kShadow), float(kShadow), 0, 1};
    vkCmdSetViewport(c, 0, 1, &vp), vkCmdSetScissor(c, 0, 1, &ri.renderArea);
    vkCmdBeginRendering(c, &ri);
    drawThings(thingShadow_, frame.shadeTexel * kShadow);
    bind(thingShadow_, thingLayout_), bridges_.draw(thingLayout_, frameAddress, camX_, camY_, frame.shadeTexel * kShadow);
    drawGround(groundShadow_, 10);
    if (more) more();
    vkCmdEndRendering(c);
    gpu_->barrier(VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
}

void Terrain::draw(const std::function<void()>& more) {
    stats.things = 0;
    drawThings(thing_, frame.reach13);
    bind(thing_, thingLayout_), bridges_.draw(thingLayout_, frameAddress, camX_, camY_, 16000);
    drawGround(ground_, -1);
    bind(sky_, thingLayout_);
    vkCmdPushConstants(gpu_->cmd, thingLayout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 8, &frameAddress);
    vkCmdDraw(gpu_->cmd, 3, 1, 0, 0);
    if (more) more();                                                   // after the sky, so that smoke can stand against it
    const float heavy = std::min(1.0f, std::fabs(frame.rain) / 2.0f) * std::clamp(2 - frame.dist / 2500, 0.0f, 1.0f);
    if (heavy > 0.02f) {
        // How the wind leans it, seen from where the camera looks.
        const float* m = frame.viewProj.m;
        const float right = m[0] * sky.windX + m[4] * sky.windY, l = std::sqrt(m[0] * m[0] + m[4] * m[4]) + 1e-9f;
        struct { VkDeviceAddress frame; float strength, lean; } push{frameAddress, heavy, std::clamp(right / l / (sky.snowing() ? 3.0f : 14.0f), -0.8f, 0.8f)};
        bind(rain_, thingLayout_);
        vkCmdPushConstants(gpu_->cmd, thingLayout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
        vkCmdDraw(gpu_->cmd, 3, 1, 0, 0);
    }
}
