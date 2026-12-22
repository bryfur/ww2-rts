// Who blows the bridges. Whoever holds a line or gives one up sends his engineers to the bridges the enemy will want, one company to each; they lay their charges,
// wait on their own bank, and fire them when he is there and our own are over. An attacker keeps his bridges. What a bridge is and what happens when it goes: bridges.cpp.
// No source gives us times or chances by the bridge; all numbers here are ours.
#include "sim.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace {
enum { pLay = 204, pDud };                                      // beside those of outside.cpp
constexpr float kReach = 700, kBrink = 250;                     // metres: an enemy so near and it goes; so near, and it goes whoever is still to come
constexpr float kStand = 250;                                   // the engineers wait so far behind it
constexpr float kLight = 900;                                   // and can fire it from so far
}  // namespace

// The place on our own bank from which a bridge is made ready and fired.
std::pair<float, float> Battle::post(const Headquarters& h, const Bridge& b) const {
    float bx = float(h.goalX) - float(b.x), by = float(h.goalY) - float(b.y);                  // whoever goes back goes there; and whoever holds has his goal behind his line
    const float l = std::hypot(bx, by);
    if (l < 500) { bx = by = 0; for (int n : h.battalions) bx -= float(battalions[size_t(n)].faceX), by -= float(battalions[size_t(n)].faceY); }
    const float m = std::hypot(bx, by) + 1, off = kStand + float(b.length) / 2;
    return {float(b.x) + bx / m * off, float(b.y) + by / m * off};
}

// The player's word for it. The engineers who can be there first go, or the company he names; they lay the charges when they are there, like those a staff sends. -1: nobody can.
int Battle::charge(size_t bridge, Side by, int company) {
    if (bridge >= bridges.size() || !seemsWhole(bridges[bridge], by)) return -1;                // what he cannot know the engineers find there
    const int who = sappers(bridges[bridge].x, bridges[bridge].y, by, company);
    if (who < 0) return -1;
    const auto [x, y] = bank(bridges[bridge], companies[size_t(who)]);
    tell(who, Order::Move, int32_t(x), int32_t(y), 5);
    companies[size_t(who)].bridge = bridges[bridge].id, companies[size_t(who)].work = 0;
    return who;
}
int Battle::sappers(int32_t x, int32_t y, Side by, int company) const {
    float best = 1e9f;
    int who = -1;
    for (size_t i = 0; i < companies.size(); ++i) {
        const Company& c = companies[i];
        if (c.side != by || !effective(c) || types[c.type].branch != Branch::Engineer || (company >= 0 && int(i) != company)) continue;
        if (const float d = std::hypot(float(c.x) / 10 - float(x), float(c.y) / 10 - float(y)); d < best) best = d, who = int(i);
    }
    return who;
}
// On his own side of it: where the company comes from.
std::pair<float, float> Battle::bank(const Bridge& b, const Company& c) const {
    const float dx = float(c.x) / 10 - float(b.x), dy = float(c.y) / 10 - float(b.y), l = std::hypot(dx, dy) + 1, stand = kStand + float(b.length) / 2;
    return {float(b.x) + dx / l * stand, float(b.y) + dy / l * stand};
}
// Fire it, now or as soon as nobody of ours is on it. False: there are no charges of his, or nobody near enough to fire them.
bool Battle::fire(size_t bridge, Side by) {
    if (bridge >= bridges.size() || bridges[bridge].state != Bridge::Prepared || bridges[bridge].by != by) return false;
    Bridge& b = bridges[bridge];
    if (std::none_of(companies.begin(), companies.end(), [&](const Company& c) { return c.side == by && effective(c) && types[c.type].branch == Branch::Engineer && std::hypot(float(c.x) / 10 - float(b.x), float(c.y) / 10 - float(b.y)) < kLight + float(b.length) / 2; })) return false;
    b.fuse = tick, b.spared = uint8_t(b.spared & ~(1 << int(by)));
    return true;
}
// Or it is to stand, whoever comes, until he says otherwise. It can be said before the charges are laid.
bool Battle::spare(size_t bridge, Side by, bool yes) {
    if (bridge >= bridges.size()) return false;
    Bridge& b = bridges[bridge];
    if (const Bridge k = bridgeAs(b, by); k.state == Bridge::Blown || (k.state == Bridge::Prepared && k.by != by)) return false;        // and never more than he knows himself
    const uint8_t bit = uint8_t(1 << int(by));
    b.spared = yes ? b.spared | bit : uint8_t(b.spared & ~bit);
    if (yes && b.state == Bridge::Prepared && b.by == by) b.fuse = -1;      // his word takes back whatever minute was set
    return true;
}

