#include "harm.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <type_traits>

namespace physics {
namespace {
const double kSide = map::tileSize(map::kThings);
constexpr int kGrid = 32;
uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
uint32_t hashOf(uint32_t a, uint32_t b, uint32_t c = 0) { return scramble(scramble(scramble(a * 0x9e3779b1u + 7) ^ b * 0x85ebca77u) ^ c * 0xc2b2ae3du); }
float chance(uint32_t h) { return float(h >> 8) * (1.0f / 16777216.0f); }
uint32_t of(const Burst& b) { return b.id ? b.id : hashOf(uint32_t(int64_t(b.x * 16)), uint32_t(int64_t(b.y * 16)), uint32_t(int64_t(b.at * 16))); }
bool plant(map::ThingKind k) { return map::kindInfo(k).plant; }
bool tree(map::ThingKind k) { return plant(k) && k != map::Bush && k != map::Hedge && k != map::Thicket && k != map::Fern && k != map::Reed; }
bool stook(map::ThingKind k) { return k == map::Stook || k == map::Haycock || k == map::Hayrack; }
bool slight(map::ThingKind k) { return stook(k) || k == map::Fence || k == map::Wall || k == map::Hedge || k == map::Bush || k == map::Thicket || k == map::Yard || k == map::Well || k == map::Rick || k == map::Cross || k == map::Fern || k == map::Reed; }
// Straw, shingles and boards: how readily it burns. By kind alone: the towns are of brick, and tiles cannot be told from straw here.
float tinder(map::ThingKind k) { return k == map::Fixture ? 0 : stook(k) ? 0.35f : k == map::Rick ? 0.8f : k == map::Barn || k == map::Stable || k == map::Shed ? 0.30f : k == map::Cottage || k == map::PostMill ? 0.22f : k == map::Bunker || k == map::Wall || k == map::Well || k == map::Cross ? 0 : 0.10f; }
}  // namespace

// Ours: that two or three shells of a field howitzer finish a cottage and a dozen a block of flats.
// Whoever changes these, or harmOf, runs out/harmtable and tells the battle's owner: Battle::ruin() is made from its numbers.
float strengthOf(map::ThingKind k) {
    switch (k) {
    case map::Fence: case map::Yard: case map::Rick: case map::Hedge: case map::Bush: case map::Thicket: case map::Fern: case map::Reed: return 0.15f;
    case map::Wall: case map::Well: case map::Cross: case map::Shed: return 0.5f;
    case map::Cottage: case map::Barn: case map::Stable: case map::PostMill: case map::SignalBox: return 2.5f;
    case map::TownHouse: case map::Inn: case map::School: case map::Windmill: case map::Watermill: case map::FireStation: case map::GoodsShed: case map::Manor: case map::Mosque: case map::Villa: return 5;
    case map::Tenement: case map::Station: case map::TownHall: case map::Synagogue: case map::WaterTower: return 12;
    case map::Lotshort: case map::Corner: return 15;
    case map::Church: case map::EastChurch: case map::Lot: case map::Factory: case map::Castle: case map::Monument: return 22;
    case map::Bunker: case map::Fixture: return 400;
    case map::Stook: case map::Haycock: case map::Hayrack: return 0.12f;
    default: return 1;                                          // trees: see harmOf
    }
}
float harmOf(const Burst& b, const map::Thing& t, float x, float y) {
    const map::ThingKind k = map::kindOf(t);
    const float force = std::pow(b.kilos / 1.4f, 0.6f), scale = float(t.scale) / 128;       // 1: a shell of 105 mm
    const float d = std::hypot(x, y);
    if (tree(k)) {                                              // near the trunk it is cut, a little further off it may be thrown over
        const float cut = 1.3f * std::cbrt(b.kilos / 1.4f) + 0.3f;
        return d < cut ? 1.2f : 0.9f * std::exp(-(d - cut) / (0.8f * cut));
    }
    const map::Footprint f = map::footprint(k);
    const float a = float(t.turn) * (6.2831853f / 256), c = std::cos(a), s = std::sin(a), l = std::max(f.x, 1.0f) * 0.5f * scale, w = std::max(f.y, 1.0f) * 0.5f * scale;
    const float u = std::max(std::fabs(x * c + y * s) - l, 0.0f), v = std::max(std::fabs(y * c - x * s) - w, 0.0f), off = std::hypot(u, v);
    // Inside it, all of it; beside the wall a third and less the further off.
    const float part = off < 0.4f ? 1.0f : 0.35f * std::exp(-off / (1.6f * std::cbrt(b.kilos / 1.4f)));
    return part < 0.02f ? 0 : force * part / (strengthOf(k) * std::max(scale, 0.4f));
}

uint64_t Harm::key(double x, double y) { return uint64_t(std::floor((y - map::kY0) / kSide)) << 32 | uint64_t(std::floor((x - map::kX0) / kSide)); }

Harm::Block Harm::sorted(Land&& land) {
    Block b;
    b.things = std::move(land.things), b.water = std::move(land.water);
    auto cell = [](const map::Thing& t) { return size_t(t.y * kGrid >> 16) * kGrid + size_t(t.x * kGrid >> 16); };
    b.first.assign(size_t(kGrid) * kGrid + 1, 0), b.list.resize(b.things.size());
    for (auto& t : b.things) ++b.first[cell(t) + 1];
    for (size_t i = 1; i < b.first.size(); ++i) b.first[i] += b.first[i - 1];
    std::vector<uint32_t> at(b.first.begin(), b.first.end() - 1);
    for (size_t i = 0; i < b.things.size(); ++i) b.list[at[cell(b.things[i])]++] = uint32_t(i);
    return b;
}
Harm::Block* Harm::block(uint64_t k) {
    auto it = blocks_.find(k);
    if (it != blocks_.end()) return it->second.used = turn_, &it->second;
    if (std::find(wanted_.begin(), wanted_.end(), k) == wanted_.end()) wanted_.push_back(k);
    return nullptr;
}
template <class F> bool Harm::near(double x, double y, float reach, F f) {
    const double u0 = (x - reach - map::kX0) / kSide, u1 = (x + reach - map::kX0) / kSide, v0 = (y - reach - map::kY0) / kSide, v1 = (y + reach - map::kY0) / kSide;
    if (u0 < 0 || v0 < 0) return true;
    bool all = true;
    for (int pass = 0; pass < 2; ++pass)                        // first whether everything is there, so that nothing is done by halves
        for (auto j = uint32_t(v0); j <= uint32_t(v1); ++j) for (auto i = uint32_t(u0); i <= uint32_t(u1); ++i) {
            const uint64_t k = uint64_t(j) << 32 | i;
            Block* b = block(k);
            if (!b) { all = false; continue; }
            if (!pass) continue;
            const double ox = map::kX0 + i * kSide, oy = map::kY0 + j * kSide, cell = kSide / kGrid;
            const int x0 = std::max(0, int((x - reach - ox) / cell)), x1 = std::min(kGrid - 1, int((x + reach - ox) / cell)), y0 = std::max(0, int((y - reach - oy) / cell)), y1 = std::min(kGrid - 1, int((y + reach - oy) / cell));
            for (int q = y0; q <= y1; ++q) for (int p = x0; p <= x1; ++p) {
                const size_t c = size_t(q) * kGrid + size_t(p);
                for (uint32_t n = b->first[c]; n < b->first[c + 1]; ++n) {
                    const map::Thing& t = b->things[b->list[n]];
                    const double tx = ox + t.x * kSide / 65535, ty = oy + t.y * kSide / 65535;
                    if (std::fabs(tx - x) <= double(reach) && std::fabs(ty - y) <= double(reach)) f(t, tx, ty);
                }
            }
        }
    return all;
}

Broken& Harm::hold(double x, double y, const map::Thing& t) {
    auto& here = where_[key(x, y)];
    for (uint32_t i : here) if (Broken& b = all_[i]; b.thing.x == t.x && b.thing.y == t.y && b.thing.kind == t.kind) return b;
    std::lock_guard l(mutex_);
    here.push_back(uint32_t(all_.size()));
    all_.push_back({x, y, t});
    if (const auto b = blocks_.find(key(x, y)); b != blocks_.end()) for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
        const size_t c = size_t((t.y * 16 >> 16) * 2 + j) * kGrid + size_t((t.x * 16 >> 16) * 2 + i);
        for (uint32_t n = b->second.first[c]; n < b->second.first[c + 1]; ++n) { const auto k = b->second.things[b->second.list[n]].kind; all_.back().many = uint16_t(all_.back().many + (k < map::Bush || k == map::Alder)); }
    }
    all_.back().id = hashOf(uint32_t(int64_t(x * 8)), uint32_t(int64_t(y * 8)), t.kind);
    return all_.back();
}
void Harm::give(Broken& b, double at, uint8_t state, float turn, float fast, bool quiet) {
    if ((b.state | state) == b.state) return;
    {
        std::lock_guard l(mutex_);
        b.was = b.state, b.state |= state, b.at = at, b.fast = fast;
        if (!(b.was & (Torn | Flat))) b.turn = turn;
    }
    if (!quiet) falls_.push_back({size_t(&b - all_.data()), at});
    const uint64_t k = key(b.x, b.y);
    if (std::find(changed_.begin(), changed_.end(), k) == changed_.end()) changed_.push_back(k);
}

