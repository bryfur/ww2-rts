// The state to bytes and back; one list of fields serves for both.
#include "navy.hpp"
#include <cstring>
#include <type_traits>

namespace navy {
namespace {
constexpr char kMagic[8] = {'W', 'W', '2', 'N', 'A', 'V', 'Y', '5'};
struct Writer {
    std::vector<uint8_t> out;
    static constexpr bool reading = false;
    bool ok = true;
    template <int N, class T> void number(Set<N, T>& s) { visitSet(*this, s); }
    template <class T> void number(T& v) { static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>); auto* p = reinterpret_cast<const uint8_t*>(&v); out.insert(out.end(), p, p + sizeof v); }
    void text(std::string& s) { auto n = uint32_t(s.size()); number(n), out.insert(out.end(), s.begin(), s.end()); }
    template <class T, class F> void list(std::vector<T>& v, F each) { auto n = uint32_t(v.size()); number(n); for (auto& e : v) each(e); }
};
struct Reader {
    const uint8_t *p, *end;
    static constexpr bool reading = true;
    bool ok = true;
    template <int N, class T> void number(Set<N, T>& s) { visitSet(*this, s); }
    template <class T> void number(T& v) { if (size_t(end - p) < sizeof v) { ok = false, v = T{}; return; } std::memcpy(&v, p, sizeof v), p += sizeof v; }
    void text(std::string& s) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } s.assign(reinterpret_cast<const char*>(p), n), p += n; }
    template <class T, class F> void list(std::vector<T>& v, F each) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } v.resize(n); for (auto& e : v) each(e); }
};
uint64_t sum(const uint8_t* p, size_t n) { uint64_t h = 1469598103934665603ull; for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull; return h; }
}  // namespace

template <class A> void Navy::visit(A& a) {
    auto all = [&](auto&... v) { (a.number(v), ...); };
    auto point = [&](Point& p) { all(p.x, p.y); };
    auto task = [&](Task& t) { all(t.order), point(t.at), all(t.reach, t.port, t.squadron, t.from, t.until); };
    auto ship = [&](Ship& s) {
        a.text(s.id), a.text(s.name), a.text(s.fate), point(s.end);
        all(s.type, s.look, s.nation, s.kind, s.state, s.cause, s.tons, s.due, s.squadron, s.home, s.berth, s.hull, s.engine, s.guns, s.flood, s.burns, s.miles, s.shells, s.small, s.torpedoes, s.mines, s.charges, s.skill, s.dead, s.endHour, s.endSecond, s.shallow);
    };
    auto guns = [&](Guns& g) { all(g.number, g.calibre, g.range); };
    auto battery = [&](Battery& b) { a.text(b.name), a.text(b.unit), all(b.nation), point(b.at), guns(b.guns), all(b.left, b.shells, b.dug, b.given); };
    auto told = [&](News& n) { all(n.hour, n.second), point(n.at), all(n.nation, n.other, n.weight, n.secret, n.squadron, n.ship), a.text(n.text); };
    auto index = [&](int32_t& i) { a.number(i); };
    all(hour, seed_);
    a.list(ships, ship);
    a.list(squadrons, [&](Squadron& q) {
        a.text(q.name), all(q.nation, q.kind, q.home, q.port, q.station, q.back, q.nextIn, q.held, q.why, q.gone, q.sailed, q.rest, q.knots, q.war, q.seen), task(q.task), task(q.next);
        a.list(q.ships, index), a.list(q.path, point), a.list(q.limit, [&](uint8_t& v) { a.number(v); }), a.list(q.run, [&](Knot& k) { all(k.second, k.way); });
    });
    a.list(batteries, battery);
    a.list(mines, [&](Mines& m) { all(m.nation), point(m.a), point(m.b), all(m.magnetic, m.number, m.left, m.hour, m.known, m.drawn, m.sunk, m.found); });
    visitCountries(a, shy, [&](Nations& v) { a.number(v); });
    a.list(flights, [&](Flight& f) { a.text(f.name), all(f.nation), point(f.at), all(f.planes, f.reach, f.load); });
    visitCountries(a, known, [&](std::vector<Sight>& k) { a.list(k, [&](Sight& f) { all(f.hour), point(f.at), all(f.heading, f.ships, f.kind, f.flags); }); });
    a.list(atFirst, [&](uint8_t& v) { a.number(v); });
    a.list(traffic, [&](Traffic& t) { all(t.open, t.why, t.sunk, t.passed, t.convoys); });
    a.list(voyages, [&](Voyage& v) {
        all(v.leg, v.id, v.what.nation, v.what.cargo), a.text(v.what.name), point(v.what.from), point(v.what.to), all(v.what.men, v.what.tanks, v.what.shore, v.what.careful, v.from, v.to, v.sails, v.until, v.load, v.unload, v.ships, v.knots, v.sunk, v.seen, v.seenHour, v.lostMen, v.lostTanks, v.taken, v.home);
        a.list(v.way, point);
    });
    a.list(landed, [&](Landed& l) { all(l.cargo), point(l.at), all(l.lostMen, l.lostTanks, l.taken, l.shore, l.home, l.all); });
    all(voyage_, magnetic_);
    a.list(gone, [&](Gone& g) { all(g.route, g.number, g.hour, g.back); });
    a.list(losses, [&](Loss& l) { all(l.hour, l.nation, l.by, l.kind, l.tons, l.ship, l.cause); });
    auto salvo = [&](Salvo& v) { all(v.what, v.second, v.by, v.at), point(v.x), all(v.calibre, v.shots, v.hits, v.flight); };
    auto blow = [&](Blow& b) { all(b.what, b.second, b.ship), point(b.at); };
    a.list(salvoes, salvo), a.list(blows, blow), a.list(before.salvoes, salvo), a.list(before.blows, blow);
    a.list(clashes, [&](Clash& c) { all(c.from, c.until), point(c.at), a.list(c.squadrons, index), a.list(c.batteries, index), a.text(c.name); });
    a.list(falls, [&](Fall& f) { all(f.nation), point(f.at), all(f.calibre, f.shells, f.squadron, f.from, f.until); });
    a.list(coming, told), a.list(news, told);
    a.list(shot, [&](std::pair<int32_t, int16_t>& p) { all(p.first, p.second); });
    a.list(needs_, [&](std::vector<int32_t>& v) { a.list(v, index); });
    a.list(after_, [&](std::pair<int32_t, Ship>& p) { all(p.first), ship(p.second); });
    a.list(works_, [&](std::pair<int32_t, Battery>& p) { all(p.first), battery(p.second); });
}

