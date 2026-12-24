// The supreme command (supreme.cpp): each division has one task, nobody goes to and fro, no front is stripped, whom allies get, what gathers where a government has a claim, what it answers its
// government of a war of choice, and the save. Single situations, each well under a minute. Needs the map: WW2_DATA.
//   test_supreme [book|choice|east|save|all] [SEED]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-126s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
bool field(const Campaign& c, const Unit& u) { const Type& t = c.types[size_t(u.type)]; return !u.gone_() && !t.local && t.kind != Type::Fortress; }
double units(const Book& b, int32_t s) { return double(s) / b.unit; }
double at(const Campaign& c, uint8_t n, command::Kind k, uint8_t beyond, bool wants) { const Book* b = c.bookOf(n); double s = 0; if (b) for (auto& t : b->theatres) if (t.kind == k && t.by.has(beyond)) s += units(*b, wants ? t.line.wants : t.now); return s; }
// What its government makes of an act today: tenths of points.
states::Urge urge(Campaign& c, const char* act) {
    states::View v = c.view();                                  // as govern() has it
    for (size_t n = 1; n < c.nations.size(); ++n) if (const int p = c.cabinets.power[n]; p >= 0 && c.war(uint8_t(n))) if (const auto q = c.prospect(uint8_t(n)); q.foe) v.outlook[p].foe = c.cabinets.power[q.foe], v.outlook[p].around = q.around, v.outlook[p].through = q.through, v.outlook[p].ready = q.ready, v.outlook[p].time = q.time;
    c.cabinets.states.show(v);
    return c.cabinets.states.urge(c.cabinets.data->row(act));
}
void say(const char* what, const states::Urge& u) { printf("      %s: %d = aim %d want %d chance %d fear %d unready %d burden %d leaning %d ground %d time %d\n", what, u.all() / 10, u.aim / 10, u.want / 10, u.chance / 10, u.fear / 10, u.unready / 10, u.burden / 10, u.leaning / 10, u.ground / 10, u.time / 10); }
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    const std::string what = argc > 1 ? argv[1] : "all";
    const uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01")) return printf("FAIL  %s\n", error.c_str()), 1;
    c.player = 0, c.seed = seed, c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    const uint8_t de = id(c, "Germany"), fr = id(c, "France"), gb = id(c, "United Kingdom"), su = id(c, "Soviet Union"), fi = id(c, "Finland"), ee = id(c, "Estonia"), be = id(c, "Belgium"), pl = id(c, "Poland");

    // Seven weeks from the first shot. Every day: one task for each, and who goes where.
    int homeless = 0, twice = 0, back = 0, sent = 0, stripped = 0, looked = 0;
    struct Trip { int32_t hour = -1; int from = 0, to = 0; };
    std::map<int, Trip> trips;
    std::vector<int32_t> was(c.units.size(), -1);
    std::vector<int16_t> stood(c.units.size(), -1);
    auto daily = [&](Campaign& w) {
        std::vector<int> told(w.units.size());
        for (auto& f : w.overseas) for (int32_t i : f.bound) ++told[size_t(i)];
        for (auto& d : w.deployments) if (d.hour >= 0) for (size_t i = 0; i < w.units.size(); ++i) if (w.units[i].nation == d.nation && w.units[i].hq >= 0 && std::find(d.hqs.begin(), d.hqs.end(), w.ends(w.units[i].hq)) != d.hqs.end()) ++told[i];
        was.resize(w.units.size(), -1), stood.resize(w.units.size(), -1);
        for (size_t i = 0; i < w.units.size(); ++i) if (const Unit& u = w.units[i]; field(w, u)) {
            const Book* b = w.bookOf(u.nation);
            if (!b) continue;
            homeless += u.theatre > 0 && !b->at(u.theatre), twice += told[i] > 1, ++looked;
            if (u.sent >= 0 && u.sent != was[i]) {
                ++sent;
                if (auto t = trips.find(int(i)); t != trips.end() && u.sent - t->second.hour < 21 * 24 && t->second.from == u.theatre) ++back;
                trips[int(i)] = {u.sent, stood[i], u.theatre};
            }
            was[i] = u.sent, stood[i] = u.theatre;
        }
        for (auto& b : w.ledger) for (auto& t : b.theatres) if (t.kind != command::Kind::Home && t.line.here >= std::min(t.line.wants, t.line.needs) && t.now < std::min({t.line.wants, t.line.needs, t.line.here}) - 3 * b.unit) ++stripped;
    };
    const int days = what == "east" ? 60 : 46;
    for (int d = 0; d < days; ++d) { for (int h = 0; h < 24; ++h) c.step(); daily(c); }
    printf("      %s; divisions of France in the book %.0f\n", dateOf(c.hour / 24).c_str(), [&] { double s = 0; for (auto& t : c.bookOf(fr)->theatres) s += units(*c.bookOf(fr), t.now); return s; }());
    if (what == "all" || what == "book") {
        check(looked > 10000 && !homeless, "division-days with a task in a theatre that does not exist", homeless);
        check(!twice, "with two tasks", twice);
        check(sent > 0 && back * 50 <= sent, "of " + std::to_string(sent) + " that were sent, back again within three weeks", back);
        check(!stripped, "fronts, borders and coasts that were held and were stripped: theatre-days", stripped);
        int there = 0;
        for (auto& u : c.units) there += u.nation == gb && field(c, u) && c.big(u) && c.guest(u) >= 0;
        check(there >= 3 && there <= 6, "British divisions in France", there);
        check(at(c, su, command::Kind::Watch, de, false) >= 8, "the Soviet Union holds its border with Germany: divisions and brigades, by strength", at(c, su, command::Kind::Watch, de, false));
        check(!c.friends(su, ee) && (at(c, su, command::Kind::Watch, fi, false) >= 10 || c.enemies(su, fi)), "and gathers where its government has a claim: before Finland", at(c, su, command::Kind::Watch, fi, false));
        check(at(c, de, command::Kind::Gate, be, false) >= 5, "Germany covers its border with Belgium", at(c, de, command::Kind::Gate, be, false));
        check(at(c, fr, command::Kind::Gate, be, false) >= 20, "and France its own", at(c, fr, command::Kind::Gate, be, false));
    }
    if (what == "all" || what == "save") {
        int bad = 0;
        for (int h = 0; h < 24; h += 3, c.step(), c.step(), c.step()) {
            Campaign a = c, b = c;
            if (!b.load(c.save()) || b.save() != c.save()) { ++bad; continue; }
            for (int k = 0; k < 26; ++k) a.step(), b.step();
            bad += a.hash() != b.hash();
        }
        check(!bad, "saved at eight hours of a day, read and gone on with: another war", bad);
    }
    if (what == "all" || what == "choice") {
        // France has given up, and it is summer: a war against the Soviet Union then, and in the next year.
        Campaign w = c;
        w.stops(fr, true, true, "France: asks for an armistice");
        auto on = [&](int y, int m, int d) { Campaign k = w; k.hour = calendar::dayOf(y, m, d) * 24 + 1; for (auto& u : k.units) if (u.state != State::Mobilising) u.ready = std::min(u.ready, k.hour); for (int h = 0; h < 32; ++h) k.step(); return k; };
        Campaign july = on(1940, 7, 1), may = on(1941, 5, 5);
        const auto late = urge(july, "soviet"), early = urge(may, "soviet");
        for (const Campaign* k : {&july, &may}) { const auto m = k->marchDays(k->seat(de), k->seat(su)), b = k->marchDays(k->seat(su)); printf("      %s: the way to Moscow thaws on day %d, is dry on day %d and sticks from day %d; Moscow %d, %d, %d; it is day %d\n", dateOf(k->hour / 24).c_str(), m.thaw, m.dry, m.mud, b.thaw, b.dry, b.mud, calendar::dayOfYear(k->hour / 24)); }
        say("Germany against the Soviet Union, on 1 July 1940", late), say("on 5 May 1941", early);
        if (const auto* a = july.cabinets.states.view().answer(july.cabinets.power[de], july.cabinets.power[su])) printf("      its answer in July: odds %d, bound %d, ready %d, gathers in %d days, takes %d of %d days left\n", a->odds, a->bound, a->ready, a->gather, a->days, a->left);
        check(late.ground <= -120 && early.ground >= -20, "what is missing of the summer speaks against a war begun in August, and not in June: points", late.ground / 10.0);
        // In the middle of a war with the Soviet Union it does not go to Norway.
        Campaign quiet = may, war = may;
        war.declare(de, su);
        for (int h = 0; h < 14 * 24; ++h) war.step();
        for (int h = 0; h < 24; ++h) quiet.step();
        const auto free = urge(quiet, "norway"), bound = urge(war, "norway");
        say("Norway while the army is free", free), say("and while it fights in Russia", bound);
        check(bound.all() <= free.all() - 100, "a war of choice while the army is bound elsewhere: points off", (free.all() - bound.all()) / 10.0);
    }
    if (what == "west") {                                       // the armies of October in the spring of 1940, and the governments left to themselves: the attack in the west is resolved, gathers, and leaves nothing bare
        Campaign w = c;
        w.hour = calendar::dayOf(1940, 4, 1) * 24 + 1;
        for (auto& u : w.units) if (u.state != State::Mobilising) u.ready = std::min(u.ready, w.hour);
        int resolved = -1, came = -1, armies = 0, divisions = 0;
        for (int d = 0; d < 75 && came < 0; ++d) {
            for (int h = 0; h < 24; ++h) w.step();
            daily(w);
            if (d % 10 == 0 && resolved < 0) { Campaign k = w; say(dateOf(k.hour / 24).c_str(), urge(k, "west")); }
            for (auto& r : w.resolves) if (r.nation == de && r.foe == fr && r.around && resolved < 0) {
                resolved = d, say("resolved on day " , urge(w, "west"));
                for (auto& f : w.fronts(de)) printf("      %-46s %s\n", f.head.c_str(), f.text.c_str());
            }
            for (auto& k : w.deployments) if (k.nation == de && k.hour >= 0) { armies = int(k.hqs.size()), divisions = 0; for (auto& u : w.units) if (u.nation == de && field(w, u) && w.big(u) && u.hq >= 0 && std::find(k.hqs.begin(), k.hqs.end(), w.ends(u.hq)) != k.hqs.end()) ++divisions; }
            if (w.enemies(de, be)) came = d;
        }
        if (resolved < 0) say("not resolved", urge(w, "west"));
        for (auto& q : w.ruses) printf("      deception: %s before %s, %s, since %s, at most %d divisions believed in, %s\n", w.nations[q.by].name.c_str(), w.nations[q.on].name.c_str(), w.place(q.cell).c_str(), dateOf(q.since / 24).c_str(), q.most, q.seen >= 0 ? "seen through" : "not seen through");
        printf("      resolved after %d days, came after %d, with %d armies of %d divisions\n", resolved, came, armies, divisions);
        check(came > 0 && divisions >= 20, "Germany attacks in the west by itself, with divisions", divisions);
        if (came > 0) {                                         // and on the fourth day of it a file is the same war
            for (int h = 0; h < 90; ++h) w.step();
            int bad = 0;
            for (int h = 0; h < 24; h += 6) {
                Campaign a = w, b = w;
                if (!b.load(w.save()) || b.save() != w.save()) ++bad;
                for (int k = 0; k < 26; ++k) a.step(), b.step();
                bad += a.hash() != b.hash();
                for (int k = 0; k < 6; ++k) w.step();
            }
            check(!bad, "saved on the fourth day of the attack, at four hours: another war", bad);
        }
        check(!stripped, "fronts, borders and coasts that were stripped for it: theatre-days", stripped);
        check(back * 50 <= sent, "of " + std::to_string(sent) + " that were sent, back again within three weeks", back);
    }
    if (what == "all" || what == "east") {
        // The Soviet Union attacks Germany, with most of its army in the west.
        Campaign w = c;
        const double before = at(w, de, command::Kind::Watch, su, false), west = at(w, de, command::Kind::Front, fr, false), need = [&] { for (auto& t : w.bookOf(de)->theatres) if (t.kind == command::Kind::Front) return units(*w.bookOf(de), t.line.needs); return 0.0; }();
        w.declare(su, de);
        trips.clear(), sent = back = stripped = 0;
        for (int d = 0; d < 35; ++d) { for (int h = 0; h < 24; ++h) w.step(); daily(w); }
        const double after = at(w, de, command::Kind::Front, su, false), left = at(w, de, command::Kind::Front, fr, false);
        printf("      Germany: before the Soviet Union %.0f and then %.0f, before France %.0f and then %.0f\n", before, after, west, left);
        check(after > before + 8, "attacked in the east it sends divisions there", after - before);
        check(left >= std::min(need, west) * 0.55, "and leaves the west more than half of what would hold it, of " + std::to_string(int(need)), left);
        check(back * 50 <= sent, "of " + std::to_string(sent) + " that were sent, back again within three weeks", back);
    }
    (void)pl;
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