bool Harm::doBurst(const Burst& b, bool quiet) {
    struct Hit { double x, y; map::Thing t; float harm; };
    std::vector<Hit> hits;
    if (!near(b.x, b.y, 24 + 8 * std::cbrt(b.kilos), [&](const map::Thing& t, double x, double y) { if (const float h = harmOf(b, t, float(b.x - x), float(b.y - y)); h > 0.02f) hits.push_back({x, y, t, h}); })) return false;
    for (const Hit& h : hits) {
        const map::ThingKind k = map::kindOf(h.t);
        const uint32_t dice = hashOf(of(b), h.t.x, h.t.y), own = hashOf(h.t.x, h.t.y, uint32_t(h.t.kind) + 77);
        // Which way it falls and what becomes of a tree is its own affair: of several shells nobody knows afterwards which was the first.
        const float away = chance(hashOf(own, 1)) * 6.2831853f;
        if (tree(k)) {
            if (chance(dice) <= h.harm) give(hold(h.x, h.y, h.t), b.at, chance(hashOf(own, 2)) < 0.45f ? Torn : Flat, away, h.harm, quiet);
            continue;
        }
        Broken& o = hold(h.x, h.y, h.t);
        o.sum = std::min(o.sum + int32_t(h.harm * 4096 + 0.5f), 1 << 24), o.borne = float(o.sum) / 4096;
        if (o.borne >= 1) give(o, b.at, uint8_t(slight(k) ? int(Flat) : Ruin | Holed), away, h.harm, quiet);
        else if (o.borne >= 0.30f && !slight(k)) give(o, b.at, Holed, away, h.harm, quiet);
        if (!quiet && !slight(k) && o.at != b.at && h.harm > 0.05f) falls_.push_back({size_t(&o - all_.data()), b.at}), o.fast = h.harm;      // tiles fly, no more
    }
    return true;
}
bool Harm::doPress(const Press& p) {
    const double dx = p.x1 - p.x0, dy = p.y1 - p.y0, l = std::hypot(dx, dy);
    if (l < 0.01) return true;
    struct Hit { double x, y; map::Thing t; };
    std::vector<Hit> hits;
    if (!near((p.x0 + p.x1) / 2, (p.y0 + p.y1) / 2, float(l / 2) + 5, [&](const map::Thing& t, double x, double y) {
            const map::ThingKind k = map::kindOf(t);
            const float tall = map::kindInfo(k).tall * float(t.scale) / 128;
            if (!slight(k) && !(tree(k) && p.tonnes > 8 && tall < 7)) return;            // a tank pushes young trees over
            if (k == map::Wall && p.tonnes < 6) return;
            const double along = ((x - p.x0) * dx + (y - p.y0) * dy) / l;
            const map::Footprint f = map::footprint(k);
            const float a = float(t.turn) * (6.2831853f / 256), out = std::fabs(float(-std::sin(a) * dx + std::cos(a) * dy) / float(l)), across = f.x * 0.5f * (1 - out) + 0.3f;     // how far it reaches to the side of the way
            if (along > -0.5 && along < l + 0.5 && std::fabs((y - p.y0) * dx - (x - p.x0) * dy) / l < double(p.half + across)) hits.push_back({x, y, t});
        })) return false;
    for (const Hit& h : hits) hold(h.x, h.y, h.t).pressed = true, give(hold(h.x, h.y, h.t), p.at + std::clamp(((h.x - p.x0) * dx + (h.y - p.y0) * dy) / l / l, 0.0, 1.0), Flat, float(std::atan2(dy, dx)), 0.3f, false);
    return true;
}
// It burns from the earliest time at which anything sets it alight, whoever comes to know of it first.
void Harm::light(Broken& b, double at) {
    if (b.lit && b.lit <= at) return;
    b.lit = at, b.out = at + 2400 + 3600 * double(chance(hashOf(hashOf(b.thing.x, b.thing.y, 5), 3)));
    const auto i = uint32_t(&b - all_.data());
    if (std::find(hot_.begin(), hot_.end(), i) == hot_.end()) hot_.push_back(i);
}
// Straw takes fire easily, brick and tile seldom; it falls off with the distance from wall to wall, goes with the wind and hates rain. The numbers are ours, set
// so that a farmyard burns as a whole and a street of thatch in a strong wind for some houses on.
bool Harm::spread(double now) {
    size_t which = hot_.size();
    for (size_t k = 0; k < hot_.size(); ++k) if (const Broken& b = all_[hot_[k]]; b.lit <= now && (which == hot_.size() || b.lit < all_[hot_[which]].lit)) which = k;
    if (which == hot_.size()) return false;
    const Broken from = all_[hot_[which]];
    struct Next { double x, y; map::Thing t; double at; };
    std::vector<Next> next;
    const Air w = air ? air(from.lit, from.x, from.y) : Air{};
    const float speed = std::sqrt(w.windX * w.windX + w.windY * w.windY), wet = 1 / (1 + 2 * std::max(w.rain, 0.0f)) * (w.snow > 5 ? 0.5f : 1.0f);
    const map::Footprint f = map::footprint(map::kindOf(from.thing));
    const float own = std::min(f.x, f.y) * 0.5f * float(from.thing.scale) / 128;
    if (!near(from.x, from.y, 34, [&](const map::Thing& t, double x, double y) {
            const map::ThingKind k = map::kindOf(t);
            if (plant(k) || k == map::Fence || k == map::Yard || tinder(k) <= 0 || (x == from.x && y == from.y)) return;
            const map::Footprint g = map::footprint(k);
            const float dx = float(x - from.x), dy = float(y - from.y), d = std::max(std::sqrt(dx * dx + dy * dy), 0.1f), gap = std::max(0.0f, d - own - std::min(g.x, g.y) * 0.5f * float(t.scale) / 128);
            const float with = std::clamp(std::exp(0.10f * (w.windX * dx + w.windY * dy) / d), 0.3f, 3.0f) * (1 + 0.02f * speed);
            const uint32_t dice = hashOf(hashOf(from.thing.x, from.thing.y, 91), hashOf(t.x, t.y, 92));
            if (chance(dice) < std::min(0.95f, 2.6f * tinder(k)) * std::exp(-gap / 7) * with * wet) next.push_back({x, y, t, from.lit + (300 + 1500 * double(chance(hashOf(dice, 1)))) / double(std::sqrt(with))});
        })) return false;
    hot_.erase(hot_.begin() + long(which));
    for (const Next& n : next) light(hold(n.x, n.y, n.t), n.at);
    return true;
}
bool Harm::doFire(const Fire& f) {
    struct Hit { double x, y; map::Thing t; };
    std::vector<Hit> hits;
    if (!near(f.x, f.y, f.half, [&](const map::Thing& t, double x, double y) { if (!plant(map::kindOf(t)) && tinder(map::kindOf(t)) > 0) hits.push_back({x, y, t}); })) return false;
    for (const Hit& h : hits) {
        const uint32_t dice = hashOf(h.t.x, h.t.y, 5);
        if (chance(dice) > 0.15f + 1.8f * tinder(map::kindOf(h.t))) continue;               // some are spared
        Broken& o = hold(h.x, h.y, h.t);
        const double lit = f.at + 900 * double(chance(hashOf(dice, 1))) * double(chance(hashOf(dice, 2)));
        light(o, lit);
    }
    return true;
}