// As move() has it, on open ground; woods and fire make it longer.
std::pair<float, int> Battle::walk(const Company& c, float x, float y) const {
    std::vector<int32_t> way;
    float metres = 0;
    if (std::hypot(float(c.x) / 10 - x, float(c.y) / 10 - y) >= 40) ground.path(c.x / 10, c.y / 10, int32_t(x), int32_t(y), moverOf(c), way);
    float px = float(c.x) / 10, py = float(c.y) / 10;
    for (size_t q = way.size(); q >= 2; q -= 2) { const float nx = float(way[q - 2]), ny = float(way[q - 1]); metres += std::hypot(nx - px, ny - py), px = nx, py = ny; }
    return {metres, int(metres / std::max(5.0f, float(types[c.type].march) * (0.5f + 0.5f * light()) * (1 - 0.3f * float(c.fatigue) / 1000)) + 0.5f)};
}

// What an order would come to, for the slip on which he gives it. Nothing is changed; asked for when the slip is opened, not for every picture.
Battle::Charging Battle::wouldCharge(size_t bridge, Side by, int company) const {
    Charging r;
    if (bridge >= bridges.size() || !seemsWhole(bridges[bridge], by)) return r;
    r.company = sappers(bridges[bridge].x, bridges[bridge].y, by, company);
    if (r.company < 0) return r;
    const Company& c = companies[size_t(r.company)];
    const auto [x, y] = bank(bridges[bridge], c);
    const auto [metres, minutes] = walk(c, x, y);
    r.metres = metres, r.minutes = 5 + int(minutes + (45 + float(bridges[bridge].length) / 3) * 170 / float(std::max<int>(20, c.men)) + 0.5f);
    r.underFire = c.suppression >= 250;
    return r;
}
Battle::Firing Battle::wouldFire(size_t bridge, Side by) const {
    Firing r;
    if (bridge >= bridges.size() || bridges[bridge].state != Bridge::Prepared || bridges[bridge].by != by) return r;
    const Bridge& b = bridges[bridge];
    const Company* hand = nullptr;
    float near = kLight + float(b.length) / 2;
    for (const Company& c : companies) if (c.side == by && effective(c) && types[c.type].branch == Branch::Engineer) if (const float d = std::hypot(float(c.x) / 10 - float(b.x), float(c.y) / 10 - float(b.y)); d < near) near = d, hand = &c;
    if (!hand) { r.why = Firing::NoEngineers; return r; }
    r.why = clear(b, by) ? Firing::Now : Firing::OursOnIt;
    // Who could not come to where the engineers stand any more, and who would have to go round.
    const int k = wayOf(b);
    if (k < 0) return r;
    Ground without = ground;
    without.carry(size_t(k), Carry::None);
    for (size_t i = 0; i < companies.size(); ++i) {
        const Company& c = companies[i];
        if (c.side != by || c.gone() || types[c.type].branch == Branch::Train) continue;
        std::vector<int32_t> now, then;
        const Mover who = moverOf(c);
        if (std::hypot(float(c.x - hand->x), float(c.y - hand->y)) < 3000 || !ground.path(c.x / 10, c.y / 10, hand->x / 10, hand->y / 10, who, now)) continue;
        if (!without.path(c.x / 10, c.y / 10, hand->x / 10, hand->y / 10, who, then)) r.cutOff.push_back(int(i));
        else for (size_t p = 0; p + 1 < now.size(); p += 2) if (!without.passes(now[p], now[p + 1], who)) { r.goRound.push_back(int(i)); break; }
    }
    return r;
}

