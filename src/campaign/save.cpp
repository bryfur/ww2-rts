// The whole state to bytes and back. One list of fields serves for writing and reading, so they cannot drift apart.
#include "campaign.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <type_traits>

namespace campaign {
namespace {
constexpr char kMagic[8] = {'W', 'W', '2', 'C', 'A', 'M', 'R', '1'};        // after MP0 to MPz and MQ0 to MQz
// The mark stays as long as nothing but optional parts are added, in rising numbers and before the 1 at the end: then older wars open in newer programs.
// Whoever changes anything else gives a new mark and takes the old ones out of ours().
bool ours(const uint8_t* p) { return !std::memcmp(p, kMagic, 8) || !std::memcmp(p, "WW2CAMQz", 8); }        // Qz: 23 December 2026, before the books and the manoeuvres

uint64_t sum(const uint8_t* p, size_t n) { uint64_t h = 1469598103934665603ull; for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull; return h; }

struct Writer {
    std::vector<uint8_t> out;
    static constexpr bool reading = false;
    bool ok = true;
    states::Seats powers;                                       // the governments that what is written speaks of: States::width
    template <int N, class T> void number(Set<N, T>& s) { visitSet(*this, s); }
    void number(states::Bits& b) { if (powers.wide()) { visitSet(*this, b); return; } auto w = uint32_t(b.word(0)); number(w); if constexpr (reading) b = {}, b.word(0, w); }
    template <class T> void number(T& v) { static_assert(std::is_trivially_copyable_v<T>); auto* p = reinterpret_cast<const uint8_t*>(&v); out.insert(out.end(), p, p + sizeof v); }
    void text(std::string& s) { auto n = uint32_t(s.size()); number(n), out.insert(out.end(), s.begin(), s.end()); }
    // Big grids are mostly long runs of the same value.
    template <class T> void runs(std::vector<T>& v) {
        auto n = uint32_t(v.size());
        number(n);
        for (size_t i = 0; i < v.size();) { size_t j = i; while (j < v.size() && v[j] == v[i]) ++j; auto k = uint32_t(j - i); number(k), number(v[i]), i = j; }
    }
    template <class T, class F> void list(std::vector<T>& v, F each) { auto n = uint32_t(v.size()); number(n); for (auto& e : v) each(e); }
    void runs2(std::vector<uint8_t>& v) { list(v, [&](uint8_t& b) { number(b); }); }
    void words(std::map<std::string, int32_t>& m) { auto n = uint32_t(m.size()); number(n); for (auto& [k, v] : m) { std::string s = k; text(s), number(v); } }
};
struct Reader {
    const uint8_t *p, *end;
    static constexpr bool reading = true;
    bool ok = true;
    states::Seats powers;                                       // the governments that what is written speaks of: States::width
    template <int N, class T> void number(Set<N, T>& s) { visitSet(*this, s); }
    void number(states::Bits& b) { if (powers.wide()) { visitSet(*this, b); return; } auto w = uint32_t(b.word(0)); number(w); if constexpr (reading) b = {}, b.word(0, w); }
    template <class T> void number(T& v) { if (size_t(end - p) < sizeof v) { ok = false, v = T{}; return; } std::memcpy(&v, p, sizeof v), p += sizeof v; }
    void number(bool& v) { uint8_t b = 0; number(b), v = b != 0; }          // a damaged file may have anything there
    void text(std::string& s) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } s.assign(reinterpret_cast<const char*>(p), n), p += n; }
    template <class T> void runs(std::vector<T>& v) {
        uint32_t n = 0;
        number(n);
        if (n != v.size()) { ok = false; return; }              // another map
        for (size_t i = 0; i < n && ok;) { uint32_t k = 0; T x{}; number(k), number(x); if (!k || k > n - i) { ok = false; return; } std::fill_n(v.begin() + ptrdiff_t(i), k, x), i += k; }
    }
    template <class T, class F> void list(std::vector<T>& v, F each) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } v.resize(n); for (auto& e : v) each(e); }
    void runs2(std::vector<uint8_t>& v) { list(v, [&](uint8_t& b) { number(b); }); }
    void words(std::map<std::string, int32_t>& m) { uint32_t n = 0; number(n); m.clear(); for (; ok && n; --n) { std::string s; int32_t v = 0; text(s), number(v), m[s] = v; } }
};
}  // namespace

// Out of the data files with only so many of the kinds of division they have today: the tables grow at their end.
static uint64_t booksWith(const Campaign& c, size_t kinds) {
    uint64_t h = 1469598103934665603ull;
    auto put = [&](const std::string& s) { for (char k : s) h = (h ^ uint8_t(k)) * 1099511628211ull; h = (h ^ 255) * 1099511628211ull; };
    for (auto& t : c.types) if (t.own < 0 && kinds) put(t.id), --kinds;         // those he has drawn up are in the file
    for (auto& t : c.troopTypes) put(t.id);
    for (auto& q : c.changes) put(q.id), h = (h ^ uint64_t(q.what)) * 1099511628211ull;
    for (auto& u : c.later) put(u.id);
    for (auto& q : c.growth) put(q.unit.id);
    return h;
}
uint64_t Campaign::books() const { return booksWith(*this, types.size()); }

