// A battle to bytes and back. One list of fields serves for writing and reading, so they cannot drift apart. The ground is
// not in it, only `scene`, the name of what it is cut out for: whoever loads puts the same ground back first.
#include "sim.hpp"
#include <algorithm>
#include <map>
#include <cmath>
#include <cstring>
#include <type_traits>

namespace sim {
namespace {
constexpr char kMagic[7] = {'W', 'W', '2', 'B', 'A', 'T', 'T'};      // and the version, a digit: 2 has beats, words and fire in the air, 3 any number of weapons, 4 the day the war began, 5 shelled ground, 6 guns from outside, 7 the evenings of staffs, 8 works, wire and mines, 9 bridges, 10 (a colon) bridges to be spared, raids that have picked their mark, aircraft lost; 11, a semicolon: the names of its types and weapons; 12, a smaller-than sign: how strong the enemy looked; 13, an equals sign: the bridge at which engineers were sent to lay charges; 14, a greater-than sign: each side's own wish that a bridge be spared, and what it has seen of the other's charges; 15, a question mark: works that belong to their place; 16, an at sign: when batteries halted and men were found, attacks without a fire plan; 17, an A: what the player has said to a staff, batteries found by their fire

constexpr int kVersion = 17;

struct Writer {
    std::vector<uint8_t> out;
    int version = kVersion;
    bool ok = true;
    template <class T> void number(T& v) { static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>); auto* p = reinterpret_cast<const uint8_t*>(&v); out.insert(out.end(), p, p + sizeof v); }
    void text(std::string& s) { auto n = uint32_t(s.size()); number(n), out.insert(out.end(), s.begin(), s.end()); }
    template <class T, class F> void list(std::vector<T>& v, F each) { auto n = uint32_t(v.size()); number(n); for (auto& e : v) each(e); }
};
struct Reader {
    const uint8_t *p, *end;
    int version;
    bool ok = true;
    template <class T> void number(T& v) {
        if (size_t(end - p) < sizeof v) { ok = false, v = T{}; return; }
        if constexpr (std::is_same_v<T, bool>) v = *p != 0; else std::memcpy(&v, p, sizeof v);
        p += sizeof v;
    }
    void text(std::string& s) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } s.assign(reinterpret_cast<const char*>(p), n), p += n; }
    template <class T, class F> void list(std::vector<T>& v, F each) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } v.assign(n, T{}); for (auto& e : v) { if (!ok) return; each(e); } }
};
uint64_t sum(const uint8_t* p, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 0x100000001b3ull;
    return h;
}
}  // namespace

