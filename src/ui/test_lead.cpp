// "Lead it?": how often one is called, and whether they do meet. Whole wars by the theatre's rules; what is foreseen comes from marches and reports alone.
//   test_lead [--runs N] [--days D] [--log]
#include "foresee.hpp"
#include "campaign/war.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace campaign;

int main(int n, char** a) {
    int runs = 1, days = 8, faults = 0;
    bool log = false;
    for (int i = 1; i < n; ++i) if (!std::strcmp(a[i], "--runs") && i + 1 < n) runs = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--days") && i + 1 < n) days = std::atoi(a[++i]); else log |= !std::strcmp(a[i], "--log");
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    const auto base = readGround(world, error);
    const Files files = findFiles(a[0]);
    if (!base) return printf("%s\n", error.c_str()), 1;
    for (const char* country : {"Germany", "Poland"}) {
        int calls = 0, empty = 0, foreseen = 0, shots = 0, attacks = 0, quarter = 0;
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
                const auto all = ui::foresee(c, c.player, seen, was);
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
                war->fights->give(c, id);
                const int less = men - c.units[size_t(m->unit)].men;
                if (first >= 0) ++shots, shot += first, quarter += first <= 60;
                if (goes >= 0) ++attacks, attack += goes;
                lost += less;
                if (log) printf("       %d companies; first shot after %d min, first attack after %d min; %d of %d men lost in ten hours\n", size, first, goes, less, men);
            }
        }
        const int n_ = std::max(1, calls);
        printf("%-13s %.1f calls in %d days; %d came to nothing; a shot in %d, after %.0f min on the average, within the hour in %d; an attack in %d, after %.0f min; %.0f men lost; something to choose from in %d of %d hours\n", country, double(calls) / runs, days, empty, shots, shot / std::max(1, shots), quarter, attacks,
            attack / std::max(1, attacks), lost / n_, foreseen, runs * days * 24);
        if (calls > runs * (days / 1.6 + 1)) printf("BAD  too many calls\n"), ++faults;
        if (calls && attacks * 2 < calls) printf("BAD  one would be led to an empty field\n"), ++faults;
    }
    return printf("%d faults\n", faults), faults != 0;
}
