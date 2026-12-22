#include "pack.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zstd.h>

namespace render {
namespace {
enum : uint32_t { kNames = 1, kModels, kLevels, kParts, kPlaces, kSkeletons, kClips, kPages = 11, kTasks = 14, kDepths = 15, kKicks = 16 };
struct V3 { float x, y, z; };
V3 turned(V3 v, const float a[3], float angle) {                    // about an axis of length 1
    const float c = std::cos(angle), s = std::sin(angle), d = (v.x * a[0] + v.y * a[1] + v.z * a[2]) * (1 - c);
    return {v.x * c + (a[1] * v.z - a[2] * v.y) * s + a[0] * d, v.y * c + (a[2] * v.x - a[0] * v.z) * s + a[1] * d, v.z * c + (a[0] * v.y - a[1] * v.x) * s + a[2] * d};
}
}  // namespace

void Pack::close() {
    if (data_) munmap(const_cast<uint8_t*>(data_), length_);
    data_ = nullptr, length_ = 0;
    names.clear(), models.clear(), levels.clear(), parts.clear(), places.clear(), skeletons.clear(), clips.clear(), tasks.clear(), depths.clear(), kicks.clear(), sections_.clear(), byName_.clear();
    pages = side = mips = 0;
}

const Pack::Section* Pack::section(uint32_t kind, uint32_t index) const {
    for (auto& s : sections_) if (s.kind == kind && s.index == index) return &s;
    return nullptr;
}
bool Pack::read(Large l, uint32_t index, void* to) const {
    const Section* s = section(l, index);
    return s && (!s->full || ZSTD_decompress(to, s->full, data_ + s->at, s->packed) == s->full);       // the checksum is looked at too
}
uint64_t Pack::size(Large l) const {
    const Section* s = section(l, 0);
    return s ? s->full : 0;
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
    const int fd = ::open(file.c_str(), O_RDONLY);
    if (fd < 0) return no("not there");
    struct stat st;
    void* m = fstat(fd, &st) == 0 && st.st_size >= 32 ? mmap(nullptr, size_t(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
    ::close(fd);
    if (m == MAP_FAILED) return no("cannot be read");
    data_ = static_cast<const uint8_t*>(m), length_ = uint64_t(st.st_size);
    uint32_t version, count;
    uint64_t whole;
    std::memcpy(&version, data_ + 8, 4), std::memcpy(&count, data_ + 12, 4), std::memcpy(&whole, data_ + 16, 8);
    if (std::memcmp(data_, "WW2MODEL", 8)) return no("not a file of models");
    if (version != kVersion) return no("of another version; run tools/assets/make --pack again");
    if (whole != length_ || count > 4096 || 32 + uint64_t(count) * sizeof(Section) > length_) return no("not whole");
    sections_.resize(count);
    std::memcpy(sections_.data(), data_ + 32, count * sizeof(Section));
    for (auto& s : sections_) if (s.at > length_ || s.packed > length_ - s.at || s.full > (1ull << 32) || (s.full && ZSTD_getFrameContentSize(data_ + s.at, s.packed) != s.full)) return no("not whole");
    std::vector<uint32_t> p;
    if (!table(kNames, names) || !table(kModels, models) || !table(kLevels, levels) || !table(kParts, parts) || !table(kPlaces, places) || !table(kSkeletons, skeletons) || !table(kClips, clips) || !table(kPages, p) || p.size() != 3) return no("damaged");
    pages = p[0], side = p[1], mips = p[2];
    if (!section(kTasks, 0) || !table(kTasks, tasks)) tasks.clear();    // older files have neither
    if (!section(kDepths, 0) || !table(kDepths, depths)) depths.clear();
    if (!section(kKicks, 0) || !table(kKicks, kicks)) kicks.clear();
    kicks.resize(clips.size(), -1), tasks.resize(places.size(), 0), depths.resize(models.size(), 0);

    // Whatever points somewhere must point inside.
    const uint64_t nv = size(Vertices) / sizeof(Vertex), ni = size(Indices) / 2, np = size(Poses) / 48;
    bool good = !names.empty() && !names.back() && mips && mips < 12 && side >> (mips - 1) >= 4;
    auto named = [&](uint32_t n) { good &= n < names.size(); };
    for (auto& s : models) {
        named(s.name), good &= s.levels >= 1 && s.levels <= 4 && uint64_t(s.level) + s.levels <= levels.size() && s.parts && uint64_t(s.part) + s.parts <= parts.size() && uint64_t(s.place) + s.places <= places.size() && (s.skeleton == 0xffff || s.skeleton < skeletons.size());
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
    for (uint32_t k = 0; k < pages; ++k) for (Large l : {Base, Surface}) { auto* s = section(l, k); good &= s && s->full == pageBytes(); }
    if (!good) return no("damaged");
    for (size_t i = 0; i < models.size(); ++i) byName_[text(models[i].name)] = int(i);
    return true;
}

int Pack::find(std::string_view name) const {
    auto it = byName_.find(std::string(name));
    return it == byName_.end() ? -1 : it->second;
}
int Pack::clip(int skeleton, std::string_view name) const {
    if (skeleton < 0 || size_t(skeleton) >= skeletons.size()) return -1;
    const Skeleton& s = skeletons[size_t(skeleton)];
    for (uint32_t k = 0; k < s.clips; ++k) if (name == text(clips[s.clip + k].name)) return int(s.clip + k);
    return -1;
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
                const float a = std::clamp(o.moves == Turret ? q.aim : q.pitch, o.least, o.most) * (1 - q.stow);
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