bool Harm::wet(double x, double y) {
    const auto it = blocks_.find(key(x, y));
    if (it == blocks_.end() || it->second.water.empty()) return false;
    const double u = (x - map::kX0) / kSide, v = (y - map::kY0) / kSide;
    const int i = std::min(map::kCells - 1, int((u - std::floor(u)) * map::kCells)), j = std::min(map::kCells - 1, int((v - std::floor(v)) * map::kCells));
    return it->second.water[size_t(j) * size_t(map::kCells) + size_t(i)];
}
bool Harm::gap(double x, double y, float& gap) {
    return near(x, y, 26, [&](const map::Thing& t, double tx, double ty) {
        const map::ThingKind k = map::kindOf(t);
        if (plant(k) || slight(k) || k == map::Fixture) return;
        const map::Footprint f = map::footprint(k);
        const float s = float(t.scale) / 128, a = float(t.turn) * (6.2831853f / 256), c = std::cos(a), n = std::sin(a), dx = float(x - tx), dy = float(y - ty);
        const float u = std::max(std::fabs(dx * c + dy * n) - f.x * 0.5f * s, 0.0f), v = std::max(std::fabs(dy * c - dx * n) - f.y * 0.5f * s, 0.0f);
        gap = std::min(gap, std::sqrt(u * u + v * v));
    });
}

