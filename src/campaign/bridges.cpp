// Bridges of the war that are not as they always were: prepared for demolition, blown, on the mend. Battles by companies decide about those on their own ground and give
// them back; here is what happens to the others. data/oob/bridges.tsv says which stood prepared. No date blows a bridge: an enemy who comes does.
#include "campaign.hpp"
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
constexpr int kDelay = 212, kSure = 213;                        // purposes of unit()
}

Campaign::Bridge* Campaign::bridgeAt(uint64_t id) {
    const auto it = std::lower_bound(bridges.begin(), bridges.end(), id, [](const Bridge& a, uint64_t b) { return a.id < b; });
    return it != bridges.end() && it->id == id ? &*it : nullptr;
}
Campaign::Bridge& Campaign::keep(const Bridge& b) {
    const auto it = std::lower_bound(bridges.begin(), bridges.end(), b.id, [](const Bridge& a, uint64_t i) { return a.id < i; });
    if (it != bridges.end() && it->id == b.id) return *it;
    return *bridges.insert(it, b);
}

// The enemy at the bridge, or next to it: his troops, or land that is his.
bool Campaign::beset(const Bridge& b) const {
    if (!war(b.nation)) return false;
    auto his = [&](int c) { return enemies(b.nation, owner[size_t(c)]) || std::any_of(at(c).begin(), at(c).end(), [&](int i) { return enemies(b.nation, units[size_t(i)].nation); }); };
    if (his(b.cell)) return true;
    for (int d = 0; d < 8; ++d) if (const int c = ground->step(b.cell, d); c >= 0 && his(c)) return true;
    return false;
}

std::string Campaign::nameOf(const Bridge& b) const {
    for (const Charge& q : charges) if (q.bridge.id == b.id) return q.name;
    return (b.rail ? "The railway bridge near " : "The bridge near ") + place(b.cell);
}

void Campaign::fell(Bridge& b, int minute, uint8_t by) {
    b.state = Bridge::Blown, b.since = minute, b.fuse = -1, b.nation = by, b.work = 0;
    if (b.rail && ground->rail[size_t(b.cell)]) track[size_t(b.cell)] = 0;
    auto& e = say(Event::Note, by, b.cell, b.length >= 200 ? 2 : 1, nameOf(b) + " has been blown up", true);
    e.hour = minute / 60, e.minute = int8_t(minute % 60);
    b.told = false, hearOf(b);
}
// Whoever blew it knows. The player hears of it when troops or land of his side lie at the bridge, or when somebody in a battle has seen it (giveBack).
void Campaign::hearOf(Bridge& b) {
    if (b.told || !player || friends(player, b.nation)) return;
    auto ours = [&](int c) { return friends(player, owner[size_t(c)]) || std::any_of(at(c).begin(), at(c).end(), [&](int i) { return friends(player, units[size_t(i)].nation); }); };
    bool near = ours(b.cell);
    for (int d = 0; d < 8 && !near; ++d) if (const int c = ground->step(b.cell, d); c >= 0) near = ours(c);
    if (!near && enemies(player, b.nation)) return;
    b.told = true;                                              // in a war that is not his it is no secret, and nobody forgets it when he enters that war
    if (!near) return;
    if (war(player)) say(Event::Note, player, b.cell, b.length >= 200 ? 2 : 1, nameOf(b) + " has been blown up", true).other = b.nation;
}

// Once an hour, before anybody moves.
// What of this is a finding and what was put in. At Tczew the middle of 6:09 over 40 wars says nothing about the simulation: the delay of 88 minutes IS 6:10 less 4:42, when the
// enemy was first seen there, and in every war he is seen at 4:45, because the far bank was Danzig's and is his from the first minute. What differs from war to war is a draw, 0.65 to 1.35
// of the delay, and 50 charges in a thousand that fail; both numbers are ours, without a source, written before the first run. After the first runs two things were changed: the delay
// from 85 and 115 minutes to 88 for both, because the sources say that both bridges went together; and that only troops on its square take a bridge whole, not the front line having moved,
// after that had happened in 5 of 40 wars at 5:00. What the war itself decides is whether a bridge goes at all, and when, where the enemy has to march to it first; nobody has compared that with history yet.
// Tried on 22 December 2026 and left out (branch physics, fb51cd6, with its rules laid down beforehand and its 38 cases by oob): each war draws the delay of another bridge of 1939 or 1940. In 40 wars Tczew's
// went at 4:45 in 32, and at Swidry Male, which the enemy has to march to, 35 of 36 within an hour of his coming, where history's stood for 11 hours 20 minutes. Far too early, both.
// To be tried next, by oob's reading of the sources, on bridges not used so far: one is held open while troops of its own side are still beyond it, and goes soon after they are over. Battles do so already.
void Campaign::demolitions() {
    const int now = hour * 60;
    for (const Charge& q : charges) {                           // from its day on it stands prepared, if its nation still holds it
        if (hour < q.from || hour >= q.from + 24 || owner[size_t(q.bridge.cell)] != q.bridge.nation || bridgeAt(q.bridge.id)) continue;
        keep(q.bridge);
    }
    for (Bridge& b : bridges) {
        if (b.state == Bridge::Blown) {
            hearOf(b);
            if (b.battle || b.rail) continue;                   // the railway's engineers see to theirs: supply.cpp
            mend(b, 1);
            continue;
        }
        if (b.state != Bridge::Prepared) continue;
        const uint8_t holds = owner[size_t(b.cell)];
        // Taken with the charges on it: by troops who are there. That the line on the map has moved does not cut a wire.
        if (holds != b.nation && !friends(holds, b.nation) && std::any_of(at(b.cell).begin(), at(b.cell).end(), [&](int i) { return !friends(units[size_t(i)].nation, b.nation) && units[size_t(i)].nation != b.nation; })) { say(Event::Note, holds, b.cell, b.length >= 200 ? 2 : 1, nameOf(b) + " has been taken whole"), b.state = Bridge::Spent, b.fuse = -1; continue; }
        if (b.fuse < 0) {
            if (!beset(b)) continue;
            // Bridges side by side go together: the dice are the square's. Within this hour he has been seen; a war begins at a quarter to, as Game::eve has it.
            const int seen = now + (hour == start ? 45 : int(60 * unit(ground->name(b.cell), kDelay, 1)));
            b.fuse = seen + int(float(b.delay) * (0.65f + 0.7f * unit(ground->name(b.cell), kDelay)));
            b.dud = unit(ground->name(b.cell), kSure) * 1000 >= float(b.sure);
        }
        if (b.fuse > now || (b.battle && !b.dud)) continue;     // a battle blows its own, at its minute
        if (b.dud) {
            say(Event::Note, b.nation, b.cell, 1, nameOf(b) + ": the charges have failed", true), b.state = Bridge::Spent, b.fuse = -1;
            continue;
        }
        fell(b, b.fuse, b.nation);
    }
    std::erase_if(bridges, [&](const Bridge& b) { return b.state == Bridge::Blown && b.work >= mending(b); });
}

