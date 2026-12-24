// States that a war makes out of others (docs/civil-war.md) have a name that no table of uniforms, emblems, voices or adjectives knows: they wear what the state wears they came from, or what it
// will wear from a certain day on. Names alone, for whoever draws and writes; filled when a war is begun (src/campaign/load_split.cpp). It decides nothing.
#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <string>

namespace kin {
struct Of { std::string name, like, adjective; int from = 0; uint32_t colour = 0; };        // from: the day on which `like` has it; colour: 0xRRGGBB on the map
inline std::deque<Of>& all() { static std::deque<Of> l; return l; }
inline const Of* find(const std::string& name) { for (auto& o : all()) if (o.name == name) return &o; return nullptr; }
inline void add(Of o) { if (!o.name.empty() && !find(o.name)) all().push_back(std::move(o)); }
inline const std::string& of(const std::string& name) { const Of* o = find(name); return o ? o->like : name; }
// A state whose signs and dress change on a day of history has them by what has become of it in this war: never before `from`, never after `until`.
struct Era { std::string name; int from = -1, until = 1 << 28; };
inline std::deque<Era>& eras() { static std::deque<Era> l; return l; }
inline const std::string& of(const std::string& name, int& day) {
    if (const Of* o = find(name)) { day = std::max(day, o->from); return o->like; }
    for (auto& e : eras()) if (e.name == name) day = std::clamp(day, std::max(0, e.from), e.until);
    return name;
}
}  // namespace kin