void Harm::clear() {
    if (busy_.valid()) busy_.wait(), busy_ = {};
    std::lock_guard l(mutex_);
    for (auto& [k, v] : where_) if (!v.empty()) changed_.push_back(k);
    bursts_.clear(), hot_.clear(), past_.clear(), presses_.clear(), fires_.clear(), all_.clear(), where_.clear(), falls_.clear(), wanted_.clear();
}
void Harm::burst(const Burst& b) { if (b.kilos > 0) bursts_.push_back(b); }
void Harm::press(const Press& p) { presses_.push_back(p); }
void Harm::past(const Burst& b) { if (b.kilos > 0) past_[key(b.x, b.y)].push_back(b); }
void Harm::burn(const Fire& f) { fires_.push_back(f); }

namespace {
constexpr uint32_t kMark = 0x32'4d'52'48;                       // "HRM2"
struct Saved { double x, y, at; map::Thing thing; float turn; uint16_t many, none; };
static_assert(sizeof(Saved) == 48 && std::is_trivially_copyable_v<Saved>);
}  // namespace
std::vector<uint8_t> Harm::save() const {
    std::vector<uint8_t> out(8);
    uint32_t n = 0;
    for (const Broken& b : all_) if (b.pressed) {
        Saved s;
        std::memset(static_cast<void*>(&s), 0, sizeof s);
        s.x = b.x, s.y = b.y, s.at = b.at, s.thing = b.thing, s.turn = b.turn, s.many = b.many;
        out.resize(out.size() + sizeof s), std::memcpy(out.data() + 8 + n++ * sizeof s, &s, sizeof s);
    }
    std::memcpy(out.data(), &kMark, 4), std::memcpy(out.data() + 4, &n, 4);
    return out;
}
bool Harm::load(const std::vector<uint8_t>& in) {
    uint32_t mark = 0, n = 0;
    if (in.size() < 8) return false;
    std::memcpy(&mark, in.data(), 4), std::memcpy(&n, in.data() + 4, 4);
    if (mark != kMark || in.size() != 8 + size_t(n) * sizeof(Saved)) return false;
    clear();
    for (uint32_t i = 0; i < n; ++i) {
        Saved s;
        std::memcpy(static_cast<void*>(&s), in.data() + 8 + i * sizeof s, sizeof s);
        if (!std::isfinite(s.x + s.y + s.at + double(s.turn)) || s.thing.kind >= map::kThingKinds) continue;
        std::lock_guard l(mutex_);
        const uint64_t k = key(s.x, s.y);
        where_[k].push_back(uint32_t(all_.size())), changed_.push_back(k);
        Broken b{s.x, s.y, s.thing};
        b.state = Flat, b.turn = s.turn, b.at = s.at, b.many = s.many, b.sure = false, b.pressed = true;
        b.id = hashOf(uint32_t(int64_t(b.x * 8)), uint32_t(int64_t(b.y * 8)), b.thing.kind);
        all_.push_back(b);
    }
    std::sort(changed_.begin(), changed_.end()), changed_.erase(std::unique(changed_.begin(), changed_.end()), changed_.end());
    unsure_ = !all_.empty();
    return true;
}

