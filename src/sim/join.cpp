// Battles of a war that is fought by companies: the same battle on other ground, and two battles that have grown together.
// Both only between two minutes. What is worked out from the state (work_) starts afresh; whatever a staff was weighing is
// dropped, for it thought about another battle.
#include "sim.hpp"
#include <algorithm>

namespace sim {
namespace {
void rethink(Headquarters& h, int tick) {
    h.study = {}, h.options.clear();
    if (h.step != Headquarters::Leaving) h.step = Headquarters::Watching, h.look = tick;
}
}  // namespace

// Every place shifts by (dx, dy) metres.
bool Battle::move(Ground to, int32_t dx, int32_t dy) {
    if (beat || !to.w || !to.h) return false;
    const int32_t X = dx * 10, Y = dy * 10;
    auto way = [&](std::vector<int32_t>& v) { for (size_t i = 0; i + 1 < v.size(); i += 2) v[i] += dx, v[i + 1] += dy; };
    auto task = [&](Task& t) { t.x += dx, t.y += dy; if (t.fromX || t.fromY) t.fromX += dx, t.fromY += dy; };
    ground = std::move(to);
    if (!ground.prepared()) ground.prepare();
    const int32_t w = ground.w * ground.cell * 10, h = ground.h * ground.cell * 10;
    for (Company& c : companies) {
        const bool train = types[size_t(c.type)].branch == Branch::Train;
        c.x += X, c.y += Y, c.goalX += train ? 0 : X, c.goalY += Y;
        if (c.knownTick >= 0) c.knownX += X, c.knownY += Y;
        if (c.aimed) c.aimX += dx, c.aimY += dy;
        way(c.path), way(c.told.path);
        c.told.x += dx, c.told.y += dy, c.resume.x += dx, c.resume.y += dy;
        if (!c.gone()) c.x = std::clamp(c.x, 0, w - 1), c.y = std::clamp(c.y, 0, h - 1);
    }
    for (Battalion& b : battalions) {
        b.rallyX += dx, b.rallyY += dy;
        for (auto* p : {&b.plan, &b.coming}) for (Task& t : *p) task(t);
        for (auto* p : {&b.cues, &b.comingCues}) for (Cue& q : *p) q.x += dx, q.y += dy, task(q.then);
        for (Trigger& t : b.triggers) t.x += dx, t.y += dy, task(t.then);
    }
    for (Headquarters& q : headquarters) {
        q.goalX += dx, q.goalY += dy;
        if (q.awayX || q.awayY) q.awayX += dx, q.awayY += dy;
        for (Line& l : q.lines) l.x0 += dx, l.x1 += dx, l.y0 += dy, l.y1 += dy;
        for (Guess& g : q.guesses) g.x += dx, g.y += dy;
        rethink(q, tick);
    }
    for (FireTask& f : fires) f.x += dx, f.y += dy;
    for (Fire& f : wanted_) f.x += dx, f.y += dy;
    for (auto* v : {&strikes, &bombed}) for (Strike& s : *v) { s.x += dx, s.y += dy; if (s.picked) s.sentX += dx, s.sentY += dy; }
    downed.clear();
    for (Smoke& s : smokes) s.x += dx, s.y += dy;
    for (Hulk& k : hulks) k.x += X, k.y += Y;
    // Shifts are whole tiles of 8 km. What lies outside of the new ground now is kept, for the battle may grow back over it.
    for (Torn& t : torn) t.x += dx / Torn::kCell, t.y += dy / Torn::kCell;
    bursts.clear(), blown.clear();
    for (Bridge& b : bridges) b.x += dx, b.y += dy;
    for (Bunker& b : bunkers) b.x += dx, b.y += dy;
    span();
    for (Event& e : events) if (e.x || e.y) e.x += dx, e.y += dy;
    for (Volley& v : volleys) if (v.spread) v.x += dx, v.y += dy;
    for (Outside& g : outside) { g.x += dx, g.y += dy; if (g.aimX || g.aimY) g.aimX += dx, g.aimY += dy; }
    way(rail);
    changed();
    return true;
}

// The other battle's companies, battalions and staffs come behind ours, on the same ground and at the same minute.
bool Battle::absorb(Battle&& o) {
    if (beat || o.beat || tick != o.tick || beats != o.beats) return false;
    const int nc = int(companies.size()), nb = int(battalions.size()), nh = int(headquarters.size());
    uint32_t top = 0;                                           // a company's chance comes from its id: no two alike
    for (const Company& c : companies) top = std::max(top, c.id + 1);
    auto on = [](int& i, int by) { if (i >= 0) i += by; };
    auto task = [&](Task& t) { on(t.by, nh); };
    for (Company& c : o.companies) {
        c.id += top;
        on(c.battalion, nb), on(c.target, nc), on(c.wordAt, nc), on(c.call.target, nc);
        companies.push_back(std::move(c));
    }
    for (Battalion& b : o.battalions) {
        on(b.hq, nh);
        for (int& i : b.companies) i += nc;
        for (auto* p : {&b.plan, &b.coming}) for (Task& t : *p) task(t);
        for (auto* p : {&b.cues, &b.comingCues}) for (Cue& q : *p) on(q.battalion, nb), task(q.then);
        for (Trigger& t : b.triggers) task(t.then);
        battalions.push_back(std::move(b));
    }
    for (Headquarters& h : o.headquarters) {
        for (int& i : h.battalions) i += nb;
        for (int& i : h.kept) i += nb;
        headquarters.push_back(std::move(h));
    }
    for (Headquarters& h : headquarters) rethink(h, tick);
    for (Hulk& k : o.hulks) on(k.company, nc), hulks.push_back(k);
    for (Event& e : o.events) on(e.battalion, nb), on(e.company, nc), events.push_back(std::move(e));
    std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.tick < b.tick; });
    for (Volley& v : o.volleys) on(v.shooter, nc), on(v.target, nc), volleys.push_back(v);
    for (Hit& t : o.landing) t.shooter += nc, t.target += nc, landing.push_back(t);
    for (FireTask& f : o.fires) on(f.by, nh), fires.push_back(f);
    keen |= o.keen;
    outside.insert(outside.end(), o.outside.begin(), o.outside.end());
    strikes.insert(strikes.end(), o.strikes.begin(), o.strikes.end());
    for (int k : {0, 1}) planes[k] += o.planes[k];
    bombed.insert(bombed.end(), o.bombed.begin(), o.bombed.end());
    smokes.insert(smokes.end(), o.smokes.begin(), o.smokes.end());
    // Fires asked for by staffs come behind those asked for by the troops: asked_ divides the two.
    const std::vector<Fire> mine = std::move(wanted_);
    wanted_.assign(mine.begin(), mine.begin() + asked_), wanted_.insert(wanted_.end(), o.wanted_.begin(), o.wanted_.begin() + o.asked_);
    wanted_.insert(wanted_.end(), mine.begin() + asked_, mine.end()), wanted_.insert(wanted_.end(), o.wanted_.begin() + o.asked_, o.wanted_.end());
    asked_ += o.asked_;
    if (rail.empty()) rail = std::move(o.rail);
    addTorn(torn, o.torn, 0, 0);
    add(o.bridges), span();
    // The same work may be on the ground of both; two companies cannot have it.
    for (Bunker& b : o.bunkers) on(b.holder, nc);
    std::vector<int> in;
    for (auto* v : {&bunkers, &o.bunkers}) for (const Bunker& b : *v) if (b.holder >= 0) in.push_back(b.holder);
    add(o.bunkers);
    std::sort(in.begin(), in.end()), in.erase(std::unique(in.begin(), in.end()), in.end());
    for (const int i : in) house(i);
    for (size_t k = 0; k < std::size(tally); ++k) for (int s = 0; s < 2; ++s) tally[k].men[s] += o.tally[k].men[s], tally[k].machines[s] += o.tally[k].machines[s];
    for (size_t k = 0; k < std::size(besides); ++k) for (int d = 0; d < 2; ++d) besides[k].men[d] += o.besides[k].men[d], besides[k].machines[d] += o.besides[k].machines[d];
    changed();
    return true;
}
}  // namespace sim
