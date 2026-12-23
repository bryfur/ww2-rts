// What stops the clock while the days go by (quiet.hpp), in Germany's autumn of 1939 without a window. That nothing is decided unasked is played: tools/dev/quiet-test.txt.
#include "campaign/war.hpp"
#include "map/world.hpp"
#include "quiet.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;

static int failures = 0;
static void check(bool ok, const char* what, double n) { printf("%s %-76s %.1f\n", ok ? "ok   " : "FAILED", what, n), failures += !ok; }

int main() {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    std::string error;
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto base = readGround(world, error);
    auto w = base ? battlefield::begin(world, findFiles("."), *base, {"", "", 0, false}, nullptr, error) : nullptr;
    if (!w) return fprintf(stderr, "%s\n", error.c_str()), 1;
    Campaign& c = *w->campaign;
    const uint8_t me = c.player;
    ui::Quiet q, late;
    q.begin(c, me);
    int foe = -1, wars = 0, ready = 0, attacked = 0, fell = -1, stirs = 0, calm = 0, extra = 0;
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == "Poland") foe = int(i);
    for (int h = 0; h < 80 * 24; ++h) {
        c.step();
        const auto why = q.hour(c);
        using Q = ui::Quiet;
        wars += why.kind == Q::War, attacked += why.kind == Q::Attacked;
        if (why.kind == Q::Ready) ++ready;
        if (why && why.text.empty()) ++extra;
        if (foe >= 0 && c.nations[size_t(foe)].fallen && fell < 0) fell = c.hour;
        if (fell >= 0 && c.hour > fell + 14 * 24) ++calm, stirs += q.moving(c);
    }
    check(wars >= 3, "wars that begin stop it: Poland, France, Britain", wars);
    check(attacked >= 1 && attacked <= 30, "attacks on us stop it, and not each square of one battle", attacked);
    check(!ready, "divisions that are ready stop no days: the slip of the new divisions tells them", ready);
    using ui::fromTheLine, ui::Matter, ui::heed, ui::Heed;
    check(heed(fromTheLine("A raid on the 25th Infantry Division, south-east of Pirmasens, was beaten off in the wire. 6 men lost, 40 of theirs. They are of the 43rd Infantry Division.")) == Heed::Noted, "a raid of a few men stops nothing", 0);
    check(heed(fromTheLine("The 11th Infantry Division is no longer in its place, at Saarbr\u00fccken. Nobody knows yet who has taken it over.")) == Heed::Noted, "nor does one division that has moved", 0);
    check(heed(fromTheLine("1st Army: many of them have come up opposite: 24 divisions lie within a day's march of our line, where on 9 September 1939 there were 7. What for, nobody knows.")) == Heed::Stops, "an army that gathers opposite does", 0);
    // An army that asks, by what has happened to it.
    auto of = [](Hq::Wants wants, Hq::Phase phase, Hq::End ended) { Hq q; q.wants = wants, q.phase = phase, q.ended = ended; return ui::matterOf(q); };
    check(heed(of(Hq::HeldUp, Hq::Stands, Hq::CutOff)) == Heed::Stops && of(Hq::HeldUp, Hq::Stands, Hq::CutOff) == Matter::ShutIn, "392: an attack he has drawn whose divisions are cut off cannot wait", 0);
    check(heed(of(Hq::HeldUp, Hq::Stands, Hq::Paid)) == Heed::Stops, "398: nor one that has stopped and stands until he answers", 0);
    check(heed(of(Hq::Chance, Hq::Goes, Hq::Under)) == Heed::Stops, "399: nor a way that is open for the fast ones", 0);
    check(heed(of(Hq::Chance, Hq::NoAttack, Hq::Under)) == Heed::Waits && of(Hq::HeldUp, Hq::NoAttack, Hq::Under) != of(Hq::Chance, Hq::NoAttack, Hq::Under), "a pocket beside the way of a course can, and it is another matter than being held up", 0);
    check(heed(of(Hq::Pressed, Hq::NoAttack, Hq::Under)) == Heed::Stops && heed(of(Hq::Reached, Hq::NoAttack, Hq::Under)) == Heed::Waits, "a course that is cut off cannot, one that is there can", 0);
    check(fromTheLine("6th Army: its front is quiet, and nobody has told it what to do") == Matter::QuietFront && heed(Matter::QuietFront) == Heed::Waits, "393: a quiet front that asks stops no days before its slip", 0);
    check(heed(fromTheLine("The raid at Pirmasens is back. They expect to attack here in two weeks. 9 of 120 men lost, 20 of theirs.")) == Heed::Stops, "and what prisoners say of an attack", 0);
    check(!extra, "a stop without a word", extra);
    check(fell >= 0, "Poland has fallen after days", (fell - c.start) / 24.0);
    int land = 0;
    for (int s : c.ground->landCells) land += c.owner[size_t(s)] == foe;
    check(!land, "squares that a country without an army has taken back", land);
    check(calm > 24 && stirs * 10 <= calm, "hours of the quiet autumn in which a front is said to move, per cent", 100.0 * stirs / std::max(1, calm));
    late.begin(c, me);
    c.step();
    check(late.at() == c.hour - 1 && late.war() == &c, "begun anew it knows of nothing that lies behind", late.at() - c.hour);
    printf("%d failures\n", failures);
    return failures != 0;
}
