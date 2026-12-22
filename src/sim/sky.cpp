// Light, mist, smoke, dive bombers, and the tanks left lying on the field.
#include "sim.hpp"
#include <cmath>

namespace sim {
enum { pBombX = 45, pBombY, pFlak };                        // beside 40 to 44, which stand as numbers below

float Battle::light() const {
    const int t = tick % 1440;                                  // half an hour or so of twilight on either side
    return std::clamp(float(std::min(t - weather.dawn + 20, weather.dusk + 25 - t)) / 50, 0.0f, 1.0f);
}

// Mist lies until the sun is up a while, then thins out over its last hour.
int Battle::visibility() const {
    const int t = tick % 1440;
    if (!weather.mist || t >= weather.clears || t < weather.dawn - 240) return weather.sight;
    const int left = std::min(60, weather.clears - t);
    return weather.mist + (std::min(weather.sight, 4000) - weather.mist) * (60 - left) / 60;
}

// Share of a view that smoke leaves. A bank about 200 m thick hides everything behind it.
float Battle::clear(int32_t ax, int32_t ay, int32_t bx, int32_t by) const {
    const float dx = float(bx - ax), dy = float(by - ay), d = std::sqrt(dx * dx + dy * dy) + 1;
    float thick = 0;
    for (const Smoke& s : smokes) {
        const float px = float(s.x - ax), py = float(s.y - ay), along = (px * dx + py * dy) / d, r = float(s.radius);
        const float off2 = px * px + py * py - along * along;
        if (off2 >= r * r || along < -r || along > d + r) continue;
        const float half = std::sqrt(r * r - off2);
        thick += std::max(0.0f, std::min(d, along + half) - std::max(0.0f, along - half));
    }
    return thick > 200 ? 0 : 1 - thick / 200;
}

void Battle::sky() {
    bombed.clear(), bursts.clear(), blown.clear(), downed.clear();
    if (!bridges.empty()) notice(), demolitions();
    if (!bunkers.empty()) collapse();
    std::erase_if(smokes, [&](const Smoke& s) { return s.until <= tick; });
    for (Smoke& s : smokes) if (!s.fixed) s.x += weather.windX, s.y += weather.windY;
    std::erase_if(fires, [&](const FireTask& f) { return f.end <= tick; });
}

// The mark is picked when they come into sight, not when the bombs fall: a column that has left the road by then is lucky.
void Battle::pick(Strike& s) {
    // Towards the enemy troops seen nearest to where they were sent.
    int32_t x = s.x * 10, y = s.y * 10;
    uint32_t whom = 0;
    int64_t best = INT64_MAX;
    nearby(x, y, 10000, 10000, [&](int j, const Quick& q) {
        const Company& c = companies[size_t(j)];
        if (q.side == uint8_t(s.side) || q.flags & fGone || (q.seen < 600 && !(c.moving && ground.coverAt(q.x / 10, q.y / 10) == Open))) return false;
        const int64_t dx = q.x - s.x * 10, dy = q.y - s.y * 10, d = dx * dx + dy * dy;
        if (d < best || (d == best && c.id < whom)) best = d, whom = c.id, x = q.x, y = q.y;
        return false;
    });
    const uint32_t key = uint32_t(s.x * 7919 + s.y);
    const float turn = unit(key, 40, 0) * 6.2832f, off = unit(key, 40, 1) * (best == INT64_MAX ? 4500 : 2000);
    x += int32_t(std::cos(turn) * off), y += int32_t(std::sin(turn) * off);
    s.sentX = s.x, s.sentY = s.y, s.x = x / 10, s.y = y / 10, s.picked = true;
}

// Whoever has a weapon that reaches them fires. How well one gun does in a minute stands in weapons.tsv and is ours; the heavier ones have them under fire for some
// two minutes, on the way in and out, machine guns only while they dive and pull out. They are hit after they have dropped: nobody turns back.
void Battle::flak(const Strike& s) {
    float hits = 0;
    for (const Company& c : companies) {
        if (c.side == s.side || c.gone() || c.state == State::Routed || c.state == State::Withdrawing) continue;
        const CompanyType& ty = types[c.type];
        const float d = std::hypot(float(c.x) / 10 - float(s.x), float(c.y) / 10 - float(s.y)), skill = (0.6f + 0.8f * float(c.experience) / 1000) * (1 - 0.85f * float(c.suppression) / 1000) * (c.moving ? 0.3f : 1.0f);
        auto gun = [&](int w, int n, int store) { if (w >= 0 && n > 0 && c.ammo[store] > 0 && weapons[w].air > 0 && d < weapons[w].airRange) hits += float(n) * weapons[w].air * skill * (weapons[w].airRange >= 2000 ? 2.0f : 0.5f); };
        for (int g = 0; g < kGroups; ++g) gun(ty.group[g].weapon, c.arms[g], g);
    }
    const int n = std::min(s.aircraft, draw(hits, uint32_t(s.x * 7919 + s.y), pFlak, int(s.side)));
    if (!n) return;
    planes[int(s.side)] += n, downed.push_back({s.side, tick, s.x, s.y, n});
    events.push_back({tick, n == 1 ? std::string("A dive bomber is shot down") : std::to_string(n) + " dive bombers are shot down", -1, -1, int(s.side), s.x, s.y});
}

// Ju 87s, each with one 250 kg and four 50 kg bombs. The fewer they can see, the wider they fall. Houses catch fire.
// Effects are ours: most of the fifteen raids at Mokra hit nothing much but frightened horses and columns.
void Battle::bomb(const Strike& s) {
    if (!weather.flying || light() < 0.5f || visibility() < 1500) return;
    if (!s.picked) return;
    const int32_t x = s.x * 10, y = s.y * 10;
    const uint32_t key = uint32_t(s.x * 7919 + s.y);
    events.push_back({tick, std::to_string(s.aircraft) + " dive bombers attack", -1, -1, int(s.side), x / 10, y / 10});
    nearby(x, y, 5000, 5000, [&](int j, const Quick& q) {
        if (q.flags & fGone) return false;
        const Company& c = companies[size_t(j)];
        const float dx = float(q.x - x) / 10, dy = float(q.y - y) / 10, near = std::exp(-(dx * dx + dy * dy) / (180.0f * 180)) * float(s.aircraft);
        if (near < 0.05f) return false;
        const float open = (c.moving ? 1.0f : 0.8f - 0.65f * float(c.dug) / 1000) * (1 - 0.9f * roofed(c)) * (without & Works ? 1.0f : std::min(1.0f, float(c.men) / 120));      // a platoon is not hit like a company; came with the works, and goes with them
        if (c.works) bombs(j, near, key);
        Harm& h = harm(j);
        h.noise += int32_t(near * 3 * (1 - 0.75f * roofed(c)) * kPart);
        if (!(q.flags & fHard)) h.men += int32_t(near * 0.8f * open * kPart), besides[byBombs].men[int(c.side)] += double(near * 0.8f * open * kBlood);
        else for (int k = 0, n = draw(near * 0.05f, c.id, 41, int(key % 1000)); k < n; ++k) h.broken[int(unit(c.id, 42, k) * kKinds)]++;
        return false;
    });
    flak(s);
    bombed.push_back(s);
    if (beats > 1) for (int k = 0; k < s.aircraft; ++k) {       // each its own aim, some hundred metres off
        auto off = [&](int purpose) { return int32_t((unit(key, purpose, k) + unit(key, purpose, k + 100) + unit(key, purpose, k + 200) - 1.5f) * 210); };
        tear(-1, -1, Torn::Load, x / 10 + off(pBombX), y / 10 + off(pBombY));
    }
    burn(x / 10, y / 10);
}

// Something heavy fell here: if it was a village, it burns for an hour or two.
void Battle::burn(int32_t x, int32_t y) {
    for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i)
        if (ground.coverAt(x + i * 60, y + j * 60) == Buildings) {
            const int32_t u = x + i * 60, v = y + j * 60;
            for (const Smoke& s : smokes) if (std::abs(s.x - u) < 200 && std::abs(s.y - v) < 200) return;
            smokes.push_back({u, v, 110, tick + 60 + int(unit(uint32_t(u * 31 + v), 43, 0) * 60), true});
            if (beats > 1) for (int q = -2; q <= 2; ++q) for (int p = -2; p <= 2; ++p) if (p * p + q * q <= 4) kindle(u + p * Torn::kCell, v + q * Torn::kCell);
            return;
        }
}

// Once an hour: tanks that only broke down are towed away and mended by whoever's own troops hold the field. Three in a
// hundred an hour brings most back within two days, as at Mokra; the rate itself is ours.
void Battle::salvage() {
    if (hulks.empty()) return;
    std::vector<int> again;
    std::erase_if(hulks, [&](const Hulk& h) {
        Company& c = companies[size_t(h.company)];
        if (h.wrecked || c.state == State::Left || tick - h.since < 180) return false;
        if (unit(c.id, 44, h.kind * 64 + h.number) > 0.03f) return false;
        if (nearby(h.x, h.y, 12000, 12000, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && q.flags & fEffective; })) return false;
        --c.broken[h.kind], ++c.running[h.kind];
        if (c.gone() && c.men >= c.start / 4) c.state = State::Withdrawing, c.cohesion = std::max<int16_t>(c.cohesion, 450);
        again.push_back(h.company);
        return true;
    });
    for (int i : again) sync(size_t(i));
}
}  // namespace sim