std::vector<uint8_t> Navy::save() const {
    Writer w;
    w.out.insert(w.out.end(), kMagic, kMagic + 8);
    const_cast<Navy*>(this)->visit(w);                          // a Writer changes nothing
    uint64_t check = sum(w.out.data(), w.out.size());
    w.number(check);
    return std::move(w.out);
}
bool Navy::sound() const {
    const int n = int(ships.size()), m = int(squadrons.size()), p = int(book->ports.size());
    auto port = [&](int i) { return i >= -1 && i < p; };
    auto good = [&](const Ship& s) { return s.type >= 0 && size_t(s.type) < book->classes.size() + size_t(unread) && s.look >= -1 && s.look < int(book->models.size()) && s.nation < kNations && s.kind < Kind::kKinds && s.state <= State::Scuttled && s.squadron >= -1 && s.squadron < m && port(s.home); };
    bool ok = known.empty() || known.size() == size_t(kNations);
    for (auto& s : ships) ok &= good(s);
    for (auto& [i, s] : after_) ok &= i >= 0 && i < n && good(s);
    for (auto& [i, b] : works_) ok &= i >= 0 && size_t(i) < batteries.size() && b.nation < kNations;
    for (auto& q : squadrons) {
        ok &= q.nation < kNations && q.kind < Kind::kKinds && port(q.home) && port(q.port) && port(q.station) && q.path.size() == q.limit.size();
        for (auto* t : {&q.task, &q.next}) ok &= t->order < Order::kOrders && port(t->port) && t->squadron < m && (t->squadron >= -1 || (t->order == Order::Escort && (convoy(t->squadron).route < int(book->routes.size()) || convoy(t->squadron).route == kTroops)));
        for (int i : q.ships) ok &= i >= 0 && i < n;
    }
    for (auto* all : {&salvoes, &before.salvoes}) for (auto& v : *all) ok &= v.by < n && v.at < n && (v.by > -2 || size_t(-2 - v.by) < batteries.size()) && (v.at > -2 || size_t(-2 - v.at) < batteries.size());
    for (auto* all : {&blows, &before.blows}) for (auto& b : *all) ok &= b.ship < n;
    for (auto& k : known) ok &= k.size() <= squadrons.size();
    ok &= shy.empty() || shy.size() == size_t(kNations);
    for (auto& f : flights) ok &= f.nation < kNations;
    for (auto& v : voyages) ok &= v.leg < Voyage::kLegs && v.what.nation < kNations && v.what.cargo >= 0 && v.what.men >= 0 && v.what.tanks >= 0 && v.from >= 0 && port(v.from) && port(v.to) && (v.to >= 0 || v.what.shore) && v.ships > 0 && v.ships <= 40 && v.knots > 0 && v.load > 0 && v.unload > 0 && v.way.size() > 1;
    for (auto& l : landed) ok &= l.cargo >= 0;
    for (auto& k : needs_) ok &= k.size() == book->basins.size();
    ok &= traffic.size() == book->routes.size();
    return ok && (needs_.empty() || (needs_.size() >= size_t(kFar) && needs_.size() <= size_t(kNations)));
}
bool Navy::load(const std::vector<uint8_t>& b) {
    if (!book || b.size() < 16 || std::memcmp(b.data(), kMagic, 8)) return false;
    uint64_t check;
    std::memcpy(&check, b.data() + b.size() - 8, 8);
    if (check != sum(b.data(), b.size() - 8)) return false;
    Navy n = *this;                                             // a file that does not fit leaves this one as it was
    Reader r{b.data() + 8, b.data() + b.size() - 8};
    n.visit(r);
    if (!r.ok || r.p != r.end || !n.sound()) return false;
    for (auto& v : n.voyages) n.draw(v);
    *this = std::move(n);
    return true;
}
uint64_t Navy::hash() const { const auto b = save(); return sum(b.data(), b.size()); }
}  // namespace navy
