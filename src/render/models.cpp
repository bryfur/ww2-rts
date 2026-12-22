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
struct Tables { VkDeviceAddress shapes, levels, parts, poses, vertices; };
const float kPixel1080 = 2 * std::tan(float(Camera::kFov) / 2) / 1080;
size_t up16(size_t n) { return (n + 15) / 16 * 16; }
}  // namespace

bool Models::init(Gpu& gpu, const std::string& file, VkDescriptorSetLayout land, VkFormat colour, VkFormat depth, VkSampleCountFlagBits samples, int skip, std::string& error) {
    if (!pack_.open(file, error)) return false;
    skip = std::clamp(skip, 0, int(pack_.mips) - 1);
    gpu_ = &gpu;
    const uint32_t side = pack_.side >> skip, mips = pack_.mips - uint32_t(skip);
    constexpr auto usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    base_ = gpu.image(side, side, pack_.pages, VK_FORMAT_BC7_SRGB_BLOCK, usage, VK_SAMPLE_COUNT_1_BIT, true, mips);
    surface_ = gpu.image(side, side, pack_.pages, VK_FORMAT_BC7_UNORM_BLOCK, usage, VK_SAMPLE_COUNT_1_BIT, true, mips);

    std::vector<Shape> shapes;
    for (auto& m : pack_.models) {
        Shape s{{m.lo[0], m.lo[1], m.lo[2]}, {m.ext[0], m.ext[1], m.ext[2]}, m.kind, m.part, 0, 0, {m.foot[0], m.foot[1], m.foot[2], m.foot[3], m.foot[4], m.foot[5]}};
        if (m.skeleton != 0xffff) s.bones = pack_.skeletons[m.skeleton].bones, s.pose = pack_.skeletons[m.skeleton].pose;
        shapes.push_back(s);
    }
    const size_t vb = pack_.size(Pack::Vertices), ib = pack_.size(Pack::Indices), pb = pack_.size(Pack::Poses);
    const size_t mb = shapes.size() * sizeof(Shape), lb = pack_.levels.size() * sizeof(Pack::Level), ob = pack_.parts.size() * sizeof(Pack::Part);
    const size_t am = up16(sizeof(Tables)), al = am + up16(mb), ao = al + up16(lb), ap = ao + up16(ob), tb = ap + up16(pb + 16);
    constexpr auto store = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    vertices_ = gpu.buffer(vb, store, false), indices_ = gpu.buffer(ib, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false), tables_ = gpu.buffer(tb, store, false);

    std::atomic<bool> good = true;
    {
        const size_t vi = up16(vb), vt = vi + up16(ib);
        Buffer s = gpu.buffer(vt + tb, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        // Unpacking reads what it has just written, and staging memory is very slow to read: so by way of ordinary memory.
        std::vector<uint8_t> own(std::max({vb, ib, pb}));
        auto get = [&](Pack::Large l, size_t n, size_t to) { return !n || (pack_.read(l, 0, own.data()) && std::memcpy(s.map + to, own.data(), n)); };
        good = get(Pack::Vertices, vb, 0) && get(Pack::Indices, ib, vi) && get(Pack::Poses, pb, vt + ap);
        const Tables t{tables_.address + am, tables_.address + al, tables_.address + ao, tables_.address + ap, vertices_.address};
        std::memcpy(s.map + vt, &t, sizeof t), std::memcpy(s.map + vt + am, shapes.data(), mb), std::memcpy(s.map + vt + al, pack_.levels.data(), lb), std::memcpy(s.map + vt + ao, pack_.parts.data(), ob);
        gpu.now([&](VkCommandBuffer c) {
            gpu.toGeneral(base_), gpu.toGeneral(surface_);
            VkBufferCopy a{0, 0, vb}, b{vi, 0, ib}, d{vt, 0, tb};
            vkCmdCopyBuffer(c, s.handle, vertices_.handle, 1, &a), vkCmdCopyBuffer(c, s.handle, indices_.handle, 1, &b), vkCmdCopyBuffer(c, s.handle, tables_.handle, 1, &d);
        });
        gpu.destroy(s);
    }
    // The pages, a few at a time, by several threads.
    const uint64_t room = up16(pack_.pageBytes());
    const uint32_t both = pack_.pages * 2, some = std::min(both, 16u);
    Buffer s = gpu.buffer(room * some, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    for (uint32_t from = 0; from < both && good; from += some) {
        const uint32_t n = std::min(some, both - from);
        std::atomic<uint32_t> next = 0;
        auto work = [&] {
            std::vector<uint8_t> own(room);
            for (uint32_t k; (k = next++) < n;)
                if (pack_.read((from + k) & 1 ? Pack::Surface : Pack::Base, (from + k) / 2, own.data())) std::memcpy(s.map + room * k, own.data(), room);
                else good = false;
        };
        std::vector<std::thread> crew;
        for (uint32_t i = 1; i < std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u); ++i) crew.emplace_back(work);
        work();
        for (auto& t : crew) t.join();
        gpu.now([&](VkCommandBuffer c) {
            for (uint32_t k = 0; k < n; ++k) {
                std::vector<VkBufferImageCopy> r;
                uint64_t at = room * k;
                for (uint32_t m = 0; m < pack_.mips; ++m) {
                    const uint32_t w = pack_.side >> m;
                    if (int(m) >= skip) r.push_back({at, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, m - uint32_t(skip), (from + k) / 2, 1}, {0, 0, 0}, {w, w, 1}});
                    at += uint64_t(w) * w;
                }
                vkCmdCopyBufferToImage(c, s.handle, ((from + k) & 1 ? surface_ : base_).handle, VK_IMAGE_LAYOUT_GENERAL, uint32_t(r.size()), r.data());
            }
        });
    }
    gpu.destroy(s);
    if (!good) { error = file + ": damaged", shutdown(); return false; }

    setLayout_ = gpu.setLayout(2), set_ = gpu.set(setLayout_);
    gpu.write(set_, 0, base_, Gpu::Slanted), gpu.write(set_, 1, surface_, Gpu::Slanted);
    layout_ = gpu.layout(32, land, setLayout_);
    PipelineInfo p{models_vert, models_frag, layout_, colour, depth, samples};
    solid_ = gpu.pipeline(p);
    p.frag = models_cut_frag;
    cut_ = gpu.pipeline(p);
    PipelineInfo g{models_contact_vert, models_contact_frag, layout_, colour, depth, samples};
    g.write = false, g.blend = true;
    contact_ = gpu.pipeline(g);
    PipelineInfo d{models_vert, {}, layout_, VK_FORMAT_UNDEFINED, VK_FORMAT_D32_SFLOAT};
    d.compare = VK_COMPARE_OP_LESS_OR_EQUAL, d.bias = 1.5f;
    solidShadow_ = gpu.pipeline(d);
    d.frag = models_shade_frag;
    cutShadow_ = gpu.pipeline(d);
    thingLayout_ = gpu.layout(56, land, setLayout_);
    p.vert = d.vert = models_things_vert, p.layout = d.layout = thingLayout_;
    thing_[0][1] = gpu.pipeline(p), thing_[1][1] = gpu.pipeline(d);
    p.frag = models_frag, d.frag = {};
    thing_[0][0] = gpu.pipeline(p), thing_[1][0] = gpu.pipeline(d);
    count_.resize(pack_.models.size() * 4);
    return true;
}