template <class A> void Battle::visit(A& a, bool studies) {
    auto all = [&](auto&... v) { (a.number(v), ...); };
    auto way = [&](std::vector<int32_t>& v) { a.list(v, [&](int32_t& c) { a.number(c); }); };
    auto indices = [&](std::vector<int>& v) { a.list(v, [&](int& c) { a.number(c); }); };
    auto task = [&](Task& t) { all(t.start, t.mission, t.x, t.y, t.fromX, t.fromY, t.width, t.end, t.go, t.by); if (a.version >= 3) a.number(t.limit); if (a.version >= 16) a.number(t.called); if (a.version >= 17) all(t.his, t.home); };
    auto plan = [&](std::vector<Task>& v) { a.list(v, task); };
    auto cues = [&](std::vector<Cue>& v) { a.list(v, [&](Cue& q) { all(q.when, q.x, q.y, q.reach, q.battalion, q.since, q.used), task(q.then); }); };
    auto shells = [&](std::vector<FireTask>& v) { a.list(v, [&](FireTask& f) { all(f.side, f.start, f.end, f.x, f.y, f.smoke); if (a.version >= 17) all(f.by, f.his, f.firm); }); };
    auto raids = [&](std::vector<Strike>& v) { a.list(v, [&](Strike& s) { all(s.side, s.tick, s.x, s.y, s.aircraft); if (a.version >= 10) all(s.picked, s.sentX, s.sentY); }); };

    a.text(scene), all(tick, seed, without);
    if (a.version >= 4) a.number(begins);
    if (a.version >= 17) a.number(keen);
    a.list(companies, [&](Company& c) {
        a.text(c.name);
        all(c.id, c.type, c.battalion, c.side, c.x, c.y, c.faceX, c.faceY, c.men, c.start, c.reserve, c.captured, c.kills, c.suppression, c.cohesion, c.fatigue, c.experience, c.dug, c.seen);
        all(c.knownX, c.knownY, c.knownTick, c.knownAs, c.state, c.order, c.goalX, c.goalY, c.wait, c.updated, c.moving, c.fired, c.target, c.aimX, c.aimY, c.aimed, c.aimSmoke, c.lost, c.held, c.cut);
        for (int g = 0; g < kGroups; ++g) all(c.arms[g], c.ammo[g]);
        for (int k = 0; k < kKinds; ++k) all(c.running[k], c.broken[k], c.wrecked[k]);
        all(c.told.order, c.told.x, c.told.y, c.told.at), way(c.told.path), way(c.path);
        if (a.version >= 2) all(c.press, c.since.lost, c.since.machines, c.since.noise, c.since.flank, c.word, c.wordUntil, c.wordAt, c.resume.order, c.resume.x, c.resume.y, c.candles, c.call.word, c.call.at, c.call.target);
        if (a.version >= 8) all(c.works, c.posts, c.wire, c.mines, c.knownWorks);
        if (a.version >= 12) a.number(c.knownSize);
        if (a.version >= 13) a.number(c.bridge);
        if (a.version >= 14) all(c.work, c.worksX, c.worksY);
        if (a.version >= 16) all(c.found, c.halted);
        if (a.version >= 17) a.number(c.loud);
    });
    a.list(battalions, [&](Battalion& b) {
        a.text(b.name), indices(b.companies), plan(b.plan), plan(b.coming), cues(b.cues), cues(b.comingCues);
        all(b.side, b.rallyX, b.rallyY, b.delay, b.task, b.phase, b.since, b.tries, b.heart, b.faceX, b.faceY, b.taken, b.stopped, b.hq, b.wake, b.held, b.arrives);
        if (a.version >= 3) a.number(b.began);
        a.list(b.triggers, [&](Trigger& t) { all(t.x, t.y, t.reach, t.used), task(t.then); });
    });
    a.list(headquarters, [&](Headquarters& h) {
        a.text(h.name), indices(h.battalions);
        all(h.side, h.automatic, h.asks, h.mission, h.goalX, h.goalY, h.start, h.end, h.delay, h.awayX, h.awayY, h.step, h.line, h.look, h.decided, h.rounds);
        a.list(h.lines, [&](Line& l) { all(l.x0, l.y0, l.x1, l.y1); });
        a.list(h.guesses, [&](Guess& g) { all(g.type, g.x, g.y, g.dug, g.dropped); });
        a.list(h.options, [&](Option& o) {
            a.text(o.name), all(o.quick, o.score, o.games, o.start, o.price), shells(o.fires);
            a.list(o.tasks, [&](std::pair<int, Task>& t) { a.number(t.first), task(t.second); });
        });
        if (a.version >= 2) all(h.plays, h.failed);
        if (a.version >= 3) a.number(h.rest);
        if (a.version >= 16) a.number(h.gunners);
        if (a.version >= 7) all(h.wish, h.counted, h.morning, h.judged);
        if (a.version >= 17) all(h.stands, h.calm, h.quick), indices(h.kept);
        if (!studies) return;
        // What the staff is in the middle of: whole battles, on the same ground.
        all(h.study.option, h.study.until);
        if (a.version >= 2) all(h.study.due);
        auto game = [&](auto& p) {
            bool there = p != nullptr;
            a.number(there);
            if (!there) { p.reset(); return; }
            Battle b;
            b.ground = ground;
            if constexpr (std::is_same_v<A, Writer>) b = *p;
            b.visit(a, false);
            if (a.version < 2) b.beats = 1;
            for (Battalion& n : b.battalions) n.hq = -1;        // on the staff's map nobody stands above them
            a.ok &= b.sound();
            if (a.ok) b.span();                                 // on his map as he knows them
            p = std::make_shared<Battle>(std::move(b));
        };
        if constexpr (std::is_same_v<A, Writer>) { Study copy = h.study; game(copy.base), game(copy.before), game(copy.map); }
        else game(h.study.base), game(h.study.before), game(h.study.map);
    });
    shells(fires), raids(strikes), raids(bombed), way(rail);
    if (a.version >= 10) all(planes[0], planes[1]);
    all(weather.dawn, weather.dusk, weather.sight, weather.mist, weather.clears, weather.windX, weather.windY, weather.flying);
    a.list(smokes, [&](Smoke& s) { all(s.x, s.y, s.radius, s.until, s.fixed); });
    a.list(hulks, [&](Hulk& h) { all(h.x, h.y, h.company, h.kind, h.number, h.since, h.wrecked); });
    a.list(events, [&](Event& e) { all(e.tick, e.battalion, e.company, e.side, e.x, e.y), a.text(e.text); });
    if (a.version >= 2) {
        all(beat, beats, asked_);
        a.list(wanted_, [&](Fire& f) { all(f.side, f.x, f.y, f.spread, f.smoke, f.share); if (a.version >= 17) a.number(f.firm); });
        a.list(volleys, [&](Volley& v) { all(v.shooter, v.target, v.weapon, v.men, v.noise, v.flank, v.left, v.x, v.y, v.spread); });
        a.list(landing, [&](Hit& t) { all(t.shooter, t.target, t.weapon, t.kind, t.wrecked, t.crew, t.in); });
    }
    auto count = [&](Tally& t) { all(t.men[0], t.men[1], t.machines[0], t.machines[1]); };
    if (a.version >= 5) a.list(torn, [&](Torn& t) { for (uint16_t& n : t.count) a.number(n); all(t.x, t.y, t.lit); });
    if (a.version >= 6) a.list(outside, [&](Outside& g) { all(g.id, g.side, g.weapon, g.guns, g.x, g.y, g.rounds, g.start, g.end, g.aimX, g.aimY, g.spread, g.heavy); });
    if (a.version >= 9) a.list(bridges, [&](Bridge& b) { all(b.id, b.x, b.y, b.length, b.state, b.by, b.known, b.since, b.fuse, b.rail); if (a.version >= 10) a.number(b.spared); 
        // Until 13 one wish stood for both, and a side's own bit at a bridge made ready said that it had found the other's charges.
        if constexpr (std::is_same_v<A, Reader>) if (a.version < 14) b.spared = b.spared ? uint8_t(1 << int(b.by)) : 0, b.known = b.state == Bridge::Blown ? b.known & 3 : b.state == Bridge::Prepared ? uint8_t((b.known & 3) << 2) : 0; });
    if (a.version >= 15) a.list(bunkers, [&](Bunker& b) { all(b.id, b.x, b.y, b.faceX, b.faceY, b.stands, b.built, b.wire, b.mines, b.state, b.side, b.by, b.spared, b.known, b.holder, b.left, b.since, b.laid); });
    if (a.version >= 3) { a.list(tally, count); for (Tally& t : besides) count(t); return; }
    tally.assign(17, {});                                       // room for seventeen weapons and three others
    for (Tally& t : tally) count(t);
    for (Tally& t : besides) count(t);
}

