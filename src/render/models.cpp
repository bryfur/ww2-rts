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
#include "models_contact_frag.h"

namespace render {
namespace {
struct Shape { float lo[3], ext[3]; uint32_t kind, part, bones, pose; float shade[6]; uint32_t joints, spine, head; };        // matches Shape in shaders/models.glsl; bones 0: made of parts
const float kPixel1080 = 2 * std::tan(float(Camera::kFov) / 2) / 1080;
}  // namespace

bool Models::readShapes(std::vector<std::vector<uint8_t>>& raw) const {
    // The far levels of everything; the rest comes in pieces, see bring().
    const auto& c = pack_.chunks[0];
    raw.resize(3);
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
    room_ = std::min(pack_.pages, few ? uint32_t(std::max(2, std::atoi(few))) : gpu.small ? kRoom / 2 : kRoom);
    if (room_ > gpu.mostLayers) return no("this graphics card cannot take that many pages of textures");
    if (pack_.chunks[0].vertices * sizeof(Pack::Vertex) > gpu.mostBytes) return no("this graphics card cannot take that many vertices in one buffer");
    skip = std::clamp(skip, 0, int(pack_.mips) - 1);
    gpu_ = &gpu;
    const uint32_t side = pack_.side >> skip, mips = pack_.mips - uint32_t(skip);
    base_ = gpu.image({.width = side, .height = side, .layers = room_, .mips = mips, .format = Format::Bc7S, .array = true});
    surface_ = gpu.image({.width = side, .height = side, .layers = room_, .mips = mips, .format = Format::Bc7, .array = true});

    std::vector<Shape> shapes;
    for (auto& m : pack_.models) {
        const auto& b = pack_.shades[shapes.size()];
        Shape s{{m.lo[0], m.lo[1], m.lo[2]}, {m.ext[0], m.ext[1], m.ext[2]}, m.kind, m.part, 0, 0, {b.box[0], b.box[1], b.much, b.box[2], b.box[3], 0}, 0, 0, 0};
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
    // A card of its own takes all shapes: a full view wants more pieces than the small room has, and what is few, as stooks, stayed coarse for ever.
    const uint64_t most = std::min<uint64_t>(gpu.small || few ? kVertices * room_ / std::min(pack_.pages, kRoom) : kVertices * 4, gpu.mostBytes / sizeof(Pack::Vertex));
    capacity_ = std::max<uint64_t>(pack_.chunks[0].vertices, std::min<uint64_t>(pack_.size(Pack::Vertices) / sizeof(Pack::Vertex), most));
    for (auto [b, l] : {std::pair{&vertices_, Pack::Vertices}, {&indices_, Pack::Indices}, {&poses_, Pack::Poses}}) *b = gpu.buffer(std::max<uint64_t>(l == Pack::Vertices ? capacity_ * sizeof(Pack::Vertex) : (pack_.size(l) + 3) / 4 * 4 + (l == Pack::Poses ? pack_.joints.size() * 16 : 0), 16));
    shaped_ = false, frames_ = 0, near_.clear();
    const size_t n = pack_.chunks.size();
    chunk_.assign(n, State::Away), home_.assign(n, -1), touched_.assign(n, -1e9), lack_.assign(n, 0), need_.assign(n, 0), chunk_[0] = State::Coming;
    chunkOf_.clear();
    for (auto& l : pack_.levels) chunkOf_.push_back(uint16_t(pack_.chunk(l)));
    if (!raw_.empty()) shape();
    shown_ = pack_.levels;
    for (auto& l : shown_) l.page = kNoPage;
    shapes_ = table(shapes.data(), shapes.size() * sizeof(Shape)), levels_ = table(shown_.data(), shown_.size() * sizeof(Pack::Level)), parts_ = table(pack_.parts.data(), pack_.parts.size() * sizeof(Pack::Part));

    set_ = gpu.textures({&base_, &surface_});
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
    thing_[0][0] = gpu.pipeline(p), thing_[1][0] = gpu.pipeline(d);
    count_.resize(pack_.models.size() * 8);
    hay_.clear();
    for (auto& m : pack_.models) { const std::string_view n = pack_.names.data() + m.name; hay_.push_back(n.starts_with("Stook_") || n.starts_with("Haycock_") || n.starts_with("Hayrack_")); }
    skip_ = skip, missing_ = 0, stop_ = false;
    state_.assign(pack_.pages, State::Away), wish_.assign(pack_.pages, 0), asked_.assign(pack_.pages, 0);
    layer_.assign(pack_.pages, kNoPage), seen_.assign(pack_.pages, -1e9), free_.clear(), used_ = spare_ = 0, now_ = last_ = 0;
    for (uint32_t i = room_; i--;) free_.push_back(i);
    for (uint32_t i = 0; i < std::clamp(std::thread::hardware_concurrency() / 2, 1u, 4u); ++i) loaders_.emplace_back([this, i] { fetch(i == 0); });
    return true;
}

void Models::shape() {
    const Buffer* to[] = {&vertices_, &indices_, &poses_};
    for (size_t i = 0; i < 3; ++i) if (!raw_[i].empty()) gpu_->write(*to[i], 0, raw_[i].data(), raw_[i].size());
    raw_.clear(), shaped_ = true, chunk_[0] = State::Here, home_[0] = 0;
}

// The level that can be drawn in place of this one, since the near ones come later than the far; and where its vertices are.
uint32_t Models::level(const Pack::Model& m, uint32_t l, uint32_t many, int32_t& vertex) {
    uint16_t c = chunkOf_[m.level + l];
    if (home_[c] < 0) {
        lack_[c] += many;
        while (l + 1 < m.levels && home_[c = chunkOf_[m.level + l]] < 0) ++l;
        c = chunkOf_[m.level + l];
    }
    touched_[c] = now_;
    vertex = int32_t(pack_.levels[m.level + l].vertex + home_[c] - int64_t(pack_.chunks[c].vertex));
    return l;
}

// A loader brings another piece of the shapes, if one is wanted or there is room for all; whether there was one.
int Models::nextChunk(bool first) const {
    int best = -1;
    for (size_t i = 1; i < chunk_.size(); ++i) {
        if (chunk_[i] != State::Away || (!need_[i] && pack_.far()) || pack_.chunks[i].vertices > (need_[i] ? roomy_ : empty_)) continue;
        if (best < 0 || need_[i] > need_[size_t(best)]) best = int(i);
    }
    return near_.size() < 2 && (first || best < 0 || need_[size_t(best)]) ? best : -1;
}
bool Models::bring(bool first) {
    int best;
    {
        std::lock_guard l(mutex_);
        if (!shaped_ || (best = nextChunk(first)) < 0) return false;
        const uint64_t n = pack_.chunks[size_t(best)].vertices;
        chunk_[size_t(best)] = State::Coming, map::later = false, roomy_ -= std::min(roomy_, n), empty_ -= std::min(empty_, n);
    }
    const auto& c = pack_.chunks[size_t(best)];
    Near n{size_t(best), std::vector<uint8_t>(c.vertices * sizeof(Pack::Vertex)), std::vector<uint8_t>(c.indices * 2ull)};
    if (!pack_.read(Pack::Vertices, uint32_t(best), n.v.data()) || !pack_.read(Pack::Indices, uint32_t(best), n.i.data())) return fprintf(stderr, "a piece of the models' shapes is damaged: they stay coarse\n"), true;
    std::lock_guard l(mutex_);
    near_.push_back(std::move(n));
    return true;
}

// A place among the vertices for this piece, those out of sight for longest giving way; false if there is none.
bool Models::settle(size_t chunk) {
    const uint64_t n = pack_.chunks[chunk].vertices;
    for (;;) {
        std::vector<std::pair<uint64_t, uint64_t>> taken;
        for (size_t i = 0; i < home_.size(); ++i) if (home_[i] >= 0) taken.push_back({uint64_t(home_[i]), home_[i] + uint64_t(pack_.chunks[i].vertices)});
        std::sort(taken.begin(), taken.end());
        taken.push_back({capacity_, capacity_});
        uint64_t at = 0;
        for (auto& [a, b] : taken) { if (a >= at + n) return home_[chunk] = int64_t(at), true; at = b; }
        size_t old = 0;
        for (size_t i = 1; i < home_.size(); ++i) if (home_[i] >= 0 && now_ - touched_[i] > kLinger && (!old || touched_[i] < touched_[old])) old = i;
        if (!old) return false;
        home_[old] = -1, chunk_[old] = State::Away;
    }
}

void Models::fetch(bool first) {
    const bool far = pack_.far();
    if (far && first) {
        { std::unique_lock l(mutex_); wake_.wait(l, [&] { return stop_ || wanted_ || frames_ > kFirst; }); if (stop_) return; }
        { std::lock_guard l(mutex_); map::later = !wanted_; }
        std::vector<std::vector<uint8_t>> raw;
        if (!readShapes(raw)) fprintf(stderr, "the shapes of the models are damaged: none are drawn\n");
        std::lock_guard l(mutex_);
        raw_ = std::move(raw);
    }
    for (;;) {
        if (bring(first)) continue;
        Page p{};
        {
            std::unique_lock l(mutex_);
            int best = -1;
            bool left = true, shapes = false;
            wake_.wait(l, [&] {
                if (stop_) return true;
                if (shaped_ && nextChunk(first) >= 0) return shapes = true;
                best = -1, left = false;
                for (size_t i = 0; i < state_.size(); ++i) if (state_[i] == State::Away) if (left = true; (used_ < room_ ? !far || first || asked_[i] : asked_[i] && spare_) && (best < 0 || asked_[i] > asked_[size_t(best)])) best = int(i);
                left = true;                    // a page may have to come again
                return !left || (best >= 0 && come_.size() < 2);       // unpacked pages are large
            });
            if (stop_) return;
            if (shapes) continue;
            if (!left) return;
            map::later = !asked_[size_t(best)];
            p.page = uint32_t(best), state_[size_t(best)] = State::Coming;
            if (used_ < room_) ++used_; else --spare_;
        }
        p.base.resize(pack_.pageBytes()), p.surface.resize(pack_.pageBytes());
        p.good = pack_.read(Pack::Base, p.page, p.base.data()) && pack_.read(Pack::Surface, p.page, p.surface.data());
        std::lock_guard l(mutex_);
        come_.push_back(std::move(p));
    }
}

void Models::place(Page& p) {
    p.begun = true;
    if (free_.empty()) {
        size_t old = state_.size();
        for (size_t i = 0; i < state_.size(); ++i) if (state_[i] == State::Here && layer_[i] != kNoPage && (old == state_.size() || seen_[i] < seen_[old])) old = i;
        for (size_t i = 0; i < shown_.size(); ++i) if (pack_.levels[i].page == old) shown_[i].page = kNoPage;
        gpu_->write(levels_, 0, shown_.data(), shown_.size() * sizeof(Pack::Level));
        free_.push_back(layer_[old]), layer_[old] = kNoPage, state_[old] = State::Away;
    }
    layer_[p.page] = free_.back(), free_.pop_back();
}

void Models::arrive() {
    now_ = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    // 0.75 GB a second, so that no picture waits for it; a slow machine does not need more pictures for the same.
    uint64_t budget = uint64_t(std::clamp((now_ - last_) * 750e6, 3e6, 23e6));
    last_ = now_;
    std::unique_lock l(mutex_);
    std::swap(asked_, wish_);
    if (!shaped_ && !raw_.empty()) shape();
    std::swap(need_, lack_), std::fill(lack_.begin(), lack_.end(), 0u);
    if (shaped_ && !near_.empty()) {
        const Near n = std::move(near_.front());
        near_.erase(near_.begin());
        const auto& c = pack_.chunks[n.chunk];
        chunk_[n.chunk] = State::Away;                                  // it may be asked for again
        if (settle(n.chunk)) {
            gpu_->write(vertices_, uint64_t(home_[n.chunk]) * sizeof(Pack::Vertex), n.v.data(), n.v.size()), gpu_->write(indices_, c.index * 2ull, n.i.data(), n.i.size());
            chunk_[n.chunk] = State::Here, touched_[n.chunk] = need_[n.chunk] ? now_ : now_ - kLinger - 1;       // one that nobody asked for gives way at once
        }
    }
    missing_ = wanted_ && !shaped_, ++frames_, spare_ = 0;
    empty_ = roomy_ = capacity_;
    for (size_t i = 0; i < chunk_.size(); ++i) {
        const uint64_t n = pack_.chunks[i].vertices;
        if (chunk_[i] != State::Away) empty_ -= std::min(empty_, n);
        if (chunk_[i] == State::Coming || (chunk_[i] == State::Here && (!i || now_ - touched_[i] <= kLinger))) roomy_ -= std::min(roomy_, n);
    }
    for (size_t i = 1; i < need_.size(); ++i) missing_ += need_[i] && (chunk_[i] == State::Coming || (chunk_[i] == State::Away && pack_.chunks[i].vertices <= roomy_));
    uint32_t coming = 0, here = 0;
    for (size_t i = 0; i < state_.size(); ++i) {
        if (asked_[i]) seen_[i] = now_;
        coming += state_[i] == State::Coming;
        if (state_[i] == State::Here) ++here, spare_ += now_ - seen_[i] > kLinger;
    }
    const uint32_t promised = coming + here > room_ ? coming + here - room_ : 0;       // places already meant for one on its way
    spare_ -= std::min(spare_, promised);
    for (size_t i = 0; i < state_.size(); ++i) missing_ += asked_[i] && (state_[i] == State::Coming || (state_[i] == State::Away && (used_ < room_ || spare_)));
    std::fill(wish_.begin(), wish_.end(), 0u);
    wake_.notify_all();
    while (budget && !come_.empty()) {
        // The loaders only add behind it, and wait while there are two.
        Page p = std::move(come_.front());
        come_.erase(come_.begin());
        l.unlock();
        if (!p.good) fprintf(stderr, "page %u of the models is damaged: they stay plain\n", p.page), p.mip = pack_.mips;
        else if (!p.begun) { l.lock(), place(p), l.unlock(); }
        while (budget && p.mip < pack_.mips) {
            const uint32_t w = pack_.side >> p.mip, rows = std::min(w - p.row, 256u);
            const uint64_t bytes = uint64_t(w) * rows;         // a byte a pixel, in rows of blocks four high
            if (int(p.mip) >= skip_) {
                const Part part{.layer = layer_[p.page], .mip = p.mip - uint32_t(skip_), .y = p.row, .width = w, .height = rows};
                gpu_->write(base_, part, p.base.data() + p.at, bytes), gpu_->write(surface_, part, p.surface.data() + p.at, bytes);
                budget -= std::min(budget, bytes * 2);
            }
            p.at += bytes, p.row += rows;
            if (p.row == w) p.row = 0, ++p.mip;
        }
        l.lock();
        if (p.mip < pack_.mips) { come_.insert(come_.begin(), std::move(p)); break; }
        state_[p.page] = State::Here, seen_[p.page] = asked_[p.page] ? now_ : now_ - kLinger - 1;
        wake_.notify_all();
        if (!p.good) continue;
        for (size_t i = 0; i < shown_.size(); ++i) if (pack_.levels[i].page == p.page) shown_[i].page = layer_[p.page];
        gpu_->write(levels_, 0, shown_.data(), shown_.size() * sizeof(Pack::Level));
    }
}

void Models::shutdown() {
    if (!gpu_) { raw_.clear(), pack_.close(); return; }
    { std::lock_guard l(mutex_); stop_ = true; }
    wake_.notify_all();
    for (auto& t : loaders_) t.join();
    loaders_.clear(), come_.clear();
    for (auto* b : {&vertices_, &indices_, &shapes_, &levels_, &parts_, &poses_}) gpu_->destroy(*b);
    for (auto* i : {&base_, &surface_}) gpu_->destroy(*i);
    for (auto* p : {&broken_, &solid_, &cut_, &solidShadow_, &cutShadow_, &contact_, &thing_[0][0], &thing_[0][1], &thing_[1][0], &thing_[1][1]}) gpu_->destroy(*p);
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
    far_ = pixel / kPixel1080 / fine;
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
void Models::add(const Instance& i, float dist, bool broken) {
    const Pack::Model& m = pack_.models[i.model];
    const float d = dist * far_ / std::max(i.scale, 0.05f);
    const uint32_t level = std::min(uint32_t(d > kReach[0]) + uint32_t(d > kReach[1]) + uint32_t(d > kReach[2]), m.levels - 1u), key = i.model * 8 + (broken ? 4 : 0) + level;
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
            batches_.push_back({uint32_t(k / 8), uint32_t(k % 4), s.first + n, count_[k], (k & 4) != 0});
            stats.triangles += int(pack_.levels[pack_.models[k / 8].level + k % 4].indices / 3 * count_[k]);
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
            if (b.level < 2 && kind != Pack::Aircraft && kind != Pack::House && kind != Pack::Tree && kind != Pack::Ship) gpu_->draw(6, b.count, 0, b.first);
        }
    }
    for (int holes = 0; holes < 2; ++holes) {
        const void* bound = nullptr;
        for (const Batch& b : batches_) {
            const Pack::Model& m = pack_.models[b.model];
            int32_t vertex;
            push.level = m.level + level(m, std::min(b.level + uint32_t(sun), m.levels - 1u), b.count, vertex);        // a shadow is taken from the next coarser level
            const Pack::Level& l = pack_.levels[push.level];
            const uint32_t count = holes ? l.indices - l.solid : l.solid;
            if (!count) continue;
            if (!sun) wish_[l.page] += b.count;
            const Pipeline& p = sun ? holes ? cutShadow_ : solidShadow_ : holes ? cut_ : b.broken ? broken_ : solid_;
            if (bound != p.handle) use(p, instances_, land), bound = p.handle;
            gpu_->constants(push);
            gpu_->drawIndexed(count, b.count, l.index + (holes ? l.solid : 0), vertex, b.first);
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
        // How far a square is, or -1: out of sight, with things in it that reach `by` metres beyond it.
        auto visible = [&](uint32_t q, float by) {
            uint32_t i, j;
            Planting::corner(q, i, j);
            const float x = t.x + float(i) * cell, y = t.y + float(j) * cell;
            const float far = std::max(0.0f, apart(x, y, cell) - by + 15);
            if (far > v.farthest) return -1.0f;
            const float high = std::max(0.0f, by - 15);
            auto beyond = [&](const float* a, float by) { return a[0] * (a[0] > 0 ? x + cell + by : x - by) + a[1] * (a[1] > 0 ? y + cell + by : y - by) + a[2] * (a[2] > 0 ? t.z1 + high : t.z0) + a[3] < 0; };
            for (int p = 0; p < 5; ++p) if (beyond(v.planes[p], v.sun ? std::max(by, v.shadow) : by)) return -1.0f;       // and its shadow too
            for (int p = 0; v.sun && p < 4; ++p) if (beyond(v.light[p], by)) return -1.0f;
            return far;
        };
        if (!whole) for (uint32_t q = 0; q < uint32_t(Planted::kSquares); ++q) d[q] = visible(q, 15);
        for (const Planted::Group& g : t.plan->groups) {
            const Pack::Model& m = pack_.models[g.model];
            const bool low = m.kind == Pack::Tree && m.foot[5] * g.fit < 1.6f, hay = g.model < hay_.size() && hay_[g.model];        // fern and reeds; stooks: terrain.frag goes on with spots where they end
            if (whole && (low || hay)) continue;
            if (whole) { runs_.push_back({uint32_t(k), g.model, m.levels - 1u, g.first, g.at[Planted::kSquares], g.fit}); continue; }
            const float* reach = m.kind == Pack::Tree ? kTree : kHouse;
            // A landmark reaches far beyond its square; fern and reeds end where nobody can tell them any more.
            const float wide = std::max({-m.foot[0], -m.foot[1], m.foot[3], m.foot[4]}) * 1.45f * g.fit, last = low ? 560.0f : hay ? 700.0f : 1e9f;
            int open = -1;                                              // the level of the run being gathered
            uint32_t from = 0;
            auto close = [&](uint32_t to) { if (open >= 0 && g.at[to] > g.at[from]) runs_.push_back({uint32_t(k), g.model, uint32_t(open), g.first + g.at[from], uint32_t(g.at[to] - g.at[from]), g.fit}); };
            for (uint32_t q = 0; q < uint32_t(Planted::kSquares); ++q) {
                if (g.at[q + 1] == g.at[q]) continue;                   // nothing of it here: the run goes on
                int level = -1;
                float near = d[q];
                if (wide > 15) near = visible(q, wide);
                if (near >= 0 && near * far_ < last) { const float e = near * far_; level = int(e > reach[0]) + int(e > reach[1]) + int(e > reach[2]), level = std::min(level + (v.sun ? level && m.kind == Pack::Tree ? 2 : 1 : 0), int(m.levels) - 1); }
                if (level != open) close(q), open = level, from = q;
            }
            close(Planted::kSquares);
        }
    }
    if (runs_.empty() || !here()) return;
    gpu_->indices(indices_, true);
    struct { uint32_t level, sun; float x, y, size, fade, fit; uint32_t model; } push{0, v.sun, 0, 0, 0, 0, 1, 0};
    for (int holes = 0; holes < 2; ++holes) {
        bool bound = false;
        for (const Run& r : runs_) {
            int32_t vertex;
            const uint32_t which = pack_.models[r.model].level + level(pack_.models[r.model], r.level, r.count, vertex);
            const Pack::Level& l = pack_.levels[which];
            const uint32_t count = holes ? l.indices - l.solid : l.solid;
            if (!count) continue;
            if (!v.sun) wish_[l.page] += r.count;
            if (!bound) use(thing_[v.sun][holes], v.things, v.sun ? Textures{} : v.land), bound = true;
            const ThingTile& t = tiles[r.tile];
            push.x = t.x, push.y = t.y, push.size = t.size, push.fade = t.fade, push.level = which, push.model = r.model, push.fit = r.fit;
            gpu_->constants(push);
            gpu_->drawIndexed(count, r.count, l.index + (holes ? l.solid : 0), vertex, t.first + r.first);
            stats.mapTriangles += int(count / 3 * r.count), ++stats.mapDraws;
        }
    }
}
}  // namespace render