// Hours of work: two days and one more for every 25 metres. Ours; it gives a kilometre at Tczew some six weeks.
int Campaign::mending(const Bridge& b) const { return (2 + b.length / 25) * 24; }
void Campaign::mend(Bridge& b, int hours) {
    const uint8_t holds = owner[size_t(b.cell)];
    if (holds != b.mender) b.mender = holds, b.work = 0;        // whoever loses it before it is whole begins anew
    if (!threat_[holds].empty() && threat_[holds][size_t(b.cell)]) return;       // under fire
    b.work = int16_t(std::min(b.work + hours, 30000));
}

// ---- To a battle and back -------------------------------------------------------------------------------------------
void Campaign::lend(std::vector<sim::Bridge>& to, const std::vector<uint8_t>& camp) const {
    for (sim::Bridge& s : to) {
        const Bridge* b = const_cast<Campaign*>(this)->bridgeAt(s.id);
        if (!b || b->state == Bridge::Spent) continue;
        s.state = b->state == Bridge::Blown ? sim::Bridge::Blown : sim::Bridge::Prepared, s.by = camp[b->nation] ? sim::Side::Poland : sim::Side::Germany;
        s.since = b->since, s.fuse = b->state == Bridge::Prepared && !b->dud && b->fuse != kHeld ? b->fuse : -1;
        if (b->fuse == kHeld) s.spared |= uint8_t(1 << int(s.by));
        // That it is gone knows whoever blew it. Of the others the war keeps count for the player alone; his side goes into a battle with what he knows.
        s.known = b->state != Bridge::Blown ? 0 : enemies(player, b->nation) && !b->told ? uint8_t(1 << int(s.by)) : 3;
    }
}
void Campaign::giveBack(const std::vector<sim::Bridge>& from, double x, double y, uint8_t first, uint8_t second, bool over) {
    for (const sim::Bridge& s : from) {
        Bridge* b = bridgeAt(s.id);
        if (b) b->battle = !over;
        // Seen in the battle: by those of his who are in it.
        auto seen = [&](Bridge& k) { if (k.state == Bridge::Blown && !k.told && !friends(player, k.nation)) for (int side = 0; side < 2; ++side) if (const uint8_t n = side ? second : first; n && friends(player, n) && (s.known >> side & 1)) { k.told = true, say(Event::Note, player, k.cell, k.length >= 200 ? 2 : 1, nameOf(k) + " is blown", true).other = k.nation; break; } };
        if (b && player) seen(*b);
        if (b && s.state == sim::Bridge::Whole && b->state == Bridge::Prepared && s.since > b->since) b->state = Bridge::Spent, b->since = s.since, b->fuse = -1;      // its charges failed there: they must be laid anew
        // A bridge he wants to stand has no fuse in the war either, and gets none; when he lets it go again it is as any other.
        auto hold = [&] { if (b->state != Bridge::Prepared || s.state != sim::Bridge::Prepared) return; if (s.spared >> int(s.by) & 1) b->fuse = kHeld, b->dud = false; else if (b->fuse == kHeld) b->fuse = -1; };
        if (b) hold();
        if (s.state == sim::Bridge::Whole || (b && (b->state == Bridge::Blown || s.since <= b->since))) continue;
        if (!b) {
            Bridge n;
            n.id = s.id, n.cell = ground->cellAt(x + s.x, y + s.y), n.length = int16_t(std::min(s.length, 30000)), n.rail = s.rail, n.battle = !over;
            if (n.cell < 0) continue;
            b = &keep(n);
        }
        const uint8_t by = s.by == sim::Side::Germany ? first : second;
        if (s.state == sim::Bridge::Blown) { fell(*b, s.since, by), b->battle = !over; if (player) seen(*b); }
        else {
            if (b->nation != by) b->fuse = -1, b->dud = false;  // another's fuse
            b->state = Bridge::Prepared, b->since = s.since, b->nation = by, hold();
        }
    }
}
}  // namespace campaign
