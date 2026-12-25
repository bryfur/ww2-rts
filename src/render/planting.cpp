#include "planting.hpp"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

static_assert(map::Stook == 46 && map::Hayrack == 48 && map::Monument == 38);           // shaders/models.glsl knows them by number
namespace render {
namespace {
constexpr int kMany = 9;                                        // plants in a square of 60 m that make a wood
void add(const Pack& p, const std::string& stem, std::vector<uint32_t>& out) {
    for (int n = 1; n < 16; ++n) if (const int m = p.find(stem + "_" + std::to_string(n)); m >= 0) out.push_back(uint32_t(m));
}
}  // namespace

uint32_t Planting::pick(const std::vector<uint32_t>& of, uint32_t chance) const {
    uint32_t all = 0;
    for (uint32_t m : of) all += weight_[m];
    if (!all) return of[chance % of.size()];
    uint32_t at = uint32_t(uint64_t(chance * 0x9e3779b1u) * all >> 32);
    for (uint32_t m : of) { if (at < weight_[m]) return m; at -= weight_[m]; }
    return of.back();
}

bool Planting::init(const Pack& pack, const map::World& world, const std::vector<std::string>& plants) {
    for (auto& k : houses_) for (auto& r : k) r.clear();
    for (auto& k : plants_) for (auto& w : k) for (auto& r : w) r.clear();
    fit_.assign(pack.models.size(), 1.0f), weight_.clear();
    for (auto& m : pack.models) weight_.push_back(m.weight);
    size_t found = 0;
    for (size_t r = 0; r < world.regions.size() && r < map::kMostRegions; ++r) for (int k = 0; k < map::kThingKinds; ++k) {
        const map::KindInfo& info = map::kindInfo(map::ThingKind(k));
        if (info.plant || k == map::Monument || k == map::Fixture) continue;
        for (auto& s : world.regions[r].stems) if (houses_[k][r].empty()) add(pack, std::string(info.name) + "_" + s, houses_[k][r]);
        if (k >= map::Lot && k <= map::Villa && houses_[k][r].empty()) add(pack, std::string(info.name) + "_Polish", houses_[k][r]);      // until each region has its own
        found += houses_[k][r].size();
    }
    for (size_t r = 0; r < world.regions.size() && r < map::kMostRegions; ++r) { ruins_[r].clear(); for (auto& s : world.regions[r].stems) if (ruins_[r].empty()) add(pack, "Bunker_" + s + "_Ruin", ruins_[r]); }
    // Until the pack has broken bunkers another shell of concrete stands for them, at half its size.
    if (const int m = pack.find("ControlTower_Ruin_1"); m >= 0) for (auto& r : ruins_) if (r.empty()) r = {uint32_t(m)}, fit_[size_t(m)] = 0.5f;
    marks_.clear();
    for (auto& m : world.landmarks) marks_.push_back(m.bridge ? -1 : pack.find(m.model));
    fixtures_.clear();
    for (auto& m : world.fixtureModels) { const int k = pack.find(m); fixtures_.push_back(k >= 0 || !m.starts_with("Embankment") ? k : pack.find("Quay_1")); }        // until the pack has them
    std::set<uint32_t> own;                                     // models whose height a row of its own has given
    for (const std::string& path : plants) {
        std::ifstream in(path);
        for (std::string line; std::getline(in, line);) {
            std::istringstream cells(line);
            std::string kind, where, stems, built, tall, s;
            if (line.empty() || line[0] == '#' || !std::getline(cells, kind, '\t') || !std::getline(cells, where, '\t') || !std::getline(cells, stems, '\t')) continue;
            std::getline(cells, built, '\t'), std::getline(cells, tall, '\t');
            const auto k = std::find_if(map::kKindInfos, map::kKindInfos + map::kThingKinds, [&](auto& i) { return i.name == kind; }) - map::kKindInfos;
            if (k == map::kThingKinds) continue;
            std::vector<uint32_t> all;
            std::istringstream list(stems);
            while (std::getline(list, s, ',')) add(pack, s, all);
            found += all.size();
            if (where == "any") {                               // buildings that are alike everywhere, where the region has none of its own
                for (auto& r : houses_[k]) if (r.empty()) r = all;
                continue;
            }
            const float high = tall.empty() ? map::kKindInfos[k].tall : std::strtof(tall.c_str(), nullptr);
            if (high > 0) for (uint32_t m : all) if (tall.empty() ? !own.count(m) : own.insert(m).second) fit_[m] = high / std::max(0.5f, pack.models[m].foot[5]);
            auto& of = plants_[k][where == "wood" ? Wood : where == "field" ? Field : Small_];
            if (built.empty()) { for (auto& r : of) r.insert(r.end(), all.begin(), all.end()); continue; }
            built = "," + built + ",";                          // only where people build so, and there nothing else; not without the models
            for (size_t r = 0; r < world.regions.size() && r < map::kMostRegions; ++r) if (!all.empty() && !world.regions[r].stems.empty() && built.find("," + world.regions[r].stems[0] + ",") != std::string::npos) of[r] = all;
        }
    }
    for (int k = 0; k < map::kThingKinds; ++k) for (auto w : {Wood, Small_, Field}) for (int r = 0; r < int(map::kMostRegions); ++r) if (plants_[k][w][r].empty()) plants_[k][w][r] = plants_[k][w == Field ? Wood : Field][r];
    return found > 0;
}

int Planting::modelOf(const map::Thing& t, int many, float& fit) const {
    fit = 1;
    if (t.kind == map::Fixture) return t.region < fixtures_.size() ? fixtures_[t.region] : -1;
    if (t.kind == map::Monument) return map::markOf(t) < marks_.size() ? marks_[map::markOf(t)] : -1;
    if (t.kind == map::Bunker && t.state & 1) if (const auto& of = ruins_[std::min<uint32_t>(t.region, 63)]; !of.empty()) { const uint32_t m = pick(of, uint32_t(t.variant) << 16); fit = fit_[m]; return int(m); }
    const std::vector<uint32_t>& of = !map::kindInfo(map::ThingKind(t.kind)).plant ? houses_[t.kind][std::min<uint32_t>(t.region, 63)] : plants_[t.kind][t.scale < 72 && many < 4 * kMany ? Small_ : many >= kMany ? Wood : Field][std::min<uint32_t>(t.region, 63)];
    if (of.empty()) return -1;
    const uint32_t m = pick(of, uint32_t(t.variant) << 16 | uint32_t(t.x & 0xff) << 8 | (t.y & 0xff));
    fit = fit_[m];
    return int(m);
}

void Planting::sort(map::Tile& tile, Planted& out) const {
    out.groups.clear();
    const size_t n = std::min(tile.things.size(), map::kThingMost);
    if (!n) return;
    // How dense the plants are in each square.
    uint16_t many[Planted::kSquares] = {};
    auto squareOf = [](const map::Thing& t) { return square(uint32_t(t.x) * Planted::kSide >> 16, uint32_t(t.y) * Planted::kSide >> 16); };
    for (size_t i = 0; i < n; ++i) if (tile.things[i].kind < map::Bush || tile.things[i].kind == map::Alder) ++many[squareOf(tile.things[i])];
    constexpr uint32_t kOld = 1u << 31;
    struct Key { uint32_t group, square, from; };               // group: kOld off for the old shapes, by kind; else the model
    std::vector<Key> keys(n);
    for (size_t i = 0; i < n; ++i) {
        const map::Thing& t = tile.things[i];
        const uint32_t q = squareOf(t);
        float fit;
        const int m = modelOf(t, many[q], fit);
        keys[i] = m < 0 ? Key{t.kind, 0, uint32_t(i)} : Key{kOld | uint32_t(m), q, uint32_t(i)};
    }
    std::sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.group != b.group ? a.group < b.group : a.square != b.square ? a.square < b.square : a.from < b.from; });
    std::vector<map::Thing> sorted(n);
    std::fill(std::begin(tile.count), std::end(tile.count), 0u);
    for (size_t i = 0; i < n; ++i) {
        const Key& k = keys[i];
        sorted[i] = tile.things[k.from];
        if (!(k.group & kOld)) { ++tile.count[k.group]; continue; }
        const uint32_t model = k.group & ~kOld;
        if (out.groups.empty() || out.groups.back().model != model) out.groups.push_back({model, uint32_t(i), fit_[model], {}, sorted[i].kind});
        ++out.groups.back().at[k.square + 1];
    }
    for (auto& g : out.groups) for (int q = 0; q < Planted::kSquares; ++q) g.at[q + 1] = uint16_t(g.at[q + 1] + g.at[q]);
    tile.things = std::move(sorted);
}
}  // namespace render
