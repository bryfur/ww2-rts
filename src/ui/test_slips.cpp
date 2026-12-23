// Slips on the table (slips.hpp): who stops the clock and who may start it, what outlives what, and what Return signs.
#include "slips.hpp"
#include <cstdio>
#include <string>
using ui::Slips;

static int failures = 0;
static void check(bool ok, const char* what) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what), failures += !ok; }
enum { Garrison, Group, Question };

struct Play {
    Slips slips;
    bool paused = false, papers = true, tool = false, modal = false, about = true;
    std::vector<int> hand{1, 2};
    double minute = 100;
    int frame = 0, gone = 0;
    Slips::Table t() { return {paused, papers, hand, minute, tool, modal}; }
    void lay(int which) { slips.lay({.which = which, .his = which != Question, .hand = hand, .about = [this] { return about; }, .gone = [this] { ++gone; }}, t()); }
    void picture() { if (!paused) minute += 1; slips.tend(t()), ++frame; for (int w : {Garrison, Group, Question}) if (papers && (w != Question || hand.empty())) slips.shows(w, frame); }
};

int main() {
    { Play p; p.lay(Group); p.picture(); check(p.paused && p.slips.signs(Group, p.frame), "a slip stops the clock, and Return signs it when it has been seen"); p.slips.close(Group, p.t()); check(!p.paused && p.gone == 1, "dropped, the clock runs on"); }
    { Play p; p.paused = true, p.lay(Group), p.picture(), p.slips.close(Group, p.t()); check(p.paused, "he had stopped it himself: it stays so"); }
    { Play p; p.lay(Group), p.picture(), p.paused = false, p.picture(), p.picture(), p.paused = true, p.picture(), p.slips.close(Group, p.t()); check(p.paused, "205, 293: he lets it run and stops it again, or a war stops it: the slip starts nothing"); }
    { Play p; p.lay(Group), p.picture(), p.minute += 30, p.slips.close(Group, p.t()); check(p.paused, "the same within one picture: time has gone by"); }
    { Play p; p.lay(Garrison), p.picture(), p.hand = {7}, p.slips.tend(p.t()); check(!p.slips.has(Garrison) && !p.slips.signs(Garrison, p.frame) && !p.paused, "192: others in hand: it goes, and Return does not sign it"); }
    { Play p; p.lay(Group), p.picture(), p.papers = false, p.slips.tend(p.t()); check(!p.slips.has(Group) && !p.paused, "295: the papers put away: it goes too"); }
    { Play p; p.papers = false, p.lay(Group); check(p.papers && !p.slips.signs(Group, p.frame), "laid with the papers away, it brings them back; and it is not signed before it has been seen"); p.picture(); check(p.slips.signs(Group, p.frame), "seen, it is"); }
    { Play p; p.lay(Group), p.picture(), p.tool = true, p.slips.tend(p.t()); check(!p.slips.has(Group), "299: a tool in hand: he has something else in mind"); }
    { Play p; p.lay(Garrison), p.picture(), p.lay(Group); check(p.gone == 1 && !p.slips.has(Garrison) && p.paused, "300: a second slip for his hand takes the place of the first"); p.picture(), p.slips.close(Group, p.t()); check(!p.paused, "and lets the clock run that the first had stopped"); }
    { Play p; p.hand.clear(), p.lay(Question), p.picture(), p.hand = {3}, p.picture(); check(p.slips.has(Question) && !p.slips.his(), "a question waits below while he has somebody in hand"); p.lay(Group), p.picture(), p.slips.close(Group, p.t()); check(p.paused && p.slips.has(Question), "the slip on it goes, and the question still holds the clock"); p.slips.close(Question, p.t()); check(!p.paused, "answered, it runs on"); }
    { Play p; p.hand.clear(), p.lay(Question), p.hand = {3}, p.lay(Group), p.slips.close(Question, p.t()); check(p.paused, "a question answered below a slip starts no clock under it"); p.slips.close(Group, p.t()); check(!p.paused, "that one does when it goes"); }
    { Play p; p.lay(Group), p.about = false, p.slips.tend(p.t()); check(!p.slips.has(Group), "what it was about is no more: it goes"); }
    { Play p; p.lay(Group), p.modal = true, p.slips.close(Group, p.t()); check(p.paused, "nothing runs under a page"); }
    { Play p; p.lay(Group), p.slips.clear(); check(p.gone == 1 && p.paused, "another war: all of them go, and the clock is that war's"); }
    printf("%s\n", failures ? "FAILED" : "all right");
    return failures != 0;
}
