// Is it the same war as before? Prints a sum of all that happened, day by day, with every hour counted from the day the war's files begin: so that
// a change to the calendar, or to the order of fields, does not hide behind another hash. Compare the lines of two builds.
//   same [--seeds N] [--first SEED] [--days N] [--companies DAYS] [--mokra] [--threads N] [--mute] [--asleep]
//   mute: no government proposes anything to another; asleep: the powers beyond the chart do nothing
#include "campaign.hpp"
#include "battlefield.hpp"
#include "fights.hpp"
#include "scenario/mokra.hpp"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>
using namespace campaign;

namespace {
int midnight(const Campaign& c) { return c.midnight(); }
struct Sum {
    uint64_t h = 1469598103934665603ull;
    void byte(uint8_t b) { h = (h ^ b) * 1099511628211ull; }
    void put(int64_t v) { for (int i = 0; i < 8; ++i) byte(uint8_t(uint64_t(v) >> (i * 8))); }
    void text(const std::string& s) { put(int64_t(s.size())); for (char c : s) byte(uint8_t(c)); }
    template <class... T> void all(T... v) { (put(int64_t(v)), ...); }
};
void battle(Sum& s, const sim::Battle& b, int zero) {
    s.all(b.tick - zero, b.companies.size(), b.battalions.size());
    for (auto& c : b.companies) {
        s.all(c.x, c.y, c.men, c.start, c.cohesion, c.suppression, c.dug, c.captured, c.state, c.order, c.goalX, c.goalY, c.reserve, c.knownX, c.knownY, c.moving, c.held, c.knownTick < 0 ? -1 : c.knownTick - zero);
        for (auto a : c.ammo) s.put(a);
        for (auto a : c.arms) s.put(a);
    }
    for (auto& e : b.events) s.put(e.tick - zero), s.text(e.text);
    for (auto& n : b.battalions) { s.all(n.phase, n.task, n.plan.size(), n.since - (n.since ? zero : 0)); for (auto& t : n.plan) s.all(t.mission, t.x, t.y, t.start ? t.start - zero : 0, t.end ? t.end - zero : 0); }
    for (auto& q : b.headquarters) { s.all(q.goalX, q.goalY, q.rounds, q.decided < 0 ? -1 : q.decided - zero, std::max(0, q.look - b.tick), q.options.size()); for (auto& o : q.options) s.text(o.name); }
}
uint64_t of(const Campaign& c) {
    const int z = midnight(c);
    Sum s;
    s.all(c.hour - z, c.units.size(), c.version, c.sectors, c.pactHour < 0 ? -1 : c.pactHour - z);
    for (auto& u : c.units) {
        s.text(u.name);
        s.all(u.type, u.hq, u.nation, u.state, u.mission, u.train, u.held, u.home, u.cell, u.next, u.gone, u.target, u.assault, u.men, u.start, u.tanks, u.broken, u.guns, u.cohesion, u.supply, u.fatigue, u.dug, u.experience);
        s.all(u.wait, u.nextMission, u.nextTarget, u.nextIn, u.reason, u.facing, u.front, u.cut, u.siege, u.lost, u.ammo, u.fuel, u.formation, u.toll, u.endCell, u.endHour < 0 ? -1 : u.endHour - z, u.ready == Campaign::kNever ? -7 : std::max(0, u.ready - c.hour), std::max(0, u.detached - c.hour));
        for (auto x : u.path) s.put(x);
        for (auto& p : u.been) s.all(p.kind, p.facing, p.slot, p.slots, p.hour - z, p.cell, p.next, p.gone);
        for (auto& p : u.stood) s.all(p.number, p.x, p.y, p.men);
    }
    // What is on the chart: so the sum is that of a program that knew no other countries, as long as those do nothing to it.
    for (size_t i = 0; i < size_t(kFar); ++i) if (const Nation& n = c.nations[i]; true) s.all(n.foes.word(0), n.friends.word(0), n.dead, n.prisoners, n.interned, n.tanksLost, n.planesLost, n.scattered, n.start, n.rearLeft, n.fallen, n.warSince < 0 ? -1 : n.warSince - z);
    for (auto& h : c.hqs) { s.all(h.stance, h.leg, h.plan, h.objective, h.score, h.held, h.orderIn, std::max(0, h.until - c.hour), h.options.size()); for (auto& o : h.options) s.text(o.name), s.all(o.objective, o.score, o.chance, o.days); }
    for (auto& u : c.units) s.all(u.wave, u.dismissed ? u.dismissed - z : 0, u.camp, u.peace);
    for (auto& w : c.wings) s.all(w.planes, w.air, w.ready, w.cell, w.zone, w.sortie, w.quality);
    for (auto& q : c.airHqs) s.all(q.held, q.order.what, q.order.hq, q.order.cell);
    for (auto& m : c.airMoves) s.all(m.hour - z, m.wing, m.cell, m.done);
    for (auto x : c.holders) s.put(x);
    for (auto& h : c.handovers) s.all(h.hour - z, h.area, h.from, h.to, h.army);
    for (auto& g : c.guests) s.all(g.until - z, g.a, g.b);
    for (auto& d : c.deployments) { s.all(d.hour < 0 ? -1 : d.hour - z, d.nation, d.against.word(0)); for (auto x : d.hqs) s.put(x); for (auto x : d.place) s.put(x); }
    for (auto& k : c.claims) s.all(k.cell, k.nation, k.hours);
    for (auto x : c.changed) s.put(x);
    for (auto x : c.joined) s.put(x);
    for (auto& [k, v] : c.left) s.text(k), s.put(v - (k.rfind("forming ", 0) ? 0 : z));
    for (auto& t : c.troops) s.all(t.men, t.guns, t.tanks, t.with, t.cell, std::max(0, t.there - c.hour));
    for (auto& t : c.timeline) if (t.nation < kFar && t.against < kFar) s.all(t.hour - z, t.nation, t.what, t.against, t.done), s.text(t.text);
    for (auto& e : c.events) if (e.nation < kFar && e.other < kFar) s.all(e.hour - z, e.cell, e.what, e.nation, e.other, e.weight, e.unit, e.hq), s.text(e.text);
    for (auto& t : c.tolls) s.all(t.day - z / 24, t.nation, t.dead, t.prisoners, t.tanks, t.planes);
    for (auto x : c.owner) s.byte(x);
    for (auto x : c.track) s.byte(x);
    for (auto x : c.flow) s.byte(x);
    for (auto x : c.trains) s.put(x);
    for (auto x : c.haul) s.put(x);
    for (auto x : c.stock) s.put(x);
    for (auto& k : c.known) for (auto& r : k) if (r.cell >= 0) s.all(r.cell, r.hour - z, r.power, r.men, r.heading, r.flags);
    if (c.home) {
        auto& e = c.home.economy;
        auto month = [&](nation::Month m) { m.month -= nation::monthOf(z / 24); auto* p = reinterpret_cast<const uint8_t*>(&m); for (size_t i = 0; i < sizeof m; ++i) s.byte(p[i]); };
        s.put(int64_t(e.months().size()));
        for (auto& m : e.months()) month(m);
        month(e.now());
        for (int m = 0; m < nation::kMats; ++m) s.put(e.stock(nation::Mat(m)));
        for (size_t d = 0; d < e.data->designs.size(); ++d) s.all(e.depot(int(d)), e.fielded(int(d)), e.due(int(d)));
        for (auto& f : e.formations()) s.all(f.type, f.number, f.pattern, f.stage, f.trained, f.men, f.quality, std::max(f.since, z / 24) - z / 24);
        for (auto& d : c.home.depot) { for (auto x : d.shells) s.put(x); s.all(d.fuel, d.avgas, d.men, d.usedShells, d.usedFuel, d.dayShells, d.dayFuel); }
        for (auto& r : e.report(e.now())) s.text(r);
    }
    return s.h;
}
}  // namespace

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    int seeds = 4, first = 1, days = 40, companies = 0, threads = 4;
    bool mokra = false, mute = false, asleep = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return i + 1 < argc ? std::atoi(argv[++i]) : 0; };
        if (a == "--seeds") seeds = value(); else if (a == "--first") first = value(); else if (a == "--days") days = value();
        else if (a == "--companies") companies = value(); else if (a == "--threads") threads = std::max(1, value()); else if (a == "--mokra") mokra = true; else if (a == "--mute") mute = true; else if (a == "--asleep") asleep = true;
        else return fprintf(stderr, "same [--seeds N] [--first SEED] [--days N] [--companies DAYS] [--mokra] [--threads N]\n"), 2;
    }
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    if (!ground || !readStart(files, world, ground, start, error, notes) || !battlefield::readLayout(files.oob, start, layout, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    const int z = midnight(start);
    for (auto& n : notes) printf("note: %s\n", n.c_str());
    if (mokra) for (int s = 0; s < seeds; ++s) {
        sim::Battle b;
        scenario::Scene scene;
        scenario::Options o;
        o.germanStaff = o.polishStaff = s & 1, o.day = start.start / 24;
        if (!scenario::mokra(world, b, scene, o)) return 1;
        b.seed = uint64_t(first + s);
        const int zero = b.tick - scenario::kStart;
        while (b.tick - zero < scenario::kEnd) { b.step(); if ((b.tick - zero) % 120 == 0) { Sum q; battle(q, b, zero); printf("mokra %d minute %d %016llx\n", first + s, b.tick - zero, static_cast<unsigned long long>(q.h)); } }
    }
    std::vector<std::vector<std::string>> out(static_cast<size_t>(seeds));
    std::atomic<int> next{0};
    std::vector<std::thread> crew;
    for (int t = 0; t < threads; ++t) crew.emplace_back([&] {
        for (int s; (s = next++) < seeds;) {
            Campaign c = start;
            c.seed = uint64_t(first + s), c.cabinets.states.mute = mute, c.asleep = asleep;
            char line[200];
            for (int d = 0; d <= days; ++d) {
                if (d) while (c.hour - z < d * 24) c.step();
                const auto& g = c.nations[c.player];
                snprintf(line, sizeof line, "war %d day %d %016llx  dead %d prisoners %d tanks %d events %zu", first + s, d, static_cast<unsigned long long>(of(c)), g.dead, g.prisoners, g.tanksLost, size_t(std::count_if(c.events.begin(), c.events.end(), [](auto& e) { return e.nation < kFar && e.other < kFar; })));
                out[size_t(s)].push_back(line);
            }
        }
    });
    for (auto& t : crew) t.join();
    for (auto& o : out) for (auto& l : o) puts(l.c_str());
    if (companies) {
        Campaign c = start;
        c.seed = uint64_t(first), c.companies = true, c.cabinets.states.mute = mute;
        battlefield::Fights fights(world, layout);
        fights.threads = threads;
        while (c.hour - z < companies * 24) {
            c.step(), fights.until(c.hour * 60, threads), fights.hour(c);
            if (c.hour % 6) continue;
            Sum s;
            s.put(int64_t(of(c)));
            for (auto& f : fights.list) s.all(f.id, f.cell, f.members.size(), f.shot - z * 60), s.text(f.name), battle(s, *f.battle, z * 60);
            printf("companies %d hour %d %016llx  %zu battles\n", first, c.hour - z, static_cast<unsigned long long>(s.h), fights.list.size()), fflush(stdout);
        }
    }
}
