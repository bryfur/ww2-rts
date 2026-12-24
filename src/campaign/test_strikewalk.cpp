// Attacks out of a front, and of whole armies (strike.cpp), and armies of his own (groups.cpp: made, joined, left, dissolved, a corps below a corps, lines near and far, by rail and on
// foot), under any orders in any order: fronts, attacks at every price and hour, Stop, Start, every answer, divisions taken out by hand
// or by rail, corps with a word of their own, the setting switched, peace and the next war, saving and loading at any moment. After every hour the same questions; at the end all is let come
// to rest, and everybody has a post. Needs the map: WW2_DATA.   test_strikewalk [SEED [DAYS [COUNTRY...]]]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <thread>
using namespace campaign;

namespace {
struct Walk {
    std::string out;
    int bad = 0;
    uint64_t r = 1;
    std::vector<std::string> did;
    std::map<std::string, int> how;
    int roll(int n) { r ^= r << 13, r ^= r >> 7, r ^= r << 17; return int(r % uint64_t(std::max(1, n))); }
    template <class... T> void tell(const char* f, T... v) { char b[4000]; std::snprintf(b, sizeof b, f, v...), out += b; }
    void fault(const Campaign& c, int h, const char* what, const std::string& who = "") {
        if (++bad > 4) return;
        std::string last;
        for (auto& t : did) last += (last.empty() ? "" : "; ") + t;
        const Hq& q = c.hqs[size_t(std::max(0, h))];
        tell("FAIL  %s, hour %d of the day: %s%s\n      %s: phase %d, ended %d, runs %d, stance %d, against %d, begins %d, began %d, order in %d, wants %d, waits %d\n      last orders: %s\n", dateOf(c.hour / 24).c_str(), c.hour % 24, what, who.c_str(), h < 0 ? "-" : q.name.c_str(), q.phase, q.ended, q.runs, int(q.running.stance), bool(q.running.against), q.running.begins < 0 ? -1 : q.running.begins - c.hour, q.began < 0 ? -1 : c.hour - q.began, q.orderIn, int(q.wants), c.waits, last.c_str());
    }
    static bool above(const Campaign& c, const Unit& u, int h) { for (int k = u.hq, n = 0; k >= 0 && n < 8; k = c.hqs[size_t(k)].parent, ++n) if (k == h) return true; return false; }

