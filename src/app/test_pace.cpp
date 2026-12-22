// The clock: the numbers of docs/design.md section 3, how it feels under a zoom, and that the screen's own clock never jumps.
#include "pace.hpp"
#include "sound/raid.hpp"
#include <cstdio>

using app::Pace, app::Reel;
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s  %s\n", ok ? "ok " : "BAD", what), bad += !ok; }
static bool about(double a, double b, double by = 0.02) { return std::fabs(a / b - 1) < by; }

int main() {
    {
        check(about(Pace::brake(300), 3) && about(Pace::brake(1000), 8.33) && about(Pace::brake(7200), 60) && about(Pace::brake(20000), 167) && Pace::brake(128000) > 17280 * 0.99, "the brake has the design's numbers");
        bool up = true;
        for (double d = 120; d < 7e6; d *= 1.01) up &= Pace::brake(d * 1.01) >= Pace::brake(d);
        check(up, "further away it never brakes harder");
        Pace p;
        p.snap(5e6), check(about(p.times(), 720) && p.why() == Pace::Own && p.map, "all Europe: a day in two minutes");
        p.snap(300), check(about(p.times(), 3) && p.why() == Pace::Close && !p.map, "a field: three times, because it is close");
        p.snap(5000), check(about(p.times(), 10) && p.why() == Pace::Own, "a battlefield: the player's ten times");
        p.notch[0] = 0, p.snap(300), check(about(p.times(), 1) && p.why() == Pace::Own, "real time is there for the asking, and never faster than asked");
    }
    {
        Pace p;                                                 // the glide of main.cpp: from 300 km to 500 m, and back
        p.notch[1] = 3;
        double d = 300e3, t = 0, low = 0, worst = 1, turns = 0, was = 0, way = 0;
        p.snap(d);
        auto glide = [&](double goal, double secs) {
            for (int i = 0; i < int(secs * 60); ++i) {
                d = std::exp(std::log(d) + (std::log(goal) - std::log(d)) * (1 - std::exp(-9 / 60.0)));
                was = p.times(), p.step(1 / 60.0, std::min(d, goal)), t += 1 / 60.0;
                if (!low && p.times() < 5) low = t;
                worst = std::max(worst, p.times() / was);
                const double dir = p.times() > was * 1.0001 ? 1 : p.times() < was * 0.9999 ? -1 : 0;
                if (dir && way && dir != way) ++turns;
                if (dir) way = dir;
            }
        };
        glide(500, 2);
        check(low > 0 && low <= 0.31, "it has slowed down within three tenths of a second, ahead of the glide");
        check(about(p.times(), 4.17), "at 500 m, 4.2 times");
        t = 0;
        double at1 = 0;
        for (int k = 0; k < 6; ++k) { glide(300e3, 0.5); if (k == 0) at1 = p.times(); }
        check(at1 < 4.17 * 2.05, "it rises by no more than double in half a second");
        glide(300e3, 6);
        check(about(p.times(), 17280) && turns == 1, "and from 300 km the war goes on as fast as before, without a key");
        check(worst < 1.03, "no frame is much faster than the last");
    }
    {
        Pace p;
        int changes = 0;
        bool map = false;
        p.snap(15000);
        for (int i = 0; i < 4000; ++i) { p.step(1 / 60.0, 25000 + 4000 * std::sin(i * 0.05)); changes += p.map != map, map = p.map; }
        check(changes == 0, "between 20 and 30 km the speeds do not change places");
        p.snap(31000), check(p.map, "from 31 km the map's"), p.snap(25000), check(p.map, "which it keeps at 25"), p.snap(19000), check(!p.map, "until 19");
    }
    {
        Pace p;
        p.snap(1200), p.locked = true;
        for (int i = 0; i < 600; ++i) p.step(1 / 60.0, 200);
        check(about(p.times(), 10) && p.why() == Pace::Locked, "locked: the player's speed at 200 m");
        for (int i = 0; i < 600; ++i) p.step(1 / 60.0, 5e6);
        check(about(p.times(), 10), "and over all Europe");
        p.locked = false;
        for (int i = 0; i < 1200; ++i) p.step(1 / 60.0, 5000);
        check(p.hold(3), "a call");
        double low = 10, t = 0;
        for (; t < 5; t += 1 / 60.0) p.step(1 / 60.0, 5000), low = std::min(low, p.times());
        check(about(low, 3), "holds the pace to three times");
        for (; t < 7; t += 1 / 60.0) p.step(1 / 60.0, 5000);
        check(about(p.times(), 10) && p.why() == Pace::Own, "and lets go by itself");
        check(!p.hold(3), "the next one within twenty seconds does not");
        for (; t < 21; t += 1 / 60.0) p.step(1 / 60.0, 5000);
        check(p.hold(3), "a later one does");
        p.step(1 / 60.0, 5000), p.set(3);
        for (int i = 0; i < 300; ++i) p.step(1 / 60.0, 5000);
        check(about(p.times(), 41.7), "a key ends it at once");
    }
    {                                                           // the effects' clock, while the pace swings between real time and a day in five seconds
        Reel r;
        double game = 36000, past = 35000, worst = 0, slow = 1, off = 0;
        r.run(game, 3);
        const double shot = game + 0.5;
        double last = r.now(), before = r.since(shot);
        bool begun = false;
        for (int i = 0; i < 60 * 60; ++i) {
            const double times = std::exp(4.9 * (1 - std::cos(i * 0.02)));       // 1 to 18,000 and back, within three seconds
            game += times / 60, r.run(game, times);
            const double ran = r.now() - last, a = r.since(shot);
            last = r.now();
            if (times < 85) worst = std::max(worst, ran * 60), slow = std::min(slow, ran * 60);
            if (a > 0 && a < 140 && begun) off = std::max(off, std::fabs(a - before - ran));
            begun = a > 0, before = a;
            past = std::max(past, r.at(game - 1));
        }
        check(worst < 1.01 && slow > 0.99, "a second on screen is a second, at any pace up to ninety times");
        check(off < 1e-6 && r.now() > 60, "whatever has happened grows older by exactly that");
        const double now = r.now();
        r.run(game, 3), r.run(game, 9000), r.run(game, 10);
        check(r.now() == now, "a new pace alone moves nothing");
        r.run(100, 10), check(std::fabs(r.since(100)) < 1e-9, "another battle begins afresh");
    }
    {                                                           // dive bombers through a zoom out: never a jump once they dive
        Reel r;
        sound::Raid raid{0, 0, 300, 0, 0, 600, 12, sim::Side::Germany, sound::Raid::Hits};
        double game = 600 * 60 - 200, was[12] = {}, seen[12] = {}, jump = 0, back = 0, ghost = 0;
        for (int i = 0; i < 60 * 90; ++i) {
            const double times = 3 + 7 * (0.5 + 0.5 * std::sin(i * 0.02));
            game += times / 60, r.run(game, times);
            for (int k = 0; k < 12; ++k) {
                const double s = raid.since(k, r), by = s - was[k];
                if (i > 0 && s > -22 && s < 16) {
                    if (raid.there(k, r) > 0.99 && game > 600 * 60 + times) jump = std::max(jump, std::fabs(by - 1 / 60.0));
                    if (raid.there(k, r) > 0) ghost = std::max(ghost, by * 60 * std::min(seen[k], double(raid.there(k, r)))), back = std::min(back, by);
                }
                was[k] = s, seen[k] = raid.there(k, r);
            }
        }
        printf("      seen flying at %.1f times its speed at most\n", ghost);
        check(jump < 1e-4 && ghost < 1.8 && back > -0.03, "aircraft fly at their own speed, whatever the clock does");
    }
    puts(bad ? "pace FAILED" : "pace passed");
    return bad != 0;
}
