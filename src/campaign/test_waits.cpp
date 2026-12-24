// The player's armies wait for him (waits.cpp): who does nothing wins nothing; who goes by his staffs' plans does about as well as they did alone; an army asks when it has
// something to ask, and not every day; new divisions wait to be given to somebody. Without the switch nothing of it is there. Needs the map: WW2_DATA.
//   test_waits [--talk [COUNTRY DAYS [START]]]        what was asked, and what the staffs proposed; of one country's war, answered with the first course each time
//   test_waits --seeds N                              the day on which Warsaw falls in N wars, under the staffs alone and where he trusts them
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
using namespace campaign;

namespace {
int failures = 0;
bool talk = false;
void check(bool ok, const std::string& what, double got) { printf("%s  %-110s %.0f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
enum class He { Sleeps, Trusts, Chooses };
struct Came { int warsaw = -1 /* taken by him: where Germany stands still the Red Army may come to it */, fallen = -1, asked = 0, days = 0, decisions = 0, dead = 0, taken = 0, pool = 0; };

uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
std::vector<int> armies(const Campaign& c) { std::vector<int> out; for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level == 2) out.push_back(int(h)); return out; }

Came play(Campaign& c, He he, int days) {
    Came r;
    const uint8_t foe = id(c, "Poland");
    int capital = -1, asked = 0;
    for (auto& t : c.ground->cities) if (t.name == "Warszawa") capital = t.cell;
    if (he == He::Trusts) for (int h : armies(c)) c.trust(h);
    size_t heard = c.events.size();
    for (int n = 0; n < days * 24; ++n) {
        const int day = c.hour / 24;
        c.step();
        for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.nation == c.player && (e.what == Event::Asks || (e.what == Event::Note && e.hq >= 0))) {
            r.asked += e.what == Event::Asks, asked += e.what == Event::Asks;
            if (talk) printf("    %s %02d:00  %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.text.c_str());
        }
        if (c.hour / 24 != day) r.days += asked > 0, asked = 0;
        if (he == He::Chooses) for (int h : armies(c)) if (c.hqs[size_t(h)].wants == Hq::Begins || c.hqs[size_t(h)].wants == Hq::Reached || c.hqs[size_t(h)].wants == Hq::Rested || c.hqs[size_t(h)].wants == Hq::Chance || c.hqs[size_t(h)].wants == Hq::Pressed) {
            const auto all = c.propose({h});
            if (all.empty()) { c.stay(h); continue; }
            const auto& list = all.begin()->second;
            if (talk) for (auto& o : list) printf("        %s: %d %%, %d days, %zu arrows\n", o.name.c_str(), o.chance, o.days, o.arrows.size());
            size_t k = 0;
            if (c.hqs[size_t(h)].wants == Hq::Chance) for (size_t i = 0; i < list.size(); ++i) if (list[i].plan == Hq::Trap) k = i;
            const bool front = list[0].plan == Hq::Strike || list[0].plan == Hq::FallBack;
            if (c.hqs[size_t(h)].stance == Stance::Hold && !front) c.stay(h); else c.approve(h, list[k]);
            ++r.decisions;
        }
        r.pool = std::max(r.pool, int(c.pool().size()));
        if (he == He::Trusts) {                                 // an army that has carried out its plan asks what next: go on by your staff. And its new divisions go to it, as the button on their paper says
            for (int h : armies(c)) if (c.idles(h)) c.trust(h), ++r.decisions;
            c.give(c.pool(), -1);
        }
        if (r.warsaw < 0 && capital >= 0 && c.owner[size_t(capital)] == c.player) r.warsaw = c.since() / 24 + 1;
        if (r.fallen < 0 && c.nations[foe].fallen) r.fallen = c.since() / 24 + 1;
    }
    for (int q : c.ground->landCells) r.taken += c.law[size_t(q)] == foe && c.owner[size_t(q)] == c.player;
    r.dead = c.nations[c.player].dead;
    if (talk) printf("    Warsaw on day %d, Poland's end on day %d; %d squares taken, %d dead and wounded; asked %d times on %d days, %d answers, most divisions in the pool %d\n", r.warsaw, r.fallen, r.taken, r.dead, r.asked, r.days, r.decisions, r.pool);
    return r;
}
// The day on which Warsaw falls, a staff alone and one that he trusts, seed by seed; 36 for not in five weeks.
std::vector<std::pair<int, int>> seeds(const Campaign& start, int n) {
    std::vector<std::pair<int, int>> out(static_cast<size_t>(n));
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (int t = 0; t < 4; ++t) pool.emplace_back([&] {
        for (int k; (k = next++) < 2 * n;) {
            Campaign c = start;
            c.seed = uint64_t(k / 2 + 1), c.waits = k % 2;
            const int day = play(c, k % 2 ? He::Trusts : He::Sleeps, 35).warsaw;
            (k % 2 ? out[size_t(k / 2)].second : out[size_t(k / 2)].first) = day < 0 ? 36 : day;
        }
    });
    for (auto& t : pool) t.join();
    return out;
}
}  // namespace

int main(int argc, char** argv) {
    talk = argc > 1 && std::string(argv[1]) == "--talk";
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto begin = [&](const char* country, const char* start = "1939-09-01") {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, start, country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        return c;
    };
    if (argc > 2 && std::string(argv[1]) == "--seeds") {        // how far apart wars are that differ in nothing else
        for (auto& [a, b] : seeds(begin("Germany"), atoi(argv[2]))) printf("Warsaw falls on day %d under the staffs alone, on day %d where he trusts them\n", a, b);
        return 0;
    }
    if (argc > 3) {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, argc > 4 ? argv[4] : "1939-09-01", argv[2])) return printf("FAIL  %s\n", error.c_str()), 1;
        c.waits = true, play(c, He::Chooses, atoi(argv[3]));
        return 0;
    }
    const Campaign germany = begin("Germany");
    Campaign alone = germany;
    const Came was = play(alone, He::Sleeps, 35);
    check(was.fallen > 0 && was.asked == 0, "without the switch the staffs of Germany win in Poland as they always did, and nobody asks: day", was.fallen);
    {
        Campaign c = germany;
        c.waits = true;
        const Came r = play(c, He::Sleeps, 35);
        check(r.warsaw < 0 && r.fallen < 0 && r.taken < was.taken / 5, "who does nothing as Germany has not won in Poland on 5 October: squares taken", r.taken);
        check(r.days <= 8, "and is not nagged: days with a question in five weeks", r.days);
        check(r.pool > 0, "new divisions wait to be given to somebody: most at a time", r.pool);
        Campaign d = germany;
        const auto bytes = c.save();
        check(d.load(bytes) && d.waits && d.hash() == c.hash(), "saved and read it is the same war", double(bytes.size()));
        for (int i = 0; i < 30; ++i) c.step(), d.step();
        check(c.hash() == d.hash(), "and goes on as the same", c.hour);
    }
    {
        Campaign c = germany;
        c.waits = true;
        const Came r = play(c, He::Trusts, 35);
        check(r.taken * 10 > was.taken * 7, "who lets all his staffs go by their plans has as much of Poland as they had alone: squares in a hundred of theirs", r.taken * 100 / std::max(1, was.taken));
        // The day Warsaw falls is another in every war, 17 to 31 with nothing changed but the seed: one war beside one other says nothing. So the mean of several of each.
        double alone_ = 0, trusted = 0;
        for (auto& [a, b] : seeds(germany, 6)) alone_ += a / 6.0, trusted += b / 6.0;
        check(std::abs(trusted - alone_) <= 5, "and takes Warsaw as they did: days apart in the mean of six wars each", std::abs(trusted - alone_));
    }
    {
        Campaign c = germany;
        c.waits = true;
        const Came r = play(c, He::Chooses, 35);
        check(r.warsaw > 0 && r.decisions >= 12, "who takes one course after another gets there too, and has decided so many times", r.decisions);
    }
    {
        Campaign c = begin("France");
        c.waits = true;
        const Came r = play(c, He::Sleeps, 30);
        check(r.pool >= 5, "France has its new divisions to give: most at a time", r.pool);
        check(r.asked >= 2 && r.days <= 8, "its armies on the German border ask when the war begins: times", r.asked);
        Campaign d = begin("France");
        d.waits = true;
        while (d.pool().size() < 4 && d.since() < 30 * 24) d.step();
        Campaign e = d;                                         // the switch turned off instead
        int far = 0, moved = 0;
        std::vector<int> away;
        for (int i : e.pool()) if (const Unit& u = e.units[size_t(i)]; u.hq >= 0) { int a = u.hq; while (a >= 0 && e.hqs[size_t(a)].level < 2) a = e.hqs[size_t(a)].parent; if (a >= 0 && e.hqs[size_t(a)].level == 2 && e.hqs[size_t(a)].cell >= 0 && e.ground->apart(u.cell, e.hqs[size_t(a)].cell) > 10) away.push_back(i), ++far; }
        e.setWaits(false);
        for (int i : away) moved += e.units[size_t(i)].train != Rail::None || e.units[size_t(i)].nextTarget >= 0;
        check(far == moved && e.pool().empty(), "the switch turned off, new divisions far from their army are sent to it", moved);
        const auto list = d.pool();
        int group = -1, army = -1;
        for (size_t h = 0; h < d.hqs.size(); ++h) if (d.hqs[h].nation == d.player) { if (d.hqs[h].level == 3 && group < 0) for (auto& k : d.hqs) if (k.parent == int(h) && k.level == 2 && k.cell >= 0) group = int(h); if (d.hqs[h].level == 2 && d.hqs[h].cell >= 0 && army < 0) army = int(h); }
        const int half = d.give({list.begin(), list.begin() + 2}, army), rest = group >= 0 ? d.give({list.begin() + 2, list.end()}, group) : 0;
        check(half == 2 && d.pool().empty() == (rest == int(list.size()) - 2) && d.units[size_t(list[0])].hq == army && !d.units[size_t(list[0])].held, "divisions given to an army and to an army group are theirs", half + rest);
    }
    {   // An answer holds: a rest lasts three days, a corps that asks carries out what it is told, and a painted order that is held up can go on.
        Campaign c = germany;
        c.waits = true;
        c.step(), c.step();
        int tenth = -1, corps = -1, eighth = -1;
        for (int h : armies(c)) if (c.hqs[size_t(h)].name.rfind("10th", 0) == 0) tenth = h; else if (c.hqs[size_t(h)].name.rfind("8th", 0) == 0) eighth = h;
        Hq::Option rest;
        rest.name = "Rest and bring up supplies", rest.plan = Hq::Halt, rest.objective = c.hqs[size_t(eighth)].cell;
        c.approve(eighth, rest);
        int early = 0;
        for (int i = 0; i < 70; ++i) c.step(), early += c.hqs[size_t(eighth)].wants != Hq::Nothing;
        for (int i = 0; i < 20; ++i) c.step();
        check(!early && c.hqs[size_t(eighth)].wants == Hq::Rested, "an army told to rest does so for three days before it asks again: hours it asked too early", early);
        for (size_t h = 0; h < c.hqs.size() && corps < 0; ++h) if (c.hqs[h].parent == tenth && c.hqs[h].level == 1 && std::count_if(c.units.begin(), c.units.end(), [&](auto& u) { return u.hq == int(h) && u.inField(); }) >= 2) corps = int(h);
        auto offer = c.propose({corps});
        check(!offer[corps].empty(), "a corps has courses of its own", double(offer[corps].size()));
        Directive d;                                            // an order for the corps alone, to a place it can reach
        d.stance = Stance::Attack;
        double nearest = 1e18;                                  // the next town: far ahead a corps alone is cut off
        for (auto& t : c.ground->cities) if (c.enemies(c.player, c.owner[size_t(t.cell)])) if (const double m = c.ground->metres(t.cell, c.hqs[size_t(corps)].cell); m < nearest) nearest = m, d.objective = t.cell;
        c.direct(corps, d);
        int there = -1;
        for (int i = 0; i < 24 * 20 && there < 0; ++i) { c.step(); if (c.hqs[size_t(corps)].wants == Hq::HeldUp) c.goOn(corps); if (c.hqs[size_t(corps)].wants == Hq::Reached) there = c.hour; }
        check(there > 0 && c.apart(corps) && c.idles(tenth), "a corps he leads is there and asks; its army still waits: hour", there);
        const auto next = c.propose({corps});
        const bool any = !next.empty();
        if (any) c.approve(corps, next.begin()->second[0]);
        for (int i = 0; i < 30; ++i) c.step();
        int marching = 0;
        for (auto& u : c.units) marching += u.hq == corps && u.inField() && (u.mission == Mission::Attack || u.nextMission == Mission::Attack);
        check(any && c.hqs[size_t(corps)].leave == Hq::ByCourse && marching > 0, "and carries out the course it is told next: divisions on their way", marching);
        int first = -1;
        for (int h : armies(c)) if (c.hqs[size_t(h)].name.rfind("1st", 0) == 0) first = h;
        // Through the Maginot line with one army alone, painted (until strikes went from place to place it was enough to send 8th Army to Warsaw): it is held up, says so, and "go on" leaves the order what it was.
        for (auto& t : c.ground->cities) if (t.name == "Metz") d.objective = t.cell;
        d.left.clear(), d.right.clear(), d.axis.clear(), d.price = Directive::Steady;                          // at any price it is there in nine days, with 40,000 men lost
        c.direct(first, d);
        int asked = 0, kept = 0;
        for (int i = 0; i < 24 * 14; ++i) { c.step(); Hq& q = c.hqs[size_t(first)]; if (q.runs && (q.wants == Hq::HeldUp || q.wants == Hq::Pressed)) { ++asked, c.goOn(first), c.step(); kept += c.hqs[size_t(first)].runs && c.hqs[size_t(first)].held && c.hqs[size_t(first)].running.objective == d.objective && c.hqs[size_t(first)].wants == Hq::Nothing; } }
        check(asked > 0 && kept == asked && asked <= 7, "an army held up on his painted order asks, and goes on with it: times in two weeks", asked);
    }
    {   // An army that holds by its staff's plan goes over the border when he tells it to: a course is his word, though its divisions are not told one by one. Finding 369.
        Campaign ready = begin("France");
        ready.waits = true;
        for (int i = 0; i < 40 * 24; ++i) ready.step();         // until they have their men
        const uint8_t de = id(ready, "Germany");
        // Before two of them the enemy is few and tired: whether they may, not whether they could, is the question.
        for (auto& u : ready.units) if (u.nation == de && u.inField() && ready.law[size_t(u.cell)] == de && std::any_of(ready.units.begin(), ready.units.end(), [&](const Unit& v) { return v.nation == ready.player && v.inField() && ready.ground->apart(u.cell, v.cell) <= 3; })) u.men /= 4, u.cohesion = 450, u.guns = 0;
        for (size_t i = 0; i < ready.units.size(); ++i) if (ready.units[i].cohesion == 450) if (Report& r = ready.known[ready.player][i]; r.cell >= 0) r.power /= 8;         // and he knows it
        for (const auto plan : {Hq::Broad, Hq::Drive}) {
            std::vector<int> who;
            int over = 0;
            Campaign c = ready;
            for (int h : armies(c)) if (c.hqs[size_t(h)].stance == Stance::Hold) for (auto& [at_, list] : c.propose({h})) for (auto& o : list) if (at_ == h && o.plan == plan && (who.empty() || who.back() != h)) c.approve(h, o), who.push_back(h);
            std::vector<uint8_t> there(c.units.size());         // who stood over there when he said it has not crossed because of it
            for (size_t k = 0; k < c.units.size(); ++k) there[k] = c.units[k].cell >= 0 && c.law[size_t(c.units[k].cell)] == de;
            for (int i = 0; i < 8 * 24; ++i) { c.step(); for (auto& u : c.units) if (u.nation == c.player && ((u.assault >= 0 && c.law[size_t(u.assault)] == de) || (u.inField() && c.law[size_t(u.cell)] == de && !(size_t(&u - c.units.data()) < there.size() && there[size_t(&u - c.units.data())]))) && std::find(who.begin(), who.end(), c.ends(u.hq)) != who.end()) ++over; }
            if (talk) printf("      %zu armies that hold are told to %s\n", who.size(), plan == Hq::Broad ? "press on" : "drive on a town");
            check(!who.empty() && over > 0, std::string("armies that hold, told to ") + (plan == Hq::Broad ? "press on" : "drive on a town") + ", go over the border: division-hours", over);
        }
    }
    {   // From Calais no staff of his proposes a town over the sea. Finding 372.
        Campaign c = begin("Germany");
        c.waits = true;
        for (int i = 0; i < 40 * 24; ++i) c.step();
        int calais = -1, army = -1, over = 0, some = 0;
        for (auto& t : c.ground->cities) if (t.name == "Calais" || t.name == "Dunkerque") calais = t.cell;
        for (int h : armies(c)) if (army < 0 && std::count_if(c.units.begin(), c.units.end(), [&](auto& u) { return u.inField() && c.ends(u.hq) == h; }) > 3) army = h;
        for (int q : c.ground->landCells) if (c.nations[c.law[size_t(q)]].name == "France" || c.nations[c.law[size_t(q)]].name == "Belgium") c.owner[size_t(q)] = c.player;
        c.nations[id(c, "France")].fallen = true;
        for (auto& u : c.units) if (u.nation != c.player && c.enemies(c.player, u.nation) && c.nations[c.law[size_t(u.cell)]].name == "France") u.state = State::Disbanded;
        for (auto& u : c.units) if (c.ends(u.hq) == army) u.cell = u.target = calais, u.next = -1, u.path.clear(), u.train = Rail::None;
        c.hqs[size_t(army)].cell = calais;
        c.step();
        for (auto& [h, list] : c.propose({army})) for (auto& o : list) if (++some, o.objective >= 0) over += !c.ground->byLand(calais, o.objective);
        check(calais >= 0 && army >= 0 && !over, "from Calais no town over the sea is proposed: such courses", over);
    }
    {   // What he tells his armies on the eve of a war out of 1936 holds when it begins.
        Campaign c = begin("Germany", "1936-01-01");
        c.waits = true;
        c.step();
        c.propose(c.player, id(c, "France"), c.hour / 24 + 12, "Attacks France");
        for (auto& d : c.decisions()) c.decide(d.turn, true);
        int told = 0, kept = 0, again = 0;
        std::vector<int> all;
        while (c.hour < (1 * 12 + 1) * 24 + 48 && !c.war(c.player)) {
            for (int h : armies(c)) if (c.asks(h) && std::find(all.begin(), all.end(), h) == all.end()) c.trust(h), all.push_back(h), ++told;
            c.step();
        }
        for (int i = 0; i < 12; ++i) { c.step(); for (int h : all) again += c.hqs[size_t(h)].wants != Hq::Nothing; }
        for (int h : all) kept += c.hqs[size_t(h)].leave == Hq::ByStaff;
        check(told > 0 && kept == told && !again, "1936: what armies are told on the eve holds when the war begins, and they do not ask twice", told);
    }
    for (const char* who : {"France", "Germany"}) {              // a war that nobody has written a plan for, out of the peace of 1936
        Campaign c = begin(who, "1936-01-01");
        c.waits = true;
        for (int i = 0; i < 24 * 5; ++i) c.step();
        check(std::none_of(c.hqs.begin(), c.hqs.end(), [](auto& q) { return q.wants != Hq::Nothing; }), std::string("1936: nobody asks as long as there is peace, ") + who, c.hour);
        const uint8_t foe = id(c, std::string(who) == "France" ? "Germany" : "France");
        c.declare(c.player, foe);
        const Came r = play(c, He::Sleeps, 15);
        int land = 0, asks = 0, offers = 0;
        for (int q : c.ground->landCells) land += c.law[size_t(q)] == foe && c.owner[size_t(q)] == c.player;
        std::vector<int> all;
        for (int h : armies(c)) if (c.asks(h)) all.push_back(h), ++asks;
        for (auto& [h, list] : c.propose(all)) offers += !list.empty();
        check(asks > 0 && offers == asks && land < 4, std::string("1936: war is declared, and the armies at the border ask, with courses, and take nothing by themselves, ") + who, asks);
        if (talk) for (int h : all) { printf("    %s at %s:", c.hqs[size_t(h)].name.c_str(), c.place(c.hqs[size_t(h)].cell).c_str()); for (auto& o : c.weigh(h)) printf(" [%s %d%% %d]", o.name.c_str(), o.chance, o.days); puts(""); }
        if (talk) printf("    asked %d, land %d, offers %d, pool %d\n", r.asked, land, offers, r.pool);
    }
    return printf("%s\n", failures ? "FAILED" : "all right"), failures ? 1 : 0;
}