template <class A> void Campaign::visit(A& a) {
    auto all = [&](auto&... v) { (a.number(v), ...); };
    if constexpr (A::reading) if (!designs.empty() || !arms.empty() || !docks.empty()) designs.clear(), arms.clear(), docks.clear(), learn(), moored();         // of the war this one is read into
    all(hour, start, version, seed, player, pactHour, sectors, companies);
    // Divisions, changes and later arrivals are kept by their place in the data files: with other files the same place is something else.
    const uint64_t files = books();
    uint64_t were = files;
    a.number(were);
    int kinds = 0, more = 0;                                    // of a program before this one: how many kinds of division its tables had, and how many have come since
    if (were != files) {
        for (auto& t : types) kinds += t.own < 0;
        for (const int today = kinds; more < today && booksWith(*this, size_t(kinds)) != were;) ++more, --kinds;
        if (booksWith(*this, size_t(kinds)) != were) a.ok = false;
    }
    // Countries beyond the chart are in the file only where there are any; in a war from before there were, they stand as they do on its first day.
    auto rows = uint32_t(!A::reading && std::all_of(nations.begin() + kFar, nations.end(), [](auto& n) { return n.name.empty(); }) ? kFar : kNations);
    a.number(rows);
    if (rows != uint32_t(kFar) && rows != uint32_t(kNations)) a.ok = false, rows = 0;
    if constexpr (A::reading) for (size_t i = rows; i < nations.size(); ++i) { Nation fresh; fresh.name = nations[i].name, nations[i] = first_ && i >= size_t(kFar) && i - kFar < first_->size() ? (*first_)[i - kFar] : fresh; }
    for (size_t i = 0; i < rows; ++i) if (Nation& n = nations[i]; true) { a.text(n.name), all(n.skill, n.planHours, n.boldness, n.replace, n.foes, n.friends, n.opens, n.warSince, n.dead, n.prisoners, n.interned, n.scattered, n.tanksLost, n.planesLost, n.start, n.rear, n.rearLeft, n.fallen); }
    auto country = [&](Country& home) {
        std::vector<uint8_t> bytes;
        if (!A::reading) bytes = home.economy.save();
        a.list(bytes, [&](uint8_t& b) { a.number(b); });
        if (A::reading && !home.economy.load(bytes, home.files->data)) a.ok = false;
        a.runs(home.taken);
        for (auto& d : home.depot) { for (auto& s : d.shells) a.number(s); all(d.fuel, d.avgas, d.men, d.usedShells, d.usedFuel, d.usedAvgas, d.dayShells, d.dayFuel, d.dayAvgas); }
        for (auto& p : home.planes) a.number(p);
        for (auto& p : home.countedPlanes) a.number(p);
        all(home.following, home.tanks, home.guns, home.countedTanks, home.countedTaken, home.countedGuns, home.metres, home.onLeave);
        a.list(home.since, [&](int32_t& x) { a.number(x); }), a.list(home.waiting, [&](int32_t& x) { a.number(x); });
        if (home.since.size() != home.regions.size()) a.ok = false;
        for (auto& f : home.asked.front) {
            for (auto& x : f.shells) a.number(x);
            for (auto& x : f.fuel) a.number(x);
            for (auto& x : f.want) a.number(x);
            for (auto& x : f.lost) a.number(x);
            all(f.men, f.dead, f.hurt, f.trains);
        }
    };
    bool backed = bool(home);
    a.number(backed);
    if (backed != bool(home)) a.ok = false;                     // begun with an economy, or without one
    if (home && a.ok) country(home);
    uint8_t others = uint8_t(lands.size());
    a.number(others);
    std::vector<Country> had;                                   // begun before his country had any: it goes on as it was played, without, until the next evening gives him some: lands.cpp
    if constexpr (A::reading) had = std::exchange(lands, {}), lands.resize(others);
    for (auto& k : lands) if (a.ok) {
        uint8_t whose = k.rule ? 255 : k.nation;                // 255: its books are made by the rule, and stand here whole
        a.number(whose);
        if (whose == 255) {
            uint8_t n = k.nation;
            int32_t day = k.ruled;
            std::vector<int32_t> kinds = k.typed;
            std::vector<std::pair<std::string, std::string>> tables;
            if (!A::reading) tables.assign(k.rule->begin(), k.rule->end());
            all(n, day), a.list(kinds, [&](int32_t& v) { a.number(v); }), a.list(tables, [&](std::pair<std::string, std::string>& t) { a.text(t.first), a.text(t.second); });
            if constexpr (A::reading) {
                std::string why;
                a.ok = a.ok && n && n < nations.size() && day >= 0 && shelve(k, n, std::make_shared<const nation::Shelf>(tables.begin(), tables.end()), day, kinds, why);
                if (!why.empty()) unfit = why;
                if (a.ok) k.front.assign(ground->size(), 0), k.taken.assign(k.files->events.size(), 0);
            }
            if (a.ok) a.runs(k.front);
            if (k.front.size() != ground->size()) a.ok = false;
        } else if constexpr (A::reading) {
            const auto at = std::find_if(had.begin(), had.end(), [&](auto& q) { return q.nation == whose && !q.rule; });
            if (at == had.end()) a.ok = false; else k = std::move(*at), had.erase(at);           // begun with other countries' books
        }
        if (a.ok) country(k);
    }
    bool ships = bool(sea);
    a.number(ships);
    if (ships != bool(sea)) a.ok = false;                       // begun with navies, or without
    if (sea && a.ok) {
        std::vector<uint8_t> bytes;
        a.list(voyageTo_, [&](std::pair<int32_t, int32_t>& p) { all(p.first, p.second); });
        a.list(waits_, [&](std::pair<int32_t, int32_t>& p) { all(p.first, p.second); });
        a.list(crossed_, [&](int32_t& v) { all(v); });
        if (!A::reading) bytes = sea.save();
        a.list(bytes, [&](uint8_t& b) { a.number(b); });
        if constexpr (A::reading) {                             // ships of classes he has drawn up himself: these come in part 23, and until then the book has a place for them
            if (classes_) { auto book = std::make_shared<navy::Book>(*sea.book); book->classes.resize(size_t(classes_)), sea.reread(std::move(book)), classes_ = 0; }
            sea.hasty = {}, sea.unread = 64;
            if (!sea.load(bytes)) a.ok = false;
            sea.unread = 0;
            int most = 0;
            for (auto& s : sea.ships) most = std::max(most, int(s.type) + 1);
            if (a.ok && size_t(most) > sea.book->classes.size()) { classes_ = int(sea.book->classes.size()); auto book = std::make_shared<navy::Book>(*sea.book); book->classes.resize(size_t(most)), sea.reread(std::move(book)); }
        }
    }
    a.list(hqs, [&](Hq& h) {
        a.text(h.id), a.text(h.name), a.text(h.commander), all(h.nation, h.level, h.parent, h.stance, h.leg, h.cell, h.plan, h.objective, h.until, h.hold, h.score);
        auto leg = [&](Leg& l) { a.text(l.name), all(l.cell, l.end); };
        auto cells = [&](std::vector<int32_t>& v) { a.list(v, [&](int32_t& c) { a.number(c); }); };
        auto option = [&](Hq::Option& o) { a.text(o.name), all(o.plan, o.objective, o.score, o.chance, o.days), a.list(o.arrows, [&](Hq::Arrow& w) { all(w.hq, w.from, w.to); }); };
        a.list(h.legs, leg), a.list(h.options, option), option(h.chosen);
        all(h.held, h.asks, h.orderIn, h.chosenUntil, h.ownStance), a.list(h.ownLegs, leg);
        all(h.runs);
        for (Directive* d : {&h.order, &h.running}) all(d->stance, d->objective), cells(d->axis), cells(d->line), cells(d->left), cells(d->right), all(d->against, d->from, d->to, d->begins, d->price, d->ahead, d->onward), cells(d->after);
        all(h.phase, h.own, h.ended, h.began, h.settled);
    });
    a.list(units, [&](Unit& u) {
        a.text(u.id), a.text(u.name);
        all(u.type, u.hq, u.nation, u.state, u.mission, u.train, u.held, u.cell, u.next, u.gone, u.target, u.assault, u.ready, u.wave, u.dismissed, u.camp, u.peace, u.detached, u.men, u.start, u.tanks, u.broken, u.guns);
        if constexpr (A::reading) if (more && u.type >= kinds) u.type = int16_t(u.type + more);          // one he has drawn up himself: those stand behind the tables
        all(u.cohesion, u.supply, u.fatigue, u.dug, u.experience, u.wait, u.facing, u.front, u.cut, u.siege, u.lost, u.endCell, u.endHour, u.ammo, u.fuel, u.formation, u.toll, u.spent, u.lay);
        all(u.nextMission, u.nextTarget, u.nextIn, u.told, u.nextTold, u.waited, u.post, u.spare, u.origin, u.reason, u.was, u.sector, u.home);
        a.list(u.path, [&](int32_t& c) { a.number(c); });
        a.list(u.been, [&](Post& p) { all(p.kind, p.facing, p.slot, p.slots, p.shut, p.hour, p.cell, p.next, p.gone); });
        a.list(u.stood, [&](Place& p) { all(p.troop, p.number, p.x, p.y, p.men, p.faceX, p.faceY); });
    });
    a.runs2(changed), a.runs2(joined), a.list(grown, [&](int32_t& d) { a.number(d); }), visitCountries(a, hurried, [&](int16_t& d) { a.number(d); });
    a.words(left);
    a.list(troops, [&](Troop& t) { a.text(t.id), a.text(t.name), all(t.type, t.hq, t.nation, t.men, t.ready, t.guns, t.tanks, t.with, t.there, t.cell, t.held); });
    a.list(airHqs, [&](AirHq& q) { a.text(q.id), a.text(q.name), a.text(q.commander), all(q.nation, q.parent, q.held, q.order.what, q.order.hq, q.order.cell); });
    a.list(airMoves, [&](AirMove& m) { all(m.hour, m.wing, m.cell, m.done); });
    a.list(wings, [&](Wing& w) { a.text(w.name), a.text(w.plane), all(w.nation, w.role, w.planes, w.ready, w.air, w.start, w.quality, w.reach, w.cell, w.zone, w.sortie); for (AirToll* t : {&w.today, &w.total}) all(t->flown, t->lost, t->hurt, t->shot, t->cuts, t->tons); });
    a.list(timeline, [&](Turn& t) { all(t.hour, t.nation, t.what, t.against, t.done, t.choice), a.text(t.text), a.text(t.condition), a.text(t.fallback); });
    a.list(events, [&](Event& e) { all(e.hour, e.cell, e.what, e.nation, e.other, e.weight, e.unit, e.hq, e.secret, e.minute, e.squadron), a.text(e.text); });
    a.list(tolls, [&](Toll& t) { all(t.day, t.nation, t.dead, t.prisoners, t.interned, t.scattered, t.tanks, t.planes); });
    a.runs2(holders);
    a.list(handovers, [&](Handover& h) { all(h.hour, h.area, h.from, h.to, h.army); });
    a.list(guests, [&](Guest& g) { all(g.until, g.a, g.b); });
    a.list(deployments, [&](Deployment& d) { all(d.hour, d.nation, d.against), a.list(d.hqs, [&](int32_t& h) { a.number(h); }), a.list(d.place, [&](int32_t& c) { a.number(c); }); });
    a.list(claims, [&](Claim& k) { all(k.cell, k.nation, k.hours); });
    a.list(bridges, [&](Bridge& b) { all(b.id, b.cell, b.state, b.nation, b.mender, b.rail, b.dud, b.battle, b.length, b.delay, b.sure, b.work, b.since, b.fuse, b.told); });
    a.list(worn, [&](Worn& w) { all(w.id, w.x, w.y, w.since, w.stands, w.wire, w.mines, w.state); });
    a.list(shelled, [&](Shelled& t) {                           // packed: most cells saw a few shells of one kind
        std::vector<Shelled::Spot> spots;
        if (!A::reading) spots = *t.spots;                      // what was there before loading is not to shine through
        a.number(t.cell);
        a.list(spots, [&](Shelled::Spot& p) {
            uint8_t has = p.lit >= 0 ? 16 : 0;
            for (int k = 0; k < 4; ++k) has |= uint8_t((p.count[k] > 0) << k | (p.count[k] > 255 ? 32 : 0));
            all(p.at, has);
            for (int k = 0; k < 4; ++k) if (has >> k & 1) { if (has & 32) a.number(p.count[k]); else { auto n = uint8_t(p.count[k]); a.number(n), p.count[k] = n; } }
            if (has & 16) a.number(p.lit);
        });
        if (A::reading) t.spots = std::make_shared<const std::vector<Shelled::Spot>>(std::move(spots));
    });
    a.runs(owner), a.runs(track), a.runs(trains), a.runs(flow), a.runs(haul), a.runs(stock);
    visitCountries(a, known, [&](std::vector<Report>& k) { a.list(k, [&](Report& r) { all(r.cell, r.hour, r.power, r.men, r.heading, r.flags); }); });
    a.list(zones_, [&](Zone& z) { for (auto& s : z.support) a.number(s); for (auto& h : z.harm) a.number(h); for (auto& p : z.planes) a.number(p); a.number(z.control); });
    // The governments, and what they did last week.
    bool governed = bool(cabinets);
    a.number(governed);
    if (governed != bool(cabinets)) a.ok = false;               // begun with governments, or without
    if (cabinets && a.ok) {
        std::vector<uint8_t> bytes;
        if (!A::reading) bytes = cabinets.states.save();
        a.list(bytes, [&](uint8_t& b) { a.number(b); });
        if constexpr (A::reading) {                             // a government more for each state that has split: the file of the governments has them, their numbers come in part 28
            auto& k = cabinets;
            if (!k.plain) k.plain = k.data;
            for (size_t p = k.plain->powers.size(); p < k.nation.size(); ++p) if (k.nation[p]) k.power[k.nation[p]] = -1;
            k.nation.resize(k.plain->powers.size());
            if (!k.states.load(bytes, k.plain, &unfit)) a.ok = false; else k.data = k.states.data, k.nation.resize(k.data->powers.size(), 0), k.gives.resize(k.data->questions.size());
        }
        a.powers = A::reading ? cabinets.states.had : cabinets.states.width();
        a.list(acts, [&](states::Act& q) { all(q.day, q.by, q.about, q.what, q.question, q.row, q.due), a.text(q.text); if (A::reading && a.ok && q.what != states::What::Decree && q.what != states::What::Order) q.row = int16_t(cabinets.states.standsNow(q.row)); });
    }
    // The player's army in peace, station.cpp: only if he has moved somebody or somebody has seen it. It begins with a 2, where what follows it begins with a 1.
    bool peace_ = !covers.empty();
    for (auto& u : units) peace_ |= u.afoot || u.parts || u.lodged || u.tents || u.district >= 0 || u.bound >= 0;
    for (auto& h : hqs) peace_ |= h.prepared;
    if constexpr (A::reading) {
        peace_ = a.ok && a.p != a.end && *a.p == 2, covers.clear();
        for (auto& u : units) u.afoot = u.lodged = u.tents = false, u.district = u.bound = -1, u.leaves = u.parts = 0;
        for (auto& h : hqs) h.prepared = false, h.plan_ = {}, h.planSince = -1;
    }
    if (peace_) {
        uint8_t mark = 2;
        a.number(mark);
        a.list(covers, [&](Cover& k) { all(k.nation, k.on, k.called, k.size, k.since, k.gone, k.seen, k.last); });
        std::vector<int32_t> out, plans;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.afoot || u.lodged || u.tents || u.leaves || u.parts || u.district >= 0 || u.bound >= 0) out.push_back(int32_t(i));
        for (size_t i = 0; i < hqs.size(); ++i) if (hqs[i].prepared) plans.push_back(int32_t(i));
        a.list(out, [&](int32_t& i) { a.number(i); if (i < 0 || size_t(i) >= units.size()) { a.ok = false; return; } Unit& u = units[size_t(i)]; all(u.afoot, u.lodged, u.tents, u.district, u.bound, u.leaves, u.parts); });
        a.list(plans, [&](int32_t& i) {
            a.number(i);
            if (i < 0 || size_t(i) >= hqs.size()) { a.ok = false; return; }
            Directive& d = hqs[size_t(i)].plan_;
            auto cells = [&](std::vector<int32_t>& v) { a.list(v, [&](int32_t& c) { a.number(c); }); };
            hqs[size_t(i)].prepared = true, all(hqs[size_t(i)].planSince), all(d.stance, d.objective), cells(d.axis), cells(d.line), cells(d.left), cells(d.right), all(d.against, d.from, d.to, d.begins, d.price, d.ahead, d.onward), cells(d.after);
        });
    }
    // Attacks out of a front, strike.cpp: only if there is one. It begins with a 3.
    std::vector<int32_t> with, theirs;
    if constexpr (!A::reading) { for (size_t i = 0; i < units.size(); ++i) if (units[i].goes) with.push_back(int32_t(i)); for (size_t i = 0; i < hqs.size(); ++i) if (const Hq& h = hqs[i]; h.phase || h.ended || h.order.many || h.running.many || h.plan_.many) theirs.push_back(int32_t(i)); }
    else {
        for (Unit& u : units) u.goes = false;
        for (Hq& h : hqs) { const int32_t began = h.began; static_cast<Account&>(h) = {}, h.began = began, h.order.many = h.running.many = h.plan_.many = 0; }       // of a war that is read into another
    }
    bool out_ = !with.empty() || !theirs.empty();
    if constexpr (A::reading) out_ = a.ok && a.p != a.end && *a.p == 3;
    if (out_) {
        uint8_t mark = 3;
        a.number(mark);
        a.list(with, [&](int32_t& i) { a.number(i); if (i < 0 || size_t(i) >= units.size()) a.ok = false; else units[size_t(i)].goes = true, all(units[size_t(i)].paid, units[size_t(i)].left); });
        a.list(theirs, [&](int32_t& i) { a.number(i); if (i < 0 || size_t(i) >= hqs.size()) { a.ok = false; return; } Hq& h = hqs[size_t(i)]; all(h.total, h.fallen, h.reckoned, h.by, h.gain, h.best, h.bestAt, h.dryAt, h.heard, h.beside, h.lapsed, h.through, h.order.many, h.running.many, h.plan_.many); });
    }
    // Corps he has put under another army, and places on a line for those who are not there yet, groups.cpp: only if there is one. The optional parts begin with a byte each: peace 2, an attack out of a front 3, this one 4, a quiet front 5, and last `waits`, 1.
    bool moved = false;
    for (auto& h : hqs) moved |= h.was != Hq::kNever;
    for (auto& u : units) moved |= u.stand >= 0;
    if constexpr (A::reading) {
        moved = a.ok && a.p != a.end && *a.p == 4;
        for (auto& h : hqs) h.was = Hq::kNever;
        for (auto& u : units) u.stand = -1;
    }
    if (moved) {
        uint8_t mark = 4;
        a.number(mark);
        std::vector<int32_t> which;
        for (size_t i = 0; i < hqs.size(); ++i) if (hqs[i].was != Hq::kNever) which.push_back(int32_t(i));
        a.list(which, [&](int32_t& i) { a.number(i); if (i < 0 || size_t(i) >= hqs.size()) { a.ok = false; return; } all(hqs[size_t(i)].was); });
        which.clear();                                          // and who is on his way to a place on a line
        for (size_t i = 0; i < units.size(); ++i) if (units[i].stand >= 0) which.push_back(int32_t(i));
        a.list(which, [&](int32_t& i) { a.number(i); if (i < 0 || size_t(i) >= units.size()) { a.ok = false; return; } all(units[size_t(i)].stand); });
    }
    // Fronts on which nothing moves, quiet.cpp: only where that is set. It begins with a 5; the optional parts are peace 2, strike 3, armies 4, quiet 5, the cost of counter-attacks 6, what is resolved 7, the general staffs 9, allies 8, dealings 10, designs 11, attacks 12, the books of the supreme commands 14, laboratories 15, paths 16, fleets 17, manoeuvres 20, the peace table 21, what one believes 22, weapons of one's own 23, waits 1, in this order.
    bool still_ = calms;
    if constexpr (A::reading) {
        still_ = a.ok && a.p != a.end && *a.p == 5, calms = still_, earth.clear(), forays.clear();
        for (auto& u : units) u.weary = u.away = u.nose = 0, u.nosed = u.raided = u.foray = -1;
        for (auto& h : hqs) h.duty = Duty::Usual, h.ordered = false, h.wish = Hq::Content, h.dutySince = h.stirred = h.wished = h.warned = h.shown = h.thin = -1, h.week = {}, h.word.clear(), h.foes = {}, h.chance = h.chanceAt = h.stoodAt = -1, h.chanceIs = 0;
    }
    if (still_) {
        uint8_t mark = 5;
        a.number(mark);
        a.list(earth, [&](Earth& e) { all(e.cell, e.nation, e.made); });
        a.list(forays, [&](Foray& f) { all(f.unit, f.cell, f.hour, f.big); });
        for (Unit& u : units) all(u.weary, u.away, u.nose, u.nosed, u.raided, u.foray);
        for (Hq& h : hqs) all(h.duty, h.ordered, h.wish, h.dutySince, h.stirred, h.wished, h.warned, h.shown, h.thin, h.week.hour, h.week.lost, h.week.made, h.week.skill, h.week.heart, h.week.named, h.foes, h.chance, h.chanceAt, h.chanceIs, h.stood, h.stoodAt), a.text(h.word);
    }
    // What armies remember of blows that gained nothing, restraint.cpp: only if one does. It begins with a 6.
    bool bled_ = false;
    for (auto& h : hqs) bled_ |= h.bled != 0;
    if constexpr (A::reading) { bled_ = a.ok && a.p != a.end && *a.p == 6; for (auto& h : hqs) h.bled = 0; }
    if (bled_) {
        uint8_t mark = 6;
        a.number(mark);
        for (Hq& h : hqs) all(h.bled);
    }
    // What governments led by the computer have resolved, resolve.cpp: only if there is something. It begins with a 7.
    bool has = !resolves.empty();
    if constexpr (A::reading) has = a.ok && a.p != a.end && *a.p == 7, resolves.clear();
    if constexpr (A::reading) for (Hq& h : hqs) h.only = {};
    if (has) {
        uint8_t mark = 7;
        a.number(mark);
        a.list(resolves, [&](Resolve& r) { all(r.nation, r.foe, r.around, r.rests, r.against, r.row, r.hour, r.place, r.begun, r.goal, r.with, r.onlyWith, r.waited, r.weak, r.idle, r.asked); });
        for (Hq& h : hqs) all(h.only);
    }
    // Whom the general staffs have sent, and what his has said to him, general.cpp: only if there is any of it. It begins with a 9.
    bool spoke = counsel.said >= 0 || counsel.looked >= 0;
    for (auto& u : units) spoke |= u.sent >= 0;
    if constexpr (A::reading) for (auto& u : units) u.sent = -1;
    if constexpr (A::reading) spoke = a.ok && a.p != a.end && *a.p == 9, counsel = {};
    if (spoke) {
        uint8_t mark = 9;
        a.number(mark);
        all(counsel.said, counsel.cell, counsel.looked, counsel.agreed, counsel.relief), a.list(counsel.moves, [&](Counsel::Named& m) { all(m.hq, m.to), a.list(m.units, [&](int32_t& i) { a.number(i); }); });
        for (Unit& u : units) all(u.sent);
    }
    // Troops for allies over the sea, allies.cpp: only if there are any. It begins with an 8.
    bool abroad = !overseas.empty();
    if constexpr (A::reading) abroad = a.ok && a.p != a.end && *a.p == 8, overseas.clear();
    if (abroad) {
        uint8_t mark = 8;
        a.number(mark);
        a.list(overseas, [&](Overseas& f) { all(f.nation, f.host, f.hq, f.since, f.saidAt, f.why, f.told, f.against, f.from, f.to, f.place, f.quay, f.chosen, f.many, f.asked, f.leaves, f.over, f.left, f.strikes, f.goal, f.corps, f.plea, f.due, f.first, f.last, f.promised, f.extra, f.by, f.wants, f.agreed, f.until, f.wantedAt, f.agreedAt, f.wantedBroken); for (int k = 0; k < Overseas::kPleas; ++k) all(f.heard[k], f.again[k], f.broken[k]); a.text(f.said), a.list(f.bound, [&](int32_t& i) { a.number(i); }), a.list(f.lands, [&](int32_t& i) { a.number(i); }), a.list(f.given, [&](uint8_t& i) { a.number(i); }); });
    }
    // What governments have proposed to one another and signed, src/states/dealings.cpp: only if there is something. It begins with a 10; 8 is allies over the sea, 9 the general staffs.
    bool dealt = cabinets && cabinets.states.dealt();
    if constexpr (A::reading) { dealt = a.ok && a.p != a.end && *a.p == 10; if (dealt && !cabinets) a.ok = false; if (cabinets && !dealt) cabinets.states.forgetDealings(); }
    if (dealt && a.ok) {
        uint8_t mark = 10;
        a.number(mark), cabinets.states.visitDealings(a);
        if constexpr (A::reading) a.ok = a.ok && cabinets.states.soundDealings();
    }
    // The kinds of division he has drawn up, design.cpp: only if there are any. It begins with an 11.
    bool drew = !designs.empty();
    if constexpr (A::reading) drew = a.ok && a.p != a.end && *a.p == 11;
    if (drew) {
        uint8_t mark = 11;
        a.number(mark);
        a.list(designs, [&](Design& d) {
            all(d.nation, d.kind, d.what), a.text(d.name), a.text(d.base), a.list(d.rows, [&](Design::Row& r) { a.text(r.company), a.text(r.role), a.number(r.count); });
            all(d.men, d.horses, d.trucks, d.tanks, d.guns, d.antiTank, d.battalions, d.speed, d.motorised, d.armoured);
            for (auto& n : d.need) a.number(n);
        });
        if constexpr (A::reading) if (a.ok) learn();
    }
    // What was asked of allies, and what was just stopped or said, offensive.cpp: only if there is any of it. It begins with a 12.
    bool asked_ = !appeals.empty() || !rested.empty() || !spoken.empty();
    if constexpr (A::reading) asked_ = a.ok && a.p != a.end && *a.p == 12, appeals.clear(), rested.clear(), spoken.clear();
    if (asked_) {
        uint8_t mark = 12;
        a.number(mark);
        a.list(appeals, [&](Appeal& p) { all(p.ally, p.by, p.due, p.heard, p.again), a.text(p.said); });
        for (auto* l : {&rested, &spoken}) a.list(*l, [&](Rested& r) { all(r.until, r.nation, r.foe); });
    }
    // The books of the supreme commands, supreme.cpp: only if there are any. It begins with a 14.
    bool booked = !ledger.empty();
    if constexpr (A::reading) { booked = a.ok && a.p != a.end && *a.p == 14, ledger.clear(); for (Unit& u : units) u.theatre = -1; }
    if (booked) {
        uint8_t mark = 14;
        a.number(mark);
        a.list(ledger, [&](Book& b) {
            all(b.nation, b.made, b.due, b.mark, b.ids, b.unit, b.keeps, b.open);
            a.list(b.theatres, [&](Theatre& t) {
                auto& l = t.line;
                all(t.id, t.kind, t.foe, t.by, t.since, t.now, l.id, l.kind, l.task, l.here, l.wants, l.needs, l.aim, l.duty, l.threat, l.worth, l.ratio, l.with, l.flow, l.next, l.turns), a.list(t.cells, [&](int32_t& c) { a.number(c); });
            });
            a.list(b.cans, [&](states::Can& c) { all(c.foe, c.odds, c.bound, c.ready, c.gather, c.days, c.left); });
        });
        for (Unit& u : units) all(u.theatre);
    }
    // Laboratories and doctrine, lab.cpp: wherever there are any. It begins with a 15.
    bool studies = bool(lab);
    if constexpr (A::reading) {
        studies = a.ok && a.p != a.end && *a.p == 15;
        if (studies && !lab) a.ok = false;
        if (!studies && lab) {                                  // a war from before there were any: they are where history had them on its day, and every team is free
            const int32_t whose = lab.led;
            lab.begin(lab.data, hour / 24, seed ^ 0x5e5e), lab.led = whose;
        }
    }
    if (studies && a.ok) {
        uint8_t mark = 15;
        lab.beyond = A::reading ? 64 : 0;                       // what he has drawn up himself is in part 23
        a.number(mark), lab.visit(a), lab.beyond = 0;
    }
    // Paths, and what governments have ordered on them, paths.cpp here and in src/states: only if there is any of it. It begins with a 16.
    bool walks = pathed();
    if constexpr (A::reading) { walks = a.ok && a.p != a.end && *a.p == 16; if (walks && !cabinets) a.ok = false; sends_.clear(), std::fill(std::begin(staffs_), std::end(staffs_), int16_t(100)); if (cabinets) cabinets.states.forgetPaths(); }
    if (walks && a.ok) {
        uint8_t mark = 16;
        a.number(mark), cabinets.states.visitPaths(a, A::reading);
        a.list(sends_, [&](Sends& s) { all(s.nation, s.host, s.many); });
        for (int i = 0; i < kFar; ++i) a.number(staffs_[i]);    // of staffs on the chart
        bool dug = !calms;                                      // with quiet fronts they are saved up there
        a.number(dug);
        if (dug) a.list(earth, [&](Earth& e) { all(e.cell, e.nation, e.made); });
        if constexpr (A::reading) a.ok = a.ok && cabinets.states.soundPaths() && std::all_of(sends_.begin(), sends_.end(), [](auto& s) { return s.nation < kNations && s.host < kNations; });
    }
    // Fleets in somebody's hand, src/navy/fleets.cpp, air fleets with an order for a stretch of land, and raids on towns, air.cpp: only if there are any. It begins with a 17.
    bool fleets_ = (sea && (sea.commanded() || !splits.empty())) || aired();         // a state in two: whose fleet lies where came out of the first day, and not again
    if constexpr (A::reading) {
        fleets_ = a.ok && a.p != a.end && *a.p == 17;
        bombings.clear();
        for (auto& q : airHqs) q.order.reach = q.order.keep = 0, q.order.night = q.order.alone = false;
        if (sea && !fleets_ && a.ok) { sea.fleets.clear(), sea.verdicts.clear(); for (auto& q : sea.squadrons) q.fleet = -1; sea.muster(); }
    }
    if (fleets_ && a.ok) {
        uint8_t mark = 17;
        bool afloat = bool(sea);
        a.number(mark), a.number(afloat);
        if (afloat != bool(sea)) a.ok = false; else if (sea) sea.visitFleets(a);
        for (auto& q : airHqs) all(q.order.reach, q.order.keep, q.order.night, q.order.alone);
        a.list(bombings, [&](Strike& s) { all(s.hour, s.cell, s.tons, s.by, s.on, s.night, s.planes, s.lost, s.dead, s.harm, s.claimed, s.seen); });
        if constexpr (A::reading) a.ok = a.ok && (!sea || sea.soundFleets());
    }
    // Manoeuvres in peace, exercise.cpp: only if there have been any. It begins with a 20.
    bool drills = !exercises.empty() || !drilled.empty() || exercised >= 0;
    if constexpr (A::reading) drills = a.ok && a.p != a.end && *a.p == 20, exercises.clear(), drilled.clear(), exercised = -1;
    if (drills) {
        uint8_t mark = 20;
        a.number(mark);
        all(exercised), a.list(drilled, [&](Drilled& d) { all(d.unit, d.hour); });
        a.list(exercises, [&](Exercise& e) { all(e.cell, e.since, e.until), a.list(e.units, [&](int32_t& i) { a.number(i); }), a.list(e.skill, [&](int16_t& i) { a.number(i); }); });
    }
    // The table at which the player sits, what was signed, and who chooses whose government, treaty.cpp: only if there is any of it. It begins with a 21.
    bool sat = affairs.data && affairs.on;
    if constexpr (A::reading) { sat = a.ok && a.p != a.end && *a.p == 21; if (sat && !affairs.data) a.ok = false; if (!sat) affairs.on = false, affairs.table = {}, affairs.treaties.clear(), affairs.signed_ = 0, affairs.holds.clear(), affairs.exiles.clear(), affairs.freed.clear(), affairs.help.clear(), affairs.deals.clear(), affairs.embargoes.clear(), cabinets.states.forgetAfter(); }
    if (sat && a.ok) {
        uint8_t mark = 21;
        uint8_t version = 2;                                    // of this part: 1 is that of 24 December 2026, in the morning
        a.number(mark), a.number(version), a.number(affairs.signed_);
        if (version < 1 || version > 2) a.ok = false;
        affairs.on = true, peace::visit(a, affairs.table, version), peace::every(a, affairs.treaties, [&](peace::Treaty& t) { peace::visit(a, t); }), cabinets.states.visitAfter(a);
        peace::every(a, affairs.holds, [&](peace::Hold& h) { peace::visit(a, h); }), peace::every(a, affairs.exiles, [&](peace::Exile& e) { peace::visit(a, e); });
        peace::every(a, affairs.freed, [&](Affairs::Freed& f) { all(f.land, f.from, f.since, f.day); if (version >= 2) all(f.host); if (f.host >= kNations) a.ok = false, f.host = 0; if (f.land >= kNations || f.from >= kNations) a.ok = false; });
        peace::every(a, affairs.help, [&](Help& h) { all(h.what, h.price, h.from, h.to, h.since, h.until, h.sent, h.arrived, h.lost), peace::every(a, h.way, [&](Help::Load& l) { all(l.day, l.n); }); if (h.what >= Help::kGoods || h.price >= Help::kPrices || h.from >= kNations || h.to >= kNations) a.ok = false; });
        peace::every(a, affairs.deals, [&](Bargain& d) { all(d.from, d.to, d.good, d.since, d.brought, d.over); if (d.from >= kNations || d.to >= kNations || d.good < 0 || size_t(d.good) >= affairs.data->goods.size()) a.ok = false; });
        peace::every(a, affairs.embargoes, [&](Embargo& x) { all(x.by, x.on, x.since); if (x.by >= kNations || x.on >= kNations) a.ok = false; });
        if constexpr (A::reading) {
            affairs.table.data = affairs.data.get(), affairs.table.words = &cabinets.states;
            const int lands_ = int(affairs.data->lands.size());
            for (auto& k : affairs.table.view.pieces) if (k.land < 0 || k.land >= lands_) a.ok = false;
            for (auto* d : {&affairs.table.draft}) for (auto& x : *d) if (x.land >= lands_) a.ok = false;
            for (auto& t : affairs.treaties) for (auto& x : t.draft) if (x.land >= lands_) a.ok = false;
        }
    }
    // What each country believes of the others, and who tells it, belief.cpp and service.cpp: wherever there is any of it. It begins with a 22.
    bool told_ = !estimates.empty();
    if constexpr (A::reading) told_ = a.ok && a.p != a.end && *a.p == 22, estimates.clear(), haunts.clear(), letters.clear(), agents.clear(), keys.clear(), ruses.clear(), massings.clear(), flights.clear(), envoys.clear(), truths.clear(), rim_.clear(), rimOf_.clear(), wide_.clear(), wideAt_ = -1;
    if (told_) {
        uint8_t mark = 22;
        a.number(mark);
        // Of the whole table only what is there.
        struct Line { uint8_t by, of; Estimate e; };
        std::vector<Line> lines;
        if constexpr (!A::reading) for (size_t n = 0; n < estimates.size(); ++n) for (size_t o = 0; o < estimates[n].size(); ++o) if (estimates[n][o].hour >= 0) lines.push_back({uint8_t(n), uint8_t(o), estimates[n][o]});
        a.list(lines, [&](Line& l) { all(l.by, l.of, l.e.hour, l.e.whole, l.e.strength, l.e.soon, l.e.later, l.e.coming, l.e.divisions, l.e.men30); });
        if constexpr (A::reading) {
            estimates.assign(kNations, {});
            for (auto& l : lines) if (l.by >= kNations || l.of >= kNations) a.ok = false; else { if (estimates[l.by].empty()) estimates[l.by].assign(kNations, {}); estimates[l.by][l.of] = l.e; }
        }
        visitCountries(a, haunts, [&](std::vector<Haunt>& h) { a.list(h, [&](Haunt& q) { all(q.cell, q.weight); }); });
        a.list(letters, [&](Letter& l) { all(l.due, l.by, l.unit, l.r.cell, l.r.hour, l.r.power, l.r.men, l.r.heading, l.r.flags); });
        a.list(agents, [&](Agent& q) { all(q.id, q.by, q.of, q.state, q.known, q.name, q.letters, q.cell, q.since, q.ready, q.heard, q.ended); });
        a.list(keys, [&](Key& q) { all(q.by, q.of, q.use, q.reads, q.suspect, q.since, q.dark); });
        a.list(ruses, [&](Ruse& q) { all(q.by, q.on, q.way, q.told, q.cell, q.since, q.until, q.seen, q.hides, q.most), a.list(q.units, [&](int32_t& i) { a.number(i); }), a.list(q.places, [&](int32_t& i) { a.number(i); }); });
        a.list(massings, [&](Massing& q) { all(q.by, q.of, q.called, q.usual, q.now, q.since, q.told, q.gone); });
        a.list(flights, [&](Flight& q) { all(q.by, q.ordered, q.cell, q.due, q.asked, q.done); });
        a.list(envoys, [&](Envoy& q) { all(q.by, q.of, q.travels, q.gone); });
        a.list(truths, [&](Truth& q) { all(q.hour, q.of, q.thought, q.were, q.placed, q.right, q.lies); });
    }
    // Weapons of one's own, arsenal.cpp: only if somebody has drawn up any. It begins with a 23.
    bool drafts = !arms.empty() || !docks.empty();
    if constexpr (A::reading) drafts = a.ok && a.p != a.end && *a.p == 23;
    if (drafts) {
        uint8_t mark = 23;
        a.number(mark);
        auto words = [&](std::vector<std::string>& v) { a.list(v, [&](std::string& s) { a.text(s); }); };
        a.list(arms, [&](Drawing& q) {
            all(q.sort, q.nation, q.waits, q.instead, q.signedOn, q.worth, q.metal, q.usual), a.text(q.name), a.text(q.base), a.text(q.vehicle), a.text(q.look), a.text(q.line), a.text(q.sketch), words(q.needs);
            a.text(q.tank.hull), a.text(q.tank.gun), a.text(q.tank.engine), all(q.tank.front, q.tank.purpose, q.tank.gear, q.tank.men, q.tank.radio);
            all(q.is.kg, q.is.front, q.is.side, q.is.road, q.is.cross, q.is.hp, q.is.crew, q.is.calibre, q.is.pierce[0], q.is.pierce[1], q.is.pierce[2], q.is.shots, q.is.hit, q.is.soft, q.is.load, q.is.stands, q.is.litres, q.is.price, q.is.steel, q.is.hours, q.is.days, q.is.risk, q.is.from, q.is.turret);
            a.text(q.plane.frame), a.text(q.plane.engine), a.text(q.plane.arms), all(q.plane.bombs, q.plane.duty, q.plane.tanks, q.plane.armour);
            auto& f = q.flies;
            all(f.kg, f.speed, f.climb, f.reach, f.bombs, f.punch, f.hp, f.engines, f.crew, f.load, f.turns, f.armour, f.losses, f.price, f.steel, f.aluminium, f.hours, f.days, f.risk, f.from);
            all(q.range, q.minutes, q.noise, q.shell, q.velocity, q.smoke, q.met, q.there, q.lost, q.failed, q.theirs), a.text(q.where);
        });
        a.list(arms, [&](Drawing& q) {
            if (q.sort != Drawing::Ship) return;
            auto& f = q.floats;
            a.text(q.ship.gun), all(q.ship.kind, q.ship.turrets, q.ship.flak, q.ship.asw, q.ship.reach, q.ship.tubes, q.ship.planes, q.ship.belt, q.ship.knots);
            all(f.kind, f.tons, f.length, f.beam, f.draught, f.knots, f.cruise, f.range, f.belt, f.deck, f.guns, f.calibre, f.reach, f.second, f.secondCalibre, f.flak, f.tubes, f.torpedoes, f.mines, f.asw, f.men, f.planes, f.shaft, f.steel, f.price, f.hours, f.slip, f.days);
        });
        a.list(docks, [&](Docks& q) {
            all(q.nation, q.repairs, q.floor), a.list(q.broke, [&](std::string& s) { a.text(s); });
            a.list(q.keels, [&](Keel& k) { all(k.state, k.size, k.kind, k.stopped, k.first, k.own, k.ship, k.yard, k.laid, k.cost, k.tons, k.given, k.work, k.slip, k.need); });
            a.list(q.rows, [&](Row& r) { all(r.kind, r.stopped, r.share, r.left, r.built, r.begins, r.given, r.lost, r.paid); });
        });
        int32_t classes = sea ? classes_ ? classes_ : int32_t(sea.book->classes.size()) : 0, had = classes;
        a.number(had);
        // How much of its shop each of them has, by country; and where the programmes of the files ended when this was written.
        int32_t tables = lab ? lab.data->tables ? lab.data->tables : int32_t(lab.data->programmes.size()) : 0, were = tables;
        a.number(were);
        std::vector<std::pair<uint8_t, std::vector<int32_t>>> mix;
        if constexpr (!A::reading) for (Country* k : [&] { std::vector<Country*> v{&home}; for (auto& l : lands) v.push_back(&l); return v; }()) if (*k) { mix.push_back({k->nation, {}}); const auto& d = *k->files->data; for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].own) mix.back().second.push_back(k->economy.policy.mix[i]); }
        a.list(mix, [&](std::pair<uint8_t, std::vector<int32_t>>& m) { a.number(m.first), a.list(m.second, [&](int32_t& v) { a.number(v); }); });
        if constexpr (A::reading) if (a.ok) {
            for (auto& q : arms) a.ok = a.ok && q.sort <= Drawing::Ship && q.nation && size_t(q.nation) < nations.size() && !q.name.empty() && q.is.price >= 0 && q.is.steel >= 0;
            for (auto& q : docks) { a.ok = a.ok && sea && drafting && q.nation < kNations; for (auto& k : q.keels) a.ok = a.ok && k.ship >= 0 && size_t(k.ship) < sea.ships.size() && k.yard >= 0 && size_t(k.yard) < drafting->yards.size() && k.state <= Keel::Afloat && k.size < 3 && k.need > 0; for (auto& r : q.rows) a.ok = a.ok && size_t(r.kind) < drafting->small.size() && r.left >= 0 && r.built >= 0 && r.share <= 100; }
            if (a.ok) {
                if (sea && had != classes) for (auto& s : sea.ships) if (s.type >= had) s.type = int16_t(s.type + classes - had);
                lab.renumber(were, tables - were), learn(), mendFast(), moored();
                for (auto& m : mix) if (Country* k = books(m.first)) a.ok = a.ok && k->economy.armed(m.second);
            }
        }
    }
    // States that have split in two, split.cpp: only if one has. It begins with a 28.
    bool rift = !splits.empty() || eve != Eve{};
    if constexpr (A::reading) for (auto& s : splits) planOfFiles[s.half[0]] = s.before;         // of the war this one is read into
    if constexpr (A::reading) rift = a.ok && a.p != a.end && *a.p == 28, splits.clear(), lifts.clear(), parted.clear(), eve = {};
    if (rift && a.ok) {
        uint8_t mark = 28;
        a.number(mark);
        auto days = [&](std::vector<int32_t>& v) { a.list(v, [&](int32_t& x) { a.number(x); }); };
        a.list(splits, [&](Split& s) {
            a.text(s.id), a.text(s.name), a.text(s.adjective), all(s.half[0], s.half[1], s.power, s.since, s.over, s.won, s.asked, s.before, s.kinds);
            for (auto& q : s.chest) all(q.men, q.guns, q.gold, q.men_, q.guns_, q.raised, q.named, q.numbers, q.divisions, q.militia);
            days(s.aided), days(s.foreign);
        });
        all(eve.loyal, eve.militia, eve.hours, eve.skill, eve.men, eve.guns, eve.gold);
        a.list(lifts, [&](Lift& l) { all(l.unit, l.to, l.men, l.since); });
        bool map = !parted.empty();
        a.number(map);
        if constexpr (A::reading) if (map) parted.assign(ground->size(), 0);
        if (map) a.runs(parted);
        if constexpr (A::reading) {
            for (auto& s : splits) a.ok = a.ok && s.half[0] > 0 && s.half[0] < kNations && s.half[1] > 0 && s.half[1] < kNations && s.half[0] != s.half[1] && (!cabinets || (s.power >= 0 && size_t(s.power) < cabinets.nation.size() && size_t(s.power) >= cabinets.plain->powers.size())) && (s.kinds < 0 || size_t(s.kinds) < designs.size());
            for (auto& l : lifts) a.ok = a.ok && l.unit >= 0 && size_t(l.unit) < units.size() && l.to >= 0 && size_t(l.to) < ground->size() && ground->land[size_t(l.to)];
            for (uint8_t o : parted) a.ok = a.ok && o < kNations;
            if (a.ok) for (auto& s : splits) { if (s.runs() && cabinets) cabinets.nation[size_t(s.power)] = s.half[1], cabinets.power[s.half[1]] = s.power; renamed(s); }
            for (auto& s : splits) for (size_t k = 0; k < s.foreign.size(); ++k) if (s.foreign[k] >= int32_t(std::max(units.size(), wings.size()))) a.ok = false;
        }
    }
    if constexpr (A::reading) if (a.ok) {
        a.ok = !lab || lab.sound();                             // nothing may name a programme, a model or a class that is not there
        if (sea) for (auto& s : sea.ships) a.ok = a.ok && size_t(s.type) < sea.book->classes.size() && (drafts || !classes_);
        if (!drafts) for (Country* k : [&] { std::vector<Country*> v{&home}; for (auto& l : lands) v.push_back(&l); return v; }()) if (*k) for (auto& w : k->economy.works()) a.ok = a.ok && (w.kind != nation::Work::Pieces || size_t(w.what) < k->files->data->designs.size());
    }
    // Landings, and men who are taken off a beach, landing.cpp: only if there have been any. It begins with a 25.
    bool overs = !landings.empty() || landings_ || !wishes.empty();
    if constexpr (A::reading) overs = a.ok && a.p != a.end && *a.p == 25, landings.clear(), landings_ = 0, wishes.clear();
    if (overs) {
        uint8_t mark = 25, version = 1;
        all(mark, version, landings_);
        if (version != 1) a.ok = false;
        a.list(landings, [&](Landing& l) {
            all(l.phase, l.end, l.id, l.place, l.port, l.hq, l.nation, l.foe, l.away, l.surprise, l.ordered, l.hour, l.begun, l.known, l.portAt, l.towed, l.brings, l.needs, l.ships, l.sunk, l.delays, l.guns, l.tanks), a.text(l.name);
            a.list(l.parts, [&](Landing::Part& p) { all(p.is, p.unit, p.beach, p.first, p.was, p.men, p.ashore, p.fallen, p.drowned, p.taken, p.flies); });
        });
        a.list(wishes, [&](Wish& w) { all(w.nation, w.place, w.hour, w.sum, w.clear); });
        if (sea) for (auto& v : sea.voyages) all(v.what.storm, v.what.light, v.what.swift, v.what.leave);
    }
    // Commanders, people.cpp: part 26, only where that is set. By the ids of data/oob/commanders.tsv, so that new rows there shut no older war.
    bool led = persons;
    if constexpr (A::reading) led = a.ok && a.p != a.end && *a.p == 26, persons = false, officers.clear(), chairs.clear();
    if (led) {
        uint8_t mark = 26, version = 1;
        all(mark, version);
        if (version != 1 || !roll) a.ok = false;
        if (a.ok) {
            std::vector<int32_t> who;
            if constexpr (A::reading) officers.assign(roll->men.size(), {}), chairs.assign(hqs.size(), {});
            else for (size_t i = 0; i < officers.size(); ++i) who.push_back(int32_t(i));
            Officer nobody;                                     // of a man who has no row any more
            a.list(who, [&](int32_t& i) {
                std::string id = A::reading ? "" : roll->men[size_t(i)].id;
                a.text(id);
                if constexpr (A::reading) { const auto it = roll->byId.find(id); i = it == roll->byId.end() ? -1 : it->second; }
                Officer& o = i < 0 ? nobody : officers[size_t(i)];
                all(o.state, o.hq, o.other, o.unit, o.grade, o.nation, o.since, o.raised);
                for (Deeds* d : {&o.all, &o.here}) all(d->lost, d->gone, d->taken, d->given, d->won, d->beaten);
                a.list(o.past, [&](Officer::Past& k) { a.text(k.what), all(k.from, k.until, k.how); });
                a.list(o.towns, [&](Officer::Town& k) { all(k.cell, k.hour); });
            });
            a.list(chairs, [&](Chair& k) {
                std::string id = A::reading || k.seen < 0 ? "" : roll->men[size_t(k.seen)].id;
                all(k.had, k.empty, k.seenAt), a.text(id);
                if constexpr (A::reading) { const auto it = roll->byId.find(id); k.seen = it == roll->byId.end() ? -1 : it->second; }
            });
            if constexpr (A::reading) if (a.ok) {
                a.ok = chairs.size() <= hqs.size();
                for (auto& o : officers) a.ok = a.ok && o.state < Officer::kStates && o.nation < kNations && o.hq >= -1 && o.hq < int(hqs.size()) && o.other >= -1 && o.other < int(hqs.size()) && o.unit >= -1 && o.unit < int(units.size());
                persons = true;
                if (a.ok) seat();
            }
        }
    }
    // Field depots in the desert, depots.cpp: only if there are any. It begins with a 27.
    bool stocked_ = !dumps.empty() || !warned.empty();
    if constexpr (A::reading) stocked_ = a.ok && a.p != a.end && *a.p == 27, dumps.clear(), warned.clear();
    if (stocked_) {
        uint8_t mark = 27;
        a.number(mark);
        a.list(dumps, [&](Dump& d) { all(d.cell, d.nation, d.tons, d.since); if (d.cell < 0 || size_t(d.cell) >= ground->size() || d.nation >= kNations || d.tons < 0) a.ok = false, d = {}; });
        a.list(warned, [&](std::pair<int32_t, int32_t>& w) { all(w.first, w.second); if (size_t(w.first < 0 ? -1 - w.first : w.first) >= units.size()) a.ok = false, w = {}; });
    }
    // The weather, sky.cpp: how much of it is history's, whom the cold has taken and what the staffs have said about the ground. It begins with a 29. A war without it has the sky of its seed from this day on.
    bool skied = season != nullptr;
    if constexpr (A::reading) skied = a.ok && a.p != a.end && *a.p == 29, skyReal = season ? season->get("real", 14) : 14, frozen.clear();
    if (skied) {
        uint8_t mark = 29;
        a.number(mark), a.number(skyReal), visitCountries(a, frozen, [&](int32_t& n) { a.number(n); });
        a.list(grounds, [&](Told& q) { all(q.hq, q.what, q.hour); });
        if (skyReal < 0 || (!frozen.empty() && frozen.size() != kNations)) a.ok = false;
        for (auto& q : grounds) if (q.hq < 0 || size_t(q.hq) >= hqs.size() || q.what >= Going::kGoings) a.ok = false;
    } else grounds.clear();
    // Wars beyond the chart, afield.cpp: only where land has changed hands or an army is in the field. It begins with a 30. Pieces and countries by their names, so that later tables may have more of them.
    bool far_ = !farHosts.empty() || !farPushes.empty() || !farWords.empty() || !affray.empty();
    if (farLand) for (size_t k = 0; k < farHolds.size(); ++k) far_ |= farHolds[k] != farLand->pieces[k].first;
    if constexpr (A::reading) {
        far_ = a.ok && a.p != a.end && *a.p == 30, farHosts.clear(), farPushes.clear(), farWords.clear(), affray.clear();
        if (farLand) for (size_t k = 0; k < farHolds.size(); ++k) farHolds[k] = farLand->pieces[k].first;
    }
    if (far_) {
        uint8_t mark = 30, version = !affray.empty() ? 3 : farWords.empty() ? 1 : 2;      // 2: with what governments have said about it; 3: and fights on borders without a war
        all(mark, version);
        if (version < 1 || version > 3) a.ok = false;
        auto who = [&](uint8_t& n) { std::string s; if constexpr (!A::reading) s = beyondOf(n) ? beyondOf(n)->id : nations[n].name; a.text(s); if constexpr (A::reading) { n = 0; for (size_t i = 1; i < nations.size() && !n; ++i) if (beyondOf(uint8_t(i)) ? beyondOf(uint8_t(i))->id == s : nations[i].name == s && !s.empty()) n = uint8_t(i); } };
        auto where = [&](int16_t& k) { std::string s; if constexpr (!A::reading) s = farLand->pieces[size_t(k)].key; a.text(s); if constexpr (A::reading) { k = -1; if (farLand) for (size_t i = 0; i < farLand->pieces.size() && k < 0; ++i) if (farLand->pieces[i].key == s) k = int16_t(i); } };
        std::vector<std::pair<int16_t, uint8_t>> taken;
        if constexpr (!A::reading) for (size_t k = 0; k < farHolds.size(); ++k) if (farHolds[k] != farLand->pieces[k].first) taken.push_back({int16_t(k), farHolds[k]});
        a.list(taken, [&](std::pair<int16_t, uint8_t>& t) { where(t.first), who(t.second); if constexpr (A::reading) if (t.first >= 0 && t.second) farHolds[size_t(t.first)] = t.second; });
        a.list(farHosts, [&](FarHost& h) { who(h.nation), all(h.men, h.calls, h.lost, h.owed, h.band, h.raid, h.took); });
        a.list(farPushes, [&](FarPush& p) { where(p.piece), who(p.by), all(p.town, p.since, p.done); });
        if (version >= 3) a.list(affray, [&](Affray& w) { a.text(w.question), who(w.by), who(w.of), all(w.since, w.lost[0], w.lost[1]); });
        if (version >= 2) a.list(farWords, [&](FarWord& w) { who(w.by), all(w.strikes, w.called, w.oil, w.strikesTo, w.calledTo, w.halts); });
        if constexpr (A::reading) std::erase_if(farHosts, [](auto& h) { return !h.nation || h.men < 0; }), std::erase_if(farPushes, [](auto& p) { return !p.by || p.piece < 0; }), std::erase_if(farWords, [](auto& w) { return !w.by; });
    }
    // What stands on the map since a letter was answered: masts, works, yards. Only if there are any. It begins with a 31.
    bool marked = !landmarks.empty();
    if constexpr (A::reading) marked = a.ok && a.p != a.end && *a.p == 31, landmarks.clear();
    if (marked) {
        uint8_t mark = 31;
        a.number(mark), a.list(landmarks, [&](Landmark& m) { all(m.x, m.y, m.day), a.text(m.sign), a.text(m.name); });
    }
    // Weapons ordered abroad, lands.cpp: only if there are any. It begins with a 32.
    bool bought = !orders.empty();
    if constexpr (A::reading) bought = a.ok && a.p != a.end && *a.p == 32, orders.clear();
    if (bought) {
        uint8_t mark = 32, version = 1;
        all(mark, version);
        if (version != 1) a.ok = false;
        a.list(orders, [&](ArmsOrder& o) {
            all(o.from, o.to, o.seller), a.text(o.design), a.text(o.name), all(o.since, o.next, o.pieces, o.month, o.price, o.sent, o.came, o.lost, o.over);
            a.list(o.way, [&](Help::Load& w) { all(w.day, w.n); });
            if (!o.from || o.from >= kNations || !o.to || o.to >= kNations || o.pieces < 0 || o.month < 1 || o.price < 0) a.ok = false;
        });
    }
    // How far his armies went into a neighbour's land, inward.cpp: only once he has been asked. It begins with a 33.
    bool called_ = inward.since > 0;
    if constexpr (A::reading) called_ = a.ok && a.p != a.end && *a.p == 33, inward = {};
    if (called_) {
        uint8_t mark = 33;
        all(mark, inward.host, inward.said, inward.since, inward.until, inward.divisions);
        a.list(inward.ways, [&](Inward::Way& w) { all(w.course, w.divisions, w.first, w.last, w.foe), a.list(w.hqs, [&](int32_t& h) { a.number(h); if (h < 0 || size_t(h) >= hqs.size()) a.ok = false; }); if (!courses || w.course < 0 || size_t(w.course) >= courses->size()) a.ok = false; });
        if (!inward.host || inward.host >= kNations) a.ok = false;
    }
    // The seas beyond the chart, src/navy/ocean.cpp: only if anybody is under way there. It begins with a 34.
    bool oceans = sea && sea.ocean;
    if constexpr (A::reading) oceans = a.ok && a.p != a.end && *a.p == 34, sea.ocean = {};
    if (oceans) {
        uint8_t mark = 34, version = 2;
        all(mark, version);
        if (version < 1 || version > 2 || !sea) a.ok = false;
        else sea.visitOcean(a, version);
    }
    if constexpr (A::reading) if (a.ok && sea) sea.enlist(), sea.clocks();        // a war from before the navies beyond the chart were counted gets them as they stood on its first day
    // Last of all, and only in a war where the player's armies wait for him: every other war has the bytes, and the hash, it had before this was there.
    bool his = waits;
    if constexpr (A::reading) { his = a.ok && a.p != a.end; if (his && *a.p != 1) a.ok = false; }         // a part nobody here knows, or one out of its turn
    if (his) {
        all(waits);
        for (Hq& h : hqs) all(h.leave, h.wants, h.asked, h.since, h.due, h.cost, h.near, h.nearAt), a.text(h.said);
        for (Unit& u : units) all(u.fresh);
    } else {
        waits = false;
        if constexpr (A::reading) {                             // what the war had that this one is read into
            const Hq none;
            for (Hq& h : hqs) h.leave = none.leave, h.wants = none.wants, h.asked = none.asked, h.since = none.since, h.due = none.due, h.cost = none.cost, h.near = none.near, h.nearAt = none.nearAt, h.said.clear();
            for (Unit& u : units) u.fresh = -1;
        }
    }
}