// Nothing in it points outside.
bool Battle::sound() const {
    const int nc = int(companies.size()), nb = int(battalions.size()), nh = int(headquarters.size()), nt = typeCount();
    auto in = [](int v, int lo, int n) { return v >= lo && v < n; };
    auto side = [](Side s) { return uint8_t(s) <= 1; };
    auto task = [](const Task& t) { return uint8_t(t.mission) <= uint8_t(Mission::Withdraw); };
    auto fire = [&](const FireTask& f) { return side(f.side) && in(f.by, -1, nh); };
    bool ok = tick >= 0 && in(beats, 1, 61) && in(beat, 0, beats) && in(asked_, 0, int(wanted_.size()) + 1);
    for (const Volley& v : volleys) ok &= in(v.shooter, 0, nc) && in(v.target, -1, nc) && in(v.weapon, 0, weaponCount()) && in(v.left, 1, beats + 1) && v.men >= 0 && v.noise >= 0;
    for (const Outside& g : outside) ok &= side(g.side) && in(g.weapon, 0, weaponCount()) && g.rounds >= 0 && g.guns >= 0 && g.spread >= 0;
    for (const Hit& t : landing) ok &= in(t.shooter, 0, nc) && in(t.target, 0, nc) && in(t.weapon, 0, weaponCount()) && in(t.kind, 0, kKinds);
    for (const Company& c : companies) {
        ok &= in(c.type, 0, nt) && in(c.battalion, -1, nb) && side(c.side) && in(c.knownAs, -1, nt) && in(c.target, -1, nc) && uint8_t(c.state) <= uint8_t(State::Left) && uint8_t(c.order) <= uint8_t(Order::FallBack);
        ok &= uint8_t(c.word) <= uint8_t(Word::Back) && uint8_t(c.call.word) <= uint8_t(Word::Back) && uint8_t(c.resume.order) <= uint8_t(Order::FallBack) && in(c.wordAt, -1, nc);
        ok &= in(c.works, 0, 5001) && in(c.posts, 0, 101) && (c.posts > 0) == (c.works > 0) && in(c.wire, 0, 1001) && in(c.mines, 0, 1001);
        ok &= c.path.size() % 2 == 0 && c.told.path.size() % 2 == 0 && c.men >= 0 && (c.gone() || (c.updated >= 0 && c.updated <= tick + 1));
    }
    for (const Battalion& b : battalions) {
        ok &= side(b.side) && in(b.hq, -1, nh) && in(b.task, -1, std::max(0, int(b.plan.size()))) && in(b.phase, 0, 5);
        for (int i : b.companies) ok &= in(i, 0, nc);
        for (auto* p : {&b.plan, &b.coming}) for (const Task& t : *p) ok &= task(t);
        for (const Trigger& t : b.triggers) ok &= task(t.then);
        for (auto* p : {&b.cues, &b.comingCues}) for (const Cue& q : *p) ok &= task(q.then) && uint8_t(q.when) <= Cue::Stopped;
    }
    for (const Headquarters& h : headquarters) {
        ok &= side(h.side) && task({0, h.mission, 0, 0, 0, 0, 0, 0}) && uint8_t(h.step) <= Headquarters::Leaving && h.line >= 0;
        ok &= !(h.step == Headquarters::Weighing && !h.study.base && (h.plays || h.asks)) && !(h.step == Headquarters::Telling && h.options.empty()) && !(h.study.map && (!h.study.before || !in(h.study.option, 0, int(h.options.size()))));
        for (int n : h.battalions) ok &= in(n, 0, nb);
        for (int n : h.kept) ok &= in(n, 0, nb);
        for (const Guess& g : h.guesses) ok &= in(g.type, 0, nt);
        for (const Option& o : h.options) { for (auto& [n, t] : o.tasks) ok &= in(n, 0, nb) && task(t); for (auto& f : o.fires) ok &= fire(f); }
        for (auto* p : {h.study.before.get(), static_cast<const Battle*>(h.study.map.get())}) if (p) ok &= p->companies.size() >= companies.size() && p->battalions.size() >= battalions.size();
        if (h.study.map) ok &= h.study.map->companies.size() == h.study.before->companies.size() && h.study.until <= h.study.map->tick + 300;
    }
    for (const FireTask& f : fires) ok &= fire(f);
    for (const Strike& s : strikes) ok &= side(s.side);
    for (const Hulk& h : hulks) ok &= in(h.company, 0, nc) && in(h.kind, 0, kKinds);
    for (const Bridge& b : bridges) ok &= b.state < Bridge::kStates && side(b.by) && b.length >= 0;
    for (size_t i = 1; i < bridges.size(); ++i) ok &= bridges[i - 1].id < bridges[i].id;
    std::vector<int> held(companies.size(), 0);
    for (const Bunker& b : bunkers) {
        ok &= b.state < Bunker::kStates && side(b.side) && side(b.by) && in(b.stands, 1, 5001) && in(b.built, 1, 5001) && in(b.wire, 0, 1001) && in(b.mines, 0, 1001) && in(b.holder, -1, nc) && !(b.gone() && b.holder >= 0);
        if (in(b.holder, 0, nc)) ++held[size_t(b.holder)];
    }
    for (size_t i = 1; i < bunkers.size(); ++i) ok &= bunkers[i - 1].id < bunkers[i].id;
    for (size_t i = 0; i < companies.size(); ++i) ok &= !held[i] || held[i] == companies[i].posts || !companies[i].posts;        // whoever has marched off this minute leaves them in the next
    for (size_t i = 1; i < torn.size(); ++i) ok &= torn[i - 1].y != torn[i].y ? torn[i - 1].y < torn[i].y : torn[i - 1].x < torn[i].x;
    return ok;
}

