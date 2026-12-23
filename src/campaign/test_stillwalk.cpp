// Winters on a quiet front under any orders in any order (quiet.cpp): what armies do with the weeks, raids from both sides, armies let go, given back, sent to attack or drawn back,
// divisions moved and handed about, peace and a second war, saving and opening. After every day the same questions: nobody has less than no men; what the state is about is there;
// a saved war is the same one; no sentence with an impossible number. Needs the map: WW2_DATA.   test_stillwalk [SEED [DAYS [COUNTRY...]]]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
using namespace campaign;

namespace {
struct Walk {
    std::string out;
    int bad = 0;
    uint64_t r = 1;
    int roll(int n) { r ^= r << 13, r ^= r >> 7, r ^= r << 17; return int(r % uint64_t(std::max(1, n))); }
    template <class... T> void tell(const char* f, T... v) { char b[2000]; std::snprintf(b, sizeof b, f, v...), out += b; }

    void questions(const Campaign& c, size_t& heard, const std::string& did) {
        auto wrong = [&](const std::string& what) { ++bad, tell("FAIL  %s %02d:00: %s\n      last orders: %s\n", dateOf(c.hour / 24).c_str(), c.hour % 24, what.c_str(), did.substr(did.size() > 500 ? did.size() - 500 : 0).c_str()); };
        for (auto& u : c.units) {
            if (u.men < 0 || u.cohesion < 0 || u.cohesion > 1000 || u.dug < 0 || u.dug > 1000 || u.ammo < 0) { wrong(u.name + ": men " + std::to_string(u.men) + " heart " + std::to_string(u.cohesion) + " dug " + std::to_string(u.dug)); break; }
            if (u.nose > 0 && u.nosed < 0) { wrong(u.name + " knows something, and nobody knows of where"); break; }
            if (u.away > 0 && !u.gone_() && !c.war(u.nation) && u.away > 340) { wrong(u.name + " has men away in peace"); break; }
        }
        for (size_t h = 0; h < c.hqs.size(); ++h) {
            const Hq& q = c.hqs[h];
            const std::string who = q.name + " (" + c.nations[q.nation].name + ")";
            const bool set = q.duty != Duty::Usual || q.ordered || q.wish != Hq::Content || q.week.hour >= 0;
            if (!set) continue;
            const auto k = c.calm(int(h));
            if (c.hour % 24 == 7 && !c.war(q.nation)) { wrong(who + " is still about its quiet front in peace"); break; }
            if (c.hour % 24 == 7 && q.duty == Duty::Patrol && k.divisions && k.quiet && !k.faced) { wrong(who + " patrols with nobody before it"); break; }
            if (c.hour % 24 == 7 && q.wish != Hq::Content && (q.nation != c.player || !c.waits || q.leave == Hq::ByStaff)) { wrong(who + " asks, and it is not his to say"); break; }
            if (q.wish != Hq::Content && ((q.runs && q.running.stance == Stance::Attack) || (q.orderIn >= 0 && q.order.stance == Stance::Attack))) { wrong(who + " asks what to do and has been told to attack"); break; }
            if (q.week.hour > c.hour || q.dutySince > c.hour) { wrong(who + " has done it since a day that is to come"); break; }
        }
        for (auto& f : c.forays) if (f.hour < c.hour - 24) { wrong("a raid that never went"); break; }
        for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.what == Event::Line) {
            if (e.text.find("-") != std::string::npos && e.text[e.text.find("-") + 1] >= '0' && e.text[e.text.find("-") + 1] <= '9') wrong("a sentence with a number below nothing: " + e.text);
            if (e.text.find("some 0") != std::string::npos || e.text.find("  ") != std::string::npos || e.text.find("..") != std::string::npos) wrong("a sentence that is none: " + e.text);
        }
    }