std::vector<uint8_t> Campaign::save() const {
    Writer w;
    w.out.insert(w.out.end(), kMagic, kMagic + 8);
    const_cast<Campaign*>(this)->visit(w);                      // a Writer changes nothing
    uint64_t check = sum(w.out.data(), w.out.size());
    w.number(check);
    return std::move(w.out);
}

// A file can be whole and still not belong to this map or these orders of battle.
bool Campaign::sound() const {
    const auto size = int32_t(ground->size());
    auto cell = [&](int32_t v) { return v >= -1 && v < size; };
    auto on = [&](int32_t v) { return v >= 0 && v < size; };
    auto cells = [&](const std::vector<int32_t>& v) { return std::all_of(v.begin(), v.end(), on); };
    auto staff = [&](int32_t v) { return v >= -1 && v < int32_t(hqs.size()); };
    auto option = [&](const Hq::Option& o) { bool k = cell(o.objective) && o.plan < Hq::kPlans; for (auto& a : o.arrows) k &= staff(a.hq) && cell(a.from) && cell(a.to); return k; };
    if (!designsFit()) return false;
    bool ok = nations.size() == kNations && known.size() == kNations && stock.size() == ground->cities.size() && zones_.size() == size_t((ground->w / kZone + 1) * (ground->h / kZone + 1)) && player < kNations;
    for (auto& u : units) {
        ok &= u.type >= 0 && size_t(u.type) < types.size() && staff(u.hq) && u.nation < kNations && on(u.cell) && cell(u.next) && cell(u.target) && cell(u.assault) && cell(u.nextTarget) && cell(u.post) && cell(u.stand) && staff(u.origin) && cells(u.path);
        ok &= u.state <= State::Disbanded && u.mission <= Mission::Refuge && u.nextMission <= Mission::Refuge && u.train <= Rail::Unloading && u.was <= State::Disbanded && u.men >= 0 && u.start >= 0 && cell(u.camp) && u.peace >= 0 && cell(u.endCell) && u.facing >= 0 && u.facing < 8;
    }
    for (auto& u : units) ok &= cell(u.district) && cell(u.bound);
    for (auto& u : units) ok &= cell(u.nosed) && u.spent >= 0 && u.spent <= 1000 && u.lay >= 0 && u.weary >= 0 && u.weary <= 1000 && u.away >= 0 && u.away <= 1000 && u.nose >= 0 && u.nose <= 1000;
    for (auto& h : hqs) ok &= cell(h.thin) && cell(h.chance) && h.duty < Duty::kDuties && h.wish < Hq::kWishes;
    for (size_t i = 0; i < earth.size(); ++i) ok &= on(earth[i].cell) && earth[i].nation < kNations && earth[i].made >= 0 && earth[i].made <= 1000 && (!i || earth[i - 1].cell < earth[i].cell);
    for (auto& f : forays) ok &= f.unit >= 0 && size_t(f.unit) < units.size() && on(f.cell);
    for (auto& d : drilled) ok &= d.unit >= 0 && size_t(d.unit) < units.size();
    for (auto& e : exercises) { ok &= on(e.cell) && !e.units.empty() && e.units.size() == e.skill.size(); for (int32_t i : e.units) ok &= i >= 0 && size_t(i) < units.size(); }
    for (auto& k : covers) ok &= k.nation > 0 && k.nation < kNations && k.size >= 0;
    for (auto& u : units) for (auto& p : u.been) ok &= p.kind <= Post::Garrison && p.facing >= 0 && p.facing < 8 && p.slots > 0 && p.slot < p.slots && p.shut < 2 && on(p.cell) && cell(p.next);
    for (size_t i = 0; i < hqs.size(); ++i) {
        const Hq& h = hqs[i];
        ok &= cell(h.beside) && h.nation < kNations && staff(h.parent) && h.parent != int(i) && cell(h.cell) && cell(h.objective) && h.leg >= 0 && size_t(h.leg) <= h.legs.size() && h.stance < Stance::kStances && h.ownStance < Stance::kStances && h.plan < Hq::kPlans && h.leave < Hq::kLeaves && h.wants < Hq::kWants && h.ended < Hq::kEnds && h.phase < Hq::kPhases && (!h.phase || (h.runs && h.running.stance == Stance::Attack && on(h.running.objective)));
        for (auto* l : {&h.legs, &h.ownLegs}) for (auto& k : *l) ok &= on(k.cell) && cell(k.end);
        ok &= option(h.chosen) && h.bled >= 0;
        ok &= h.was == Hq::kNever || (staff(h.was) && h.was != int(i));
        ok &= !h.prepared || (h.plan_.stance == Stance::Attack && on(h.plan_.objective));
        for (const Directive* d : {&h.order, &h.running, &h.plan_}) ok &= cell(d->objective) && cells(d->axis) && cells(d->line) && cells(d->left) && cells(d->right) && cells(d->after) && cell(d->from) && cell(d->to) && d->price < Directive::kPrices && d->stance < Stance::kStances;
        int above = 0;                                          // no circle of staffs above one another
        for (int k = h.parent; k >= 0 && k < int(hqs.size()) && above < 9; k = hqs[size_t(k)].parent) ++above;
        ok &= above < 9;
        for (auto& o : h.options) ok &= option(o);
    }
    for (auto& k : known) { ok &= k.empty() || k.size() == units.size(); for (auto& q : k) ok &= cell(q.cell) && q.heading < 8; }
    for (auto& t : troops) ok &= t.type >= 0 && size_t(t.type) < troopTypes.size() && staff(t.hq) && t.nation < kNations && t.with >= -1 && t.with < int(units.size()) && cell(t.cell) && t.men >= 0 && t.guns >= 0 && t.tanks >= 0;
    for (auto& w : wings) ok &= on(w.cell) && w.zone >= -1 && w.zone < int(zones_.size()) && w.nation < kNations && w.planes >= 0 && w.ready >= 0 && w.ready <= w.planes && w.role <= Role::Transport && w.air >= -1 && w.air < int(airHqs.size());
    for (auto& q : airHqs) ok &= q.nation < kNations && q.parent >= -1 && q.parent < int(airHqs.size()) && q.order.what < Sortie::kSorties && q.order.reach >= 0 && q.order.keep >= 0 && q.order.keep <= 100 && q.order.hq >= -1 && q.order.hq < int(hqs.size()) && cell(q.order.cell);
    for (auto& s : bombings) ok &= on(s.cell) && s.by < kNations && s.on < kNations && s.dead >= 0;
    for (auto& m : airMoves) ok &= m.wing >= 0 && size_t(m.wing) < wings.size() && on(m.cell);
    for (auto& t : timeline) ok &= t.nation < kNations && t.against < kNations && t.what <= Turn::Peace;
    for (auto& e : events) ok &= cell(e.cell) && e.nation < kNations && e.other < kNations;
    if (sea) {
        for (auto& v : sea.voyages) ok &= v.what.cargo >= 0 && size_t(v.what.cargo) < units.size() && units[size_t(v.what.cargo)].nation == v.what.nation;
        for (auto& l : sea.landed) ok &= l.cargo >= 0 && size_t(l.cargo) < units.size();
    }
    for (auto* pairs : {&voyageTo_, &waits_}) for (auto& [u, c] : *pairs) ok &= u >= 0 && size_t(u) < units.size() && on(c) && ground->land[size_t(c)];
    for (int32_t u : crossed_) ok &= u >= 0 && size_t(u) < units.size();
    ok &= holders.empty() || holders.size() == 256;
    for (uint8_t h : holders) ok &= h < kNations || h == kAsBegun;
    for (auto& h : handovers) ok &= h.from < kNations && h.to < kNations && h.army <= Terms::Joins && !holders.empty();
    for (auto& g : guests) ok &= g.a < kNations && g.b < kNations;
    ok &= cell(counsel.cell);
    for (auto& m : counsel.moves) { ok &= staff(m.hq) && on(m.to) && !m.units.empty(); for (int32_t i : m.units) ok &= i >= 0 && size_t(i) < units.size(); }
    for (auto& r : resolves) ok &= r.nation > 0 && r.nation < kNations && r.foe < kNations && cell(r.place) && cell(r.goal) && r.row >= -1 && cabinets && (r.row < 0 || size_t(r.row) < cabinets.data->acts.size());
    for (auto& p : appeals) ok &= p.ally > 0 && p.ally < kNations;
    for (size_t i = 0; i < ledger.size(); ++i) {
        const Book& b = ledger[i];
        ok &= b.nation > 0 && b.nation < kNations && (!i || ledger[i - 1].nation < b.nation) && b.unit > 0 && !b.theatres.empty() && b.theatres[0].id == 0 && b.theatres[0].kind == command::Kind::Home;
        for (auto& t : b.theatres) { ok &= t.id >= 0 && t.id <= b.ids && t.kind < command::Kind::kKinds && t.line.task < command::Task::kTasks && t.foe < kNations && !t.cells.empty() && cells(t.cells); }
        for (auto& c : b.cans) ok &= c.foe >= 0 && c.foe < states::kPowers;
    }
    for (auto* l : {&rested, &spoken}) for (auto& r : *l) ok &= r.nation < kNations && r.foe < kNations;
    ok &= haunts.empty() || haunts.size() == kNations;
    for (auto& l : haunts) for (auto& h : l) ok &= on(h.cell) && h.weight > 0;
    auto two = [](uint8_t a, uint8_t b) { return a > 0 && a < kNations && b > 0 && b < kNations; };
    for (auto& l : letters) ok &= two(l.by, 1) && l.unit >= 0 && size_t(l.unit) < units.size() && cell(l.r.cell) && l.r.heading < 8;
    for (auto& q : agents) ok &= two(q.by, q.of) && q.state <= Agent::Home && cell(q.cell) && q.name >= 0;
    for (auto& q : keys) ok &= two(q.by, q.of) && q.use >= 0 && q.use <= 2;
    for (auto& q : ruses) { ok &= two(q.by, q.on) && q.way <= Ruse::Hearsay && on(q.cell) && cell(q.hides) && q.units.size() == q.places.size() && cells(q.places); for (int32_t i : q.units) ok &= i >= 0 && size_t(i) < units.size(); }
    for (auto& q : massings) ok &= two(q.by, q.of);
    for (auto& q : flights) ok &= two(q.by, 1) && on(q.cell);
    for (auto& q : envoys) ok &= two(q.by, q.of);
    for (auto& q : truths) ok &= q.of < kNations;
    for (auto& f : overseas) {
        ok &= f.nation > 0 && f.nation < kNations && f.host > 0 && f.host < kNations && staff(f.hq) && cell(f.from) && cell(f.to) && cell(f.place) && cell(f.quay) && f.why < Overseas::kWhys && f.told < Overseas::kWhys && f.plea < Overseas::kPleas && cell(f.first) && cell(f.last) && cell(f.goal);
        ok &= f.lands.size() == f.bound.size() && f.given.size() == f.bound.size();
        for (int32_t i : f.bound) ok &= i >= 0 && size_t(i) < units.size();
    }
    for (auto& w : wishes) ok &= w.nation < kNations && on(w.place);
    for (auto& l : landings) {
        ok &= l.phase < Landing::kPhases && l.end < Landing::kEnds && l.nation > 0 && l.nation < kNations && l.foe < kNations && on(l.place) && cell(l.port) && staff(l.hq) && !l.parts.empty();
        for (auto& p : l.parts) ok &= p.is < Landing::Part::kIs && p.unit >= 0 && size_t(p.unit) < units.size() && cell(p.beach) && staff(p.was);
    }
    for (auto& d : deployments) {
        ok &= d.nation < kNations && !d.hqs.empty() && d.hqs.size() == d.place.size();
        for (int32_t h : d.hqs) ok &= h >= 0 && size_t(h) < hqs.size();
        for (int32_t c : d.place) ok &= on(c);
    }
    for (auto& k : claims) ok &= cell(k.cell) && k.nation < kNations;
    for (size_t i = 0; i < bridges.size(); ++i) ok &= on(bridges[i].cell) && bridges[i].state < Bridge::kStates && bridges[i].nation < kNations && bridges[i].mender < kNations && bridges[i].length >= 0 && (!i || bridges[i - 1].id < bridges[i].id);
    for (size_t i = 0; i < worn.size(); ++i) ok &= worn[i].state < Worn::kStates && worn[i].stands > 0 && worn[i].stands <= 5000 && worn[i].wire >= 0 && worn[i].wire <= 1000 && worn[i].mines >= 0 && worn[i].mines <= 1000 && (!i || worn[i - 1].id < worn[i].id);
    for (size_t i = 0; i < shelled.size(); ++i) {
        const auto& t = *shelled[i].spots;
        ok &= on(shelled[i].cell) && (!i || shelled[i - 1].cell < shelled[i].cell);
        for (size_t k = 0; k < t.size(); ++k) ok &= t[k].at < Shelled::kSide * Shelled::kSide && (!k || t[k - 1].at < t[k].at);
    }
    for (uint8_t o : owner) ok &= o < kNations;
    for (int16_t t : trains) ok &= t >= 0;
    for (auto& z : zones_) ok &= z.control >= -1 && z.control < kSides;
    return ok;
}