void Models::shutdown() {
    if (!gpu_) return;
    gpu_->waitIdle();
    for (auto* b : {&vertices_, &indices_, &tables_}) gpu_->destroy(*b);
    for (auto* i : {&base_, &surface_}) gpu_->destroy(*i);
    for (auto* p : {&solid_, &cut_, &solidShadow_, &cutShadow_, &contact_, &thing_[0][0], &thing_[0][1], &thing_[1][0], &thing_[1][1]}) vkDestroyPipeline(gpu_->device, *p, nullptr), *p = VK_NULL_HANDLE;
    vkDestroyPipelineLayout(gpu_->device, layout_, nullptr), vkDestroyPipelineLayout(gpu_->device, thingLayout_, nullptr), vkDestroyDescriptorSetLayout(gpu_->device, setLayout_, nullptr);
    layout_ = thingLayout_ = VK_NULL_HANDLE, setLayout_ = VK_NULL_HANDLE, gpu_ = nullptr;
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
    Slice s = gpu_->alloc(list_.size() * sizeof(Instance));
    instances_ = s.address;
    std::vector<uint32_t> at(count_.size());
    uint32_t n = 0;
    for (size_t k = 0; k < count_.size(); ++k) {
        at[k] = n;
        if (count_[k]) {
            batches_.push_back({uint32_t(k / 4), uint32_t(k % 4), n, count_[k]});
            stats.triangles += int(pack_.levels[pack_.models[k / 4].level + k % 4].indices / 3 * count_[k]);
        }
        n += count_[k];
    }
    for (size_t i = 0; i < list_.size(); ++i) std::memcpy(s.map + sizeof(Instance) * at[key_[i]]++, &list_[i], sizeof(Instance));
    stats.things = int(list_.size()), stats.draws = int(batches_.size());
}

