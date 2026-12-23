// His army in peace (station.cpp) under any orders in any order: garrisons, fronts, lines, plans, call-ups, stand-downs, letting go, saving and loading, and days that pass. After each
// quiet stretch the same questions: with nobody called up every division has the men of peace and no more; whoever has no front and no garrison under way is at home; nobody is on his
// way for ever; a post belongs to a front. Needs the map: WW2_DATA.   test_peacewalk [SEED [STEPS [COUNTRY...]]]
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
    std::vector<int> began, left;                               // [unit]: how often it has set out in this quiet stretch
    uint64_t r = 1;
    bool groups = false;                                        // armies of his own too: groups.cpp
    int roll(int n) { r ^= r << 13, r ^= r >> 7, r ^= r << 17; return int(r % uint64_t(std::max(1, n))); }
    template <class... T> void tell(const char* f, T... v) { char b[6000]; std::snprintf(b, sizeof b, f, v...), out += b; }

    void day(Campaign& c) {
        c.step();
        began.resize(c.units.size()), left.resize(c.units.size());
        for (size_t i = 0; i < c.units.size(); ++i) if (const int now = c.units[i].leaves; now != left[i]) began[i] += now > 0, left[i] = now;
    }
    void questions(const Campaign& c, int step, const std::string& did) {
        const uint8_t me = c.player;
        int fat = 0, astray = 0, way = 0, post = 0, thin = 0;
        std::string who;
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            if (u.nation != me || u.gone_() || u.peace <= 0) continue;
            bool front = false;
            for (int h = u.hq, n = 0; h >= 0 && n < 8; h = c.hqs[size_t(h)].parent, ++n) front |= c.painted(c.hqs[size_t(h)]);
            const bool posted = u.post >= 0 || u.spare;
            const int was = fat + astray + way + post + thin;
            fat += u.men > u.peace;                             // reservists nobody has called, whom the economy has back
            thin += u.men * 10 < u.peace * 7;
            // On its way it may be when the quiet comes to an end, for whatever began late; but not for more than 41 days, and nobody sets out again and again.
            const bool under = u.leaves > 0 && c.hour < u.leaves + 41 * 24, again = i < began.size() && began[i] > 2;
            way += (u.leaves > 0 && !under) || (u.bound >= 0 && !u.leaves) || again;
            post += posted && !front;
            astray += !posted && !under && (u.afoot || !u.home || c.ground->apart(u.cell, u.camp) > 5);
            if (fat + astray + way + post + thin > was && who.size() < 300) who += " [" + u.name + " at " + c.place(u.cell) + ", camp " + c.place(u.camp) + ", men " + std::to_string(u.men) + "/" + std::to_string(u.peace) + ", state " + std::to_string(int(u.state)) + " afoot " + std::to_string(u.afoot) + " home " + std::to_string(u.home) + " post " + std::to_string(u.post) + " bound " + std::to_string(u.bound) + " train " + std::to_string(int(u.train)) + " target " + c.place(u.target) + " path " + std::to_string(u.path.size()) + " lodged " + std::to_string(u.lodged) + " leaves " + std::to_string(u.leaves ? u.leaves - c.hour : 0) + " dismissed " + std::to_string(u.dismissed ? u.dismissed - c.hour : 0) + "]";
        }
        if (fat + astray + way + post + thin == 0) return;
        if (std::getenv("WW2_TRACE")) for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && !u.gone_() && u.peace > 0 && u.post < 0 && !u.spare && u.afoot) {        // where it goes in the next days
            Campaign t = c;
            tell("      %s, to %s:", u.name.c_str(), c.place(u.camp).c_str());
            for (int h = 0; h < 240; ++h) { if (h > 40 && t.hour % 24 != 7 && t.hour % 24 != 12) { t.step(); continue; } const Unit& v = t.units[i]; tell(" %d:%d/%d/%zu/t%d/p%d/s%d/a%d/l%d", t.hour % 24, v.cell, v.next, v.path.size(), int(v.train), v.post, v.spare, v.afoot, v.leaves ? t.hour - v.leaves : -1); t.step(); }
            out += "\n";
            break;
        }
        ++bad, tell("FAIL  step %d, %s: %d with too many men, %d with too few, %d astray, %d still on the way, %d with a post and no front:%s\n      last orders: %s\n", step, dateOf(c.hour / 24).c_str(), fat, thin, astray, way, post, who.c_str(), did.c_str());
    }

    void go(const Campaign& begun, uint64_t seed, int steps) {
        Campaign c = begun;
        c.seed = seed, r = seed * 0x9e3779b97f4a7c15ull | 1;
        const uint8_t me = c.player;
        const Ground& g = *c.ground;
        std::vector<int32_t> towns;
        for (auto& t : g.cities) if (c.owner[size_t(t.cell)] == me) towns.push_back(t.cell);
        std::vector<std::string> did;
        int quiet = 0, war_ = 0, corps = 0, saves = 0, orders = 0, wars = 0, fronts = 0;
        for (int step = 1; step <= steps && bad < 5; ++step) {
            if (step % 330 == 40 && !c.war(me)) {                // a war of his own making, the first in January 1936: Germany's against France, over a border it may not man in peace
                uint8_t foe = 0;
                for (size_t o = 1; o < c.nations.size(); ++o) if (c.nations[o].name == (c.nations[me].name == "Germany" ? "France" : c.nations[me].name == "France" ? "Germany" : "Poland")) foe = uint8_t(o);
                c.declare(me, foe);
                for (int k = 0; k < 30; ++k) c.step();
                war_ = 60, began.clear(), left.clear();
                Directive d;
                d.stance = Stance::Hold, d.against = 1ull << foe;
                for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == me && c.hqs[h].level == 2 && c.war(me)) {
                    size_t heard = c.events.size();
                    if (!c.direct(int(h), d)) continue;
                    for (int k = 0; k < 4 * 24; ++k) c.step();
                    bool gone = false;
                    for (; heard < c.events.size(); ++heard) gone |= c.events[heard].what == Event::Front && c.events[heard].text.find("no front any more") != std::string::npos;
                    if (!gone && !c.painted(c.hqs[h]) && c.hqs[h].running.stance != Stance::Attack) ++bad        // the attack it had prepared may have begun
                       , tell("FAIL  step %d: a front signed in the war is gone after four days, and nobody says why: %s, %s, held %d, runs %d, order in %d, stance %d, still at war %d, fallen %d\n", step, c.hqs[h].name.c_str(), dateOf(c.hour / 24).c_str(), c.hqs[h].held, c.hqs[h].runs, c.hqs[h].orderIn, int(c.hqs[h].running.stance), c.enemies(me, foe), c.nations[foe].fallen);
                    break;
                }
            }
            if (war_ && --war_ == 0 && c.war(me)) {
                int way = 0;
                for (auto& u : c.units) way += u.nation == me && !u.gone_() && (u.bound >= 0 || (u.afoot && u.train == Rail::None && u.inField() && u.state != State::Away && c.hour >= u.ready + 24));
                if (way) ++bad, tell("FAIL  step %d: in the war %d are still on their way to a garrison, or without their men\n", step, way);
            }
            if (c.war(me) && !war_) { ++wars, c = begun, c.seed = seed + uint64_t(step), did.clear(); }        // it has come to a war: from the beginning, and otherwise
            std::vector<int> armies, all, painted;
            for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == me && c.hqs[h].cell >= 0) { if (c.hqs[h].level <= 2) armies.push_back(int(h)); if (c.painted(c.hqs[h])) painted.push_back(int(h)); }
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && !u.gone_()) all.push_back(int(i));
            const int h = armies[size_t(roll(int(armies.size())))], i = all[size_t(roll(int(all.size())))], what = roll(groups ? 28 : 20);
            const int32_t town = towns[size_t(roll(int(towns.size())))];
            std::string s = "hq " + std::to_string(h) + " ";
            Directive d;
            Reply a;
            if (what < 4) a = c.station(i, town, roll(72)), s = "garrison " + c.units[size_t(i)].name + " to " + c.place(town);
            else if (what < 6) {                                // a whole staff
                std::vector<int> go;
                for (int k : all) for (int q = c.units[size_t(k)].hq, n = 0; q >= 0 && n < 8; q = c.hqs[size_t(q)].parent, ++n) if (q == h) go.push_back(k);
                const auto cells = c.lodgings(go, town);
                for (size_t k = 0; k < go.size(); ++k) c.station(go[k], cells[k], 24 * int(k / 4));
                s += "garrisons";
            } else if (what < 10) {
                uint64_t beside = 0;
                for (int q : g.landCells) if (c.owner[size_t(q)] == me) for (int e = 0; e < 8; e += 2) if (const int o = g.step(q, e); o >= 0 && g.land[size_t(o)] && c.owner[size_t(o)] && !c.friends(me, c.owner[size_t(o)])) beside |= 1ull << c.owner[size_t(o)];
                std::vector<int> whom;
                for (int o = 1; o < kNations; ++o) if (beside >> o & 1) whom.push_back(o);
                if (!whom.empty()) {
                    d.stance = Stance::Hold, d.against = 1ull << whom[size_t(roll(int(whom.size())))];
                    const auto pieces = c.border(me, d.against).pieces;
                    if (!pieces.empty()) { const auto& p = pieces[size_t(roll(int(pieces.size())))]; d.from = p.front(), d.to = p.back(); }
                    a = c.direct(h, d), fronts += bool(a), s += "front";
                }
            } else if (what < 11) d.stance = Stance::Hold, d.line = {town, towns[size_t(roll(int(towns.size())))]}, a = c.direct(h, d), s += "line";
            else if (what < 13) { if (roll(2) && !painted.empty()) c.releaseHq(painted[size_t(roll(int(painted.size())))]), s = "front let go"; else a = c.release(i), s = "let go " + c.units[size_t(i)].name; }
            else if (what < 14) c.callUp(me, roll(3)), s = "call-up";
            else if (what < 16) { if (!c.war(me)) c.standDown(me); s = "stand-down"; }
            else if (what < 17) { d.stance = Stance::Attack; for (int k = 0; k < 30 && d.objective < 0; ++k) if (const int32_t t = g.cities[size_t(roll(int(g.cities.size())))].cell; !c.friends(me, c.owner[size_t(t)])) d.objective = t; a = c.direct(h, d), s += "plan"; }
            else if (what < 18) {                               // orders that lead nowhere leave a front where it is
                static const Stance kinds[] = {Stance::Attack, Stance::Hold, Stance::Halt, Stance::Withdraw, Stance::Delay};
                const int at = painted.empty() ? h : painted[size_t(roll(int(painted.size())))];
                const bool was = c.painted(c.hqs[size_t(at)]);
                d.stance = kinds[roll(5)];
                if (d.stance == Stance::Attack && roll(2)) d.objective = town;
                a = c.direct(at, d), s += "nonsense";
                if (was && a && !c.war(me)) ++bad, tell("FAIL  step %d: an order that leads nowhere takes a front away: stance %d\n", step, int(d.stance));
            } else if (what < 19) {
                Campaign b = c;
                if (!b.load(c.save()) || b.hash() != c.hash()) ++bad, tell("FAIL  step %d: saved and read it is another\n", step);
                c = std::move(b), ++saves, s = "saved and read";
            } else if (what >= 20) {                            // some divisions, neighbours in the list, or a whole staff
                std::vector<int> some, own;
                if (roll(2)) for (int k = roll(8), n = roll(int(all.size())); k >= 0; --k) some.push_back(all[size_t(n + k) % all.size()]);
                else for (int k : all) for (int q = c.units[size_t(k)].hq, n = 0; q >= 0 && n < 8; q = c.hqs[size_t(q)].parent, ++n) if (q == h) some.push_back(k);
                for (size_t q = 0; q < c.hqs.size(); ++q) if (c.hqs[q].own && !c.empty(int(q))) own.push_back(int(q));
                const int to = c.ends(h);
                if (h != to && c.considerGroup(some, h)) ++bad, tell("FAIL  step %d: divisions may join a corps that has an army\n", step);
                const auto before = c.considerGroup(some, to);
                if (what < 23) s = c.found(some, "Group") >= 0 ? "a new army of " + std::to_string(some.size()) : "no new army";
                else if (what < 26) { const int n = c.join(some, to); s += "joined by " + std::to_string(n); if (n != int(before.divisions.size() + before.whole.size())) ++bad, tell("FAIL  step %d: %d join and not as many as was said\n", step, n); }
                else if (what < 27) s = std::to_string(c.sendBack(some)) + " sent back";
                else if (!own.empty()) c.dissolve(own[size_t(roll(int(own.size())))]), s = "dissolved";
                for (size_t k = 0; k < c.units.size(); ++k) if (const Unit& u = c.units[k]; u.nation == me && !u.gone_() && u.post >= 0) {          // nobody keeps a place in the front of an army he has left
                    bool front = false;
                    for (int q = u.hq, n = 0; q >= 0 && n < 8; q = c.hqs[size_t(q)].parent, ++n) front |= c.painted(c.hqs[size_t(q)]);
                    if (!front) { ++bad, tell("FAIL  step %d: %s has a post and no front after: %s\n", step, u.name.c_str(), s.c_str()); break; }
                }
            } else {                                            // an order to the army while its corps holds a front of its own: the corps keeps its posts
                int k = -1;
                for (int q : painted) if (c.hqs[size_t(q)].level == 1 && c.hqs[size_t(q)].parent >= 0 && c.hqs[size_t(c.hqs[size_t(q)].parent)].level == 2) k = q;
                if (k >= 0) {
                    const int up = c.hqs[size_t(k)].parent;
                    d.stance = Stance::Hold, d.line = {town, towns[size_t(roll(int(towns.size())))]};
                    if (c.war(me)) d.stance = Stance::Attack, d.objective = d.line[0], d.line.clear();
                    a = c.direct(up, d), s = "army over corps";
                    std::vector<std::pair<int, int32_t>> posts;
                    auto of = [&] { posts.clear(); for (int q : all) if (const Unit& u = c.units[size_t(q)]; u.hq == k && !u.gone_() && u.post >= 0) posts.push_back({q, u.post}); };
                    while (a && c.hqs[size_t(up)].orderIn > 1) c.step();          // it arrives in the next hour
                    of();
                    const int hour = c.hour;
                    c.step();
                    int lost = 0;
                    for (auto& [q, post] : posts) lost += !c.units[size_t(q)].gone_() && c.units[size_t(q)].post < 0 && !c.units[size_t(q)].held;
                    if (a && c.painted(c.hqs[size_t(k)]) && lost && hour % 6 != 3) ++bad, tell("FAIL  step %d: an order to the army takes %d of %d posts from a corps that holds its own front\n", step, lost, int(posts.size()));
                    corps += a && !posts.empty();
                } else s = "nothing";
            }
            ++orders;
            did.push_back(dateOf(c.hour / 24) + " " + s + (a ? "" : std::string(" (") + words(a.answer) + ")"));
            if (did.size() > 12) did.erase(did.begin());
            for (int k = roll(11); k > 0; --k) c.step();
            if (step % 110) continue;
            if (c.war(me)) continue;
            // A quiet stretch: everybody home, or the fronts stay.
            if (roll(3)) for (size_t q = 0; q < c.hqs.size(); ++q) if (c.hqs[q].nation == me && (c.painted(c.hqs[q]) || c.hqs[q].orderIn >= 0)) c.releaseHq(int(q));
            c.standDown(me);
            began.clear(), left.clear();
            for (int k = 0; k < 45 * 24 && !c.war(me); ++k) day(c);
            for (int k = 0; k < 6 && c.called(me) >= 0 && !c.war(me); ++k) { c.standDown(me); for (int e = 0; e < 22 * 24 && !c.war(me); ++e) c.step(); }          // his own government has called somebody meanwhile
            if (c.war(me) || c.called(me) >= 0) continue;
            for (int k = 0; k < 30 * 24 && !c.war(me) && std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == me && u.dismissed; }); ++k) c.step();
            if (c.war(me) || c.called(me) >= 0) continue;
            std::string last;
            for (auto& t : did) last += (last.empty() ? "" : "; ") + t;
            for (int k = 0; k < 45 * 24 && !c.war(me) && std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == me && !u.gone_() && (u.leaves || (u.afoot && u.post < 0 && !u.spare)); }); ++k) day(c);       // the longest anybody may be on his way
            if (c.war(me) || c.called(me) >= 0 || std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == me && u.dismissed; })) continue;
            ++quiet, questions(c, step, last);
            if (!groups) continue;
            // All his armies dissolved and everybody sent back: it is the army that history gave him.
            for (size_t q = 0; q < c.hqs.size(); ++q) if (c.hqs[q].own) c.dissolve(int(q));
            std::vector<int> every;
            for (size_t k = 0; k < c.units.size(); ++k) every.push_back(int(k));
            c.sendBack(every);
            int wrong = 0;
            std::string whose;
            auto name = [&](int q) { return q < 0 ? std::string("nobody") : c.hqs[size_t(q)].name; };
            for (size_t k = 0; k < begun.units.size() && k < c.units.size(); ++k) if (const Unit &u = c.units[k], &b = begun.units[k]; u.nation == me && !u.gone_() && u.id == b.id && (u.origin >= 0 || u.hq != b.hq)) if (++wrong < 4) whose += " " + u.name + " under " + name(u.hq) + " and not " + name(b.hq) + ";";
            for (size_t q = 0; q < begun.hqs.size(); ++q) if (c.hqs[q].nation == me && (c.hqs[q].was != Hq::kNever || c.hqs[q].parent != begun.hqs[q].parent)) if (++wrong < 4) whose += " " + c.hqs[q].name + " under " + name(c.hqs[q].parent) + " and not " + name(begun.hqs[q].parent) + ";";
            for (size_t q = begun.hqs.size(); q < c.hqs.size(); ++q) if (c.hqs[q].own && (c.hqs[q].cell >= 0 || c.hqs[q].held || !c.empty(int(q)))) ++wrong, whose += " " + c.hqs[q].name + " is still there;";
            if (wrong) ++bad, tell("FAIL  step %d: dissolved and sent back, %d are not where they were:%s\n      last orders: %s\n", step, wrong, whose.c_str(), last.c_str());
        }
        tell("%s  %s: %d orders, %d fronts, %d times saved, %d orders over a corps, %d wars, %d quiet stretches, until %s\n", bad || quiet < 3 ? "FAIL" : "ok  ", c.nations[me].name.c_str(), orders, fronts, saves, corps, wars, quiet, dateOf(c.hour / 24).c_str());
        bad += quiet < 3;
    }
};
}  // namespace

int main(int argc, char** argv) {
    const uint64_t seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
    const int steps = argc > 2 ? std::atoi(argv[2]) : 770;
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    std::vector<Campaign> starts;
    std::vector<std::string> whose{"France", "Germany"};
    if (argc > 3) whose.assign(argv + 3, argv + argc);
    for (auto& who : whose) {
        Campaign c;
        std::vector<std::string> notes;
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1936-01-01", who)) return printf("FAIL  %s\n", error.c_str()), 1;
        starts.push_back(std::move(c));
    }
    const size_t plain = starts.size();
    for (size_t k = 0; k < plain; ++k) starts.push_back(starts[k]);              // and once more with armies of his own
    std::vector<Walk> walks(starts.size());
    for (size_t k = plain; k < walks.size(); ++k) walks[k].groups = true;
    std::vector<std::thread> crew;
    for (size_t k = 0; k < walks.size(); ++k) crew.emplace_back([&, k] { walks[k].go(starts[k], seed + k, steps); });
    int bad = 0;
    for (size_t k = 0; k < walks.size(); ++k) crew[k].join(), printf("%s", walks[k].out.c_str()), bad += walks[k].bad;
    printf(bad ? "%d failed\n" : "all good\n", bad);
    return bad != 0;
}
