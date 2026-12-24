#include "fights.hpp"
#include "sim/decided.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <sstream>
#include <thread>

namespace battlefield {
using namespace campaign;

namespace {
// All of these are ours. A battle of eight divisions on 48 km is about what the rules can still run quickly, and about a corps' front.
constexpr int kMostMen = 8 * 16000, kMostSquares = 5;           // no battle grows beyond this: the front is cut there
constexpr double kTile = map::tileSize(10);                     // 8 km; grounds are cut on whole ones
constexpr int kMostTiles = 9;
constexpr double kMargin = 9000, kEdge = 2500;                  // metres of ground around the squares; no company closer to the edge than that
constexpr double kNear = 4500;                                  // an enemy this close is contact
constexpr int kBeaten = 250;                                    // cohesion, companies lost counting as none, under which a division gives up its square
constexpr int kQuiet = 5 * 60;                                  // minutes without a shot after which a battle is over

bool tank(const sim::Company& m) { const auto b = sim::types[size_t(m.type)].branch; return b == sim::Branch::Tank || b == sim::Branch::Tankette; }
int magazine(const sim::Company& m) { return sim::types[size_t(m.type)].branch == sim::Branch::Artillery ? 1000 : 2000; }

Fight::Count count(const sim::Battle& b, const Share& s) {
    Fight::Count n;
    for (int i : s.companies) {
        const auto& m = b.companies[size_t(i)];
        n.men += m.men, n.taken += m.captured, n.shells.push_back(m.gone() ? int16_t(-1) : m.reserve);
        if (m.gone()) continue;
        if (sim::types[size_t(m.type)].branch == sim::Branch::Artillery) n.guns += m.arms[0];
    }
    // Tanks put out of action are counted for as long as the battle lasts, also of companies that are no more.
    for (int i : s.companies) if (const auto& m = b.companies[size_t(i)]; tank(m)) { n.tanks += m.gone() ? 0 : m.vehiclesRunning(); for (int k = 0; k < sim::kKinds; ++k) n.broken += m.broken[k], n.wrecked += m.wrecked[k]; }
    return n;
}
struct Middle { double x = 0, y = 0, cohesion = 0, fatigue = 0, dug = 0, moving = 0; bool any = false; };      // map metres
Middle middle(const sim::Battle& b, const Tie& t, const Share& s) {
    Middle v;
    double weight = 0, on = 0;
    for (int i : s.companies) {
        const auto& m = b.companies[size_t(i)];
        // A division's spirit is that of its companies by their size at the start; those that ran or are gone weigh as broken.
        const double w = std::max<int>(1, m.start);
        v.cohesion += w * (m.gone() ? 0 : m.state == sim::State::Routed ? std::min<int>(150, m.cohesion) : m.cohesion), v.fatigue += w * m.fatigue, weight += w;
        if (m.gone() || m.state == sim::State::Routed) continue;
        v.x += w * m.x / 10.0, v.y += w * m.y / 10.0, v.dug += w * m.dug, v.moving += m.moving ? w : 0, on += w;
    }
    if (weight > 0) v.cohesion /= weight, v.fatigue /= weight;
    if (on > 0) v.x = t.x + v.x / on, v.y = t.y + v.y / on, v.dug /= on, v.moving /= on, v.any = true;
    return v;
}
}  // namespace

std::vector<uint8_t> camps(const Campaign& c) {
    std::vector<uint8_t> camp(c.nations.size(), 2);
    std::vector<int> queue;
    auto from = [&](int n) { if (camp[size_t(n)] < 2) return; camp[size_t(n)] = 0, queue = {n}; for (size_t k = 0; k < queue.size(); ++k) for (size_t j = 0; j < camp.size(); ++j) if (camp[j] == 2 && c.enemies(uint8_t(queue[k]), uint8_t(j))) camp[j] = uint8_t(1 - camp[size_t(queue[k])]), queue.push_back(int(j)); };
    for (size_t n = 0; n < camp.size(); ++n) if (c.nations[n].name == "Germany") from(int(n));
    for (size_t n = 0; n < camp.size(); ++n) if (c.war(uint8_t(n))) from(int(n));        // the Soviet Union and Finland, say
    for (auto& v : camp) if (v == 2) v = 0;
    return camp;
}

// ---- Time -----------------------------------------------------------------------------------------------------
void Fights::reach(int seconds, int threads) {
    // The slowest first, so that nobody waits for one that was begun last.
    work_.clear(), at_ = 0, to_ = seconds;
    for (size_t i = 0; i < list.size(); ++i) if (list[i].battle->seconds() < seconds) work_.push_back({-list[i].battle->toil(), i});
    std::sort(work_.begin(), work_.end());
    const int hands = std::min(threads, int(work_.size())) - 1;
    if (hands > 0) {
        while (int(crew_.size()) < hands) crew_.emplace_back([this] { help(); });
        std::lock_guard lock(mutex_);
        ++round_, wanted_ = hands;
    }
    if (hands > 0) wake_.notify_all();
    run();
    if (hands > 0) {
        std::unique_lock lock(mutex_);
        wanted_ = 0;                                            // who has not woken up by now is not needed any more
        rest_.wait(lock, [&] { return !busy_; });
    }
}
void Fights::run() {
    for (size_t k; (k = at_++) < work_.size();) {
        Fight& f = list[work_[k].second];
        while (f.battle->seconds() < to_) {
            const bool minute = !f.battle->beat && to_ - f.battle->seconds() >= 60;
            if (f.watched && to_ - f.battle->seconds() <= (minute ? 60 : 60 / f.battle->beats)) { if (f.before) *f.before = *f.battle; else f.before = std::make_shared<sim::Battle>(*f.battle); }
            if (minute) f.battle->step(); else f.battle->pulse();
            if (f.battle->beat) continue;                       // counted by the minute, whoever watches
            f.contact += f.battle->inContact();
            int fired = 0;
            if (f.battle->inContact()) for (auto& m : f.battle->companies) fired += m.fired;
            if (fired) f.shot = f.battle->tick, f.firing += fired;
        }
    }
}
void Fights::help() {
    std::unique_lock lock(mutex_);
    for (int seen = 0;;) {
        wake_.wait(lock, [&] { return quit_ || (wanted_ > 0 && round_ != seen); });
        if (quit_) return;
        seen = round_, --wanted_, ++busy_;
        lock.unlock(), run(), lock.lock();
        if (!--busy_) rest_.notify_all();
    }
}
int Fights::minute(int threads) {
    int tick = 0;
    for (auto& f : list) tick = std::max(tick, f.battle->tick);
    until(tick + 1, threads);
    return tick + 1;
}

void Fights::hour(Campaign& c) { begin(c), finish(c); }
static void lead(const Campaign& c, Fight& f, int nation, bool yes) {
    for (auto& s : f.tie.shares) if (s.troop < 0 && s.hq >= 0 && c.units[size_t(s.unit)].nation == nation) f.battle->take(s.hq, yes);
}
void Fights::command(const Campaign& c, int id, uint8_t nation, bool yes) {
    if (Fight* f = find(id)) f->led = yes ? nation : -1, battlefield::lead(c, *f, nation, yes);
}

void Fights::begin(Campaign& c) {
    chart_.on(c.hour / 24);
    book(c);
    part(c);
    meet(c);
    done_ = jobs_.size(), next_ = 0, begun_ = true;
    size_t heavy = 0;
    for (auto& j : jobs_) heavy += j.changed;
    if (!heavy) return;
    then_ = std::make_shared<const Campaign>(c), done_ = 0;
    for (int t = 0; t < std::clamp(int(heavy), 1, std::max(1, threads)); ++t) pool_.emplace_back([this] { for (size_t k; (k = next_++) < jobs_.size(); ++done_) build(*then_, jobs_[k]); });
}

void Fights::finish(Campaign& c) {
    for (auto& t : pool_) t.join();
    pool_.clear(), then_.reset(), begun_ = false;
    for (auto& j : jobs_) {
        notes.insert(notes.end(), j.notes.begin(), j.notes.end());
        if (!j.f.battle) {                                      // no field, no battle
            for (auto& m : j.f.members) if (Unit& u = c.units[size_t(m.unit)]; u.state == State::Away) u.state = u.was;
            continue;
        }
        j.f.before.reset();                                     // other people, perhaps other ground
        if (j.changed) recount(c, j.f);
        if (Fight* f = find(j.f.id)) *f = std::move(j.f); else list.push_back(std::move(j.f));
    }
    jobs_.clear(), done_ = 0;
    std::erase_if(list, [](const Fight& f) { return f.members.empty(); });
    std::sort(list.begin(), list.end(), [](const Fight& a, const Fight& b) { return a.id < b.id; });
    for (auto& f : list) serve(c, f);
    int companies = 0;
    for (auto& f : list) for (auto& m : f.battle->companies) companies += !m.gone();
    tally.most = std::max(tally.most, int(list.size())), tally.companies = std::max(tally.companies, companies);
}
Fights::~Fights() {
    for (auto& t : pool_) t.join();
    { std::lock_guard lock(mutex_); quit_ = true; }
    wake_.notify_all();
    for (auto& t : crew_) t.join();
}

// ---- Books ----------------------------------------------------------------------------------------------------
void Fights::recount(const Campaign& c, Fight& f) {
    f.counts.clear();
    for (auto& s : f.tie.shares) f.counts.push_back(count(*f.battle, s));
    f.tie.hour = c.hour, f.tie.start = f.battle->tick;
    for (auto& s : f.tie.shares) { const auto& n = f.counts[size_t(&s - f.tie.shares.data())]; s.men = n.men, s.tanks = n.tanks, s.guns = n.guns; }
    f.tie.forces.clear();
    for (auto& m : f.members) if (m.here) {
        const Unit& u = c.units[size_t(m.unit)];
        f.tie.forces.push_back({m.unit, u.men, u.tanks, u.guns, u.cohesion, u.supply, u.fatigue, u.dug, u.experience, u.facing, u.mission, u.cell, u.assault, u.target, u.ammo, u.fuel});
        m.menNow = u.men, m.tanksNow = u.tanks;
        if (m.ammo < 0) m.ammo = u.ammo;                        // new here: its companies came with what it had
    }
}

// What has become of the bridges on its ground, to the war; and what the war has decided about those that stand prepared, to the battle.
void Fights::bridges(Campaign& c, Fight& f, bool over) {
    uint8_t whose[2] = {};
    for (auto& m : f.members) if (!whose[size_t(m.side)]) whose[size_t(m.side)] = c.units[size_t(m.unit)].nation;
    c.giveBack(f.battle->bridges, f.scene.x, f.scene.y, whose[0], whose[1], over);
    if (over) return c.wear(f.battle->bunkers);
    const auto camp = camps(c);
    std::vector<sim::Bridge> now = f.battle->bridges;
    for (auto& b : now) b.state = sim::Bridge::Whole, b.fuse = -1;
    c.lend(now, camp);
    for (size_t i = 0; i < now.size(); ++i) if (auto& b = f.battle->bridges[i]; now[i].state == sim::Bridge::Prepared && b.state != sim::Bridge::Blown) b.state = now[i].state, b.by = now[i].by, b.fuse = b.spared >> int(b.by) & 1 ? -1 : b.fuse < 0 ? now[i].fuse : b.fuse;
    // What the war has told the player of a bridge his side in the battle knows: one answer for diary, picture, slip and staffs.
    int his = -1;
    for (auto& m : f.members) if (his < 0 && c.player && c.friends(c.player, c.units[size_t(m.unit)].nation)) his = int(m.side);
    if (his >= 0) for (auto& b : f.battle->bridges) if (b.state == sim::Bridge::Blown && !(b.known >> his & 1))
        for (auto& w : c.bridges) if (w.id == b.id && w.state == Campaign::Bridge::Blown && c.knows(w, c.player)) b.known = uint8_t(b.known | 1 << his);
}

// The zones of the air war a battle lies in, and which of the theatre's sides one of its two is.
static std::vector<int> sky(const Campaign& c, const Fight& f) {
    std::vector<int> zones;
    for (auto& m : f.members) if (m.here) zones.push_back(c.zoneOf(c.units[size_t(m.unit)].cell));
    std::sort(zones.begin(), zones.end()), zones.erase(std::unique(zones.begin(), zones.end()), zones.end());
    return zones;
}
static int flies(const Campaign& c, const Fight& f, int side) {
    int whose = -1;
    for (auto& m : f.members) if (m.here && int(m.side) == side) if (const int k = c.side(c.units[size_t(m.unit)].nation); k >= 0) whose = k;
    return whose;
}

void Fights::book(Campaign& c) {
    for (auto& f : list) bridges(c, f, false);
    Outcome all;                                                // of every battle at once: the theatre is told in one go
    struct Mark { int unit; int16_t dug; };
    std::vector<Mark> marks;
    for (auto& f : list) {
        for (int s = 0; s < 2; ++s) if (const int n = f.battle->planes[s] - f.down[s]; n > 0) f.down[s] = f.battle->planes[s], c.shotDown(sky(c, f), flies(c, f, s), n);
        const size_t first = all.lines.size();
        for (size_t k = 0; k < f.tie.shares.size(); ++k) {
            const Share& s = f.tie.shares[k];
            const Fight::Count now = count(*f.battle, s), &was = f.counts[k];
            const int lost = std::max(0, was.men - now.men), taken = std::clamp(now.taken - was.taken, 0, lost), broken = now.broken - was.broken, wrecked = now.wrecked - was.wrecked;
            if (s.troop >= 0) {                                 // lent troops: their own account
                const Troop& t = c.troops[size_t(s.troop)];
                all.troops.push_back({s.troop, std::max(0, t.men - lost), std::max(0, t.guns - std::max(0, was.guns - now.guns)), std::max(0, t.tanks - wrecked - (now.broken / 2 - was.broken / 2)), taken});      // half of the whole battle's, as settle() has it
                continue;
            }
            const Unit& u = c.units[size_t(s.unit)];
            if (u.gone_()) continue;                            // the theatre has seen its end: hunger
            const Middle v = middle(*f.battle, f.tie, s);
            Outcome::Line l;
            l.unit = s.unit, l.men = std::max(0, u.men - lost), l.prisoners = taken;
            l.broken = std::max(0, u.broken + broken), l.tanks = std::max(0, u.tanks - broken - wrecked), l.guns = std::max(0, u.guns - std::max(0, was.guns - now.guns));
            // Men behind the line steady the rest a little.
            l.cohesion = int(v.cohesion * 0.9 + u.cohesion * 0.1), l.fatigue = int(v.fatigue), l.supply = u.supply;
            // Shells: what companies still there have fired. What the others had is lost with them, and with it their part of the whole.
            int full = 0, fired = 0;
            for (size_t i = 0; i < s.companies.size(); ++i) if (now.shells[i] >= 0) full += magazine(f.battle->companies[size_t(s.companies[i])]), fired += std::max(0, (i < was.shells.size() ? was.shells[i] : now.shells[i]) - now.shells[i]);
            for (auto& m : f.members) if (m.here && m.unit == s.unit) m.up = std::max(0, u.ammo - m.ammo);
            l.ammo = std::clamp(u.ammo - (full ? int(int64_t(fired) * 1000 / full) : 0), 0, 1000);
            l.fuel = std::max(0, u.fuel - int((c.types[size_t(u.type)].motorised ? 22 : 10) * v.moving));
            l.cell = v.any ? c.ground->cellAt(v.x, v.y) : u.cell;
            // Not over the sea, not on a neutral's land, and no more than one square an hour.
            if (l.cell < 0 || !c.ground->land[size_t(l.cell)] || (!c.friends(u.nation, c.owner[size_t(l.cell)]) && !c.enemies(u.nation, c.owner[size_t(l.cell)]))) l.cell = u.cell;
            if (c.ground->apart(u.cell, l.cell) > 1) l.cell = u.cell;             // its foremost companies ran and the middle leapt: it is still where it was
            if (!v.any || l.cohesion < kBeaten) for (auto& m : f.members) if (m.here && m.unit == s.unit) m.beaten = true;
            marks.push_back({s.unit, int16_t(v.dug)});
            all.lines.push_back(l);
        }
        // On the map of the war two enemies do not stand on one square: who has more left keeps it, the other is next to it.
        for (size_t a = first; a < all.lines.size(); ++a) for (size_t d = first; d < all.lines.size(); ++d) {
            Outcome::Line &x = all.lines[a], &y = all.lines[d];
            if (a == d || x.cell != y.cell || !c.enemies(c.units[size_t(x.unit)].nation, c.units[size_t(y.unit)].nation) || int64_t(x.cohesion) * x.men > int64_t(y.cohesion) * y.men) continue;
            const Unit &w = c.units[size_t(x.unit)], &s = c.units[size_t(y.unit)];
            // Hardly anybody left there against him: the square is his, and the beaten one leaves the battle and it.
            Fight::Member* loser = nullptr;
            for (auto& m : f.members) if (m.here && m.unit == x.unit) loser = &m;
            // That he is few does not do it: a brigade holds a town against a division as long as it is itself, and two hundred men held the Westerplatte. Ours.
            const bool spent = x.cohesion < 550 || int64_t(x.men) * 100 < int64_t(w.start) * 40;
            if (loser && (loser->beaten || (spent && int64_t(x.cohesion) * x.men * 4 < int64_t(y.cohesion) * y.men))) { loser->beaten = true, x.cell = w.cell; continue; }
            if (w.cell != y.cell) { x.cell = w.cell; continue; }
            if (s.cell != y.cell) { y.cell = s.cell; continue; }             // it holds on there
        }
    }
    c.book(all);
    won_.clear();
    for (auto& f : list) if (c.hour - f.hour >= 5) decide(c, f);
    for (auto& m : marks) if (Unit& u = c.units[size_t(m.unit)]; !u.gone_()) u.dug = m.dug;
}

// A battle the player opened by hand is decided when he who came for the place has it, with twice what the other has left: five hours into it at the earliest, or when the player gives it back.
// Then the other gives up the square, and the war goes by what was won on the field. Without this it ended where it had begun, whoever led. Wars without a player are fought as before.
void Fights::decide(const Campaign& c, Fight& f) {
    if (!c.player || c.companies) return;
    for (auto& s : f.tie.shares) {
        if (s.troop >= 0 || s.hq < 0) continue;
        const Fight::Member* m = nullptr;
        for (auto& q : f.members) if (q.unit == s.unit && q.here && !q.beaten) m = &q;
        const sim::Headquarters& q = f.battle->headquarters[size_t(s.hq)];
        const int place = c.ground->cellAt(f.scene.x + q.goalX, f.scene.y + q.goalY);
        if (!m || place < 0 || !sim::won(*f.battle, q)) continue;                // the rule the slip goes by as well
        for (auto& o : f.members) if (o.here && o.side != m->side && c.units[size_t(o.unit)].cell == place) o.beaten = true;
        won_.push_back({m->unit, place});
    }
}
void Fights::carry(Campaign& c) {
    for (auto [unit, cell] : won_) if (!c.units[size_t(unit)].gone_()) c.moveIn(unit, cell);
    won_.clear();
}

// ---- Who goes, and when it is over ------------------------------------------------------------------------------
void Fights::dismiss(Campaign& c, Fight& f, Fight::Member& m, Outcome& home) {
    Unit& u = c.units[size_t(m.unit)];
    std::vector<int> away;
    Tie own = f.tie;
    std::erase_if(own.shares, [&](const Share& s) { return s.unit != m.unit; });
    for (auto& s : own.shares) away.insert(away.end(), s.companies.begin(), s.companies.end());
    if (!u.gone_()) deploy::leave(c, layout_, own, *f.battle);  // his companies stay where they stood
    f.battle->leave(away);
    std::erase_if(f.tie.shares, [&](const Share& s) { return s.unit == m.unit; });
    m.here = false, m.menNow = u.men, m.tanksNow = u.tanks;
    if (!u.gone_()) home.lines.push_back({m.unit, u.men, u.tanks, u.broken, u.guns, u.cohesion, u.supply, u.fatigue, u.cell, 0, u.ammo, u.fuel});
}

void Fights::part(Campaign& c) {
    Outcome home;
    struct End { size_t at; bool stood[2]; };
    std::vector<End> ended;
    for (auto& f : list) {
        // Where everybody is, battalion by battalion: near enough to say who is in touch with whom.
        struct Spot { double x, y; int side; };
        std::vector<Spot> spots;
        std::vector<std::pair<int, size_t>> whose;              // division, spot; not the share, for whoever leaves below takes his out of the list
        for (size_t k = 0; k < f.tie.shares.size(); ++k) for (size_t i = 0; i < f.tie.shares[k].companies.size(); i += 2) {
            const auto& q = f.battle->companies[size_t(f.tie.shares[k].companies[i])];
            if (!q.gone()) whose.push_back({f.tie.shares[k].unit, spots.size()}), spots.push_back({q.x / 10.0, q.y / 10.0, int(q.side)});
        }
        bool sides[2] = {};
        for (auto& m : f.members) if (m.here) {
            const Unit& u = c.units[size_t(m.unit)];
            double near = 1e9;
            bool pressed = false;
            for (auto& [who, i] : whose) if (who == m.unit) for (auto& o : spots) if (o.side != spots[i].side) near = std::min(near, std::hypot(o.x - spots[i].x, o.y - spots[i].y));
            for (auto& s : f.tie.shares) if (s.unit == m.unit) for (int i : s.companies) pressed |= !f.battle->companies[size_t(i)].gone() && f.battle->companies[size_t(i)].suppression > 60;
            // An attack that has been ordered needs its hours of preparation, and one ordered in the evening waits for the morning:
            // so long both sides stay, he who is to attack and he who will be attacked.
            auto coming = [&](const Unit& o, const Fight::Member& who) { return o.assault >= 0 && c.hour - who.came < 14; };
            bool ordered = coming(u, m);
            for (auto& o : f.members) ordered |= o.here && o.side != m.side && c.units[size_t(o.unit)].assault == u.cell && coming(c.units[size_t(o.unit)], o);
            m.quiet = near < kNear || pressed || ordered ? 0 : m.quiet + 1;
            const bool elsewhere = u.assault < 0 && (!u.path.empty() || u.mission == Mission::Withdraw || u.mission == Mission::Refuge);
            if (u.gone_() || m.beaten || (c.companies && ((m.quiet >= 2 && elsewhere) || m.quiet >= 4))) {
                char line[240];
                std::snprintf(line, sizeof line, "  %02d:00 %s leaves %s: %s; spirit %d, %d of %d men, the enemy %.1f km off", c.hour % 24, u.name.c_str(), f.name.c_str(), u.gone_() ? "it is no more" : m.beaten ? "beaten" : elsewhere ? "it has orders elsewhere and nobody holds it" : "four hours without an enemy near",
                    u.cohesion, u.men, u.start, near < 1e8 ? near / 1000 : 99.0);
                journal.push_back(line);
                dismiss(c, f, m, home);
            }
            else sides[size_t(m.side)] = true;
        }
        // Over when one side has left, or nobody has fired for hours. By night both sides sleep, and it goes on in the morning.
        const int dawn = f.battle->tick / 1440 * 1440 + 5 * 60, shot = c.hour % 24 >= 5 ? std::max(f.shot, dawn) : f.shot;       // the night's quiet does not count
        // One that was opened by hand ends after six hours without a shot, by day or night.
        const bool on = c.companies ? f.battle->tick - shot < kQuiet || c.night() || c.hour - f.hour < 14 : f.battle->tick - f.shot <= 6 * 60;
        bool foes = false;                                      // they may have made peace meanwhile
        for (auto& a : f.members) for (auto& b : f.members) foes |= a.here && b.here && a.side != b.side && c.enemies(c.units[size_t(a.unit)].nation, c.units[size_t(b.unit)].nation);
        if (sides[0] && sides[1] && on && foes) continue;
        decide(c, f);                                           // it may be over because the other has run: then as well the place is his who holds it
        ended.push_back({size_t(&f - list.data()), {sim::stands(*f.battle, sim::Side(0)), sim::stands(*f.battle, sim::Side(1))}});       // while they are still there
        for (auto& m : f.members) if (m.here) dismiss(c, f, m, home);
        c.shell(f.battle->torn, f.scene.x, f.scene.y), bridges(c, f, true);
        ++tally.closed;
    }
    c.book(home, true);
    for (auto& f : list) for (auto& m : f.members) if (!m.here && m.beaten) c.giveWay(m.unit), m.beaten = false;
    carry(c);
    for (auto& e : ended) journal.push_back(over(c, list[e.at], "quiet", e.stood));       // now that it is known whose the square is
    std::erase_if(list, [](const Fight& f) { return std::none_of(f.members.begin(), f.members.end(), [](const Fight::Member& m) { return m.here; }); });
    for (auto& f : list) recount(c, f);
}

std::string Fights::over(Campaign& c, Fight& f, const char* why, const bool stood[2]) {
    int any = 0;
    for (auto& m : f.members) any += m.men - m.menNow;
    for (int s = 0; s < 2 && any; ++s) {                    // each side hears of its own losses, if there were any
        int men = 0, lost = 0, first = -1;
        for (auto& m : f.members) if (int(m.side) == s) { men += m.men, lost += m.men - m.menNow; if (first < 0) first = m.unit; }
        if (first < 0) continue;
        auto round = [](int n) { std::string t = std::to_string(n < 1000 ? n / 10 * 10 : n / 100 * 100); if (t.size() > 3) t.insert(t.size() - 3, ","); return t; };
        const std::string where = f.name.find(' ') == std::string::npos ? "at " + f.name : f.name;       // "at Mokra", "north of Radom"
        std::string word = round(lost) + " of our " + round(men) + " men lost";
        if (const uint8_t n = c.units[size_t(first)].nation; c.player && n == c.player) {        // the player is told more: whose the place is, what it cost them, and what decided it
            const bool ours = c.friends(n, c.owner[size_t(f.cell)]);
            const bool we = !ours && stood[s], they = ours && stood[1 - s];
            const auto d = sim::decided(*f.battle, sim::Side(s), ours ? !they : we);
            word = std::string(we ? kWeStand : they ? kTheyStand : ours ? "the position is ours" : "the enemy holds the position") + ". " + (lost < 10 ? std::string("Our losses were very light") + (d.theirs >= 10 ? "; the enemy lost about " + round(d.theirs) : "") : "We lost " + round(lost) + " of " + round(men) + " men" + (d.theirs >= 10 ? ", the enemy about " + round(d.theirs) : "")) + "." + (d.say.empty() ? "" : " " + d.say);
        }
        c.tell(Event::Fought, c.units[size_t(first)].nation, f.cell, lost > 1500 || men > 40000 ? 2 : 1, "The battle " + where + " is over: " + word, true).unit = first;
        c.proved(c.units[size_t(first)].nation, *f.battle, s, f.cell, where);
    }
    if (c.persons && any) {                                     // to the account of those who led there: whose the place is, has won it
        std::vector<int> of[2];
        for (auto& m : f.members) if (const uint8_t n = c.units[size_t(m.unit)].nation; m.men > m.menNow || m.menNow > 0) of[!c.friends(n, c.owner[size_t(f.cell)])].push_back(m.unit);
        if (!of[0].empty() && !of[1].empty()) c.fought(of[0], of[1]);
    }
    char line[400];
    int men[2] = {}, lost[2] = {}, tanks[2] = {}, n[2] = {};
    for (auto& m : f.members) { const int s = int(m.side); ++n[s], men[s] += m.men, lost[s] += m.men - m.menNow, tanks[s] += m.tanks - m.tanksNow; }
    std::snprintf(line, sizeof line, "%d hours to %02d:00: %zu companies; %lld company-hours in contact, %lld firing, %d battalion-hours attacking; %d divisions lost %d of %d men, %d tanks; %d lost %d of %d, %d tanks", c.hour - f.hour, c.hour % 24,
        f.battle->companies.size(), (long long)f.contact / 60, (long long)f.firing / 60, f.attacks, n[0], lost[0], men[0], tanks[0], n[1], lost[1], men[1], tanks[1]);
    std::string say = "battle " + f.name + " over, " + why;
    for (auto& m : f.members) say += "; " + c.units[size_t(m.unit)].name + " " + std::to_string(m.menNow) + " men, " + std::to_string(m.tanksNow) + " tanks";
    say += std::string("; ") + line;
    double hurt[2] = {};
    for (auto& t : f.battle->tally) for (int s = 0; s < 2; ++s) hurt[s] += t.men[s];
    int left[2] = {}, gone[2] = {}, states[2][6] = {}, start[2] = {};
    for (auto& q : f.battle->companies) ++states[int(q.side)][int(q.state)], left[int(q.side)] += q.men, start[int(q.side)] += q.start, gone[int(q.side)] += q.captured;
    std::snprintf(line, sizeof line, " | its own tally %.0f and %.0f; men %d of %d, %d of %d", hurt[0], hurt[1], left[0], start[0], left[1], start[1]);
    if (std::getenv("WW2_FIGHTS")) { say += line; for (size_t k = 0; k < f.battle->events.size() && k < 25; ++k) { auto& e = f.battle->events[k]; say += "\n        " + std::to_string(e.tick / 60 % 24) + ":" + std::to_string(e.tick % 60) + " " + e.text; } }
    return say;
}

int Fights::lead(Campaign& c, int unit, int tick) {
    if (int id = of(unit)) return id;
    chart_.on(c.hour / 24);
    for (auto& k : clashes(c, c.units[size_t(unit)].nation)) {
        std::vector<int> all = k.attackers;
        all.insert(all.end(), k.defenders.begin(), k.defenders.end());
        if (std::find(all.begin(), all.end(), unit) == all.end()) continue;
        std::erase_if(all, [&](int i) { return !c.units[size_t(i)].inField() || c.units[size_t(i)].state == State::Away; });
        Job job;
        for (int i : all) job.cells.push_back(c.units[size_t(i)].cell);
        job.cells.push_back(k.cell);
        job.f.id = ++c.sectors, job.f.hour = c.hour, job.f.cell = k.cell, job.f.name = c.place(k.cell), job.f.tie.sector = job.f.id;
        for (int i : k.attackers) if (c.units[size_t(i)].assault < 0) c.units[size_t(i)].assault = k.cell;       // about to begin: it begins now
        enlist(c, job, all), job.changed = true, job.tick = std::max(tick, c.hour * 60 - 60);       // the clock is up to an hour behind the war
        build(c, job);
        notes.insert(notes.end(), job.notes.begin(), job.notes.end());
        if (!job.f.battle) { for (auto& m : job.f.members) c.units[size_t(m.unit)].state = c.units[size_t(m.unit)].was; return 0; }
        job.f.battle->keen = c.player != 0;                     // both sides use what stands behind them at once: src/sim/reserve.cpp
        recount(c, job.f);
        list.push_back(std::move(job.f)), ++tally.opened;
        return list.back().id;
    }
    return 0;
}
void Fights::give(Campaign& c, int id) {
    Fight* f = find(id);
    if (!f) return;
    book(c);
    decide(c, *f);
    const bool stood[2] = {sim::stands(*f->battle, sim::Side(0)), sim::stands(*f->battle, sim::Side(1))};
    std::vector<int> out;
    for (auto& m : f->members) if (m.here && m.beaten) out.push_back(m.unit);
    Outcome home;
    for (auto& m : f->members) if (m.here) dismiss(c, *f, m, home);
    c.shell(f->battle->torn, f->scene.x, f->scene.y), bridges(c, *f, true);
    c.book(home, true);
    if (!won_.empty()) { for (int i : out) c.giveWay(i); carry(c); }
    journal.push_back(over(c, *f, "handed over", stood)), ++tally.closed;
    std::erase_if(list, [&](const Fight& o) { return o.id == id; });
}

// ---- Who comes ------------------------------------------------------------------------------------------------
bool Fights::stage(const Campaign& c, Fight& f, const std::vector<int>& cells, const std::vector<deploy::Extent>& troops) {
    double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
    auto add = [&](double x, double y, double m) { x0 = std::min(x0, x - m), x1 = std::max(x1, x + m), y0 = std::min(y0, y - m), y1 = std::max(y1, y + m); };
    for (int q : cells) add(c.ground->mapX(q), c.ground->mapY(q), kMargin);
    for (auto& e : troops) if (e.x0 <= e.x1) add(e.x0, e.y0, kEdge), add(e.x1, e.y1, kEdge);        // who comes brings his column: nobody is to appear at the edge
    if (f.battle) for (auto& m : f.battle->companies) if (!m.gone()) add(f.scene.x + m.x / 10.0, f.scene.y + m.y / 10.0, kEdge);
    if (f.battle && x0 >= f.scene.x && y0 >= f.scene.y && x1 <= f.scene.x + f.battle->ground.w * 32.0 && y1 <= f.scene.y + f.battle->ground.h * 32.0) return true;
    int tx = int(std::floor((x0 - map::kX0) / kTile)), ty = int(std::floor((y0 - map::kY0) / kTile)), w = int(std::floor((x1 - map::kX0) / kTile)) - tx + 1, h = int(std::floor((y1 - map::kY0) / kTile)) - ty + 1;
    if (f.battle && f.tie.scene.rfind("tiles:", 0) == 0) {      // it grows: keep what it has, and one tile more where it was too small, or it would be cut again in an hour
        const int ox = int(std::lround((f.scene.x - map::kX0) / kTile)), oy = int(std::lround((f.scene.y - map::kY0) / kTile)), oz = ox + int(f.battle->ground.w * 32.0 / kTile), ow = oy + int(f.battle->ground.h * 32.0 / kTile);
        const int zx = tx + w, zy = ty + h, nx = tx < ox ? tx - 1 : ox, ny = ty < oy ? ty - 1 : oy;
        w = std::max(oz, zx > oz ? zx + 1 : zx) - nx, h = std::max(ow, zy > ow ? zy + 1 : zy) - ny;
        if (w <= kMostTiles && h <= kMostTiles) tx = nx, ty = ny;
        else w = zx - tx, h = zy - ty;
    }
    if (w > kMostTiles) tx += (w - kMostTiles) / 2, w = kMostTiles;
    if (h > kMostTiles) ty += (h - kMostTiles) / 2, h = kMostTiles;
    if (f.battle && f.tie.scene.rfind("tiles:", 0) == 0) {      // as large as may be, and hardly elsewhere: not worth another
        int ox, oy, ow, oh;
        if (std::sscanf(f.tie.scene.c_str(), "tiles:%d:%d:%d:%d", &ox, &oy, &ow, &oh) == 4 && w <= ow && h <= oh && std::abs(tx - ox) < 2 && std::abs(ty - oy) < 2 && (w == kMostTiles || h == kMostTiles)) return true;
    }
    char name[64];
    std::snprintf(name, sizeof name, "tiles:%d:%d:%d:%d", tx, ty, w, h);
    if (name == f.tie.scene) return true;
    sim::Battle stage;
    scenario::Scene at;
    if (!battlefield::ground(world_, name, stage, at, c.hour / 24, &chart_)) return false;
    if (f.battle) f.battle->move(stage.ground, int32_t(std::lround(f.scene.x - at.x)), int32_t(std::lround(f.scene.y - at.y)));
    else f.battle = std::make_shared<sim::Battle>(), f.battle->ground = stage.ground;
    c.lend(stage.bridges, camps(c)), f.battle->add(stage.bridges), f.battle->span();
    f.battle->add(battlefield::works(layout_, c, at.x, at.y, f.battle->ground.w * f.battle->ground.cell, f.battle->ground.h * f.battle->ground.cell));
    f.scene = at, f.battle->scene = f.tie.scene = name, f.tie.x = at.x, f.tie.y = at.y;
    return true;
}

// The war gives a division away: from here on its battle has it.
void Fights::enlist(Campaign& c, Job& job, const std::vector<int>& units) {
    const auto camp = camps(c);
    for (auto& q : c.open(units).forces) {
        Unit& u = c.units[size_t(q.unit)];
        u.sector = job.f.id;
        // The foe: whom it attacks, or who comes at it, or the nearest.
        int foe = q.assault;
        double far = 1e18;
        if (foe < 0) for (auto& o : c.units) if (o.inField() && c.enemies(u.nation, o.nation)) if (double m = c.ground->metres(o.cell, u.cell) - (o.assault == u.cell ? 1e6 : 0); m < far) far = m, foe = o.cell;
        if (foe < 0) foe = u.cell;
        job.aims.push_back({q.unit, {q.assault >= 0, c.ground->mapX(foe), c.ground->mapY(foe), camp[u.nation] ? sim::Side::Poland : sim::Side::Germany}});
        Fight::Member m;
        m.unit = q.unit, m.side = job.aims.back().second.side, m.came = c.hour, m.men = m.menNow = q.men, m.tanks = m.tanksNow = q.tanks;
        std::erase_if(job.f.members, [&](const Fight::Member& o) { return o.unit == q.unit && !o.here && (m.men = o.men, m.tanks = o.tanks, true); });      // back again: one account
        job.f.members.push_back(m);
    }
}

// Makes or enlarges the field, brings two battles together and puts the newcomers on it. Reads the war and changes only its own copy.
void Fights::build(const Campaign& c, Job& job) {
    if (!job.changed && job.cells.empty()) return;
    Fight& f = job.f;
    std::vector<int> cells = job.cells;
    if (f.battle) f.battle = std::make_shared<sim::Battle>(*f.battle);
    for (size_t k = 0; k < job.others.size(); ++k) {
        // The older battle keeps its number, and its ground grows; the other's troops come over as they stand.
        sim::Battle o = *job.others[k];
        const Tie& t = job.ties[k];
        for (auto& m : o.companies) if (!m.gone()) cells.push_back(std::max(0, c.ground->cellAt(t.x + m.x / 10.0, t.y + m.y / 10.0)));
        stage(c, f, cells, {});
        o.move(f.battle->ground, int32_t(std::lround(t.x - f.scene.x)), int32_t(std::lround(t.y - f.scene.y)));
        const int nc = int(f.battle->companies.size()), nh = int(f.battle->headquarters.size());
        f.battle->absorb(std::move(o));
        for (auto s : t.shares) { for (int& i : s.companies) i += nc; if (s.hq >= 0) s.hq += nh; f.tie.shares.push_back(std::move(s)); }
        f.shot = std::max(f.shot, job.shots[k]);
    }
    const bool fresh = !f.battle;
    const int begins = job.tick >= 0 ? job.tick : c.hour * 60;
    std::vector<deploy::Division> arrive;
    std::vector<deploy::Extent> where;
    for (auto& [unit, aim] : job.aims) arrive.push_back(deploy::muster(chart_, c, layout_, unit, fresh ? begins : f.battle->tick, job.notes)), where.push_back(deploy::extent(arrive.back()));
    if (!stage(c, f, cells, where)) { job.notes.push_back("no ground for a battle " + f.name); if (fresh) return; }
    if (fresh) f.battle->tick = begins, f.battle->begins = c.midnight() * 60, f.battle->seed = c.seed ^ uint64_t(c.since()) * 1000003u ^ uint64_t(f.cell);
    if (job.aims.empty()) return;
    for (size_t k = 0; k < job.aims.size(); ++k) for (auto& sh : deploy::put(chart_, *f.battle, f.scene, c, arrive[k], job.aims[k].first, job.aims[k].second)) f.tie.shares.push_back(std::move(sh));
    // A staff cannot go on weighing when the field has changed under its map: it looks again.
    for (auto& h : f.battle->headquarters) { h.study = {}, h.options.clear(); if (h.step != sim::Headquarters::Leaving) h.step = sim::Headquarters::Watching, h.look = f.battle->tick; }
    if (f.led >= 0) battlefield::lead(c, f, f.led, true);
    f.battle->changed();
    f.shot = f.battle->tick;                                    // begun anew
}

void Fights::meet(Campaign& c) {
    if (!c.companies) return;                                   // the theatre decides the rest by its own rules
    // Pairs that are about to fight: an attacker and everybody on the square he goes for.
    const int n = int(c.units.size());
    std::vector<int> in(size_t(n), -1);                         // index into list
    for (size_t k = 0; k < list.size(); ++k) for (auto& m : list[k].members) if (m.here) in[size_t(m.unit)] = int(k);
    struct Group { std::vector<int> units, fights; int men = 0, x0, y0, x1, y1; };
    std::vector<Group> groups;
    std::vector<int> of(size_t(n), -1);
    auto box = [&](Group& g, int cell) { g.x0 = std::min(g.x0, c.ground->x(cell)), g.x1 = std::max(g.x1, c.ground->x(cell)), g.y0 = std::min(g.y0, c.ground->y(cell)), g.y1 = std::max(g.y1, c.ground->y(cell)); };
    auto fresh = [&] { groups.push_back({{}, {}, 0, 1 << 20, 1 << 20, -1, -1}); return int(groups.size()) - 1; };
    for (size_t k = 0; k < list.size(); ++k) {
        const int g = fresh();
        groups[size_t(g)].fights = {int(k)};
        for (auto& m : list[k].members) if (m.here) of[size_t(m.unit)] = g, groups[size_t(g)].men += c.units[size_t(m.unit)].men, box(groups[size_t(g)], c.units[size_t(m.unit)].cell);
    }
    auto group = [&](int i) {
        if (of[size_t(i)] < 0) { const int g = fresh(); of[size_t(i)] = g, groups[size_t(g)].units = {i}, groups[size_t(g)].men = c.units[size_t(i)].men, box(groups[size_t(g)], c.units[size_t(i)].cell); }
        return of[size_t(i)];
    };
    for (int i = 0; i < n; ++i) {
        const Unit& u = c.units[size_t(i)];
        if (!u.inField() || !c.war(u.nation)) continue;
        std::vector<int> foes;
        if (u.assault >= 0) for (int j : c.at(u.assault)) if (c.enemies(u.nation, c.units[size_t(j)].nation)) foes.push_back(j);
        for (int j : c.at(u.cell)) if (j > i && c.enemies(u.nation, c.units[size_t(j)].nation)) foes.push_back(j);        // ran into each other
        for (int j : foes) {
            const int a = group(i), b = group(j);
            if (a == b) continue;
            Group &x = groups[size_t(std::min(a, b))], &y = groups[size_t(std::max(a, b))];
            // Two battles only become one on ground cut from the map; Mokra's was made by hand.
            bool can = x.men + y.men <= kMostMen && std::max(x.x1, y.x1) - std::min(x.x0, y.x0) < kMostSquares && std::max(x.y1, y.y1) - std::min(x.y0, y.y0) < kMostSquares;
            if (x.units.size() + y.units.size() == 2 && x.fights.empty() && y.fights.empty()) can = true;       // two alone always may
            for (auto* g : {&x, &y}) for (int k : g->fights) can &= list[size_t(k)].tie.scene.rfind("tiles:", 0) == 0;
            if (!can) { ++tally.refused; if (u.state != State::Away) c.units[size_t(i)].reason = Reason::Neighbours; continue; }
            for (int k : y.units) of[size_t(k)] = std::min(a, b);
            for (auto& v : of) if (v == std::max(a, b)) v = std::min(a, b);
            x.units.insert(x.units.end(), y.units.begin(), y.units.end()), x.fights.insert(x.fights.end(), y.fights.begin(), y.fights.end());
            x.men += y.men, x.x0 = std::min(x.x0, y.x0), x.x1 = std::max(x.x1, y.x1), x.y0 = std::min(x.y0, y.y0), x.y1 = std::max(x.y1, y.y1);
            y = {{}, {}, 0, 1 << 20, 1 << 20, -1, -1};
        }
    }
    // The war decides, one after another and always in the same order; the fields are made afterwards.
    for (auto& g : groups) {
        std::sort(g.units.begin(), g.units.end()), std::sort(g.fights.begin(), g.fights.end());
        if (g.fights.empty() && g.units.size() < 2) continue;
        Job job;
        for (int i : g.units) { job.cells.push_back(c.units[size_t(i)].cell); if (c.units[size_t(i)].assault >= 0) job.cells.push_back(c.units[size_t(i)].assault); }
        if (g.fights.empty()) {
            Fight& q = job.f;
            q.id = ++c.sectors, q.hour = c.hour, q.cell = c.units[size_t(g.units[0])].cell;
            for (int i : g.units) if (c.units[size_t(i)].assault >= 0) { q.cell = c.units[size_t(i)].assault; break; }
            q.name = c.place(q.cell), q.tie.sector = q.id, ++tally.opened;
        } else {
            job.f = list[size_t(g.fights[0])];
            for (size_t k = 1; k < g.fights.size(); ++k) {
                Fight& o = list[size_t(g.fights[k])];
                for (auto m : o.members) {
                    if (m.here) c.units[size_t(m.unit)].sector = job.f.id;
                    bool known = false;                         // it has been in both: one account, from when it first came in
                    for (auto& q : job.f.members) if (q.unit == m.unit) {
                        const bool first = q.came <= m.came;
                        Fight::Member live = m.here ? m : q;
                        live.came = first ? q.came : m.came, live.men = first ? q.men : m.men, live.tanks = first ? q.tanks : m.tanks, q = live, known = true;
                    }
                    if (!known) job.f.members.push_back(m);
                }
                if (o.led >= 0) job.f.led = o.led;
                for (int s = 0; s < 2; ++s) job.f.down[s] += o.down[s];         // absorb() adds up what the battles have counted
                job.others.push_back(o.battle), job.ties.push_back(o.tie), job.shots.push_back(o.shot), ++tally.merged;
                o.members.clear();                              // it goes when the hour is finished
            }
            if (!g.units.empty()) ++tally.joined;
            else if (g.fights.size() < 2 && roomy(job.f)) continue;             // nobody new, nobody near the edge
        }
        if (!g.units.empty()) enlist(c, job, g.units);
        job.changed = true;
        jobs_.push_back(std::move(job));
    }
}

// Nobody has come near the edge of the ground.
bool Fights::roomy(const Fight& f) const {
    const double w = f.battle->ground.w * 32.0, h = f.battle->ground.h * 32.0;
    for (auto& m : f.battle->companies) if (!m.gone() && (m.x < kEdge * 10 || m.y < kEdge * 10 || m.x > (w - kEdge) * 10 || m.y > (h - kEdge) * 10)) return false;
    return true;
}

bool Fights::join(Campaign& c, std::shared_ptr<sim::Battle> mokra, const scenario::Scene& at) {
    Fight f;
    f.tie = joinMokra(c, *mokra, at);
    if (!f.tie.sector) return false;
    deploy::recognise(f.tie, c, layout_, *mokra);               // which company of its division each of them is
    f.id = f.tie.sector, f.name = "Mokra", f.hour = c.hour, f.scene = at, f.battle = std::move(mokra), f.shot = f.battle->tick;
    f.battle->scene = f.tie.scene;
    for (auto& q : f.tie.forces) {
        if (f.cell < 0) f.cell = q.cell;
        Fight::Member m;
        m.unit = q.unit, m.came = c.hour, m.men = m.menNow = q.men, m.tanks = m.tanksNow = q.tanks;
        for (auto& s : f.tie.shares) if (s.unit == q.unit && !s.companies.empty()) m.side = f.battle->companies[size_t(s.companies[0])].side;
        f.members.push_back(m);
    }
    recount(c, f);
    list.push_back(std::move(f));
    std::sort(list.begin(), list.end(), [](const Fight& a, const Fight& b) { return a.id < b.id; });
    return true;
}

// ---- Orders and supply from the war above ------------------------------------------------------------------------
void Fights::serve(Campaign& c, Fight& f) {
    sim::Battle& b = *f.battle;
    for (auto& n : b.battalions) f.attacks += n.task >= 0 && n.task < int(n.plan.size()) && n.plan[size_t(n.task)].mission == sim::Mission::Attack;
    const Ground& g = *c.ground;
    const double w = b.ground.w * b.ground.cell, h = b.ground.h * b.ground.cell;
    auto here = [&](double x, double y, int32_t& ox, int32_t& oy) { ox = int32_t(std::clamp(x - f.scene.x, 200.0, w - 200)), oy = int32_t(std::clamp(y - f.scene.y, 200.0, h - 200)); };
    for (auto& m : f.members) if (m.here) {
        const Unit& u = c.units[size_t(m.unit)];
        const Share* s = nullptr;
        for (auto& q : f.tie.shares) if (q.unit == m.unit && q.troop < 0) s = &q;
        if (!s) continue;
        // What came up by road since the last hour goes to the companies' columns, to those that lack most, and into the count.
        if (m.up > 0) {
            int64_t full = 0, lack = 0;
            for (int i : s->companies) if (auto& q = b.companies[size_t(i)]; !q.gone()) full += magazine(q), lack += magazine(q) - q.reserve;
            const int64_t give = std::min(lack, full * m.up / 1000);
            auto& n = f.counts[size_t(s - f.tie.shares.data())];
            for (size_t k = 0; k < s->companies.size() && lack > 0; ++k) if (auto& q = b.companies[size_t(s->companies[k])]; !q.gone()) q.reserve = int16_t(q.reserve + (magazine(q) - q.reserve) * give / lack), n.shells[k] = q.reserve;
        }
        m.ammo = u.ammo, m.up = 0;
        // Hunger, and days without a way out, tell on every man: the theatre's rule for a division at rest, company by company.
        if (c.companies) {
            const int most = c.heart(u), less = u.supply == 0 ? 4 : 0, slow = c.behindWalls(u) ? c.hour % 2 : 3;
            for (int i : s->companies) if (auto& q = b.companies[size_t(i)]; !q.gone()) q.cohesion = int16_t(std::max(0, (q.cohesion > most ? std::max(most, q.cohesion - slow) : int(q.cohesion)) - less));
        }
        if (s->hq < 0 || f.tie.scene == "mokra" || !c.companies) continue;     // Mokra's staffs have their orders from history
        const sim::Headquarters& q = b.headquarters[size_t(s->hq)];
        sim::Mission want = sim::Mission::Hold;
        int to = -1;
        if (u.mission == Mission::Withdraw || u.mission == Mission::Refuge) want = sim::Mission::Withdraw;
        else if (u.assault >= 0) want = sim::Mission::Attack, to = u.assault;
        else if (u.mission == Mission::Attack && !u.path.empty()) want = sim::Mission::Attack;
        if (to < 0 && want != sim::Mission::Hold) to = u.path.size() >= 2 ? u.path[u.path.size() - 2] : u.path.size() == 1 ? u.path[0] : -1;
        if (to < 0) want = sim::Mission::Hold;                  // nowhere to go yet
        // Whoever has too few companies left to lead an attack holds, whatever his army wants: those with half their men and some spirit
        // are to be a third at least. The two limits are combat's: weaker ones do not go forward any more.
        if (want == sim::Mission::Attack) {
            int all = 0, fit = 0;
            for (int i : s->companies) {
                const auto& k = b.companies[size_t(i)];
                const auto& ty = sim::types[size_t(k.type)];
                if (ty.branch != sim::Branch::Rifle && ty.branch != sim::Branch::MotorRifle && ty.branch != sim::Branch::Cavalry && ty.branch != sim::Branch::Tank) continue;
                ++all, fit += !k.gone() && k.men * 2 >= ty.men && k.cohesion >= 560;
            }
            if (fit * 3 < all) want = sim::Mission::Hold, c.units[size_t(m.unit)].assault = -1, c.units[size_t(m.unit)].reason = Reason::Worn;
        }
        if (want == sim::Mission::Hold) {
            if (q.mission == sim::Mission::Hold && !q.lines.empty()) { b.direct(s->hq, q.mission, q.goalX, q.goalY, std::vector<sim::Line>(q.lines), q.start, b.tick + 24 * 60); continue; }
            // Where it stands now, towards the enemy next to it.
            const Middle v = middle(b, f.tie, *s);
            if (!v.any) continue;
            double ex = 0, ey = 0, near = 1e18;
            for (auto& o : f.tie.shares) if (o.troop < 0 && o.unit != m.unit) for (auto& e : f.members) if (e.unit == o.unit && e.here && e.side != m.side) if (const Middle t = middle(b, f.tie, o); t.any) if (double d = std::hypot(t.x - v.x, t.y - v.y); d < near) near = d, ex = t.x, ey = t.y;
            double fx = near < 1e17 ? (ex - v.x) / std::max(1.0, near) : 1, fy = near < 1e17 ? (ey - v.y) / std::max(1.0, near) : 0;
            const double rx = fy, ry = -fx, half = std::clamp(double(u.men) / 16000, 0.35, 1.0) * 3700;
            std::vector<sim::Line> lines;
            for (double deep : {1500.0, -1200.0}) {
                sim::Line l{};
                here(v.x + fx * deep - rx * half, v.y + fy * deep - ry * half, l.x0, l.y0), here(v.x + fx * deep + rx * half, v.y + fy * deep + ry * half, l.x1, l.y1);
                lines.push_back(l);
            }
            int32_t x, y;
            here(v.x, v.y, x, y);
            b.direct(s->hq, want, x, y, lines, b.tick, b.tick + 24 * 60);
            continue;
        }
        int32_t x, y;
        here(g.mapX(to), g.mapY(to), x, y);
        // An attack ordered at night begins at first light.
        const int day = b.tick / 1440 * 1440, dawn = b.tick % 1440 < b.weather.dawn ? day + b.weather.dawn : b.tick % 1440 > b.weather.dusk ? day + 1440 + b.weather.dawn : b.tick + 60;
        b.direct(s->hq, want, x, y, {}, want == sim::Mission::Attack ? dawn : b.tick, b.tick + 24 * 60);
    }
    // Ships before the coast, as they have been told to fire in this hour (navy::Navy::falls): as guns outside this ground.
    for (auto& s : c.sea.falls) {
        const double x = s.at.x - f.scene.x, y = s.at.y - f.scene.y;
        if (x < 0 || y < 0 || x >= b.ground.w * b.ground.cell || y >= b.ground.h * b.ground.cell || s.squadron < 0) continue;
        int side = -1, guns = 0;
        for (auto& m : f.members) if (m.here && side < 0) { const uint8_t n = c.units[size_t(m.unit)].nation; if (c.friends(n, s.nation)) side = int(m.side); else if (c.enemies(n, s.nation)) side = 1 - int(m.side); }
        const int weapon = sim::shipGun(s.calibre);
        if (side < 0 || weapon < 0) continue;
        const auto& q = c.sea.squadrons[size_t(s.squadron)];
        for (int i : q.ships) { const auto& k = c.sea.book->classes[size_t(c.sea.ships[size_t(i)].type)]; for (auto* g : {&k.guns, &k.second}) if (g->calibre == s.calibre) guns += g->number; }
        const auto at = c.sea.lead(s.squadron, 1800);
        b.outside.push_back({sim::kOutside + uint32_t(s.squadron) * 1000 + uint32_t(s.calibre), sim::Side(side), weapon, std::max(1, guns), int32_t(at.x - f.scene.x), int32_t(at.y - f.scene.y), s.shells, b.tick + s.from / 60, b.tick + std::max(s.from / 60 + 1, s.until / 60), int32_t(x), int32_t(y), 150});
    }
    // Aircraft over this part of the front: those that fly in support of the zones it lies in, as strikes on troops their side knows
    // of. Two or three flights a day for each machine, in nines, over fourteen hours of light.
    if (c.night() || c.zones().empty()) return;
    const std::vector<int> zones = sky(c, f);
    for (int side = 0; side < 2; ++side) {
        const int whose = flies(c, f, side);
        int planes = 0;
        if (whose >= 0) for (int z : zones) planes += c.zones()[size_t(z)].planes[whose];
        std::vector<int> marks;
        for (size_t i = 0; i < b.companies.size(); ++i) if (const auto& q = b.companies[i]; !q.gone() && int(q.side) != side && q.knownTick >= b.tick - 120) marks.push_back(int(i));
        auto chance = [&](int k) { return (c.seed ^ uint64_t(c.since()) * 0x9e3779b97f4a7c15ull ^ uint64_t(f.id * 32 + side * 16 + k) * 0xbf58476d1ce4e5b9ull) * 0x94d049bb133111ebull; };
        const int tenths = planes * 25 / 14 / 9, flights = std::min(8, tenths / 10 + (int((chance(15) >> 40) % 10) < tenths % 10));
        for (int k = 0; k < flights && !marks.empty(); ++k) {
            const uint64_t r = chance(k);
            const auto& q = b.companies[size_t(marks[size_t((r >> 20) % marks.size())])];
            b.strikes.push_back({sim::Side(side), b.tick + 12 + int((r >> 52) % 47), q.knownX / 10, q.knownY / 10, 9});
        }
    }
}

// ---- On disk --------------------------------------------------------------------------------------------------
void Fights::save(savefile::File& file) const {
    for (auto& f : list) {
        std::ostringstream o;
        o << "fight4 " << f.id << ' ' << f.cell << ' ' << f.hour << ' ' << f.shot << ' ' << f.led << ' ' << f.down[0] << ' ' << f.down[1] << ' ' << f.members.size() << ' ' << f.counts.size() << '\n';
        for (auto& m : f.members) o << m.unit << ' ' << int(m.side) << ' ' << m.here << ' ' << m.came << ' ' << m.quiet << ' ' << m.men << ' ' << m.tanks << ' ' << m.menNow << ' ' << m.tanksNow << ' ' << m.ammo << '\n';
        for (auto& n : f.counts) o << n.men << ' ' << n.tanks << ' ' << n.broken << ' ' << n.wrecked << ' ' << n.guns << ' ' << n.taken << ' ' << n.shells.size(), [&] { for (int v : n.shells) o << ' ' << v; o << '\n'; }();
        const auto tie = f.tie.save(), battle = f.battle->save();
        o << tie.size() << ' ' << battle.size() << ' ' << f.name << '\n';
        std::string s = o.str();
        std::vector<uint8_t> bytes(s.begin(), s.end());
        bytes.insert(bytes.end(), tie.begin(), tie.end()), bytes.insert(bytes.end(), battle.begin(), battle.end());
        file.parts.push_back({"fight:" + std::to_string(f.id), std::move(bytes)});
    }
}

bool Fights::load(const savefile::File& file) {
    std::vector<Fight> all;
    for (auto& p : file.parts) {
        if (p.name.rfind("fight:", 0) != 0) continue;
        Fight f;
        std::istringstream i(std::string(p.bytes.begin(), p.bytes.end()));
        std::string magic;
        size_t members = 0, counts = 0, tie = 0, battle = 0;
        if (!(i >> magic >> f.id >> f.cell >> f.hour >> f.shot >> f.led >> f.down[0] >> f.down[1] >> members >> counts) || magic != "fight4" || members > 1000 || counts > 5000) return false;
        for (size_t k = 0; k < members; ++k) { Fight::Member m; int side = 0; i >> m.unit >> side >> m.here >> m.came >> m.quiet >> m.men >> m.tanks >> m.menNow >> m.tanksNow >> m.ammo, m.side = sim::Side(side & 1), f.members.push_back(m); }
        for (size_t k = 0; k < counts; ++k) { Fight::Count n; i >> n.men >> n.tanks >> n.broken >> n.wrecked >> n.guns >> n.taken; size_t k2 = 0; i >> k2; if (k2 > 100000) return false; for (int v; k2 && i >> v; --k2) n.shells.push_back(int16_t(v)); f.counts.push_back(std::move(n)); }
        i >> tie >> battle, i.get(), std::getline(i, f.name);
        if (!i) return false;
        const size_t at = size_t(i.tellg());
        if (at > p.bytes.size() || tie > p.bytes.size() - at || battle != p.bytes.size() - at - tie) return false;
        const auto from = p.bytes.begin() + long(at);
        f.battle = std::make_shared<sim::Battle>();
        if (!f.tie.load({from, from + long(tie)}) || f.tie.shares.size() != counts || !battlefield::ground(world_, f.tie.scene, *f.battle, f.scene, f.hour / 24, &chart_) || !f.battle->load({from + long(tie), p.bytes.end()})) return false;
        for (auto& s : f.tie.shares) for (int k : s.companies) if (k < 0 || size_t(k) >= f.battle->companies.size()) return false;
        all.push_back(std::move(f));
    }
    list = std::move(all);
    return true;
}

uint64_t Fights::hash(const Campaign& c) const {
    uint64_t h = c.hash();
    auto mix = [&](uint64_t v) { h = (h ^ v) * 0x100000001b3ull, h ^= h >> 29; };
    for (auto& f : list) {
        mix(uint64_t(f.id)), mix(uint64_t(f.shot)), mix(f.battle->hash());
        const auto t = f.tie.save();
        mix(savefile::hash(t.data(), t.size()));
        for (auto& m : f.members) mix(uint64_t(m.unit) << 32 ^ uint64_t(m.men)), mix(uint64_t(m.here) << 40 ^ uint64_t(m.quiet) << 20 ^ uint64_t(m.ammo));
        for (auto& n : f.counts) { mix(uint64_t(n.men)); for (int v : n.shells) mix(uint64_t(v)); }
    }
    return h;
}
}  // namespace battlefield