// Three quarters of an hour for a small bridge and a full company, longer for a long one; not under fire, and only on the spot.
void Battle::lay(int i, size_t k) {
    const Company& c = companies[size_t(i)];
    const Bridge& b = bridges[k];
    if (b.state != Bridge::Whole || std::hypot(float(c.x) / 10 - float(b.x), float(c.y) / 10 - float(b.y)) >= kStand + float(b.length) / 2 + 200 || c.moving || c.suppression >= 250) return;
    if (unit(c.id, pLay, int(k & 0xffff)) >= float(c.men) / 170 / (45 + float(b.length) / 3)) return;
    prepare(k, c.side), events.push_back({tick, "Charges are laid at a bridge", c.battalion, i, int(c.side), b.x, b.y});
}

void Battle::demolitions() {
    if (bridges.empty() || beat) return;
    auto off = [](const Company& c, float x, float y) { return std::hypot(float(c.x) / 10 - x, float(c.y) / 10 - y); };
    for (size_t q = 0; q < headquarters.size(); ++q) {
        const Headquarters& h = headquarters[q];
        if (!h.automatic || h.asks || h.mission == Mission::Attack) continue;
        std::vector<int> sappers;
        float cx = 0, cy = 0;
        int n = 0;
        for (int k : h.battalions) for (int i : battalions[size_t(k)].companies) {
            const Company& c = companies[size_t(i)];
            if (!effective(c)) continue;
            cx += float(c.x) / 10, cy += float(c.y) / 10, ++n;
            if (types[c.type].branch == Branch::Engineer && !c.held && !battalions[size_t(k)].held) sappers.push_back(i);
        }
        if (sappers.empty()) continue;
        cx /= float(n), cy /= float(n);
        // Which he will want: those on the way we go, or before the line we hold; and only when he is about.
        std::vector<std::pair<float, size_t>> wanted;
        for (size_t k = 0; k < bridges.size(); ++k) {
            const Bridge& b = bridges[k];
            if (b.state == Bridge::Blown || (b.state == Bridge::Prepared && b.by != h.side)) continue;
            const float x = float(b.x), y = float(b.y);
            bool ours = false;
            if (h.mission == Mission::Withdraw) {
                const float dx = float(h.goalX) - cx, dy = float(h.goalY) - cy, l2 = dx * dx + dy * dy + 1, u = std::clamp(((x - cx) * dx + (y - cy) * dy) / l2, 0.0f, 1.0f);
                ours = std::hypot(x - cx - dx * u, y - cy - dy * u) < 2500;
            } else if (!h.lines.empty()) {
                const Line& l = h.lines[size_t(std::min<int>(h.line, int(h.lines.size()) - 1))];
                const float dx = float(l.x1 - l.x0), dy = float(l.y1 - l.y0), l2 = dx * dx + dy * dy + 1, u = std::clamp(((x - float(l.x0)) * dx + (y - float(l.y0)) * dy) / l2, 0.0f, 1.0f);
                const float px = float(l.x0) + dx * u, py = float(l.y0) + dy * u;
                // In front of it or under it, not behind it: farther from the goal than the line is.
                ours = std::hypot(x - px, y - py) < 2000 && std::hypot(x - float(h.goalX), y - float(h.goalY)) + 300 > std::hypot(px - float(h.goalX), py - float(h.goalY));
            }
            if (!ours || !known(h.side, b.x, b.y, 8000)) continue;
            float near = 1e9f;
            for (int j : work_.known) if (const Company& e = companies[size_t(j)]; e.side != h.side && effective(e)) near = std::min(near, std::hypot(float(e.knownX) / 10 - x, float(e.knownY) / 10 - y));
            wanted.push_back({near, k});
        }
        std::sort(wanted.begin(), wanted.end(), [&](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : bridges[a.second].id < bridges[b.second].id; });
        // The nearest to him first. Whoever is at one, or on his way to it, stays with it until it has gone.
        for (auto [near, k] : wanted) {
            if (sappers.empty()) break;
            const auto [x, y] = post(h, bridges[k]);
            auto who = std::find_if(sappers.begin(), sappers.end(), [&](int i) { const Company& c = companies[size_t(i)]; return std::hypot(float(c.goalX) / 10 - x, float(c.goalY) / 10 - y) < 300; });
            if (who == sappers.end()) {
                who = std::min_element(sappers.begin(), sappers.end(), [&](int a, int b) { const float p = off(companies[size_t(a)], x, y), r = off(companies[size_t(b)], x, y); return p != r ? p < r : companies[size_t(a)].id < companies[size_t(b)].id; });
                if (off(companies[size_t(*who)], x, y) > 8000) continue;
                order(*who, Order::Move, int32_t(x), int32_t(y), 5);
            }
            const int i = *who;
            sappers.erase(who);
            lay(i, k);
        }
    }
    // Those the player has sent, each at the bridge he was sent to and at no other, though one may stand near by.
    for (size_t i = 0; i < companies.size(); ++i) if (Company& c = companies[i]; c.held && c.bridge && effective(c) && types[c.type].branch == Branch::Engineer && c.path.empty() && c.told.at < 0)
        for (size_t k = 0; k < bridges.size(); ++k) if (Bridge& b = bridges[k]; b.id == c.bridge) {
            if (b.state == Bridge::Whole) { lay(int(i), k); break; }
            // Somebody was there before them, and that is seen from close by only. Their own charges they stay with.
            if (b.by == c.side && b.state == Bridge::Prepared) break;
            if (off(c, float(b.x), float(b.y)) < kStand + float(b.length) / 2 + 200) {
                if (b.state == Bridge::Prepared) b.known |= uint8_t(4 << int(c.side)), events.push_back({tick, c.name + " finds the enemy's charges at a bridge", c.battalion, int(i), int(c.side), b.x, b.y});
                c.bridge = 0;
            }
            break;
        }
    // Fire. Not while our own are on it; and as long as some are still to come over, not before he is upon it.
    for (size_t k = 0; k < bridges.size(); ++k) {
        const Bridge& b = bridges[k];
        if (b.state != Bridge::Prepared || b.fuse >= 0 || (b.spared >> int(b.by) & 1)) continue;
        const float x = float(b.x), y = float(b.y);
        float near = 1e9f;
        bool hand = false, coming = false;
        for (int j : work_.known) if (const Company& e = companies[size_t(j)]; e.side != b.by && effective(e) && e.seen >= 300) near = std::min(near, off(e, x, y));
        if (near > kReach + float(b.length) / 2) continue;
        for (const Company& c : companies) if (c.side == b.by && !c.gone()) {
            hand |= types[c.type].branch == Branch::Engineer && effective(c) && c.suppression < 700 && off(c, x, y) < kLight + float(b.length) / 2;
            if (c.state != State::Routed) for (size_t p = 0; p + 1 < c.path.size() && !coming; p += 2) coming = std::hypot(float(c.path[p]) - x, float(c.path[p + 1]) - y) < 200 + float(b.length) / 2;
        }
        if (!hand || (coming && near > kBrink + float(b.length) / 2) || !clear(b, b.by)) continue;
        if (unit(uint32_t(b.id ^ b.id >> 32), pDud, 0) < 0.1f) {         // cut by a shell, or wet: they must begin again, if he lets them
            bridges[k].state = Bridge::Whole, bridges[k].since = tick;
            events.push_back({tick, "The charges at a bridge fail", -1, -1, int(b.by), b.x, b.y});
            continue;
        }
        const Side by = b.by;
        if (!blow(k, by)) continue;
        // Their work is done: after the division, if it is going back.
        for (const Headquarters& h : headquarters) if (h.side == by && h.mission == Mission::Withdraw) for (int n : h.battalions) for (int i : battalions[size_t(n)].companies)
            if (const Company& c = companies[size_t(i)]; types[c.type].branch == Branch::Engineer && effective(c) && !c.held && off(c, x, y) < kLight + float(bridges[k].length) / 2) order(i, Order::FallBack, h.goalX, h.goalY, 2);
    }
}
}  // namespace sim