    std::map<int, std::vector<int>> trail;                      // [staff]: squares to go, hour by hour
    std::map<int, int> lost;                                    // hours its staff has been alone: it looks every three
    std::map<int, int> old, promised;                           // hours a question has not been so; the limit he saw last
    std::map<int, int> paid;                                    // hours its price has been paid: it looks every three
    std::map<int, int> since;                                   // [staff]: hours it has been signed for a later day
    void hour(Campaign& c) {
        const uint8_t me = c.player;
        std::map<int, std::pair<int, int64_t>> had;
        std::map<int, std::vector<std::pair<int, int>>> men;
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.toldOff(c.hqs[h])) { had[int(h)] = {c.hqs[h].total, 0}; for (int i : c.goers(int(h))) men[int(h)].push_back({i, c.units[size_t(i)].men}); }
        std::map<int, int32_t> goals;
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.striking(c.hqs[h])) goals[int(h)] = c.hqs[h].running.objective;
        std::vector<int> then;
        for (auto& u : c.units) then.push_back(u.men);
        c.step();
        for (auto& [h, goal] : goals) if (const Hq& q = c.hqs[size_t(h)]; q.wants == Hq::Reached && q.asked == c.hour - 1 && q.said.find(" has reached ") != std::string::npos) {
            int near = 999;
            for (auto& u : c.units) if (u.nation == c.player && u.inField() && above(c, u, h)) near = std::min(near, c.ground->apart(u.cell, goal));
            if (near > 4) fault(c, h, "says it is there, and nobody of it is: squares ", std::to_string(near));
        }
        for (auto& [h, was] : had) if (const Hq& q = c.hqs[size_t(h)]; q.phase && q.total > was.first) {        // what is counted has been lost, by those who go
            int lost = 0;
            for (int i : c.goers(h)) if (std::none_of(men[h].begin(), men[h].end(), [&](auto& p) { return p.first == i; })) men[h].push_back({i, then[size_t(i)]});           // has joined it in this hour
            for (auto [i, m] : men[h]) lost += std::max(0, m - c.units[size_t(i)].men);
            if (q.total - was.first > lost + 15 * int(men[h].size()) + 15) fault(c, h, "more men counted than those who go have lost: ", std::to_string(q.total - was.first) + " and " + std::to_string(lost) + [&] { std::string t; for (auto [i, m] : men[h]) t += "; " + c.units[size_t(i)].name + " " + std::to_string(m) + " " + std::to_string(c.units[size_t(i)].men) + " state " + std::to_string(int(c.units[size_t(i)].state)); return t.substr(0, 300); }());
        }
        const bool war = c.war(me);
        for (size_t k = 0; k < c.hqs.size(); ++k) {
            const Hq& q = c.hqs[k];
            const int h = int(k);
            if (!q.phase) {
                since.erase(h), trail.erase(h), promised.erase(h), old.erase(h);
                if (q.nation == me && war && q.runs && q.level <= 2 && q.running.stance == Stance::Attack && q.running.objective >= 0 && (q.running.against || c.waits)) fault(c, h, "an attack in force that has no phase");
                continue;
            }
            if (!war || !q.runs || q.running.stance != Stance::Attack || q.running.objective < 0) fault(c, h, "a phase without an attack");
            if (q.phase == Hq::Signed && c.hour > q.running.begins - 24 + 1) fault(c, h, "its hour comes, and nobody is told off");
            if (q.phase == Hq::Gathers && c.hour > q.running.begins + 1) fault(c, h, "its hour has come, and it does not go");
            if (q.phase == Hq::Rests && c.hour > q.running.begins + 1) fault(c, h, "it has rested, and does not go on");
            if (q.phase == Hq::Goes && c.goers(h).empty() && q.until < c.hour - 1) fault(c, h, "it goes, and nobody goes");
            if (q.phase == Hq::Goes && c.limit(h) && q.total >= c.limit(h)) { if (++paid[h] > 6) fault(c, h, "the price is long paid"); } else paid.erase(h);
            // Who has come nearer all the time has not stopped for want of it, whoever has joined him or left him.
            auto& t = trail[h];
            if (q.phase == Hq::Goes) t.push_back(c.togo(h));
            else if (q.phase == Hq::Stands && q.ended == Hq::Held && !t.empty()) {
                const size_t look = std::min<size_t>(t.size(), q.running.price == Directive::Careful ? 36 : q.running.price == Directive::Steady ? 48 : 96);
                if (look >= 36 && t[t.size() - look] - t.back() >= 4 && t.back() >= 0) fault(c, h, "held up, though the foremost have come nearer: ", std::to_string(t[t.size() - look]) + " to " + std::to_string(t.back()));
                t.clear();
            } else if (q.phase != Hq::Stands) t.clear();
            // Its staff is where it is.
            if (q.phase == Hq::Goes && !q.running.against && c.hour > q.began + 6 && c.togo(h) >= 0) {
                int off = 999;
                for (int i : c.goers(h)) if (c.units[size_t(i)].inField()) off = std::min(off, c.ground->apart(c.units[size_t(i)].cell, q.cell));
                if (off == 999 || off <= 9) lost.erase(h); else if (++lost[h] > 4) fault(c, h, "its staff is far from everybody who goes: squares ", std::to_string(off));
            }
            // A question lies there only while it is so.
            if (q.phase == Hq::Goes && q.wants != Hq::Nothing && (q.beside >= 0 ? c.bare(h) < 0 : c.open(h).unit < 0)) { if (++old[h] > 7) fault(c, h, "asks what is no longer so"); } else old.erase(h);
            // What the slip promises is what the rule does.
            if (q.phase == Hq::Stands && q.ended == Hq::Paid && promised.count(h) && c.hour == q.until && q.total + 60 < promised[h] * 9 / 10) fault(c, h, "stopped before the price on the slip was paid: ", std::to_string(q.total) + " of " + std::to_string(promised[h]));
            if (c.limit(h)) promised[h] = c.limit(h); else promised.erase(h);
            if (q.phase == Hq::Stands && (!q.ended || (c.waits && q.orderIn < 0 && q.wants == Hq::Nothing && !quiet))) fault(c, h, "it stands, and nobody is asked");
            const bool later = q.phase == Hq::Signed || (q.phase == Hq::Halted && q.began < 0);
            if (later) ++since[h]; else since.erase(h);
            if (later && since[h] > 40) for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.inField() && !u.held && u.state == State::Ready && u.told && u.mission == Mission::Attack && u.cut < 24 && u.train == Rail::None && above(c, u, h) && c.mans(h, u)) { fault(c, h, "nobody goes yet, and one attacks: ", u.name); break; }
        }
        for (const Unit& u : c.units) if (u.goes && !u.gone_()) {
            int whose = -1;
            for (int k = u.hq, n = 0; k >= 0 && n < 8 && whose < 0; k = c.hqs[size_t(k)].parent, ++n) if (c.striking(c.hqs[size_t(k)])) whose = k; else if (c.apart(k)) break;
            if (whose < 0 || !c.toldOff(c.hqs[size_t(whose)])) { fault(c, whose < 0 ? u.hq : whose, "goes with an attack that is none: ", u.name); break; }
            if (u.post >= 0 || u.spare) { fault(c, whose, "goes, and has a post: ", u.name); break; }
        }
    }
    bool quiet = false;                                         // he has answered nothing on purpose

    // Who is under whom, and what hangs on it: groups.cpp.
    std::vector<std::pair<int, int>> corpsWere;
    static std::vector<int> below(const Campaign& c, int h) { std::vector<int> v; for (size_t i = 0; i < c.units.size(); ++i) if (c.movable(c.units[i]) && above(c, c.units[i], h)) v.push_back(int(i)); return v; }
    void staffs(const Campaign& c) {
        for (size_t h = 0; h < c.hqs.size(); ++h) {
            int up = 0;
            for (int k = int(h); k >= 0 && up < 9; k = c.hqs[size_t(k)].parent) ++up;
            if (up > 8) return fault(c, int(h), "stands above itself");
            if (const Hq& q = c.hqs[h]; q.nation == c.player && q.was != Hq::kNever && q.was == q.parent) return fault(c, int(h), "would go back to where it is");
            if (const Hq& q = c.hqs[h]; q.own && q.cell < 0 && c.empty(int(h)) && (q.held || q.runs || q.phase || q.ended || q.prepared || q.wants != Hq::Nothing)) return fault(c, int(h), "is dissolved, and has an order or a question");
        }
        for (const Unit& u : c.units) if (u.nation == c.player && !u.gone_()) {
            bool front_ = false, line = false;
            for (int k = u.hq; k >= 0; k = c.hqs[size_t(k)].parent) front_ |= c.painted(c.hqs[size_t(k)]), line |= c.hqs[size_t(k)].runs && !c.hqs[size_t(k)].running.line.empty();
            if ((u.post >= 0 || u.spare) && !front_) return fault(c, u.hq, "has a place in a front, and none of its staffs holds one: ", u.name);
            if (u.stand >= 0 && !line) return fault(c, u.hq, "is on its way to a line, and none of its staffs has one: ", u.name);
            if (u.stand >= 0 && (u.goes || u.post >= 0)) return fault(c, u.hq, "has a place on a line, and goes with an attack or has a post: ", u.name);
            if (u.origin >= 0 && u.origin == u.hq) return fault(c, u.hq, "would go back to where it is: ", u.name);
        }
    }

    // What an army does on a quiet front, and raids: quiet.cpp.
    void weeks(const Campaign& c) {
        for (size_t h = 0; h < c.hqs.size(); ++h) {
            const Hq& q = c.hqs[h];
            if (q.duty == Duty::Usual && !q.ordered && q.wish == Hq::Content) continue;
            if (!c.war(q.nation)) return fault(c, int(h), "is about a quiet front in peace");
            if (c.ends(int(h)) != int(h)) return fault(c, int(h), "is about a quiet front, and that is its army's to say");
            if (q.own && c.empty(int(h))) return fault(c, int(h), "is dissolved, and about a quiet front");
            if (c.toldOff(q)) return fault(c, int(h), "attacks, and is about a quiet front");
        }
        for (const Unit& u : c.units) {
            if (u.men < 0) return fault(c, u.hq, "has less than nobody: ", u.name);
            if (c.still(u) && (u.goes || u.stand >= 0)) return fault(c, u.hq, "lies still, and is on its way: ", u.name);
            if (u.nose > 0 && u.nosed < 0) return fault(c, u.hq, "knows something, and nobody knows of where: ", u.name);
        }
        for (auto& f : c.forays) if (f.hour < c.hour - 24) return fault(c, c.units[size_t(f.unit)].hq, "a raid that never went: ", c.units[size_t(f.unit)].name);
    }

    void go(const Campaign& begun, uint64_t seed, int days) {
        Campaign c = begun;
        r = seed * 0x9e3779b97f4a7c15ull | 1;
        const uint8_t me = c.player;
        const Ground& g = *c.ground;
        c.setWaits(true), c.setCalm(true);
        // A corps below a corps, as in the spring of 1940.
        { std::vector<int> all; for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == me && c.hqs[h].level == 1 && c.hqs[h].parent >= 0 && !below(c, int(h)).empty()) all.push_back(int(h)); for (size_t k = 0; k + 1 < all.size() && k < 4; k += 2) if (c.hqs[size_t(all[k])].parent == c.hqs[size_t(all[k + 1])].parent) c.hqs[size_t(all[k + 1])].parent = int16_t(all[k]); c.step(); }
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == me && c.hqs[h].level == 1 && !below(c, int(h)).empty()) corpsWere.push_back({int(h), c.hqs[h].parent});
        Campaign older = c;
        const int last = c.hour + days * 24;
        uint8_t foe = 0;
        while (c.hour < last && bad < 4) {
            std::vector<int> armies, front, out_, mine;
            for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == me && q.level <= 2 && q.cell >= 0 && (q.level == 2 || roll(5) == 0) && (!c.war(me) || c.nears(int(h)))) { armies.push_back(int(h)); if (c.painted(q)) front.push_back(int(h)); }
            for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == me && (c.striking(q) || q.ended)) out_.push_back(int(h));
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.goes && !u.gone_()) mine.push_back(int(i));
            if (armies.empty()) { hour(c); continue; }
            const int h = armies[size_t(roll(int(armies.size())))], a = out_.empty() ? h : out_[size_t(roll(int(out_.size())))];
            std::string s;
            Directive d;
            const int what = roll(40);
            auto town = [&](int from, int far) { std::vector<int32_t> t; for (auto& q : g.cities) if (c.enemies(me, c.owner[size_t(q.cell)]) && g.apart(q.cell, from) <= far) t.push_back(q.cell); return t.empty() ? -1 : t[size_t(roll(int(t.size())))]; };
            if (what < 5) {
                d.stance = Stance::Hold, d.against = c.nations[me].foes;
                double best = 1e18;
                for (auto& p : c.border(me, d.against).pieces) for (size_t k = 0; k < p.size(); ++k) if (const double m = g.metres(p[k], c.hqs[size_t(h)].cell); m < best) best = m, d.from = p[k > 12 ? k - 12 : 0], d.to = p[std::min(p.size() - 1, k + 12)];
                s = d.from >= 0 && c.direct(h, d) ? "front" : "no front";
            } else if (what < 11) {
                const int who = !front.empty() && roll(3) ? front[size_t(roll(int(front.size())))] : h;
                d.stance = Stance::Attack, d.objective = town(c.hqs[size_t(who)].cell, 28), d.price = Directive::Price(roll(3)), d.many = int16_t(roll(3) ? 0 : 1 + roll(6));
                const int when = roll(4);
                d.begins = when == 0 ? c.hour + 20 : when == 1 ? c.hour + 72 : when == 2 ? c.hour + 6 : -1;
                s = d.objective >= 0 && c.direct(who, d) ? "attack" : "no attack";
            } else if (what < 13) {                             // the same at another price, or hour
                if (c.striking(c.hqs[size_t(a)]) && c.hqs[size_t(a)].orderIn < 0) { d = c.hqs[size_t(a)].order, d.price = Directive::Price(roll(3)); if (roll(2)) d.begins = c.hour + roll(80); s = c.direct(a, d) ? "changed" : "not changed"; } else s = "nothing to change";
            } else if (what < 15) c.pause(a), s = "stop";
            else if (what < 17) c.resume(a), s = "start";
            else if (what < 18 && !mine.empty()) { const int i = mine[size_t(roll(int(mine.size())))]; s = c.order(i, Mission::Hold, c.units[size_t(i)].cell) ? "taken out " : "not taken out "; s += c.units[size_t(i)].name; }
            else if (what < 19 && !mine.empty()) { const int i = mine[size_t(roll(int(mine.size())))]; s = c.byRail(i, c.hqs[size_t(armies[0])].cell) ? "by rail" : "not by rail"; }
            else if (what < 20) { for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].nation == me && c.units[i].held && c.units[i].fresh < 0) c.release(int(i)); s = "all let go"; }
            else if (what < 21) c.releaseHq(a), s = "released";
            else if (what < 22) c.stay(a), s = "wait here";
            else if (what < 23) c.trust(a), s = "its staff's plan";
            else if (what < 24) { std::vector<int> corps; for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].parent == a && c.hqs[k].level == 1) corps.push_back(int(k)); if (!corps.empty()) { const int k = corps[size_t(roll(int(corps.size())))]; d.stance = Stance::Attack, d.objective = town(c.hqs[size_t(k)].cell, 20), d.price = Directive::Price(roll(3)); s = d.objective >= 0 && c.direct(k, d) ? "a corps by itself" : "no corps"; } else s = "no corps"; }
            else if (what < 25) c.setWaits(!c.waits), s = c.waits ? "armies wait" : "led by staffs";
            else if (what < 27) {                               // into the war as it is, or into the one of some days ago
                const auto bytes = c.save();
                Campaign b = roll(2) ? c : older;
                if (!b.load(bytes) || b.hash() != c.hash()) { fault(c, a, "saved and read it is another"); break; }
                older = c, c = std::move(b), s = "saved and read";
            } else if (roll(4) == 0) {                          // peace, and some days later the next war
                if (c.war(me)) { for (size_t n = 1; n < c.nations.size(); ++n) if (c.enemies(me, uint8_t(n))) foe = uint8_t(n), c.peace(me, uint8_t(n)); s = "peace"; }
                else if (foe && !c.nations[foe].fallen) c.declare(me, foe), s = "war again";
            } else if (what >= 28) {
                // Some divisions: of those who are off with an attack, neighbours in the list, or a whole staff; now and then a corps with its own attack.
                std::vector<int> some, all_, own;
                for (size_t i = 0; i < c.units.size(); ++i) if (c.movable(c.units[i])) all_.push_back(int(i));
                for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].own && !c.empty(int(k))) own.push_back(int(k));
                const int kind = roll(3);
                if (kind == 0 && !mine.empty()) for (int k = roll(6), n = roll(int(mine.size())); k >= 0; --k) some.push_back(mine[size_t(n + k) % mine.size()]);
                else if (kind == 1 && !all_.empty()) for (int k = roll(6), n = roll(int(all_.size())); k >= 0; --k) some.push_back(all_[size_t(n + k) % all_.size()]);
                else some = below(c, a);
                if (what < 31) s = c.found(some, "Group") >= 0 ? "new army" : "no new army";
                else if (what < 34) {
                    const int to = c.ends(h);
                    const auto said = c.considerGroup(some, to);
                    const int n = c.join(some, to);
                    s = n ? "joined " + std::to_string(n) : "not joined";
                    if (n != int(said.divisions.size() + said.whole.size())) fault(c, to, "not as many have come as was said");
                    for (int k : said.whole) if (c.ends(c.units[size_t(k)].hq) != to) fault(c, to, "has not come along: ", c.units[size_t(k)].name);
                } else if (what < 35) s = c.sendBack(some) ? "sent back" : "not sent back";
                else if (what < 37) { if (!own.empty()) c.dissolve(own[size_t(roll(int(own.size())))]), s = "dissolved"; else s = "nothing to dissolve"; }
                else if (what < 39) {                           // a line of two points, somewhere in the country
                    std::vector<int32_t> t;
                    for (auto& q : g.cities) if (t.size() < 200 && c.friends(me, c.owner[size_t(q.cell)])) t.push_back(q.cell);
                    if (!t.empty()) {
                        const int32_t to = t[size_t(roll(int(t.size())))];
                        static const Stance kinds[] = {Stance::Hold, Stance::Hold, Stance::Withdraw, Stance::Delay};
                        d.stance = kinds[roll(4)], d.line = {to, std::clamp(g.y(to) + roll(21) - 10, 0, g.h - 1) * g.w + std::clamp(g.x(to) + roll(21) - 10, 0, g.w - 1)};
                        s = c.direct(h, d) ? "line" : "no line";
                    }
                } else if (!all_.empty()) { const int i = all_[size_t(roll(int(all_.size())))]; s = c.byRail(i, c.hqs[size_t(h)].cell) ? "by rail" : "not by rail"; }
                staffs(c);
            } else s = "nothing";
            for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].nation == me && c.hqs[k].wants != Hq::Nothing && !c.striking(c.hqs[k]) && !c.hqs[k].ended && roll(2)) c.trust(int(k));
            for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].phase == Hq::Goes && c.hqs[k].wants != Hq::Nothing) ++how[c.hqs[k].wants == Hq::Chance ? "way open" : "flank bare"], c.answer(int(k), Campaign::After(5 + roll(3)));
            for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].nation == me && (c.hqs[k].phase == Hq::Stands || (c.hqs[k].ended && !c.hqs[k].phase)) && roll(3) == 0) { const int say = roll(8); c.answer(int(k), Campaign::After(say)), s += ", answer " + std::to_string(say), ++how["answer"]; }
            ++how[s.substr(0, s.find(' ', 6))];
            did.push_back(dateOf(c.hour / 24).substr(0, 6) + " " + std::to_string(c.hour % 24) + "h " + c.hqs[size_t(a)].name.substr(0, 9) + "/" + c.hqs[size_t(h)].name.substr(0, 9) + " " + s);
            if (did.size() > 9) did.erase(did.begin());
            if (roll(3) == 0) { const int d = roll(int(Duty::kDuties)); c.tell(h, Duty(d)), did.back() += std::string(", weeks: ") + words(Duty(d)), ++how["weeks"]; }
            if (roll(3) == 0) for (int k = 0; k < 40; ++k) {    // a raid, ours or theirs
                const Unit& u = c.units[size_t(roll(int(c.units.size())))];
                if (!u.inField() || !c.war(me)) continue;
                if (c.enemies(me, u.nation)) { if (c.foray(u.cell, roll(2))) { ++how["raid"], did.back() += ", a raid"; break; } }
                else if (u.nation == me) { bool sent = false; for (int n = 1; n < kNations && !sent; ++n) if (c.enemies(me, uint8_t(n))) if (const auto v = c.considerForay(u.cell, k & 1, uint8_t(n))) c.forays.push_back({v.unit, v.cell, v.hour, bool(k & 1)}), ++how["raided"], did.back() += ", raided", sent = true; if (sent) break; }
            }
            for (int k = 1 + roll(9); k > 0 && bad < 4; --k) hour(c);
            staffs(c), weeks(c);
        }
        // Let it come to rest: every attack is over, all are let go, and whoever is under a front has a post on it.
        quiet = true;
        for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].nation == me && c.units[i].held && c.units[i].fresh < 0) c.release(int(i));
        for (int d = 0; d < 6 && bad < 4; ++d) {
            for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].nation == me && (c.hqs[k].phase || c.hqs[k].ended)) { c.pause(int(k)); if (c.hqs[k].phase == Hq::Halted) { if (c.hqs[k].running.against) { Directive o = c.hqs[k].running; o.stance = Stance::Hold, o.objective = -1, o.axis.clear(), c.direct(int(k), o); } else c.stay(int(k)); } else c.answer(int(k), Campaign::After::Hold); }
            for (int k = 0; k < 24; ++k) hour(c);
        }
        do hour(c); while (c.hour % 6 != 4);                    // the staff has just looked: whoever has got off a train since would have no post yet
        int none = 0, all = 0;
        std::string who;
        for (const Unit& u : c.units) if (u.nation == me && u.inField() && u.train == Rail::None && !u.held && !u.cut && u.state != State::Mobilising && !c.types[size_t(u.type)].local && c.types[size_t(u.type)].kind != Type::Fortress) {
            int h = -1;
            for (int k = u.hq, n = 0; k >= 0 && n < 8 && h < 0; k = c.hqs[size_t(k)].parent, ++n) if (c.painted(c.hqs[size_t(k)])) h = k; else if (c.apart(k)) break;
            all += h >= 0;
            double far = 1e18;                                  // in Africa he waits until a ship brings him
            if (h >= 0) for (auto& p : c.stretch(me, c.hqs[size_t(h)].running)) for (int32_t q : p) far = std::min(far, double(g.apart(q, u.cell)));
            const bool off = u.been.size() > 1 && u.been[u.been.size() - 2].kind == Post::Unloading && c.hour - u.been.back().hour < 6;       // off its train this hour: posts are given every six
            if (h >= 0 && c.war(me) && u.post < 0 && !u.spare && far <= 30 && !off) ++none, who += " " + u.name + " at " + c.place(u.cell) + " state " + std::to_string(int(u.state)) + " cohesion " + std::to_string(u.cohesion) + " cut " + std::to_string(u.cut) + " goes " + std::to_string(u.goes) + " lodged " + std::to_string(u.lodged) + " mission " + std::to_string(int(u.mission)) + " under " + c.hqs[size_t(h)].name + ";";
        }
        if (none && bad < 4) fault(c, -1, "at the end some have no post on their front: ", std::to_string(none) + who.substr(0, 400));
        // All his armies dissolved and everybody sent back: the corps are where they were, and nobody is with an army of his.
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].own) c.dissolve(int(h));
        std::vector<int> every;
        for (size_t i = 0; i < c.units.size(); ++i) every.push_back(int(i));
        c.sendBack(every), staffs(c), weeks(c);
        for (auto& [k, up] : corpsWere) if (bad < 4 && c.hqs[size_t(k)].was == Hq::kNever && c.hqs[size_t(k)].parent != up && !c.empty(k)) fault(c, k, "is not under the staff it was under, after everybody was sent back");
        for (const Unit& u : c.units) if (bad < 4 && c.movable(u) && ((u.hq >= 0 && c.hqs[size_t(u.hq)].own) || u.origin >= 0 || u.goes)) fault(c, u.hq, "is not at home after everybody was sent back: ", u.name);
        std::string sum;
        for (auto& [k, n] : how) sum += (sum.empty() ? "" : ", ") + k + " " + std::to_string(n);
        tell("%s  %s, seed %d: %d days, %d on fronts at the end; %s\n", bad ? "FAIL" : "ok  ", c.nations[me].name.c_str(), int(seed), days, all, sum.c_str());
    }
};
}  // namespace

int main(int argc, char** argv) {
    const uint64_t seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
    const int days = argc > 2 ? std::atoi(argv[2]) : 45;
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    std::vector<std::string> whose{"Germany", "France", "Germany", "Poland"};
    if (argc > 3) whose.assign(argv + 3, argv + argc);
    std::vector<Campaign> starts;
    for (auto& who : whose) {
        Campaign c;
        std::vector<std::string> notes;
        const auto ground = readGround(world, error);           // its own each time: readStart() writes the towns of its start into it
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "", who)) return printf("FAIL  %s\n", error.c_str()), 1;
        for (int i = 0; i < 24 * (who == "France" ? 4 : 1); ++i) c.step();
        starts.push_back(std::move(c));
    }
    std::vector<Walk> walks(starts.size());
    std::vector<std::thread> crew;
    for (size_t k = 0; k < walks.size(); ++k) crew.emplace_back([&, k] { walks[k].go(starts[k], seed + k, days); });
    int bad = 0;
    for (size_t k = 0; k < walks.size(); ++k) crew[k].join(), printf("%s", walks[k].out.c_str()), bad += walks[k].bad;
    printf(bad ? "%d failed\n" : "all good\n", bad);
    return bad != 0;
}