    void go(const Campaign& begun, uint64_t seed, int days) {
        Campaign c = begun;
        c.seed = seed, r = seed * 0x9e3779b97f4a7c15ull | 1;
        const uint8_t me = c.player;
        std::string did;
        int duties = 0, raids = 0, attacks = 0, saves = 0, wars = 0, moved = 0, prisoners = 0;
        uint8_t foe = 0;
        size_t heard = c.events.size();
        for (int day = 0; day < days && bad < 5; ++day) {
            std::vector<int> armies, all;
            for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == me && c.hqs[h].level <= 2 && c.calm(int(h)).divisions) armies.push_back(int(h));
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && u.inField()) all.push_back(int(i));
            if (armies.empty() || all.empty()) break;
            if (day % 45 == 30) {                               // peace, a week of it, and another war with the same one
                for (int n = 1; n < kNations; ++n) if (c.enemies(me, uint8_t(n)) && !c.nations[size_t(n)].fallen) foe = uint8_t(n), c.peace(me, uint8_t(n));
                did += "; peace";
            } else if (day % 45 == 37 && foe && !c.enemies(me, foe)) c.declare(me, foe), did += "; war", ++wars;
            for (int n = 0; n < 5; ++n) {
                const int h = armies[size_t(roll(int(armies.size())))], i = all[size_t(roll(int(all.size())))], what = roll(18);
                const std::string who = c.hqs[size_t(h)].name;
                if (what < 6) { const int d = roll(int(Duty::kDuties)); c.tell(h, Duty(d)), ++duties, did += "; " + who + " " + words(Duty(d)); }
                else if (what < 10) {                           // a raid at somebody who lies there, by us or by them
                    const bool us = roll(3) > 0;
                    for (int k = 0; k < 60; ++k) if (const int j = roll(int(c.units.size())); c.units[size_t(j)].inField() && (us ? c.enemies(me, c.units[size_t(j)].nation) : c.units[size_t(j)].nation == me)) {
                        const bool big = roll(2);
                        const int cell = c.units[size_t(j)].cell;
                        if (us) { if (c.foray(cell, big)) { ++raids; break; } }
                        else for (int o = 1; o < kNations; ++o) if (c.enemies(me, uint8_t(o))) if (const auto v = c.considerForay(cell, big, uint8_t(o))) { c.forays.push_back({v.unit, v.cell, v.hour, big}), ++raids; break; }
                    }
                    did += "; a raid";
                } else if (what < 11) c.trust(h), did += "; " + who + " to its staff";
                else if (what < 12) c.stay(h), did += "; " + who + " waits";
                else if (what < 13) c.releaseHq(h), did += "; " + who + " let go";
                else if (what < 14) {                           // to attack, somewhere near
                    Directive d;
                    d.stance = Stance::Attack;
                    const Unit& u = c.units[size_t(i)];
                    for (int k = 0; k < 40 && d.objective < 0; ++k) { const int x = c.ground->x(u.cell) + roll(9) - 4, y = c.ground->y(u.cell) + roll(9) - 4; if (x < 0 || y < 0 || x >= c.ground->w || y >= c.ground->h) continue; const int q = y * c.ground->w + x; if (c.ground->land[size_t(q)] && c.enemies(me, c.owner[size_t(q)])) d.objective = q; }
                    if (d.objective >= 0 && c.war(me)) { const int a = std::max(0, c.ends(u.hq)); if (c.direct(a, d)) ++attacks, did += "; " + c.hqs[size_t(a)].name + " attacks"; }
                } else if (what < 15) { const Unit& u = c.units[size_t(i)]; const int to = c.units[size_t(all[size_t(roll(int(all.size())))])].cell; if (roll(2)) c.byRail(i, to); else c.order(i, Mission::Hold, to); ++moved, did += "; " + u.name + " moved"; }
                else if (what < 16) c.release(i);
                else if (what < 17) c.assign(i, h), did += "; a division to " + who;
                else if (Unit& v = c.units[size_t(roll(int(c.units.size())))]; roll(6) == 0 && v.inField() && v.state == State::Ready && v.men > 500) v.men = v.start = 150 + roll(300), did += "; " + v.name + " is a handful";       // small units there are in every army
                if (roll(40) == 0) c.setWaits(!c.waits), did += "; waits " + std::to_string(c.waits);
            }
            if (!c.waits && roll(10) == 0) c.setWaits(true);
            const int stop = roll(24);
            for (int k = 0; k < 24; ++k) {
                c.step();
                if (k == stop && day % 3 == 0) {
                    Campaign b = begun;
                    if (!b.load(c.save()) || b.hash() != c.hash()) { ++bad, tell("FAIL  %s: saved and opened it is another war, or refused\n      last orders: %s\n", dateOf(c.hour / 24).c_str(), did.substr(did.size() > 500 ? did.size() - 500 : 0).c_str()); break; }
                    c = std::move(b), ++saves;
                }
                if (c.hour % 24 == 7 || c.hour % 24 == 13) questions(c, heard, did);
            }
        }
        for (auto& e : c.events) prisoners += e.what == Event::Line && e.text.find("brought in") != std::string::npos;
        tell("%s  %s, %d days from %s on, seed %d: %d duties, %d raids (%d with prisoners), %d attacks, %d moved, %d second wars, %d saved and opened\n", bad ? "FAIL" : "ok  ", c.nations[me].name.c_str(), days, dateOf(begun.hour / 24).c_str(), int(seed), duties, raids, prisoners, attacks, moved, wars, saves);
    }
};
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    std::vector<std::string> who;
    for (int i = 3; i < argc; ++i) who.push_back(argv[i]);
    if (who.empty()) who = {"France", "Germany"};
    std::vector<Campaign> begun;
    std::vector<Walk> walks;
    for (auto& name : who) {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", name)) return printf("FAIL  %s\n", error.c_str()), 1;
        c.setWaits(true), c.setCalm(true);
        for (int k = 0; k < 10 * 24; ++k) c.step();
        for (int seed = 0; seed < 2; ++seed) begun.push_back(c);
    }
    walks.resize(begun.size());
    std::vector<std::thread> go;
    const uint64_t seed = argc > 1 ? uint64_t(atoll(argv[1])) : 1;
    for (size_t i = 0; i < walks.size(); ++i) go.emplace_back([&, i] { walks[i].go(begun[i], seed + i, argc > 2 ? atoi(argv[2]) : 75); });
    for (auto& t : go) t.join();
    int bad = 0;
    for (auto& w : walks) fputs(w.out.c_str(), stdout), bad += w.bad;
    return bad;
}
