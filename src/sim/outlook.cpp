// What the player is told of a battle he looks at, and what he could say to a staff now, as data: the strip at its foot (src/ui/fight.cpp) puts it into words. Nothing here changes anything, all of it is read from
// the companies and the plans themselves, so that a copy that was never stepped can be asked too, and nothing is in it that his side does not know. test_orderwalk takes it, lets the battle go on, and looks
// whether it was true.
#include "sim.hpp"
#include "staff.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace {
enum Phase { Forming, Attacking, PullingBack, Gathering, Holding };      // of command.cpp
constexpr int kAhead = 10 * 60;                                 // minutes: what comes later than that is no news yet
}  // namespace

Battle::Outlook Battle::outlook(int index) const {
    const Headquarters& h = headquarters[size_t(index)];
    Outlook o;
    o.leads = h.automatic && !h.asks && h.step != Headquarters::Leaving, o.attacks = h.mission == Mission::Attack, o.stands = h.stands;
    if (h.calm > tick) o.quiet = h.calm;
    o.hand = inHand(index, true);
    for (int n : h.kept) if (const Duty d = duty(n); d != Duty::Gone) o.kept.push_back({n, d});
    for (auto& [n, t] : nextLine(index, true).tasks) o.back.push_back(n);
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) if (const Task& t = b.plan[q]; t.mission == Mission::Withdraw && !t.home) {
            if (int(q) > b.task) o.stepping = true;
            else for (int i : b.companies) o.stepping |= effective(companies[size_t(i)]) && (!companies[size_t(i)].path.empty() || companies[size_t(i)].wait > 0);
        }
    }
    return o;
}

Battle::Shoot Battle::shoot(Side side, int32_t x, int32_t y, int start, int end) const {
    Shoot s;
    s.near = tooNear(side, x, y);
    int left = 0;
    for (size_t i = 0; i < companies.size(); ++i) {
        const Company& c = companies[i];
        if (c.side != side || c.gone() || types[c.type].branch != Branch::Artillery || c.arms[0] <= 0) continue;
        if (std::hypot(float(c.x) / 10 - float(x), float(c.y) / 10 - float(y)) >= float(weapons[types[c.type].group[0].weapon].range)) continue;
        const int minutes = c.ammo[0] / 10 + c.reserve / 10;
        if (minutes * 2 < end - start) continue;                // it would be silent before half of it is over
        const bool laid = !c.moving && c.path.empty() && start - c.halted >= kLay;
        if (!effective(c) || !laid || c.suppression >= 500) { ++s.late; continue; }
        s.guns.push_back(int(i)), left += minutes;
    }
    if (!s.guns.empty()) s.minutes = left / int(s.guns.size());
    for (const FireTask& f : fires) if (f.side == side && f.his && f.start < end && f.end > start && (std::abs(f.x - x) > 200 || std::abs(f.y - y) > 200))
        for (int i : s.guns) if (const Company& c = companies[size_t(i)]; std::hypot(float(c.x) / 10 - float(f.x), float(c.y) / 10 - float(f.y)) < float(weapons[types[c.type].group[0].weapon].range)) { ++s.others; break; }
    return s;
}

