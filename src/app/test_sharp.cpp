// How sharply the land is drawn: that weak cards end where they are fast enough, that strong ones are left alone, and that it settles.
#include "sharp.hpp"
#include <cmath>
#include <cstdio>

using app::Sharp;
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s  %s\n", ok ? "ok " : "BAD", what), bad += !ok; }

// A screen of 60 pictures a second, a processor, and a card that takes `flat` ms for a frame and `land` more for all pixels of the land.
struct Desk {
    double flat, land, processor = 3;
    bool timed = true;                      // the card can say how long it took
    double hz = 60;
    bool jerky = false;                     // pictures in time, and then a long wait: a browser behind
    Sharp s = {};
    int changes = 0;
    double fps = 0, low = 1, share = 0;                // of the last run: its second half; the least share; the mean one
    void run(double seconds) {
        double t = 0, sum = 0, debt = 0;
        int n = 0, late = 0;
        changes = 0, low = 1;
        while (t < seconds) {
            const double k = s.share(), card = flat + land * k * k, work = std::max(card, processor), behind = debt + work - 1000 / hz,
                whole = !jerky ? std::ceil(work * hz / 1000 - 1e-6) / hz : behind > 60 ? (1000 / hz + behind) / 1000 : 1 / hz;
            debt = whole > 1.5 / hz ? 0 : std::max(0.0, behind);
            changes += s.step(whole, timed ? card / 1000 : 0, processor / 1000), t += whole, sum += k * whole, ++n, low = std::min(low, s.share());
            if (t > seconds / 2) ++late;
        }
        fps = late / (seconds / 2), share = sum / t;
    }
};

int main() {
    {
        Desk d{1, 8};
        d.run(120), check(d.changes == 0 && d.s.share() == 1, "a card that is fast enough draws every pixel, always");
    }
    {
        Desk d{3, 42};                      // the Radeon in bryan-cc on a sharp screen: 45 ms
        d.run(4), check(d.s.share() <= 0.59 && d.changes == 1, "45 ms a frame: down to where 60 pictures a second are in reach, in one go");
        d.run(600), check(d.fps > 57 && d.changes <= 40, "and there it stays, but for a look now and then");
        printf("     %.1f pictures a second, %d changes in 600 s, share %.2f\n", d.fps, d.changes, d.share);
        d.land = 10, d.run(60), check(d.s.share() == 1, "the camera leaves the woods: all pixels again");
    }
    {
        Desk d{3, 42, 3, false};
        d.run(600), check(d.fps > 57, "the same where the card's time cannot be measured");
        printf("     %.1f pictures a second, %d changes in 600 s, share %.2f\n", d.fps, d.changes, d.share);
    }
    {
        Desk d{8, 37};
        d.jerky = true, d.run(600), check(d.share < 0.62 && d.changes < 40, "nor does a browser hide that it is behind");
        printf("     %.1f pictures a second, %d changes in 600 s, share %.2f\n", d.fps, d.changes, d.share);
    }
    {
        Desk d{3, 200};
        d.run(60), check(d.s.share() == 0.5, "far too weak: half, and no less");
    }
    {
        Desk d{2, 6, 40};
        d.run(60), check(d.changes == 0, "a slow processor is not cured by fewer pixels");
        Desk e{35, 6};
        e.run(300), check(e.changes <= 20 && e.share > 0.8, "nor is a card that is busy with something else than pixels");
        printf("     %d changes in 300 s, share %.2f\n", e.changes, e.share);
    }
    {
        Desk d{1, 8, 3, true, 30};          // a browser that saves the battery
        d.run(60), check(d.changes == 0, "a screen that shows 30 pictures a second is no reason either");
    }
    {
        Desk d{3, 42};
        d.s.fixed = 0.84, d.run(10), check(d.changes == 0 && d.s.share() == 0.84, "what the player has set stays");
    }
    printf("%d bad\n", bad);
    return bad != 0;
}
