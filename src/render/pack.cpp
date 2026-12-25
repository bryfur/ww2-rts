#include "pack.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <zstd.h>

namespace render {
namespace {
enum : uint32_t { kNames = 1, kModels, kLevels, kParts, kPlaces, kSkeletons, kClips, kPages = 11, kTasks = 14, kDepths = 15, kKicks = 16, kChain = 17, kJoints = 18, kSizes = 19, kShades = 20, kChunks = 21 };
struct V3 { float x, y, z; };
V3 turned(V3 v, const float a[3], float angle) {                    // about an axis of length 1
    const float c = std::cos(angle), s = std::sin(angle), d = (v.x * a[0] + v.y * a[1] + v.z * a[2]) * (1 - c);
    return {v.x * c + (a[1] * v.z - a[2] * v.y) * s + a[0] * d, v.y * c + (a[2] * v.x - a[0] * v.z) * s + a[1] * d, v.z * c + (a[0] * v.y - a[1] * v.x) * s + a[2] * d};
}
}  // namespace

void Pack::close() {
    file_.reset();
    names.clear(), models.clear(), levels.clear(), parts.clear(), places.clear(), skeletons.clear(), clips.clear(), tasks.clear(), depths.clear(), kicks.clear(), chain.clear(), joints.clear(), shades.clear(), sizes.clear(), chunks.clear(), sections_.clear(), byName_.clear();
    pages = side = mips = 0;
}

const Pack::Section* Pack::section(uint32_t kind, uint32_t index) const {
    for (auto& s : sections_) if (s.kind == kind && s.index == index) return &s;
    return nullptr;
}
bool Pack::read(Large l, uint32_t index, void* to) const {
    const Section* s = section(l, index);
    if (!s || !s->full) return s;
    std::vector<uint8_t> room;
    const uint8_t* p = file_->read(s->at, size_t(s->packed), room);
    return p && ZSTD_decompress(to, size_t(s->full), p, size_t(s->packed)) == s->full;       // the checksum is looked at too
}
bool Pack::shapes(Vertex* v, uint16_t* i) const {
    for (uint32_t k = 0; k < chunks.size(); ++k) if (!read(Vertices, k, v + chunks[k].vertex) || !read(Indices, k, i + chunks[k].index)) return false;
    return true;
}
uint64_t Pack::size(Large l) const {
    uint64_t n = 0;
    for (auto& s : sections_) if (s.kind == l) n += s.full;
    return n;
}
uint64_t Pack::pageBytes() const {
    uint64_t n = 0;
    for (uint32_t m = 0; m < mips; ++m) n += uint64_t(side >> m) * (side >> m);                         // BC7: a byte a texel
    return n;
}
template <class T> bool Pack::table(uint32_t kind, std::vector<T>& out) {
    const Section* s = section(kind, 0);
    if (!s || s->full % sizeof(T)) return false;
    out.resize(s->full / sizeof(T));
    return read(Large(kind), 0, out.data());
}

bool Pack::open(const std::string& file, std::string& error) {
    close();
    auto no = [&](const char* why) { error = file + ": " + why; close(); return false; };
    file_ = map::openSource(file);
    if (!file_) return no("not there");
    std::vector<uint8_t> room;
    const uint8_t* head = file_->read(0, 32, room);
    if (!head || std::memcmp(head, "WW2MODEL", 8)) return no("not a file of models");
    uint32_t version, count;
    uint64_t whole;
    std::memcpy(&version, head + 8, 4), std::memcpy(&count, head + 12, 4), std::memcpy(&whole, head + 16, 8);
    if (version != kVersion && version != 2) return no("of another version; run tools/assets/make --pack again");
    const uint8_t* list = whole != file_->size() || count > 4096 ? nullptr : file_->read(32, count * sizeof(Section), room);
    if (!list) return no("not whole");
    sections_.resize(count);
    std::memcpy(sections_.data(), list, count * sizeof(Section));
    for (auto& s : sections_) if (s.at > whole || s.packed > whole - s.at || s.full > (1ull << 32)) return no("not whole");
    std::vector<uint32_t> p;
    if (!table(kNames, names) || !table(kModels, models) || !table(kLevels, levels) || !table(kParts, parts) || !table(kPlaces, places) || !table(kSkeletons, skeletons) || !table(kClips, clips) || !table(kPages, p) || p.size() != 3) return no("damaged");
    pages = p[0], side = p[1], mips = p[2];
    if (!section(kTasks, 0) || !table(kTasks, tasks)) tasks.clear();    // older files have neither
    if (!section(kDepths, 0) || !table(kDepths, depths)) depths.clear();
    if (!section(kKicks, 0) || !table(kKicks, kicks)) kicks.clear();
    if (!section(kChain, 0) || !table(kChain, chain)) chain.clear();
    if (!section(kJoints, 0) || !table(kJoints, joints)) joints.clear();
    if (!section(kShades, 0) || !table(kShades, shades)) shades.clear();
    if (shades.size() != models.size()) {                               // an older file: the whole box
        shades.clear();
        for (auto& m : models) shades.push_back({{m.foot[0], m.foot[1], m.foot[3], m.foot[4]}, 0.8f});
    }
    if (!section(kSizes, 0) || !table(kSizes, sizes)) sizes.clear();
    size_t bones = 0;
    for (auto& s : skeletons) bones += s.bones;
    chain.resize(clips.size(), {0, 0}), joints.resize(bones, {{0, 0, 0}, 0});
    kicks.resize(clips.size(), -1), tasks.resize(places.size(), 0), depths.resize(models.size(), 0), sizes.resize(models.size(), 1);

    // Whatever points somewhere must point inside.
    if (!section(kChunks, 0) || !table(kChunks, chunks)) chunks = {{0, uint32_t(size(Vertices) / sizeof(Vertex)), 0, uint32_t(size(Indices) / 2)}};       // an older file
    const uint64_t nv = size(Vertices) / sizeof(Vertex), ni = size(Indices) / 2, np = size(Poses) / 48;
    bool good = !names.empty() && !names.back() && mips && mips < 12 && side >> (mips - 1) >= 4;
    auto named = [&](uint32_t n) { good &= n < names.size(); };
    for (auto& s : models) {
        named(s.name), good &= s.levels >= 1 && s.levels <= kFinest && uint64_t(s.level) + s.levels <= levels.size() && s.parts && uint64_t(s.part) + s.parts <= parts.size() && uint64_t(s.place) + s.places <= places.size() && (s.skeleton == 0xffff || s.skeleton < skeletons.size());
        if (!good) break;
        for (uint32_t k = 0; k < s.parts; ++k) good &= parts[s.part + k].parent < int(k);              // parents come first, so there is no circle
    }
    for (auto& l : levels) good &= uint64_t(l.index) + l.indices <= ni && l.solid <= l.indices && l.vertex >= 0 && uint64_t(l.vertex) + l.vertices <= nv && l.page < pages;
    for (auto& s : skeletons) {
        named(s.name), good &= s.bones && s.bones <= 32 && uint64_t(s.clip) + s.clips <= clips.size();
        for (uint32_t k = 0; good && k < s.clips; ++k) { auto& c = clips[s.clip + k]; named(c.name), good &= c.count && s.pose + (uint64_t(c.first) + c.count) * s.bones <= np; }
    }
    for (auto& s : parts) named(s.name);
    for (auto& s : places) named(s.name);
    for (auto& s : tasks) named(s);
    for (auto& s : chain) named(s.from), named(s.to);
    for (uint32_t k = 0; k < pages; ++k) for (Large l : {Base, Surface}) { auto* s = section(l, k); good &= s && s->full == pageBytes(); }
    uint64_t v = 0, i = 0;
    for (uint32_t k = 0; k < chunks.size(); ++k) {                      // one behind the other, and each level within one
        const Chunk& c = chunks[k];
        const Section *a = section(Vertices, k), *b = section(Indices, k);
        good &= a && b && c.vertex == v && c.index == i && a->full == c.vertices * sizeof(Vertex) && b->full == c.indices * 2ull;
        v += c.vertices, i += c.indices;
    }
    good &= v == nv && i == ni;
    if (!good) return no("damaged");
    sides();
    for (size_t i = 0; i < models.size(); ++i) byName_[text(models[i].name)] = int(i);
    return true;
}

bool Pack::feet(int model, Feet& out) const {
    if (model < 0) return false;
    const Model& m = models[size_t(model)];
    float low = 1e9f, n = 0;
    auto wheels = [&](auto&& f) { for (uint32_t k = 0; k < m.parts; ++k) if (const Part& p = parts[m.part + k]; p.moves == Wheel) f(p); };
    out = {-1e9f, 1e9f, 0, false, false};
    for (uint32_t k = 0; k < m.parts; ++k) out.tracks |= parts[m.part + k].moves == Track;
    wheels([&](const Part& p) { low = std::min(low, p.pivot[2] - p.size); });
    wheels([&](const Part& p) { if (p.pivot[2] - p.size < low + 0.12f) out.front = std::max(out.front, p.pivot[0]), out.rear = std::min(out.rear, p.pivot[0]), out.half += std::fabs(p.pivot[1]), ++n; });
    if (!n) return false;
    out.half = std::max(out.half / n, 0.12f);
    // Front wheels steer. Of what has tracks only those that stand well ahead of them and are larger: a half-track's.
    if (m.kind != Vehicle || out.front - out.rear < 0.8f) return true;
    if (!out.tracks) return out.steers = true;
    float next = -1e9f, big = 0, small = 0;
    wheels([&](const Part& p) { if (p.pivot[2] - p.size >= low + 0.12f) return; if (p.pivot[0] > out.front - 0.1f) big = p.size; else if (p.pivot[0] > next) next = p.pivot[0], small = p.size; });
    out.steers = out.front - next > 0.9f && big > small * 1.15f;
    return true;
}
void Pack::sides() {
    for (Model& m : models) {
        Feet b;
        const bool some = feet(int(&m - models.data()), b);
        for (uint32_t k = 0; k < m.parts; ++k) {
            Part& p = parts[m.part + k];
            p.steers = p.side = 0;
            const char* n = text(p.name);
            if (p.moves == Wheel) p.side = p.pivot[1], p.steers = some && b.steers && p.pivot[0] > b.front - 0.1f && p.pivot[2] < 0.8f ? 1.0f : 0.0f;
            if (p.moves == Track) p.side = std::strstr(n, "_l") ? b.half : std::strstr(n, "_r") ? -b.half : 0;
        }
    }
}

int Pack::find(std::string_view name) const {
    auto it = byName_.find(std::string(name));
    return it == byName_.end() ? -1 : it->second;
}
int Pack::part(int model, std::string_view name) const {
    if (model < 0) return -1;
    const Model& m = models[size_t(model)];
    for (uint32_t k = 0; k < m.parts; ++k) if (name == text(parts[m.part + k].name)) return int(k);
    return -1;
}
uint32_t Pack::under(int model, int part) const {
    if (model < 0 || part < 0) return 0;
    const Model& m = models[size_t(model)];
    uint32_t bits = 0;
    for (uint32_t k = 0; k < m.parts; ++k) for (int up = int(k); up >= 0; up = parts[m.part + uint32_t(up)].parent) if (up == part) bits |= 1u << std::min(k, 31u);
    return bits;
}
int Pack::clip(int skeleton, std::string_view name) const {
    if (skeleton < 0 || size_t(skeleton) >= skeletons.size()) return -1;
    const Skeleton& s = skeletons[size_t(skeleton)];
    for (uint32_t k = 0; k < s.clips; ++k) if (name == text(clips[s.clip + k].name)) return int(s.clip + k);
    return -1;
}

// As in shaders/models_vertex.glsl: a ship's turrets rest looking ahead, astern or abeam, and turn from there to one bearing.
static float trained(const Pack::Part& o, float bearing) {
    float a = bearing - std::atan2(o.ahead[1], o.ahead[0]);
    a -= 6.2831853f * std::round(a / 6.2831853f);
    return std::clamp(a, o.least, o.most) * std::clamp(1 - std::max(o.least - a, a - o.most) * 3, 0.0f, 1.0f);
}
bool Pack::place(int model, std::string_view name, const Pose& q, float at[3], float ahead[3]) const {
    if (model < 0) return false;
    const Model& m = models[size_t(model)];
    for (uint32_t k = 0; k < m.places; ++k) {
        const Place& p = places[m.place + k];
        if (name != text(p.name)) continue;
        V3 v{p.at[0], p.at[1], p.at[2]}, d{p.ahead[0], p.ahead[1], p.ahead[2]};
        for (int i = m.skeleton == 0xffff ? p.part : -1; i >= 0;) {
            const Part& o = parts[m.part + uint32_t(i)];
            v = {v.x - o.pivot[0], v.y - o.pivot[1], v.z - o.pivot[2]};
            if (o.moves == Turret || o.moves == Elevates) {
                const float a = (o.moves == Turret && m.kind == Ship ? trained(o, q.aim) : std::clamp(o.moves == Turret ? q.aim : q.pitch, o.least, o.most)) * (1 - q.stow);
                v = turned(v, o.axis, a), d = turned(d, o.axis, a);
            } else if (o.moves == Barrel) {
                const float b = o.size * q.recoil;
                v = {v.x - o.ahead[0] * b, v.y - o.ahead[1] * b, v.z - o.ahead[2] * b};
            }
            const float moved = o.moves == Hatch ? q.hatch : q.stow;
            if (moved > 0) {
                const float half = std::acos(std::clamp(o.stowTurn[3], -1.0f, 1.0f)), s = std::sin(half), axis[3] = {s > 1e-6f ? o.stowTurn[0] / s : 0, s > 1e-6f ? o.stowTurn[1] / s : 0, s > 1e-6f ? o.stowTurn[2] / s : 1};
                v = turned(v, axis, 2 * half * moved), d = turned(d, axis, 2 * half * moved);
                v = {v.x + o.stowMove[0] * moved, v.y + o.stowMove[1] * moved, v.z + o.stowMove[2] * moved};
            }
            v = {v.x + o.pivot[0], v.y + o.pivot[1], v.z + o.pivot[2]};
            i = o.parent;
        }
        at[0] = v.x, at[1] = v.y, at[2] = v.z;
        if (ahead) ahead[0] = d.x, ahead[1] = d.y, ahead[2] = d.z;
        return true;
    }
    return false;
}
}  // namespace render
