// The whole state to bytes and back. One list of fields serves for writing and reading, so they cannot drift apart.
#include "campaign.hpp"
#include <cstring>
#include <type_traits>

namespace campaign {
namespace {
constexpr char kMagic[8] = {'W', 'W', '2', 'C', 'A', 'M', 'P', '2'};

struct Writer {
    std::vector<uint8_t> out;
    static constexpr bool reading = false;
    bool ok = true;
    template <class T> void number(T& v) { static_assert(std::is_trivially_copyable_v<T>); auto* p = reinterpret_cast<const uint8_t*>(&v); out.insert(out.end(), p, p + sizeof v); }
    void text(std::string& s) { auto n = uint32_t(s.size()); number(n), out.insert(out.end(), s.begin(), s.end()); }
    // Big grids are mostly long runs of the same value.
    template <class T> void runs(std::vector<T>& v) {
        auto n = uint32_t(v.size());
        number(n);
        for (size_t i = 0; i < v.size();) { size_t j = i; while (j < v.size() && v[j] == v[i]) ++j; auto k = uint32_t(j - i); number(k), number(v[i]), i = j; }
    }
    template <class T, class F> void list(std::vector<T>& v, F each) { auto n = uint32_t(v.size()); number(n); for (auto& e : v) each(e); }
};
struct Reader {
    const uint8_t *p, *end;
    static constexpr bool reading = true;
    bool ok = true;
    template <class T> void number(T& v) { if (size_t(end - p) < sizeof v) { ok = false, v = T{}; return; } std::memcpy(&v, p, sizeof v), p += sizeof v; }
    void text(std::string& s) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } s.assign(reinterpret_cast<const char*>(p), n), p += n; }
    template <class T> void runs(std::vector<T>& v) {
        uint32_t n = 0;
        number(n);
        if (n != v.size()) { ok = false; return; }              // another map
        for (size_t i = 0; i < n && ok;) { uint32_t k = 0; T x{}; number(k), number(x); if (!k || k > n - i) { ok = false; return; } std::fill_n(v.begin() + ptrdiff_t(i), k, x), i += k; }
    }
    template <class T, class F> void list(std::vector<T>& v, F each) { uint32_t n = 0; number(n); if (n > size_t(end - p)) { ok = false; return; } v.resize(n); for (auto& e : v) each(e); }
};
}  // namespace

template <class A> void Campaign::visit(A& a) {
    auto all = [&](auto&... v) { (a.number(v), ...); };
    all(hour, version, seed);
    a.list(nations, [&](Nation& n) { a.text(n.name), all(n.skill, n.planHours, n.boldness, n.replace, n.foes, n.friends, n.warSince, n.dead, n.prisoners, n.interned, n.tanksLost, n.planesLost, n.start, n.fallen); });
    bool backed = bool(home);
    a.number(backed);
    if (backed != bool(home)) a.ok = false;                     // begun with an economy, or without one
    if (home && a.ok) {
        std::vector<uint8_t> bytes;
        if (!A::reading) bytes = home.economy.save();
        a.list(bytes, [&](uint8_t& b) { a.number(b); });
        if (A::reading && !home.economy.load(bytes, home.files->data)) a.ok = false;
        a.runs(home.taken);
        for (auto& d : home.depot) { for (auto& s : d.shells) a.number(s); all(d.fuel, d.avgas, d.men, d.usedShells, d.usedFuel, d.usedAvgas, d.dayShells, d.dayFuel, d.dayAvgas); }
        for (auto& p : home.planes) a.number(p);
        all(home.following, home.tanks, home.guns, home.countedTanks, home.countedPlanes, home.countedGuns, home.metres);
    }
    a.list(hqs, [&](Hq& h) {
        a.text(h.id), a.text(h.name), a.text(h.commander), all(h.nation, h.level, h.parent, h.stance, h.leg, h.cell, h.plan, h.objective, h.until, h.hold, h.score);
        a.list(h.legs, [&](Leg& l) { a.text(l.name), all(l.cell, l.end); });
    });
    a.list(units, [&](Unit& u) {
        a.text(u.id), a.text(u.name);
        all(u.type, u.hq, u.nation, u.state, u.mission, u.train, u.held, u.cell, u.next, u.gone, u.target, u.assault, u.ready, u.detached, u.men, u.start, u.tanks, u.broken, u.guns);
        all(u.cohesion, u.supply, u.fatigue, u.dug, u.experience, u.wait, u.facing, u.front, u.cut, u.lost, u.endCell, u.endHour, u.ammo, u.fuel, u.formation, u.toll);
        a.list(u.path, [&](int32_t& c) { a.number(c); });
    });
    a.list(wings, [&](Wing& w) { a.text(w.name), all(w.nation, w.role, w.planes, w.start, w.quality, w.reach, w.cell, w.zone, w.sortie); });
    a.list(timeline, [&](Turn& t) { all(t.hour, t.nation, t.what, t.against, t.done), a.text(t.text), a.text(t.condition), a.text(t.fallback); });
    a.list(events, [&](Event& e) { all(e.hour, e.cell), a.text(e.text); });
    a.runs(owner), a.runs(track), a.runs(trains), a.runs(flow), a.runs(haul), a.runs(stock);
    a.list(known, [&](std::vector<Report>& k) { a.list(k, [&](Report& r) { all(r.cell, r.hour, r.power); }); });
    a.list(zones_, [&](Zone& z) { for (auto& s : z.support) a.number(s); for (auto& h : z.harm) a.number(h); a.number(z.control); });
}

std::vector<uint8_t> Campaign::save() const {
    Writer w;
    w.out.insert(w.out.end(), kMagic, kMagic + 8);
    const_cast<Campaign*>(this)->visit(w);                      // a Writer changes nothing
    return std::move(w.out);
}

bool Campaign::load(const std::vector<uint8_t>& b) {
    if (!ground || b.size() < 8 || std::memcmp(b.data(), kMagic, 8)) return false;
    Campaign c = *this;                                         // a damaged file leaves this one as it was
    Reader r{b.data() + 8, b.data() + b.size()};
    c.visit(r);
    auto cell = [&](int32_t v) { return v >= -1 && v < int32_t(ground->size()); };
    bool ok = r.ok && r.p == r.end && c.nations.size() == kNations;
    for (auto& u : c.units) {
        ok &= size_t(u.type) < types.size() && u.hq >= -1 && u.hq < int(c.hqs.size()) && u.nation < kNations && u.cell >= 0 && cell(u.cell) && cell(u.next) && cell(u.target) && cell(u.assault);
        for (int32_t p : u.path) ok &= p >= 0 && cell(p);
    }
    for (auto& h : c.hqs) ok &= h.nation < kNations && h.parent < int(c.hqs.size()) && cell(h.cell) && cell(h.objective);
    for (auto& k : c.known) { ok &= k.empty() || k.size() == c.units.size(); for (auto& q : k) ok &= cell(q.cell); }
    ok &= c.known.size() == kNations && c.zones_.size() == zones_.size();
    if (!ok) return false;
    for (auto& f : c.fear_) f.clear();                          // forget what was worked out for the other state
    for (auto& s : c.seen_) s.clear();
    *this = std::move(c);
    index(), believe();
    return true;
}

uint64_t Campaign::hash() const {
    uint64_t h = 1469598103934665603ull;
    for (uint8_t b : save()) h = (h ^ b) * 1099511628211ull;
    return h;
}
}  // namespace campaign
