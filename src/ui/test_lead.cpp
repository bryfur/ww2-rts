// "Lead it?": how often one is called, and whether they do meet. Whole wars by the theatre's rules; what is foreseen comes from marches and reports alone.
//   test_lead [--runs N] [--days D] [--log] [--led SEEDS]
#include "foresee.hpp"
#include "campaign/war.hpp"
#include "map/world.hpp"
#include "scenario/hand.hpp"
#include "sim/decided.hpp"
#include "scenario/meter.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace campaign;

// The same fight a dozen times left to its staff, and a dozen times led by a plain man at the table: does his hand matter? Seven hours of each, the other side under its staff both times.
struct Fare { int held = 0, runs = 0, begun = 0, decided = 0; double own = 0, his = 0, first = 0, worth = 0, from = 0, to = 0; };
static void fare(const sim::Battle& start, int hq, int seeds, int led, Fare& sum) {         // led: 0 not, 1 by the plain man, 2 only that he throws everybody in when it is laid before him, twice at most, 3 the same at the second place, where there is one
    for (int k = 0; k < seeds; ++k) {
        sim::Battle b = start;
        b.seed = uint64_t(k) * 7919 + 17;
        scenario::Hand hand;
        scenario::Meter meter;
        const auto& h = b.headquarters[size_t(hq)];
        int thrown = 0, last = -1000;
        if (led == 1) hand.begin(b, hq);
        for (int t = 0; t < 420; ++t) {
            if (led == 1) hand.play(b);
            if (led >= 2 && thrown < 2 && b.tick - last > 150) {
                int32_t at[2], beside[2];
                if (const auto o = b.everybody(hq, 0, at); int(o.tasks.size()) >= (h.mission == sim::Mission::Attack ? 3 : 1)) {
                    if (led == 3 && !b.everybody(hq, 1, beside).tasks.empty()) at[0] = beside[0], at[1] = beside[1];
                    thrown += !b.throwIn(hq, at[0], at[1]).empty(), last = b.tick;
                }
            }
            b.step(), meter.watch(b);
        }
        if (!k && std::getenv("WW2_EVENTS")) for (auto& e : b.events) printf("         %s %02d:%02d %s (%.1f km from the place)\n", led ? "led  " : "staff", e.tick / 60 % 24, e.tick % 60, e.text.c_str(), e.x || e.y ? std::hypot(e.x - h.goalX, e.y - h.goalY) / 1000.0 : -1.0);
        int ours = 0, theirs = 0;
        auto nearest = [&](const sim::Battle& z) { std::vector<double> d; for (auto& c : z.companies) if (c.side == h.side && scenario::Hand::fights(c) && sim::types[c.type].branch != sim::Branch::Artillery) d.push_back(std::hypot(c.x / 10.0 - h.goalX, c.y / 10.0 - h.goalY)); std::sort(d.begin(), d.end()); return d.empty() ? 0 : d[std::min<size_t>(5, d.size() - 1)] / 1000; };
        sum.worth += b.worth(h, start), sum.from += nearest(start), sum.to += nearest(b);
        for (size_t i = 0; i < b.companies.size(); ++i) {
            const auto &c = b.companies[i], &o = start.companies[i];
            (c.side == h.side ? sum.own : sum.his) += o.men - c.men;
            if (scenario::Hand::fights(c) && std::hypot(c.x / 10.0 - h.goalX, c.y / 10.0 - h.goalY) < 1200) ++(c.side == h.side ? ours : theirs);
        }
        if (k < 4) { const bool won = ours >= 2 && ours > 2 * theirs; const auto d = sim::decided(b, h.side, won); printf("         %s, %s: %d of ours, %d of theirs, tanks %d and %d. %s\n", led >= 2 ? "thrown in" : led ? "led" : "staff", won ? "ours" : "theirs", d.ours, d.theirs, d.tanks, d.theirTanks, d.say.c_str()); }
        ++sum.runs, sum.held += ours >= 2 && ours > 2 * theirs, sum.begun += meter.first >= 0, sum.decided += meter.decided >= 0 && meter.decided - start.tick < 300;
        if (meter.first >= 0) sum.first += meter.first - start.tick;
    }
}

