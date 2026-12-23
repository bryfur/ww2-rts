// "Lead it?": how often one is called, and whether they do meet. Whole wars by the theatre's rules; what is foreseen comes from marches and reports alone.
//   test_lead [--runs N] [--days D] [--log] [--led SEEDS [--hours H] [--up N]] [--country NAME]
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
// What he may do about it, each as the interface offers it. Staff: nothing. Hand: scenario::Hand, who leads everybody himself. AllIn, Beside: whoever has not been in goes at once, twice at most, at the first or
// the second place. Keep: half of those who have not been in stay in hand. Half: the nearer half goes in at once, the rest stays in his hand and goes when the line breaks or they lie stopped. Guns: every battery in reach on the nearest of the enemy, twenty minutes, once in two hours. Always: one place after another, as long as there are shells. Timed: before an attack
// of ours, on the place it goes against, and on three companies or more that come within a kilometre; else they are silent. Stand: at any cost. Back: to the next line,
// when two of his companies have run within the hour. Early: when four of theirs are seen within 1,500 m, before anybody has run. The last two with the guns once in two hours. Off: broken off for three hours, when the first attack has been thrown back.
enum Way { Staff, Led, AllIn, Beside, Keep, Half, Guns, Always, Timed, Stand, Back, Early, GunsStand, GunsEarly, Off, kWays };
static const char* const wayName[] = {"left to the staff", "led by a player", "all thrown in", "all, beside him", "half kept back", "half in, half kept", "guns where he is", "guns all the time", "guns at the hour", "held at any cost", "back a line", "back before it", "guns and stand", "guns and back", "broken off"};
static int hours_ = 7, up_ = 300;                               // up_: thousandths of what a company's column carries that come up in a night, for both sides: Campaign::feed() brings 400 on the best roads in twelve hours, and nothing while a battle he has opened goes on
static void fare(const sim::Battle& start, int hq, int seeds, int led, Fare& sum) {
    for (int k = 0; k < seeds; ++k) {
        sim::Battle b = start;
        b.seed = uint64_t(k) * 7919 + 17;
        scenario::Hand hand;
        scenario::Meter meter;
        const auto& h = b.headquarters[size_t(hq)];
        int thrown = 0, last = -1000;
        size_t heard = b.events.size();
        std::vector<int> ran;
        if (led == Led) hand.begin(b, hq);
        for (int t = 0; t < hours_ * 60; ++t) {
            if (led == Led) hand.play(b);
            const bool offered = led >= AllIn && led <= Half && thrown < 2 && b.tick - last > 150;
            int32_t at[2], beside[2];
            if (offered) if (const auto o = b.everybody(hq, 0, at); int(o.tasks.size()) >= (h.mission == sim::Mission::Attack ? 3 : 1)) {
                if (led == Beside && !b.everybody(hq, 1, beside).tasks.empty()) at[0] = beside[0], at[1] = beside[1];
                if (led == Half) {
                    std::vector<int> go, stay;
                    for (auto& [n, q] : o.tasks) go.push_back(n);
                    auto away = [&](int n) { const auto& c = b.companies[size_t(b.battalions[size_t(n)].companies[0])]; return std::hypot(c.x / 10.0 - at[0], c.y / 10.0 - at[1]); };
                    std::stable_sort(go.begin(), go.end(), [&](int x, int y) { return away(x) < away(y); });
                    stay.assign(go.begin() + long((go.size() + 1) / 2), go.end()), go.resize((go.size() + 1) / 2);
                    thrown += !b.throwIn(hq, at[0], at[1], go).empty(), b.keep(hq, stay);
                } else if (led == Keep) {
                    std::vector<int> half;
                    for (size_t q = 0; q < o.tasks.size(); q += 2) half.push_back(o.tasks[q].first);
                    b.keep(hq, half), ++thrown;
                } else thrown += !b.throwIn(hq, at[0], at[1]).empty();
                last = b.tick;
            }
            if (led == Half && !(b.tick % 5) && !h.kept.empty()) if (const auto c = b.chance(hq, h.kept); c.kind) b.seize(hq, c);
            if ((led == Guns || led == Always || led == GunsStand || led == GunsEarly) && b.tick - last >= (led == Always ? 20 : 120)) {
                const sim::Company* mark = nullptr;
                float near = 1e9f;
                for (auto& e : b.companies) if (e.side != h.side && !e.gone() && e.knownTick >= 0 && b.tick - e.knownTick < 60) for (int n : h.battalions) for (int i : b.battalions[size_t(n)].companies) if (const float d = std::hypot(float(b.companies[size_t(i)].x - e.x), float(b.companies[size_t(i)].y - e.y)); !b.companies[size_t(i)].gone() && d > 4000 && d < near) near = d, mark = &e;
                if (mark && near < 40000) b.fires.push_back({h.side, b.tick + 10, b.tick + 30, mark->knownX / 10, mark->knownY / 10}), last = b.tick;
            }
            if (led == Timed && b.tick - last >= 20) {
                int32_t x = 0, y = 0;
                bool any = false;
                for (int n : h.battalions) { const auto& m = b.battalions[size_t(n)]; for (size_t q = size_t(std::max(0, m.task)); q < m.plan.size() && !any; ++q) if (const auto& f = m.plan[q]; f.mission == sim::Mission::Attack && f.start > b.tick + 5 && f.start - b.tick <= 25) any = true, x = f.x, y = f.y; }
                if (!any) for (auto& e : b.companies) if (!any && e.side != h.side && !e.gone() && e.seen >= 600 && e.moving) {
                    int with = 0;
                    bool near = false, ours = false;
                    for (auto& f : b.companies) {
                        const float d = std::hypot(float(f.x - e.x), float(f.y - e.y));
                        if (f.side != h.side) with += !f.gone() && f.seen >= 600 && d < 4000; else if (!f.gone() && sim::types[f.type].branch != sim::Branch::Artillery) near |= d < 10000, ours |= d < 3300;
                    }
                    if (with >= 3 && near && !ours) any = true, x = e.x / 10, y = e.y / 10;
                }
                if (any) b.fires.push_back({h.side, b.tick + 10, b.tick + 30, x, y}), last = b.tick;
            }
            if ((led == Early || led == GunsEarly) && !thrown && !(b.tick % 5)) {
                int near = 0;
                for (auto& e : b.companies) if (e.side != h.side && !e.gone() && e.seen >= 600) { bool at_ = false; for (int n : h.battalions) for (int i : b.battalions[size_t(n)].companies) at_ |= !b.companies[size_t(i)].gone() && std::hypot(float(b.companies[size_t(i)].x - e.x), float(b.companies[size_t(i)].y - e.y)) < 15000; near += at_; }
                if (near >= 4) if (auto o = b.nextLine(hq); !o.tasks.empty()) { int first = INT32_MAX; for (auto& [n, q] : o.tasks) first = std::min(first, q.start); for (auto& [n, q] : o.tasks) q.start -= std::max(0, first - b.tick - 20); ++thrown, b.adopt(hq, o); }
            }
            if ((led == Stand || led == GunsStand) && !t) b.stand(hq, true);
            for (; heard < b.events.size(); ++heard) if (const auto& e = b.events[heard]; e.battalion >= 0 && b.battalions[size_t(e.battalion)].hq == hq) {
                if (e.text.ends_with(" breaks and runs")) ran.push_back(e.tick);
                if (led == Off && !thrown && e.company < 0 && (e.text.ends_with(" pulls back") || e.text.ends_with(" breaks off"))) ++thrown, b.breakOff(hq, 180);
            }
            if (led == Back && !thrown && ran.size() >= 2 && ran[ran.size() - 1] - ran[ran.size() - 2] < 60) if (const auto o = b.nextLine(hq); !o.tasks.empty()) ++thrown, b.adopt(hq, o);
            if (b.tick % 1440 == 300) for (auto& c : b.companies) if (!c.gone()) { const int full = sim::types[c.type].branch == sim::Branch::Artillery ? 1000 : 2000; c.reserve = int16_t(std::max<int>(c.reserve, std::min<int>(full, c.reserve + full * up_ / 1000))); }
            b.step(), meter.watch(b);
        }
        if (!k && std::getenv("WW2_EVENTS")) for (auto& e : b.events) printf("         %s %02d:%02d %s (%.1f km from the place)\n", wayName[led], e.tick / 60 % 24, e.tick % 60, e.text.c_str(), e.x || e.y ? std::hypot(e.x - h.goalX, e.y - h.goalY) / 1000.0 : -1.0);
        int ours = 0, theirs = 0;
        auto nearest = [&](const sim::Battle& z) { std::vector<double> d; for (auto& c : z.companies) if (c.side == h.side && scenario::Hand::fights(c) && sim::types[c.type].branch != sim::Branch::Artillery) d.push_back(std::hypot(c.x / 10.0 - h.goalX, c.y / 10.0 - h.goalY)); std::sort(d.begin(), d.end()); return d.empty() ? 0 : d[std::min<size_t>(5, d.size() - 1)] / 1000; };
        sum.worth += b.worth(h, start), sum.from += nearest(start), sum.to += nearest(b);
        for (size_t i = 0; i < b.companies.size(); ++i) {
            const auto &c = b.companies[i], &o = start.companies[i];
            (c.side == h.side ? sum.own : sum.his) += o.men - c.men;
            if (scenario::Hand::fights(c) && std::hypot(c.x / 10.0 - h.goalX, c.y / 10.0 - h.goalY) < 1200) ++(c.side == h.side ? ours : theirs);
        }
        if (k < 2) { const bool won = ours >= 2 && ours > 2 * theirs; const auto d = sim::decided(b, h.side, won); printf("         %s, %s: %d of ours, %d of theirs, tanks %d and %d. %s\n", wayName[led], won ? "ours" : "theirs", d.ours, d.theirs, d.tanks, d.theirTanks, d.say.c_str()); }
        ++sum.runs, sum.held += ours >= 2 && ours > 2 * theirs, sum.begun += meter.first >= 0, sum.decided += meter.decided >= 0 && meter.decided - start.tick < 300;
        if (meter.first >= 0) sum.first += meter.first - start.tick;
    }
}

