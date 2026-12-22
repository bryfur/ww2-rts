// The bridges of a battle: who may pass, and what happens when one is blown. Who decides that is not here: command.cpp and player.cpp call prepare() and blow().
#include "sim.hpp"
#include <algorithm>

namespace sim {
namespace {
constexpr int32_t kWay = 320;                                   // a bridge belongs to the crossing whose middle is no farther: as crossings themselves are told apart
constexpr int32_t kClear = 1500;                                // decimetres: nobody of ours so near when it goes
constexpr int32_t kSees = 20000;                                // and from so near the enemy learns that it is gone. Ours
}  // namespace

int Battle::wayOf(const Bridge& b) const {
    int best = -1;
    int32_t near = kWay;
    const auto& ways = ground.ways();
    for (size_t k = 0; k < ways.size(); ++k) if (const int32_t d = std::abs(ways[k].first - b.x) + std::abs(ways[k].second - b.y); d <= near) near = d, best = int(k);
    return best;
}

// The ground as its bridges are. Two of them side by side are one crossing, and it carries what the better one does.
void Battle::span() {
    if (bridges.empty()) return;
    if (!ground.prepared()) ground.prepare();
    std::vector<std::pair<int, Carry>> best;
    for (const Bridge& b : bridges) {
        const int k = wayOf(b);
        if (k < 0) continue;
        auto it = std::find_if(best.begin(), best.end(), [&](auto& p) { return p.first == k; });
        if (it == best.end()) best.push_back({k, b.carry()}); else it->second = std::max(it->second, b.carry());
    }
    for (auto [k, c] : best) if (ground.carried(size_t(k)) != c) ground.carry(size_t(k), c);
}

void Battle::add(const std::vector<Bridge>& more) {
    for (const Bridge& b : more) {
        const auto it = std::lower_bound(bridges.begin(), bridges.end(), b.id, [](const Bridge& a, uint64_t id) { return a.id < id; });
        if (it == bridges.end() || it->id != b.id) bridges.insert(it, b);
        else {
            const Bridge was = *it;
            if (b.since > it->since) *it = b;                   // whoever saw it later
            // What each side wants of it holds in both, and nobody forgets what he has seen: of the same state all of it, of another the charges he found (they are his until he sees what became of them).
            it->spared = was.spared | b.spared;
            it->known = uint8_t(it->known | ((was.state == b.state ? 15 : 12) & (was.known | b.known)));
            if (it->state == Bridge::Prepared) it->known = uint8_t(it->known & ~(4 << int(it->by)));
            if (was.state == Bridge::Prepared && b.state == was.state && b.by == was.by) it->fuse = was.fuse < 0 ? b.fuse : b.fuse < 0 ? was.fuse : std::min(was.fuse, b.fuse);
            if (it->state == Bridge::Prepared && it->spared >> int(it->by) & 1) it->fuse = -1;
        }
    }
}

bool Battle::prepare(size_t i, Side by) {
    Bridge& b = bridges[i];
    if (beat || b.state != Bridge::Whole) return false;
    b.state = Bridge::Prepared, b.by = by, b.since = tick, b.known = uint8_t(b.known & ~(4 << int(by)));      // whoever knew of the enemy's charges there does not forget it; his own men have seen for themselves
    return true;
}

bool Battle::clear(const Bridge& b, Side of) const {
    const int32_t x = b.x * 10, y = b.y * 10;
    return std::none_of(companies.begin(), companies.end(), [&](const Company& c) {
        return c.side == of && !c.gone() && c.state != State::Routed && std::abs(c.x - x) < kClear + b.length * 5 && std::abs(c.y - y) < kClear + b.length * 5;
    });
}

bool Battle::blow(size_t i, Side by) {
    Bridge& b = bridges[i];
    if (beat || b.state == Bridge::Blown || !clear(b, by)) return false;
    b.state = Bridge::Blown, b.by = by, b.fuse = -1, b.since = tick, b.known = uint8_t((b.known & 12) | 1 << int(by));
    blown.push_back({b.id, seconds()});
    events.push_back({tick, "A bridge is blown", -1, -1, int(by), b.x, b.y});
    span();
    // Who was to go over it looks for another way. Both sides at once, and also who has not seen it: an enemy column 20 km off
    // turns away from a bridge nobody told it of. Later: only who knows it or stands before it, and the staffs weigh anew.
    for (size_t k = 0; k < companies.size(); ++k) {
        Company& c = companies[k];
        if (c.gone()) continue;
        auto cut = [&](const std::vector<int32_t>& way, Mover who) { for (size_t q = 0; q + 1 < way.size(); q += 2) if (!ground.passes(way[q], way[q + 1], who)) return true; return false; };
        const Mover who = moverOf(c);
        if (cut(c.path, who)) {
            ground.path(c.x / 10, c.y / 10, c.goalX / 10, c.goalY / 10, who, c.path);
            if (c.path.size() == 2 && std::abs(c.path[0] * 10 - c.x) + std::abs(c.path[1] * 10 - c.y) < 400) c.path.clear();
        }
        if (const Mover told = types[c.type].vehicles[0].vehicle >= 0 ? std::max(who, Mover::Light) : Mover::Men; cut(c.told.path, told)) ground.path(c.x / 10, c.y / 10, c.told.x, c.told.y, told, c.told.path);
        if (k < work_.quick.size()) sync(k);
    }
    return true;
}

// Once a minute: what is due goes, and whoever comes near enough sees that it is gone.
void Battle::notice() {
    for (size_t i = 0; i < bridges.size(); ++i) if (const Bridge& b = bridges[i]; b.state == Bridge::Prepared && b.fuse >= 0 && tick >= b.fuse && !(b.spared >> int(b.by) & 1)) blow(i, b.by);
    for (Bridge& b : bridges) {
        if (b.state == Bridge::Blown && (b.known & 3) != 3)
            for (const Company& c : companies) if (!(b.known >> int(c.side) & 1) && !c.gone() && std::abs(c.x - b.x * 10) < kSees && std::abs(c.y - b.y * 10) < kSees) { b.known |= 3; break; }
        // Charges that were found there and are gone since: engineers beside it see that as well.
        if (b.state == Bridge::Whole && (b.known & 12))
            for (const Company& c : companies) if ((b.known >> int(c.side) & 4) && !c.gone() && types[c.type].branch == Branch::Engineer && std::abs(c.x - b.x * 10) < 5000 + b.length * 5 && std::abs(c.y - b.y * 10) < 5000 + b.length * 5) b.known = uint8_t(b.known & ~(4 << int(c.side)));
    }
}

// Its own preparations; the enemy's only where its engineers have found them, and then until it is seen what became of them; and that it is gone only once somebody
// has seen it. Of everything else a side believes that the bridge stands and is free.
Bridge Battle::bridgeAs(const Bridge& b, Side side) const {
    Bridge k = b;
    k.spared = uint8_t(b.spared & 1 << int(side));
    if (b.state == Bridge::Blown ? b.known >> int(side) & 1 : b.state == Bridge::Prepared && b.by == side) return k;
    k.since = k.fuse = -1, k.state = Bridge::Whole;
    if (b.known >> int(side) & 4) k.state = Bridge::Prepared, k.by = Side(1 - int(side));     // when it is to go, only they know
    return k;
}
std::vector<Bridge> Battle::bridgesAs(Side side) const {
    std::vector<Bridge> out = bridges;
    for (Bridge& b : out) b = bridgeAs(b, side);
    return out;
}
}  // namespace sim