// Types and weapons are written as rows of their tables, and tables grow: with the names beside them a row that has moved is found again.
template <class T, class W> void Battle::rows(T type, W weapon) {
    for (Company& c : companies) { type(c.type); if (c.knownAs >= 0) type(c.knownAs); }
    for (Volley& v : volleys) weapon(v.weapon);
    for (Hit& t : landing) weapon(t.weapon);
    for (Outside& g : outside) weapon(g.weapon);
    for (Headquarters& h : headquarters) {
        for (Guess& g : h.guesses) type(g.type);
        // Two of the three maps may be one and the same.
        std::vector<Battle*> maps;
        for (Battle* p : {const_cast<Battle*>(h.study.base.get()), const_cast<Battle*>(h.study.before.get()), h.study.map.get()}) if (p && std::find(maps.begin(), maps.end(), p) == maps.end()) maps.push_back(p), p->rows(type, weapon);
    }
}

std::vector<uint8_t> Battle::save(int version) const {
    Writer w;
    if (version) w.version = version;
    w.out.insert(w.out.end(), kMagic, kMagic + 7), w.out.push_back(uint8_t('0' + w.version));
    const_cast<Battle*>(this)->visit(w, true);                  // a Writer changes nothing
    std::map<int, std::string> named[2];
    const_cast<Battle*>(this)->rows([&](int& t) { named[0].try_emplace(t, types[t].name); }, [&](int& t) { named[1].try_emplace(t, weapons[t].name); });
    for (size_t k = 0; k < tally.size(); ++k) if (const Tally& t = tally[k]; t.men[0] || t.men[1] || t.machines[0] || t.machines[1]) named[1].try_emplace(int(k), weapons[k].name);
    for (auto& m : named) {
        int n = int(m.size());
        w.number(n);
        for (auto& [row, name] : m) { int k = row; std::string s = name; w.number(k), w.text(s); }
    }
    uint64_t check = sum(w.out.data(), w.out.size());
    w.number(check);
    return std::move(w.out);
}
std::string Battle::sceneOf(const std::vector<uint8_t>& b) {
    std::string s;
    if (b.size() < 16 || std::memcmp(b.data(), kMagic, 7) || b[7] < '1' || b[7] > '0' + kVersion) return s;
    Reader r{b.data() + 8, b.data() + b.size() - 8, b[7] - '0'};
    r.text(s);
    return s;
}
bool Battle::load(const std::vector<uint8_t>& b) {
    if (b.size() < 16 || std::memcmp(b.data(), kMagic, 7) || b[7] < '1' || b[7] > '0' + kVersion) return false;
    uint64_t check = 0;
    std::memcpy(&check, b.data() + b.size() - 8, 8);
    if (check != sum(b.data(), b.size() - 8)) return false;
    Battle n;                                                   // a damaged file leaves this one as it was
    n.ground = ground;
    Reader r{b.data() + 8, b.data() + b.size() - 8, b[7] - '0'};
    n.visit(r, true);
    if (r.version >= 11 && r.ok) {
        std::map<int, int> now[2];
        bool moved = false;
        for (int k : {0, 1}) {
            int count = 0;
            r.number(count);
            for (int i = 0; i < count && r.ok; ++i) {
                int row = 0;
                std::string name;
                r.number(row), r.text(name);
                int found = k ? -1 : typeByName(name.c_str());
                if (k) for (int j = 0; j < weaponCount() && found < 0; ++j) if (name == weapons[j].name) found = j;
                if (found < 0) return false;                    // a kind that is not in the tables any more
                now[k][row] = found, moved |= found != row;
            }
        }
        if (moved) {
            bool all = true;
            auto to = [&](int k) { return [&all, &m = now[k]](int& row) { if (auto i = m.find(row); i != m.end()) row = i->second; else all = false; }; };
            n.rows(to(0), to(1));
            auto was = n.tally;
            n.tally.assign(size_t(weaponCount()), {});
            for (auto [row, k] : now[1]) if (size_t(row) < was.size()) n.tally[size_t(k)] = was[size_t(row)];
            if (!all) return false;
        }
    }
    if (!r.ok || r.p != r.end || !n.sound() || (!scene.empty() && n.scene != scene)) return false;
    *this = std::move(n);
    span();
    return true;
}
}  // namespace sim