void Harm::step(double now, const Load& load, bool wait, double budget) {
    const auto begun = std::chrono::steady_clock::now();
    auto left = [&, n = 0]() mutable { return wait || ++n % 16 || std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begun).count() < budget; };
    bool time = true;
    for (;;) {
        if (busy_.valid() && (wait || busy_.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) blocks_[coming_] = busy_.get(), blocks_[coming_].used = turn_;
        // In the order in which they happen, so that it does not matter when the houses came to be known.
        due_.clear();
        for (size_t i = 0; i < bursts_.size(); ++i) if (bursts_[i].at <= now) due_.push_back({bursts_[i].at, 0, i});
        for (size_t i = 0; i < presses_.size(); ++i) if (presses_[i].at <= now) due_.push_back({presses_[i].at, 1, i});
        for (size_t i = 0; i < fires_.size(); ++i) if (fires_[i].at <= now) due_.push_back({fires_[i].at, 2, i});
        std::stable_sort(due_.begin(), due_.end(), [](const Due& a, const Due& b) { return a.at < b.at; });
        for (const Due& d : due_) {
            if (d.kind == 0 ? !doBurst(bursts_[d.which], false) : d.kind == 1 ? !doPress(presses_[d.which]) : !doFire(fires_[d.which])) break;
            if (d.kind == 0) bursts_[d.which].kilos = -1;
            else if (d.kind == 1) presses_[d.which].half = -1;
            else fires_[d.which].half = -1;
        }
        std::erase_if(bursts_, [](const Burst& b) { return b.kilos < 0; }), std::erase_if(presses_, [](const Press& p) { return p.half < 0; }), std::erase_if(fires_, [](const Fire& f) { return f.half < 0; });
        for (auto it = past_.begin(); it != past_.end() && time;) {
            auto& list = it->second;
            if (block(it->first)) while (!list.empty() && (time = left())) {
                list.back().at = std::min(list.back().at, now - 1000);
                if (!doBurst(list.back(), true)) break;         // it reaches into the next tile, and that one is not here yet
                list.pop_back();
            }
            if (list.empty()) it = past_.erase(it); else ++it;
        }
        // What nobody asked for in a while is read again when it is wanted.
        ++turn_;
        if (blocks_.size() > 80) std::erase_if(blocks_, [&](const auto& b) { return b.second.used + 600 < turn_; });
        if (busy_.valid() || wanted_.empty()) break;
        coming_ = wanted_.back(), wanted_.pop_back();
        busy_ = std::async(std::launch::async, [load, k = coming_] { return sorted(load(uint32_t(k), uint32_t(k >> 32))); });
        if (!wait) break;
    }
    while (spread(now)) {}
    if (unsure_) {                                              // a few at a time, or every tile of the war would be read at once
        unsure_ = false;
        size_t asked = 0;
        for (Broken& b : all_) if (!b.sure) {
            const uint64_t k = key(b.x, b.y);
            unsure_ = true;
            if (!blocks_.count(k) && ++asked > 2) continue;
            const Block* have = block(k);
            if (!have) continue;
            b.sure = true;
            if (std::none_of(have->things.begin(), have->things.end(), [&](const map::Thing& t) { return t.kind == b.thing.kind && t.x == b.thing.x && t.y == b.thing.y; })) b.state = 0, b.lit = b.out = 0, b.pressed = false;
        }
    }
    // Whatever burns out falls in: timber and straw to ash, walls of stone stand empty.
    for (Broken& b : all_) if (b.out > 0 && now >= b.out && !(b.state & Burnt)) give(b, b.out, slight(map::kindOf(b.thing)) ? Flat | Burnt : Ruin | Holed | Burnt, b.turn, 0.2f, b.out < now - 60);
    while (!falls_.empty() && (falls_.front().at < now - 90 || falls_.size() > 4000)) falls_.pop_front();
}

void Harm::wear(uint32_t x, uint32_t y, std::vector<map::Thing>& things) const {
    std::lock_guard l(mutex_);
    const auto it = where_.find(uint64_t(y) << 32 | x);
    if (it == where_.end()) return;
    std::unordered_map<uint64_t, uint32_t> at;
    auto name = [](const map::Thing& t) { return uint64_t(t.kind) << 32 | uint64_t(t.x) << 16 | t.y; };
    for (uint32_t i : it->second) if (all_[i].state) at[name(all_[i].thing)] = i;
    for (map::Thing& t : things) if (auto f = at.find(name(t)); f != at.end()) {
        const uint8_t s = all_[f->second].state;
        t.state = s;
        if (s & (Ruin | Torn | Flat) || all_[f->second].drawn) t.scale = 0;
    }
}
}  // namespace physics