void Models::draw(VkDeviceAddress frame, VkDescriptorSet land, bool sun) {
    if (batches_.empty()) return;
    VkCommandBuffer c = gpu_->cmd;
    const VkDescriptorSet sets[2] = {land, set_};
    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 2, sets, 0, nullptr);
    vkCmdBindIndexBuffer(c, indices_.handle, 0, VK_INDEX_TYPE_UINT16);
    struct { VkDeviceAddress frame, instances, tables; uint32_t level, sun; } push{frame, instances_, tables_.address, 0, sun};
    if (!sun) {                                                         // the ground first, dark under what stands on it
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, contact_);
        vkCmdPushConstants(c, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
        for (const Batch& b : batches_) {
            const auto kind = pack_.models[b.model].kind;
            if (b.level < 2 && kind != Pack::Aircraft && kind != Pack::House && kind != Pack::Tree) vkCmdDraw(c, 6, b.count, 0, b.first);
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
            if (!bound) vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, sun ? holes ? cutShadow_ : solidShadow_ : holes ? cut_ : solid_), bound = true;
            vkCmdPushConstants(c, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
            vkCmdDrawIndexed(c, count, b.count, l.index + (holes ? l.solid : 0), l.vertex, b.first);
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
            if (!v.sun) for (int p = 0; p < 5; ++p) {
                const float* a = v.planes[p];
                if (a[0] * (a[0] > 0 ? x + cell + 15 : x - 15) + a[1] * (a[1] > 0 ? y + cell + 15 : y - 15) + a[2] * (a[2] > 0 ? t.z1 : t.z0) + a[3] < 0) { d[q] = -1; break; }
            }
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
                if (d[q] >= 0) { const float e = d[q] * far_; level = std::min(int(e > reach[0]) + int(e > reach[1]) + int(e > reach[2]) + int(v.sun), int(m.levels) - 1); }
                if (level != open) close(q), open = level, from = q;
            }
            close(Planted::kSquares);
        }
    }
    if (runs_.empty()) return;
    VkCommandBuffer c = gpu_->cmd;
    const VkDescriptorSet sets[2] = {v.land, set_};
    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, thingLayout_, 0, 2, sets, 0, nullptr);
    vkCmdBindIndexBuffer(c, indices_.handle, 0, VK_INDEX_TYPE_UINT16);
    struct { VkDeviceAddress frame, things, tables; uint32_t level, sun; float x, y, size, fade, fit; uint32_t model; } push{v.frame, 0, tables_.address, 0, v.sun, 0, 0, 0, 0, 1, 0};
    static_assert(sizeof push == 56);
    for (int holes = 0; holes < 2; ++holes) {
        bool bound = false;
        for (const Run& r : runs_) {
            const Pack::Level& l = pack_.levels[pack_.models[r.model].level + r.level];
            const uint32_t count = holes ? l.indices - l.solid : l.solid;
            if (!count) continue;
            if (!bound) vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, thing_[v.sun][holes]), bound = true;
            const ThingTile& t = tiles[r.tile];
            push.things = t.things, push.x = t.x, push.y = t.y, push.size = t.size, push.fade = t.fade, push.level = pack_.models[r.model].level + r.level, push.model = r.model, push.fit = r.fit;
            vkCmdPushConstants(c, thingLayout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
            vkCmdDrawIndexed(c, count, r.count, l.index + (holes ? l.solid : 0), l.vertex, r.first);
            stats.mapTriangles += int(count / 3 * r.count), ++stats.mapDraws;
        }
    }
}
}  // namespace render