int main(int n, char** a) {
    int runs = 1, days = 8, faults = 0, led = 0;
    bool log = false;
    std::string only;
    for (int i = 1; i < n; ++i) if (!std::strcmp(a[i], "--runs") && i + 1 < n) runs = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--days") && i + 1 < n) days = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--led") && i + 1 < n) led = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--hours") && i + 1 < n) hours_ = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--up") && i + 1 < n) up_ = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--country") && i + 1 < n) only = a[++i]; else log |= !std::strcmp(a[i], "--log");
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    const auto base = readGround(world, error);
    const Files files = findFiles(a[0]);
    if (!base) return printf("%s\n", error.c_str()), 1;
    for (const char* country : {"Germany", "Poland"}) if (only.empty() || only == country) {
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
                        const bool attacks = f->battle->headquarters[size_t(hq)].mission == sim::Mission::Attack;
                        for (int w : {Staff, Led, AllIn, Beside, Keep, Half, Guns, Always, Timed, Stand, Back, Early, GunsStand, GunsEarly, Off}) {
                            if (attacks ? w == Stand || w == Back || w == Early || w == GunsStand || w == GunsEarly : w == Beside || w == Off) continue;
                            Fare q;
                            fare(*f->battle, hq, led, w, q);
                            printf("       %-18s place ours in %2d of %d, the foremost %.1f km off at first, %.1f at last; %5.0f lost, the others %5.0f; worth %5.0f; first attack after %.0f min\n", wayName[w], q.held, q.runs, q.from / q.runs, q.to / q.runs, q.own / q.runs, q.his / q.runs, q.worth / q.runs, q.first / std::max(1, q.begun));
                        }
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
                    if (log) if (auto* z = war->fights->find(id)) { printf("       %02d:00 shells of the divisions here:", c.hour % 24); for (auto& m : z->members) if (m.here) printf(" %d (%d in this hour)", c.units[size_t(m.unit)].ammo, m.up); puts(""); }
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