std::vector<Battle::Happening> Battle::happenings(const std::vector<int>& who) const {
    std::vector<Happening> out;
    auto line = [](const Company& c) { const Branch k = types[c.type].branch; return k != Branch::Artillery && k != Branch::Train && k != Branch::AntiAir; };
    for (int k : who) {
        const Battalion& n = battalions[size_t(k)];
        if (n.companies.empty()) continue;
        auto nearest = [&](float x, float y) { int best = -1; float least = 1e18f; for (int i : n.companies) if (const Company& c = companies[size_t(i)]; !c.gone() && c.state != State::Routed) if (const float d = std::hypot(float(c.x) / 10 - x, float(c.y) / 10 - y); d < least) least = d, best = i; return best; };
        auto metres = [&](int i, float x, float y) { return int(std::hypot(float(companies[size_t(i)].x) / 10 - x, float(companies[size_t(i)].y) / 10 - y)); };
        if (!line(companies[size_t(n.companies[0])])) {         // guns and trains: only when somebody has found them
            for (int i : n.companies) if (const Company& c = companies[size_t(i)]; !c.gone() && c.suppression > 250 && types[c.type].branch == Branch::Artillery) { out.push_back({Happening::UnderFire, -1, {k}, i, c.x / 10, c.y / 10}); break; }
            continue;
        }
        // An attack that is under way, or the next.
        for (size_t q = size_t(std::max(0, n.task)); q < n.plan.size(); ++q) {
            const Task& t = n.plan[q];
            const bool on = int(q) == n.task;
            if (t.mission != Mission::Attack || (on && (n.phase > Attacking || (n.phase == Forming && tick >= t.end)))) continue;
            const int c = nearest(float(t.x), float(t.y));
            if (c < 0) break;
            const int far = metres(c, float(t.x), float(t.y));
            if (on && n.phase == Attacking) { out.push_back({Happening::Attack, -1, {k}, c, t.x, t.y, far}); break; }
            if (on && t.start < tick) { out.push_back({Happening::Forming, -1, {k}, c, t.x, t.y, far}); break; }       // its hour is past, and it is not ready
            if (t.start > tick + kAhead) break;
            out.push_back({Happening::Next, t.start, {k}, c, t.x, t.y, far});
            break;
        }
        // Who is close to breaking, and whom they come at.
        int coming = 0, under = 0, worst = -1, first = -1;
        float foe = 1600, fx = 0, fy = 0;
        for (int i : n.companies) {
            const Company& c = companies[size_t(i)];
            if (c.gone() || c.state == State::Routed) continue;
            if (c.cohesion < 540 && c.suppression > 250 && (worst < 0 || c.cohesion < companies[size_t(worst)].cohesion)) worst = i;
            under += c.suppression > 200;
        }
        for (const Company& e : companies) if (e.side != n.side && !e.gone() && e.seen >= 600 && e.state != State::Routed && line(e)) {
            const int i = nearest(float(e.x) / 10, float(e.y) / 10);
            if (i < 0) break;
            const float dx = float(companies[size_t(i)].x - e.x), dy = float(companies[size_t(i)].y - e.y), d = std::hypot(dx, dy) / 10;
            if (d > 1600) continue;
            coming += e.moving && dx * float(e.faceX) + dy * float(e.faceY) > d * 10 * 1000 * 0.6f;        // towards us, not across or away
            if (d < foe) foe = d, first = i, fx = float(e.x) / 10, fy = float(e.y) / 10;
        }
        const bool attacks = n.task >= 0 && size_t(n.task) < n.plan.size() && n.plan[size_t(n.task)].mission == Mission::Attack && n.phase < PullingBack;
        if (worst >= 0) { const Company& c = companies[size_t(worst)]; out.push_back({Happening::Shaking, -1, {k}, worst, first >= 0 ? int32_t(fx) : c.x / 10, first >= 0 ? int32_t(fy) : c.y / 10, first >= 0 ? int(foe) : 0, coming}); }
        else if (!attacks && first >= 0 && (coming || under)) out.push_back({coming ? Happening::Coming : Happening::UnderFire, -1, {k}, first, int32_t(fx), int32_t(fy), int(foe), coming});
    }
    // Several of one staff that go to one place within half an hour are one matter: that of the first of them.
    std::stable_sort(out.begin(), out.end(), [](const Happening& a, const Happening& b) { return a.at < b.at; });
    for (size_t a = 0; a < out.size(); ++a) if (out[a].kind == Happening::Next) for (size_t b = a + 1; b < out.size();) {
        if (out[b].kind == Happening::Next && battalions[size_t(out[a].who[0])].hq == battalions[size_t(out[b].who[0])].hq && out[b].at - out[a].at <= 30 && std::hypot(float(out[a].x - out[b].x), float(out[a].y - out[b].y)) < 2000) out[a].who.push_back(out[b].who[0]), out.erase(out.begin() + long(b));
        else ++b;
    }
    return out;
}
}  // namespace sim
