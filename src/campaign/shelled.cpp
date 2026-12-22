// What the war has done to the ground: Campaign::shelled. Battles by companies count their own shells and add them when they are over;
// where the theatre's rules decide, the shells of an hour are laid here. Nothing in the war looks at it: villages in ruins and
// craters are drawn from it, the same for whoever comes, whether he watched or not.
#include "campaign.hpp"
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
constexpr int kSide = Campaign::Shelled::kSide;
static_assert(sim::Torn::kKinds == 4 && kSide * sim::Torn::kCell == kCell);
using Spot = Campaign::Shelled::Spot;
bool before(const Spot& a, const Spot& b) { return a.at < b.at; }
}  // namespace

const std::vector<Spot>* Campaign::shelledAt(int cell) const {
    const auto t = std::lower_bound(shelled.begin(), shelled.end(), cell, [](const Shelled& a, int c) { return a.cell < c; });
    return t != shelled.end() && t->cell == cell ? t->spots.get() : nullptr;
}

void Campaign::shell(int cell, std::vector<Spot> more) {
    if (more.empty()) return;
    std::stable_sort(more.begin(), more.end(), before);
    auto t = std::lower_bound(shelled.begin(), shelled.end(), cell, [](const Shelled& a, int c) { return a.cell < c; });
    if (t == shelled.end() || t->cell != cell) t = shelled.insert(t, {cell, std::make_shared<const std::vector<Spot>>()});
    std::vector<Spot> all;
    all.reserve(t->spots->size() + more.size());
    std::merge(t->spots->begin(), t->spots->end(), more.begin(), more.end(), std::back_inserter(all), before);
    size_t n = 0;
    for (const Spot& s : all) {
        if (!n || all[n - 1].at != s.at) { all[n++] = s; continue; }
        Spot& o = all[n - 1];
        for (int k = 0; k < 4; ++k) o.count[k] = uint16_t(std::min(int(o.count[k]) + int(s.count[k]), 65535));
        if (s.lit >= 0) o.lit = o.lit < 0 ? s.lit : std::min(o.lit, s.lit);
    }
    all.resize(n), all.shrink_to_fit();
    t->spots = std::make_shared<const std::vector<Spot>>(std::move(all));
}

void Campaign::shell(const std::vector<sim::Torn>& from, double x, double y) {
    const auto ox = int(std::lround((x - ground->x0) / sim::Torn::kCell)), oy = int(std::lround((y - ground->y0) / sim::Torn::kCell));
    std::vector<std::pair<int, Spot>> all;
    all.reserve(from.size());
    for (const sim::Torn& t : from) {
        const int u = ox + t.x, v = oy + t.y;
        if (u < 0 || v < 0 || u >= ground->w * kSide || v >= ground->h * kSide) continue;
        Spot s;
        s.at = uint16_t(v % kSide * kSide + u % kSide), s.lit = t.lit;
        std::copy(std::begin(t.count), std::end(t.count), s.count);
        all.push_back({v / kSide * ground->w + u / kSide, s});
    }
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (size_t a = 0, b; a < all.size(); a = b) {
        std::vector<Spot> here;
        for (b = a; b < all.size() && all[b].first == all[a].first; ++b) here.push_back(all[b].second);
        shell(all[a].first, std::move(here));
    }
}

// All invented but the sum: what rest() takes from its columns in an hour of fighting, 15 of 1000 parts of twelve tonnes a gun. They fall on five places
// of the day a division, some 300 m around each, in the half of the square towards the guns. Six of ten are light, 7 kg; the others 20 kg.
void Campaign::bombard(int unit_, int from, int target) {
    const Unit& u = units[size_t(unit_)];
    const Ground& g = *ground;
    auto dice = [&](int purpose, int when, int k) {             // not unit(): the places stay for a day
        uint64_t h = seed * 0x9e3779b97f4a7c15ull ^ (uint64_t(uint32_t(when)) << 32 | uint32_t(unit_)) * 0xbf58476d1ce4e5b9ull ^ (uint64_t(uint32_t(purpose)) << 32 | uint32_t(k)) * 0x94d049bb133111ebull;
        h ^= h >> 30, h *= 0xbf58476d1ce4e5b9ull, h ^= h >> 27, h *= 0x94d049bb133111ebull, h ^= h >> 31;
        return float(h >> 40) / 16777216.0f;
    };
    const int shells = int(float(u.guns) * 12000 * float(std::min<int>(u.ammo, 15)) / 1000 / 12.2f), dx = g.x(from) - g.x(target), dy = g.y(from) - g.y(target);
    std::vector<uint16_t> count(size_t(kSide * kSide) * 2);
    std::vector<Spot> spots;
    std::vector<uint8_t> lit(size_t(kSide * kSide));
    for (int k = 0; k < shells; ++k) {
        const int place = 100 + std::min(4, int(dice(200, since(), k) * 5)), day = since() / 24;
        auto at = [&](int axis, int way) {
            const float middle = dice(201 + axis, day, place) * (way ? 0.5f : 1.0f) + (way > 0 ? 0.5f : 0.0f);
            return int(std::floor(middle * kSide + (dice(203 + axis, since(), k) + dice(205 + axis, since(), k) - 1) * 6));
        };
        const int x = at(0, dx), y = at(1, dy);
        if (x < 0 || y < 0 || x >= kSide || y >= kSide) continue;
        const auto i = size_t(y * kSide + x);
        const int kind = dice(207, since(), k) < 0.6f ? 0 : 1;
        ++count[i * 2 + size_t(kind)];
        if (dice(208, since(), k) < (kind ? 0.02f : 0.012f)) lit[i] = 1;        // as in a battle, if houses stand there: whoever draws knows
    }
    for (size_t i = 0; i < lit.size(); ++i) if (count[i * 2] || count[i * 2 + 1]) spots.push_back({uint16_t(i), {count[i * 2], count[i * 2 + 1]}, lit[i] ? hour * 60 : -1});
    shell(target, std::move(spots));
}
}  // namespace campaign
