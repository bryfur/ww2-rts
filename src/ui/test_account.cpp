// The account of a war: what closes it, whom it was against, how long it was. Courses out of the review of 22 December 2026 (FINDINGS2.md, 34 to 38).
#include "account.hpp"
#include <cstdio>
using namespace ui;
using campaign::Nation;
static int bad = 0, done = 0;
static void check(bool yes, const char* what) { ++done, bad += !yes, printf("%s %s\n", yes ? "ok  " : "FAIL", what); }

enum : uint8_t { Us = 1, Poland, France, Finland, Kinds };
struct World {
    std::vector<Nation> all{Kinds};
    Account a;
    int hour = 100;
    bool closed = false;
    void war(uint8_t x, uint8_t y) { for (auto [p, q] : {std::pair{x, y}, {y, x}}) { Nation& n = all[p]; if (!n.foes) n.warSince = hour; n.foes |= 1ull << q; } }
    void peace(uint8_t x, uint8_t y) { all[x].foes &= ~(1ull << y), all[y].foes &= ~(1ull << x); }
    void truce(uint8_t x) { for (auto& n : all) n.foes &= ~(1ull << x); all[x].foes = 0, all[x].fallen = true; }
    void run(int days) { closed = false; for (int k = 0; k < days * 24; ++k) ++hour, closed |= a.step(all, Us, hour); }
};
int main() {
    {   // As the Soviet Union: Poland beaten, then Finland attacked, and peace on terms.
        World w;
        w.run(3), check(!w.a.open && w.a.end == Account::None, "in peace there is no account");
        w.war(Us, Poland), w.run(20), check(w.a.open && !w.closed, "a war is open while somebody fights us");
        w.all[Us].dead = 1000, w.all[Poland].fallen = true, w.run(1), check(w.closed && w.a.end == Account::Won && w.a.days() == 21, "it is closed when all who fought it are beaten");
        w.run(50), check(!w.closed && !w.a.open, "and once only");
        w.war(Us, Finland), w.all[Us].dead = 1500, w.run(104), check(w.a.open && w.a.foes == 1ull << Finland, "the next war is against Finland alone, though Poland is an enemy on paper");
        w.peace(Us, Finland), w.run(1), check(w.closed && w.a.end == Account::Peace, "a signed peace is told as a peace (35)");
        check(w.a.days() == 105, "and counted from its own beginning (35)");
        check(w.a.before.dead == 1500, "what was lost before it is not charged to it");
        w.run(30), w.war(Us, Finland), w.run(10), check(w.a.open && w.a.from == w.hour - 239, "a second war against the same enemy opens again (36)");
        w.all[Us].fallen = true, w.run(1), check(w.closed && w.a.end == Account::Fell, "    and his own defeat in it is told (36)");
        w.run(10), check(!w.closed && !w.a.open, "    once, and nothing opens after it");
    }
    {   // An armistice, and the enemy goes on fighting others; then beaten in a war of two.
        World w;
        w.war(Us, Poland), w.war(France, Poland), w.run(5), w.truce(Us), w.run(1);
        check(w.closed && w.a.end == Account::Armistice, "an armistice is no peace (38)");
        check(Account::fighting(w.all) && Account::fighting(w.all, Poland), "the others fight on");
        World v;
        v.war(Us, Poland), v.run(5), v.all[Us].fallen = true, v.run(1);
        check(v.closed && v.a.end == Account::Fell && !Account::fighting(v.all), "after a war of two nobody fights any more (34)");
    }
    {   // Another war begins before he has read the account of the last: that one stays as it was (91).
        World w;
        w.war(Us, Poland), w.run(4), w.all[Us].dead = 700, w.all[Poland].fallen = true, w.run(1);
        const Account::Closed was = w.a.closed;
        check(was.end == Account::Won && was.lost.dead == 700 && was.foes == 1ull << Poland && was.days() == w.a.days(), "what is over is kept for the sheet");
        w.war(Us, Finland), w.run(1), w.all[Us].dead = 900, w.run(6);
        check(w.a.open && w.a.end == Account::None && w.a.closed.end == Account::Won && w.a.closed.until == was.until && w.a.closed.lost.dead == 700 && w.a.closed.foes == was.foes, "    also when the next war is on: no sheet without an end (91)");
        w.peace(Us, Finland), w.run(1), check(w.a.closed.end == Account::Peace && w.a.closed.lost.dead == 200, "    and the next account is the next war's");
    }
    {   // One signs, the other is beaten.
        World w;
        w.war(Us, Poland), w.run(2), w.war(Us, France), w.run(2), w.peace(Us, France), w.run(2);
        check(w.a.open && w.a.foes == (1ull << Poland | 1ull << France), "a peace with one of two closes nothing, and he stays in the account");
        w.all[Poland].fallen = true, w.run(1), check(w.closed && w.a.end == Account::Peace, "the last one closes it");
    }
    printf("%d checks, %d failed\n", done, bad);
    return bad != 0;
}