bool Campaign::load(const std::vector<uint8_t>& b) {
    unfit.clear();
    if (!ground || b.size() < 16 || !ours(b.data())) return false;
    uint64_t check;
    std::memcpy(&check, b.data() + b.size() - 8, 8);
    if (check != sum(b.data(), b.size() - 8)) return false;     // damaged on the way
    Campaign c = *this;                                         // a file that does not fit leaves this one as it was
    Reader r{b.data() + 8, b.data() + b.size() - 8};
    c.visit(r);
    if (!r.ok && atlas) {                                       // saved with the other chart awake, and here it sleeps, or the other way round: the file has the squares of the one or of both
        c = *this, c.fitTo(awake() ? europe : atlas), r = Reader{b.data() + 8, b.data() + b.size() - 8};
        c.visit(r);
    }
    if (!r.ok || r.p != r.end || !c.sound()) {                  // for whoever has to find out why
        fprintf(stderr, "this war does not fit: %s; %zu units, %zu stores for %zu towns, %zu zones for %d x %d squares\n", !r.ok ? "a part cannot be read" : r.p != r.end ? "something is left over" : "something in it is not on this map or in these armies", c.units.size(),
                c.stock.size(), ground->cities.size(), c.zones_.size(), ground->w, ground->h);
        unfit = c.unfit;
        return false;
    }
    for (auto& f : c.fear_) f.clear();                          // forget what was worked out for the other state
    for (auto& f : c.dread_) f.clear();
    for (auto& s : c.seen_) s.clear();
    for (auto& t : c.threat_) t.clear();
    *this = std::move(c);
    if (awake()) commands(true);
    forts_.clear(), raiseWorks(), rights(), given(), skies_.reset(), monthsSet_ = false, weather(), rebuild(), believe(), outfit();
    if (cabinets) cabinets.states.renew(view());
    eras();
    if (reports) rims();
    return true;
}

uint64_t Campaign::hash() const {
    auto b = save();
    return sum(b.data(), b.size());
}
}  // namespace campaign
