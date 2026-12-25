#include "models.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <thread>
#include "models_vert.h"
#include "models_frag.h"
#include "models_cut_frag.h"
#include "models_broken_frag.h"
#include "models_shade_frag.h"
#include "models_contact_vert.h"
#include "models_things_vert.h"
#include "models_crown_vert.h"
#include "models_contact_frag.h"

namespace render {
namespace {
struct Shape { float lo[3], ext[3]; uint32_t kind, part, bones, pose; float shade[6]; uint32_t joints, spine, head, fine; };        // matches Shape in shaders/models.glsl; bones 0: made of parts
const float kPixel1080 = 2 * std::tan(float(Camera::kFov) / 2) / 1080;
}  // namespace

bool Models::readShapes(std::vector<std::vector<uint8_t>>& raw) const {
    // The far levels of everything; the rest comes in pieces, see bring().
    const auto& c = pack_.chunks[0];
    raw.resize(4), raw[3].resize(pack_.size(Pack::Tiny));
    if (!raw[3].empty() && !pack_.read(Pack::Tiny, 0, raw[3].data())) return raw.clear(), false;
    raw[0].resize(c.vertices * sizeof(Pack::Vertex)), raw[1].resize((c.indices * 2ull + 3) / 4 * 4), raw[2].resize(pack_.size(Pack::Poses));
    if (!pack_.read(Pack::Vertices, 0, raw[0].data()) || !pack_.read(Pack::Indices, 0, raw[1].data()) || !pack_.read(Pack::Poses, 0, raw[2].data())) return raw.clear(), false;
    for (auto& j : pack_.joints) {                                      // the joints lie behind the poses
        const float v[4] = {j.at[0], j.at[1], j.at[2], float(j.group)};
        raw[2].insert(raw[2].end(), reinterpret_cast<const uint8_t*>(v), reinterpret_cast<const uint8_t*>(v) + 16);
    }
    return true;
}
bool Models::load(const std::string& file, std::string& error) {
    if (!pack_.open(file, error)) return false;
    if (!pack_.far() && !readShapes(raw_)) return error = file + ": damaged", pack_.close(), false;
    return true;
}

bool Models::init(Gpu& gpu, const std::string& file, Textures land, Format colour, Format depth, int samples, int skip, std::string& error) {
    if (pack_.models.empty() && !load(file, error)) return false;
    auto no = [&](const char* why) { error = std::string(why) + ": the simple shapes stay", raw_.clear(), pack_.close(); return false; };
    if (!gpu.bc7) return no("this graphics card cannot read the textures of the models (BC7)");
    const char* few = std::getenv("WW2_PAGES");                          // for tests: how it goes with less room
    room_ = std::min(pack_.pages, few ? uint32_t(std::max(2, std::atoi(few))) : gpu.small ? kRoom / 2 << 2 * skip : kRoom);
    if (room_ > gpu.mostLayers) return no("this graphics card cannot take that many pages of textures");
    skip = std::clamp(skip, 0, int(pack_.mips) - 1);
    gpu_ = &gpu;
    const uint32_t side = pack_.side >> skip, mips = pack_.mips - uint32_t(skip);
    base_ = gpu.image({.width = side, .height = side, .layers = room_, .mips = mips, .format = Format::Bc7S, .array = true});
    surface_ = gpu.image({.width = side, .height = side, .layers = room_, .mips = mips, .format = Format::Bc7, .array = true});

    // A small picture of every page, which always stays.
    uint64_t pixels = 0;
    for (uint32_t m = kFifth; m < pack_.mips; ++m) pixels += uint64_t(pack_.side >> m) * (pack_.side >> m);
    small_ = pixels && pack_.size(Pack::Tiny) == pixels * 2 * pack_.pages && pack_.pages <= gpu.mostLayers;
    const uint32_t little = small_ ? pack_.side >> kFifth : 4, few_ = small_ ? pack_.mips - kFifth : 1, layers = small_ ? pack_.pages : 1;
    smallBase_ = gpu.image({.width = little, .height = little, .layers = layers, .mips = few_, .format = Format::Bc7S, .array = true});
    smallSurface_ = gpu.image({.width = little, .height = little, .layers = layers, .mips = few_, .format = Format::Bc7, .array = true});

    std::vector<Shape> shapes;
    for (auto& m : pack_.models) {
        const auto& b = pack_.shades[shapes.size()];
        Shape s{{m.lo[0], m.lo[1], m.lo[2]}, {m.ext[0], m.ext[1], m.ext[2]}, m.kind, m.part, 0, 0, {b.box[0], b.box[1], b.much, b.box[2], b.box[3], 0}, 0, 0, 0, m.fine()};
        if (m.kind == Pack::Gun) {                                      // on the road its trails lie between the wheels: half as wide as those stand apart
            const Pack::Part* wheel = nullptr;
            for (uint32_t k = 0; k < m.parts; ++k) if (const auto& q = pack_.parts[m.part + k]; q.moves == Pack::Wheel) {
                if (wheel) { s.shade[5] = 0.5f * std::hypot(q.pivot[0] - wheel->pivot[0], q.pivot[1] - wheel->pivot[1]) + 0.12f; break; }
                wheel = &q;
            }
        }
        if (m.skeleton != 0xffff) s.bones = pack_.skeletons[m.skeleton].bones, s.pose = pack_.skeletons[m.skeleton].pose;
        if (m.skeleton != 0xffff) {                                     // see readShapes()
            uint32_t first = 0;
            for (uint32_t k = 0; k < m.skeleton; ++k) first += pack_.skeletons[k].bones;
            s.joints = uint32_t((pack_.size(Pack::Poses) + 3) / 4 / 4) + first;
            for (uint32_t k = s.bones; k-- > 0;) {
                const uint32_t g = pack_.joints[first + k].group;
                if (g == 1) s.spine = k;
                if (g == 2) s.head = k;
            }
        }
        shapes.push_back(s);
    }
    auto table = [&](const void* data, size_t bytes) { Buffer b = gpu.buffer(std::max<size_t>(bytes, 16)); gpu.write(b, 0, data, bytes); return b; };
    // Pieces of shapes, in places of one size behind the far levels of everything, which always stay. A card of its own takes them all, up to
    // 400 MB of vertices; a small one a quarter of that.
    farV_ = pack_.chunks[0].vertices, farI_ = pack_.chunks[0].indices + (pack_.chunks[0].indices & 1), slotV_ = 1, slotI_ = 2;
    for (size_t i = 1; i < pack_.chunks.size(); ++i) slotV_ = std::max<uint64_t>(slotV_, pack_.chunks[i].vertices), slotI_ = std::max<uint64_t>(slotI_, pack_.chunks[i].indices);
    const uint64_t most = std::min<uint64_t>(few ? kVertices * room_ / std::min(pack_.pages, kRoom) : gpu.small ? kVertices : kVertices * 4, gpu.mostBytes / sizeof(Pack::Vertex));
    if (farV_ > gpu.mostBytes / sizeof(Pack::Vertex)) return no("this graphics card cannot take that many vertices in one buffer");
    const uint64_t slots = std::min<uint64_t>(pack_.chunks.size() - 1, most > farV_ ? (most - farV_) / slotV_ : 0);
    pieces_.start(pack_.chunks.size(), uint32_t(slots), 1), textures_.start(pack_.pages, room_);
    for (auto [b, l] : {std::pair{&vertices_, Pack::Vertices}, {&indices_, Pack::Indices}, {&poses_, Pack::Poses}}) *b = gpu.buffer(std::max<uint64_t>(l == Pack::Vertices ? (farV_ + slots * slotV_) * sizeof(Pack::Vertex) : l == Pack::Indices ? (farI_ + slots * slotI_) * 2 : (pack_.size(l) + 3) / 4 * 4 + pack_.joints.size() * 16, 16));      // the joints stand behind the poses
    shaped_ = false, frames_ = 0, near_.clear();
    chunkOf_.clear();
    for (auto& l : pack_.levels) chunkOf_.push_back(uint16_t(pack_.chunk(l)));
    if (!raw_.empty()) shape();
    shown_ = pack_.levels;
    for (auto& l : shown_) l.page = none(l.page);
    shapes_ = table(shapes.data(), shapes.size() * sizeof(Shape)), levels_ = table(shown_.data(), shown_.size() * sizeof(Pack::Level)), parts_ = table(pack_.parts.data(), pack_.parts.size() * sizeof(Pack::Part));

    set_ = gpu.textures({&base_, &surface_, &smallBase_, &smallSurface_});
    PipelineInfo p{.vert = models_vert, .frag = models_frag, .buffers = 6, .textures = {land, set_}, .colour = colour, .depth = depth, .samples = samples};
    solid_ = gpu.pipeline(p);
    p.frag = models_broken_frag;
    broken_ = gpu.pipeline(p);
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
    PipelineInfo c = d;
    c.vert = models_crown_vert, crown_ = gpu.pipeline(c);
    static constexpr uint16_t kHexagon[12] = {0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5};
    hexagon_ = table(kHexagon, sizeof kHexagon);
    thing_[0][0] = gpu.pipeline(p), thing_[1][0] = gpu.pipeline(d);
    count_.resize(pack_.models.size() * 16), pixels_.resize(count_.size());
    hay_.clear(), mills_.clear();
    for (auto& m : pack_.models) { const std::string_view n = pack_.names.data() + m.name; hay_.push_back(n.starts_with("Stook_") || n.starts_with("Haycock_") || n.starts_with("Hayrack_")), mills_.push_back(std::any_of(pack_.parts.begin() + m.part, pack_.parts.begin() + m.part + m.parts, [](const Pack::Part& q) { return q.moves != Pack::Fixed; })); }
    skip_ = skip, missing_ = 0, stop_ = false;
    last_ = 0;
    for (uint32_t i = 0; i < std::clamp(std::thread::hardware_concurrency() / 2, 1u, 4u); ++i) loaders_.emplace_back([this, i] { fetch(i == 0); });
    return true;
}

void Models::shape() {
    const Buffer* to[] = {&vertices_, &indices_, &poses_};
    for (size_t i = 0; i < 3; ++i) if (!raw_[i].empty()) gpu_->write(*to[i], 0, raw_[i].data(), raw_[i].size());
    uint64_t at = 0;
    if (small_) for (uint32_t p = 0; p < pack_.pages; ++p) for (const Image* i : {&smallBase_, &smallSurface_}) for (uint32_t m = kFifth; m < pack_.mips; ++m) {
        const uint32_t w = pack_.side >> m;
        gpu_->write(*i, {.layer = p, .mip = m - kFifth, .width = w, .height = w}, raw_[3].data() + at, uint64_t(w) * w), at += uint64_t(w) * w;
    }
    raw_.clear(), shaped_ = true;
}

// The level that can be drawn in place of this one, since the near ones come later than the far; and where its shape is.
uint32_t Models::level(const Pack::Model& m, uint32_t l, float pixels, int32_t& vertex, uint32_t& index) {
    uint16_t c = chunkOf_[m.level + l];
    if (c) pieces_.see(c, pixels);
    while (c && !pieces_.here(c) && l + 1 < m.levels) c = chunkOf_[m.level + ++l];
    const Pack::Level& q = pack_.levels[m.level + l];
    const Pack::Chunk& of = pack_.chunks[c];
    const uint64_t place = c ? uint64_t(pieces_.place(c)) : 0;
    vertex = int32_t((c ? farV_ + place * slotV_ : 0) + uint64_t(q.vertex) - of.vertex), index = uint32_t((c ? farI_ + place * slotI_ : 0) + q.index - of.index);
    return l;
}

void Models::fetch(bool first) {
    const bool far = pack_.far();
    if (far && first) {
        map::later = map::soon = true;                                  // at once, while the line has nothing to do but wait for the war to be set up: all houses, trees and men hang on it. Then before the globe's fine pictures, the weather and any texture
        std::vector<std::vector<uint8_t>> raw;
        if (!readShapes(raw)) fprintf(stderr, "the shapes of the models are damaged: none are drawn\n");
        std::lock_guard l(mutex_);
        raw_ = std::move(raw);
    }
    for (;;) {
        Page p{};
        Near n{};
        int piece = -1;
        {
            std::unique_lock l(mutex_);
            // Few wait here unpacked: they are large.
            wake_.wait(l, [&] { return stop_ || (shaped_ && near_.size() < 4 && !pieces_.next.empty()) || ((shaped_ || !far) && come_.size() < 2 && !textures_.next.empty()); });
            if (stop_) return;
            if (shaped_ && near_.size() < 4 && !pieces_.next.empty()) piece = pieces_.take(), map::later = !pieces_.shown(size_t(piece));
            else p.page = uint32_t(textures_.take()), map::later = true, map::soon = textures_.shown(p.page);          // in plain colours a house is there all the same: the land goes first
        }
        if (piece >= 0) {
            const auto& c = pack_.chunks[n.chunk = size_t(piece)];
            n.v.resize(c.vertices * sizeof(Pack::Vertex)), n.i.resize(c.indices * 2ull);
            if (!pack_.read(Pack::Vertices, uint32_t(piece), n.v.data()) || !pack_.read(Pack::Indices, uint32_t(piece), n.i.data())) { fprintf(stderr, "a piece of the models' shapes is damaged: they stay coarse\n"); continue; }
            std::lock_guard l(mutex_);
            near_.push_back(std::move(n));
            continue;
        }
        p.base.resize(pack_.pageBytes()), p.surface.resize(pack_.pageBytes());
        p.good = pack_.read(Pack::Base, p.page, p.base.data()) && pack_.read(Pack::Surface, p.page, p.surface.data());
        std::lock_guard l(mutex_);
        come_.push_back(std::move(p));
    }
}

// Its place among the pages on the card, somebody else's if need be; false if there is none for it any more.
bool Models::place(Page& p) {
    int32_t old;
    if (!textures_.put(p.page, old)) return false;
    if (old >= 0) {
        for (size_t i = 0; i < shown_.size(); ++i) if (pack_.levels[i].page == uint32_t(old)) shown_[i].page = none(uint32_t(old));
        gpu_->write(levels_, 0, shown_.data(), shown_.size() * sizeof(Pack::Level));
    }
    return p.begun = true;
}

void Models::arrive() {
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(), passed = std::min(now - last_, 1.0);
    // 0.75 GB a second, so that no picture waits for it; a slow machine does not need more pictures for the same.
    uint64_t budget = uint64_t(std::clamp(passed * 750e6, 3e6, 23e6));
    last_ = now;
    std::unique_lock l(mutex_);
    if (!shaped_ && !raw_.empty()) shape();
    while (shaped_ && budget && !near_.empty()) {
        const Near n = std::move(near_.front());
        near_.erase(near_.begin());
        int32_t old;
        if (!pieces_.put(n.chunk, old)) continue;
        const uint64_t place = uint64_t(pieces_.place(n.chunk));
        gpu_->write(vertices_, (farV_ + place * slotV_) * sizeof(Pack::Vertex), n.v.data(), n.v.size()), gpu_->write(indices_, (farI_ + place * slotI_) * 2, n.i.data(), n.i.size());
        budget -= std::min<uint64_t>(budget, n.v.size() + n.i.size());
    }
    // A file is read ahead while there is room; from a server only pages of textures, one after the other.
    pieces_.picture(float(passed), pack_.far() ? 0 : 4), textures_.picture(float(passed), pack_.far() ? frames_ > kFirst : 4);
    missing_ = (wanted_ && !shaped_) + pieces_.missing + textures_.missing, ++frames_;
    stats.pieces = pieces_.wanted, stats.pages = textures_.wanted, stats.starved = pieces_.starved + textures_.starved;
    wake_.notify_all();
    while (budget && !come_.empty()) {
        // The loaders only add behind it, and wait while there are two.
        Page p = std::move(come_.front());
        come_.erase(come_.begin());
        l.unlock();
        if (!p.good) fprintf(stderr, "page %u of the models is damaged: they stay plain\n", p.page), p.mip = pack_.mips;
        else if (!p.begun) {
            l.lock();
            if (!place(p)) continue;                    // nobody wants it any more
            l.unlock();
        }
        while (budget && p.mip < pack_.mips) {
            const uint32_t w = pack_.side >> p.mip, rows = std::min(w - p.row, 256u);
            const uint64_t bytes = uint64_t(w) * rows;         // a byte a pixel, in rows of blocks four high
            if (int(p.mip) >= skip_) {
                const Part part{.layer = uint32_t(textures_.place(p.page)), .mip = p.mip - uint32_t(skip_), .y = p.row, .width = w, .height = rows};
                gpu_->write(base_, part, p.base.data() + p.at, bytes), gpu_->write(surface_, part, p.surface.data() + p.at, bytes);
                budget -= std::min(budget, bytes * 2);
            }
            p.at += bytes, p.row += rows;
            if (p.row == w) p.row = 0, ++p.mip;
        }
        l.lock();
        if (p.mip < pack_.mips) { come_.insert(come_.begin(), std::move(p)); break; }
        wake_.notify_all();
        if (!p.good) continue;
        for (size_t i = 0; i < shown_.size(); ++i) if (pack_.levels[i].page == p.page) shown_[i].page = uint32_t(textures_.place(p.page));
        gpu_->write(levels_, 0, shown_.data(), shown_.size() * sizeof(Pack::Level));
    }
}

void Models::shutdown() {
    if (!gpu_) { raw_.clear(), pack_.close(); return; }
    { std::lock_guard l(mutex_); stop_ = true; }
    wake_.notify_all();
    for (auto& t : loaders_) t.join();
    loaders_.clear(), come_.clear();
    for (auto* b : {&vertices_, &indices_, &shapes_, &levels_, &parts_, &poses_, &hexagon_}) gpu_->destroy(*b);
    for (auto* i : {&base_, &surface_, &smallBase_, &smallSurface_}) gpu_->destroy(*i);
    for (auto* p : {&broken_, &solid_, &cut_, &solidShadow_, &cutShadow_, &contact_, &thing_[0][0], &thing_[0][1], &thing_[1][0], &thing_[1][1], &crown_}) gpu_->destroy(*p);
    gpu_->destroy(set_);
    gpu_ = nullptr;
    list_.clear(), key_.clear(), count_.clear(), batches_.clear(), pack_.close();
}

uint32_t Models::step(int clip, float phase) const {
    if (clip < 0) return 0;
    const Pack::Clip& c = pack_.clips[size_t(clip)];
    const float f = c.loop ? (phase - std::floor(phase)) * float(c.count) : std::clamp(phase, 0.0f, 1.0f) * float(c.count - 1);
    const uint32_t a = std::min(uint32_t(f), c.count - 1), b = c.loop ? (a + 1) % c.count : std::min(a + 1, c.count - 1);
    return (c.first + a) | (c.first + b) << 13 | uint32_t(std::clamp(f - float(a), 0.0f, 1.0f) * 63 + 0.5f) << 26;      // 8192 steps a skeleton: tools/assets/common/pack.py watches it
}

uint32_t Models::rides(float steer, float up, float roll, float rise) {
    auto q = [](float v, float most) { return uint32_t(uint8_t(int8_t(std::lround(std::clamp(v / most, -1.0f, 1.0f) * 127)))); };
    return q(steer, 0.7f) | q(up, 0.15f) << 8 | q(roll, 0.15f) << 16 | q(rise, 0.3f) << 24;          // as in shaders/models_vertex.glsl
}

void Models::begin(float pixel) {
    list_.clear(), key_.clear(), batches_.clear(), stats = {};
    std::fill(count_.begin(), count_.end(), 0u);
    far_ = pixel / kPixel1080 / fine, pixel_ = pixel;
    std::fill(pixels_.begin(), pixels_.end(), 0.0f);
    if (gpu_) arrive();
}
uint32_t Models::Instance::thrown(Vec3 d, float strength) {       // as shaders/models_light.glsl reads it
    const auto much = uint32_t(std::clamp(strength, 0.0f, 1.0f) * 15 + 0.5f);
    const float l = std::fabs(d.x) + std::fabs(d.y) + std::fabs(d.z);
    if (!much || l <= 0) return 0;
    float x = d.x / l, y = d.y / l;
    if (d.z < 0) { const float w = x; x = (1 - std::fabs(y)) * (x >= 0 ? 1.0f : -1.0f), y = (1 - std::fabs(w)) * (y >= 0 ? 1.0f : -1.0f); }
    return uint32_t((x + 1) * 31.5f + 0.5f) | uint32_t((y + 1) * 31.5f + 0.5f) << 6 | much << 12;
}
// How many pixels it covers, roughly: a ball around it, seen from so far.
float Models::covers(const Pack::Model& m, float scale, float dist) const {
    const float across = std::hypot(m.ext[0], m.ext[1], m.ext[2]) * 0.5f * scale / (std::max(dist, 5.0f) * pixel_);
    return across * across;
}
float Models::great(const Pack::Model& m) { return std::clamp(std::max({-m.foot[0], -m.foot[1], m.foot[3], m.foot[4], m.foot[5] * 0.6f}) / 8, 1.0f, 6.0f); }
void Models::mark(const Instance& i, float dist) { add(i, dist * kReach[0] / kHouse[0] / great(pack_.models[i.model])); }
void Models::add(const Instance& i, float dist, bool broken) {
    const Pack::Model& m = pack_.models[i.model];
    const float d = dist * far_ / std::max(i.scale, 0.05f);
    const uint32_t level = std::min(uint32_t(m.fine() && d > kClose) + uint32_t(d > kReach[0]) + uint32_t(d > kReach[1]) + uint32_t(d > kReach[2]), m.levels - 1u), key = i.model * 16 + (broken ? 8 : 0) + level;
    list_.push_back(i), key_.push_back(key), ++count_[key], pixels_[key] += covers(m, i.scale, dist);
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
            batches_.push_back({uint32_t(k / 16), uint32_t(k % 8), s.first + n, count_[k], (k & 8) != 0, pixels_[k]});
            stats.triangles += int(pack_.levels[pack_.models[k / 16].level + k % 8].indices / 3 * count_[k]);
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

// The shapes are; or else they are wanted.
bool Models::here() {
    if (!shaped_ && !wanted_) { std::lock_guard l(mutex_); wanted_ = true; }
    return shaped_;
}

void Models::draw(Textures land, bool sun) {
    if (batches_.empty() || !here()) return;
    if (sun) land = {};
    gpu_->indices(indices_, true);
    struct { uint32_t level, sun; } push{0, sun};
    if (!sun) {                                                         // the ground first, dark under what stands on it
        use(contact_, instances_, land);
        gpu_->constants(push);
        for (const Batch& b : batches_) {
            const auto kind = pack_.models[b.model].kind;
            if (b.level < (pack_.models[b.model].fine() ? 3u : 2u) && kind != Pack::Aircraft && kind != Pack::House && kind != Pack::Tree && kind != Pack::Ship) gpu_->draw(6, b.count, 0, b.first);
        }
    }
    for (int holes = 0; holes < 2; ++holes) {
        const void* bound = nullptr;
        for (const Batch& b : batches_) {
            const Pack::Model& m = pack_.models[b.model];
            int32_t vertex;
            uint32_t index;
            push.level = m.level + level(m, std::min(b.level + uint32_t(sun), m.levels - 1u), sun ? 0 : b.pixels, vertex, index);        // a shadow is taken from the next coarser level
            const Pack::Level& l = pack_.levels[push.level];
            const uint32_t count = holes ? l.indices - l.solid : l.solid;
            if (!count) continue;
            if (!sun) textures_.see(l.page, b.pixels);
            const Pipeline& p = sun ? holes ? cutShadow_ : solidShadow_ : holes ? cut_ : b.broken ? broken_ : solid_;
            if (bound != p.handle) use(p, instances_, land), bound = p.handle;
            gpu_->constants(push);
            gpu_->drawIndexed(count, b.count, index + (holes ? l.solid : 0), vertex, b.first);
        }
    }
}

void Models::things(const ThingView& v, std::span<const ThingTile> tiles) {
    // Trees are many and thin, so they change sooner than houses.
    static constexpr float kTree[3] = {70, 220, 700};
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
        // How far a square is, or -1: out of sight, with things in it that reach `by` metres beyond it.
        float most = 0;
        auto visible = [&](uint32_t q, float by) {
            uint32_t i, j;
            Planting::corner(q, i, j);
            const float x = t.x + float(i) * cell, y = t.y + float(j) * cell;
            const float far = std::max(0.0f, apart(x, y, cell) - by + 15);
            if (far > most) return -1.0f;
            const float high = std::max(0.0f, by - 15);
            auto beyond = [&](const float* a, float by) { return a[0] * (a[0] > 0 ? x + cell + by : x - by) + a[1] * (a[1] > 0 ? y + cell + by : y - by) + a[2] * (a[2] > 0 ? t.z1 + high : t.z0) + a[3] < 0; };
            for (int p = 0; p < 5; ++p) if (beyond(v.planes[p], v.sun ? std::max(by, v.shadow) : by)) return -1.0f;       // and its shadow too
            for (int p = 0; v.sun && p < 4; ++p) if (beyond(v.light[p], by)) return -1.0f;
            return far;
        };
        const float edge = apart(t.x, t.y, t.size);
        most = std::min(v.farthest, t.reach);
        if (!whole) for (uint32_t q = 0; q < uint32_t(Planted::kSquares); ++q) d[q] = visible(q, 15);
        for (const Planted::Group& g : t.plan->groups) {
            const Pack::Model& m = pack_.models[g.model];
            const bool low = m.kind == Pack::Tree && m.foot[5] * g.fit < 1.6f, hay = g.model < hay_.size() && hay_[g.model];        // fern and reeds; stooks: terrain.frag goes on with spots where they end
            const bool plant = m.kind == Pack::Tree || hay;
            if ((whole && (low || hay)) || (plant && edge > v.plants)) continue;
            const bool mark = g.kind == map::Monument;              // large, so its levels change farther off, and it stands as long as its tile is there: marks.cpp goes on where that ends
            most = mark ? 1e9f : std::min(v.farthest, plant ? v.plants : t.reach);
            if (whole && !mark) { runs_.push_back({uint32_t(k), g.model, m.levels - 1u, g.first, g.at[Planted::kSquares], g.fit, covers(m, g.fit, apart(t.x, t.y, t.size) + t.size / 2) * float(g.at[Planted::kSquares])}); continue; }
            const float times = mark ? great(m) : 1, reach[3] = {(m.kind == Pack::Tree ? kTree : kHouse)[0] * times, (m.kind == Pack::Tree ? kTree : kHouse)[1] * times, (m.kind == Pack::Tree ? kTree : kHouse)[2] * times};
            // A landmark reaches far beyond its square; fern and reeds end where nobody can tell them any more.
            const float wide = std::max({-m.foot[0], -m.foot[1], m.foot[3], m.foot[4], mark ? m.foot[5] * 0.7f : 0.0f, mark ? 11.0f : 0.0f}) * 1.45f * g.fit, last = low ? 560.0f : hay ? 700.0f : m.kind == Pack::Tree && m.foot[5] * g.fit < 3.4f ? (v.sun ? 1600.0f : 3200.0f) : 1e9f;       // bushes: two pixels high
            int open = -1;                                              // the level of the run being gathered
            uint32_t from = 0;
            float pixels = 0;
            auto close = [&](uint32_t to) { if (open >= 0 && g.at[to] > g.at[from]) runs_.push_back({uint32_t(k), g.model, uint32_t(open), g.first + g.at[from], uint32_t(g.at[to] - g.at[from]), g.fit, pixels}); };
            for (uint32_t q = 0; q < uint32_t(Planted::kSquares); ++q) {
                if (g.at[q + 1] == g.at[q]) continue;                   // nothing of it here: the run goes on
                int level = -1;
                float near = d[q];
                if (wide > 15) near = visible(q, wide);
                if (near >= 0 && near <= most && near * far_ < last) { const float e = near * far_; level = int(e > reach[0]) + int(e > reach[1]) + int(e > reach[2]), level = std::min(level + (v.sun ? level && m.kind == Pack::Tree ? 2 : 1 : 0), int(m.levels) - 1); }
                if (level != open) close(q), open = level, from = q, pixels = 0;
                if (level >= 0) pixels += covers(m, g.fit, near + cell / 3) * float(g.at[q + 1] - g.at[q]);
            }
            close(Planted::kSquares);
        }
    }
    if (runs_.empty() || !here()) return;
    gpu_->indices(indices_, true);
    struct { uint32_t level, sun; float x, y, size, fade, fit; uint32_t model; float reach; } push{0, v.sun, 0, 0, 0, 0, 1, 0, 0};
    // Far off a wood's shadow is one of plain shapes: models_crown.vert.
    const auto plain = [&](const Run& r) { const Pack::Model& m = pack_.models[r.model]; return v.sun && v.leaves && m.kind == Pack::Tree && r.level + 1u == m.levels && pack_.levels[m.level + r.level].vertices > 12; };
    for (int holes = 0; holes < 2; ++holes) {
        bool bound = false;
        for (const Run& r : runs_) {
            if (plain(r)) continue;
            int32_t vertex;
            uint32_t index;
            const uint32_t which = pack_.models[r.model].level + level(pack_.models[r.model], r.level, v.sun ? 0 : r.pixels, vertex, index);
            const Pack::Level& l = pack_.levels[which];
            const uint32_t count = holes ? l.indices - l.solid : l.solid;
            if (!count) continue;
            if (!v.sun) textures_.see(l.page, r.pixels);
            if (!bound) use(thing_[v.sun][holes], v.things, v.sun ? Textures{} : v.land), bound = true;
            const ThingTile& t = tiles[r.tile];
            push.x = t.x, push.y = t.y, push.size = t.size, push.fade = t.fade, push.level = which, push.sun = (v.sun ? 1u : r.level * 2) | uint32_t(mills_[r.model]) << 8, push.model = r.model, push.fit = r.fit, push.reach = t.reach;       // how coarse it is, for the leaves of a crown; and whether something on it turns
            gpu_->constants(push);
            gpu_->drawIndexed(count, r.count, index + (holes ? l.solid : 0), vertex, t.first + r.first);
            stats.mapTriangles += int(count / 3 * r.count), ++stats.mapDraws;
        }
    }
    bool bound = false;
    for (const Run& r : runs_) if (plain(r)) {
        if (!bound) use(crown_, v.things, Textures{}), gpu_->indices(hexagon_, true), bound = true;
        const ThingTile& t = tiles[r.tile];
        push.x = t.x, push.y = t.y, push.size = t.size, push.fade = t.fade, push.model = r.model, push.fit = r.fit, push.reach = t.reach;
        gpu_->constants(push);
        gpu_->drawIndexed(12, r.count, 0, 0, t.first + r.first);
        stats.mapTriangles += int(4 * r.count), ++stats.mapDraws;
    }
}
}  // namespace render