int main(int n, char** a) {
    int runs = 1, days = 8, faults = 0, led = 0;
    bool log = false;
    for (int i = 1; i < n; ++i) if (!std::strcmp(a[i], "--runs") && i + 1 < n) runs = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--days") && i + 1 < n) days = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--led") && i + 1 < n) led = std::atoi(a[++i]); else log |= !std::strcmp(a[i], "--log");
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    const auto base = readGround(world, error);
    const Files files = findFiles(a[0]);
    if (!base) return printf("%s\n", error.c_str()), 1;
    for (const char* country : {"Germany", "Poland"}) {
        int calls = 0, empty = 0, foreseen = 0, decided = 0, taken = 0, shots = 0, attacks = 0, quarter = 0;
        double shot = 0, attack = 0, lost = 0;
        for (int run = 0; run < runs; ++run) {
            auto war = battlefield::begin(world, files, *base, {"", country, uint64_t(run + 1), false}, nullptr, error);
            if (!war) { printf("BAD  %s: %s\n", country, error.c_str()), ++faults; break; }
            Campaign& c = *war->campaign;
            int last = c.start - 24;
            std::vector<int32_t> was;
            while (c.since() < days * 24) {
                c.step(), war->fights->hour(c);
                std::unordered_map<int, Sighting> seen;
                for (auto& k : c.sightings(c.player)) seen[k.unit] = k;
                auto all = ui::foresee(c, c.player, seen, was);
                ui::dropIdle(all, c, c.player);
                was.clear();
                for (auto& u : c.units) was.push_back(u.assault);
                foreseen += !all.empty();
                for (auto& m : all) if (!seen.count(m.foe) || seen[m.foe].peacetime || c.units[size_t(m.unit)].nation != c.player) printf("BAD  a slip about somebody it cannot know\n"), ++faults;
                const auto* m = ui::worthACall(all, c.hour, last, 40);
                if (!m) continue;
                ++calls, last = c.hour;
                if (log) printf("     %s day %d, %02d:00: %s %s %s, worth %.1f%s\n", country, c.since() / 24 + 1, c.hour % 24, c.units[size_t(m->unit)].name.c_str(), m->attacked ? "is attacked at" : "attacks at", c.place(m->cell).c_str(), m->worth, seen[m->foe].known ? "" : ", kind unknown");
                // What he would see if he went: ten hours of it, led by nobody but the staffs, and given back.
                const int from = c.hour * 60, id = war->fights->lead(c, m->unit, from);
                auto* f = war->fights->find(id);
                if (!f) { ++empty; if (log) printf("       no battle came of it\n"); continue; }
                if (led) {
                    int hq = -1;
                    for (auto& q : f->tie.shares) if (q.unit == m->unit && q.troop < 0) hq = q.hq;
                    if (hq >= 0) {
                        Fare left, own, in, beside;
                        fare(*f->battle, hq, led, 0, left), fare(*f->battle, hq, led, 1, own), fare(*f->battle, hq, led, 2, in), fare(*f->battle, hq, led, 3, beside);
                        for (const Fare* q : {&left, &own, &in, &beside}) printf("       %s: place ours in %d of %d, the foremost %.1f km off at first and %.1f at last, worth %.0f; %.0f men lost, the others %.0f; an attack fired in %d, after %.0f min; decided within five hours in %d\n", q == &left ? "left to the staff" : q == &own ? "led by a player  " : q == &in ? "all thrown in    " : "all, beside him  ", q->held, q->runs, q->from / q->runs, q->to / q->runs, q->worth / q->runs, q->own / q->runs, q->his / q->runs, q->begun, q->first / std::max(1, q->begun), q->decided);
                    }
                }
                int first = -1, goes = -1;
                const int size = int(f->battle->companies.size()), men = c.units[size_t(m->unit)].men;
                for (int h = 0; h < 10 && (f = war->fights->find(id)); ++h) {
                    for (int t = c.hour * 60 + 1; t <= c.hour * 60 + 60; ++t) {
                        war->fights->until(t, 8);
                        const auto& b = *f->battle;
                        for (auto& q : b.companies) if (first < 0 && q.fired) first = t - from;
                        for (auto& q : b.battalions) for (auto& k : q.plan) if (k.mission == sim::Mission::Attack && k.start <= t && goes < 0) goes = t - from;
                    }
                    c.step(), war->fights->hour(c);
                    was.clear();
                    for (auto& u : c.units) was.push_back(u.assault);
                }
                const bool settled = !war->fights->find(id);    // before he gave it back
                war->fights->give(c, id);
                decided += settled, taken += m->attacked != bool(c.friends(c.player, c.owner[size_t(m->cell)]));
                const int less = men - c.units[size_t(m->unit)].men;
                if (first >= 0) ++shots, shot += first, quarter += first <= 60;
                if (goes >= 0) ++attacks, attack += goes;
                lost += less;
                if (log) printf("       %d companies; %s after %d hours, the place is %s; first shot after %d min, first attack after %d min; %d of %d men lost\n", size, settled ? "over" : "given back", c.hour - from / 60, c.friends(c.player, c.owner[size_t(m->cell)]) ? "ours" : "theirs", first, goes, less, men);
            }
        }
        const int n_ = std::max(1, calls);
        printf("%-13s %.1f calls in %d days; %d came to nothing; a shot in %d, after %.0f min on the average, within the hour in %d; an attack in %d, after %.0f min; %.0f men lost; settled by itself in %d, whoever attacked has the place in %d; something to choose from in %d of %d hours\n", country, double(calls) / runs, days, empty, shots, shot / std::max(1, shots), quarter, attacks,
            attack / std::max(1, attacks), lost / n_, decided, taken, foreseen, runs * days * 24);
        if (calls > runs * (days / 1.6 + 1)) printf("BAD  too many calls\n"), ++faults;
        if (empty) printf("BAD  he was called to where no battle opened\n"), ++faults;
        if (calls && attacks * 2 < calls) printf("BAD  one would be led to an empty field\n"), ++faults;
    }
    return printf("%d faults\n", faults), faults != 0;
}
