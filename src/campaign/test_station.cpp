// His army in peace (station.cpp): divisions of 1936 with the men of peace get other garrisons, lie along a border as covering troops, are called up where they are, and
// begin what was prepared when that war comes; the neighbours see it. Needs the map: WW2_DATA.   test_station [--talk] [COUNTRY...]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
using namespace campaign;

namespace {
// Each country in a thread of its own, and what it says in one piece.
thread_local int failures = 0;
thread_local std::string said;
bool talk = false;
template <class... T> void tell(const char* f, T... v) { char b[600]; std::snprintf(b, sizeof b, f, v...), said += b; }
void check(bool ok, const std::string& what, double got) { tell("%s  %-112s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
int town(const Campaign& c, const std::string& name) { for (auto& t : c.ground->cities) if (t.name == name) return t.cell; return -1; }
thread_local size_t heard = 0;
void hours(Campaign& c, int n) {
    for (int i = 0; i < n; ++i) c.step();
    for (heard = std::min(heard, c.events.size()); heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; talk && (e.nation == c.player || e.other == c.player) && e.weight > 0) tell("        %s %02d:00  %s: %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, c.nations[e.nation].name.c_str(), e.text.c_str());
}
std::vector<int> under(const Campaign& a, int h) { std::vector<int> v; for (size_t i = 0; i < a.units.size(); ++i) if (!a.units[i].gone_()) for (int k = a.units[i].hq; k >= 0; k = a.hqs[size_t(k)].parent) if (k == h) { v.push_back(int(i)); break; } return v; }
bool field(const Campaign& c, int i) { const Unit& u = c.units[size_t(i)]; return u.nation == c.player && c.cadre(u) && c.types[size_t(u.type)].kind != Type::Fortress && !c.types[size_t(u.type)].local && c.types[size_t(u.type)].men >= 9000; }
bool again(const Campaign& c, int days) {                       // written, read and gone on with: the same
    Campaign a = c, b = c;
    if (!b.load(a.save()) || a.hash() != b.hash()) return false;
    hours(a, days * 24), hours(b, days * 24);
    return a.hash() == b.hash();
}
}  // namespace

struct Who { const char *me, *him; };
void country(const Campaign& begun, const Who w) {
    Campaign c = begun;
    const Ground& g = *c.ground;
    const uint8_t me = c.player, him = id(c, w.him);
    std::vector<int> all;
    for (size_t i = 0; i < c.units.size(); ++i) if (field(c, int(i))) all.push_back(int(i));
    check(all.size() > 3, "divisions in their barracks with the men of peace", double(all.size()));
    hours(c, 3 * 24);
    const Campaign quiet = c;

    // ---- One goes across the country, and lives there from then on. The one whose way is the longest, to the garrison of another.
    int one = all[0], to = -1;
    double far = 0;
    for (int i : all) for (int k : {all.front(), all.back(), all[all.size() / 2]}) if (const double d = g.metres(c.units[size_t(i)].cell, c.units[size_t(k)].cell); d > far) if (const Reply r = c.considerStation(i, c.units[size_t(k)].cell); r && r.way.size() > 12) far = d, one = i, to = c.units[size_t(k)].cell;
    const int from = c.units[size_t(one)].camp, men = c.units[size_t(one)].men;
    const Reply said = c.station(one, to);
    tell("      %s from %s to %s, %.0f km: said %d hours\n", c.units[size_t(one)].name.c_str(), c.place(from).c_str(), c.place(to).c_str(), far / 1000, said.arrives + said.march);
    int trains = 0, there = -1, least = men;
    for (int h = 0; h < 30 * 24 && there < 0; ++h) { hours(c, 1); const Unit& u = c.units[size_t(one)]; trains += u.state == State::OnTrain, least = std::min(least, u.men); if (u.camp != from && u.home) there = h + 1; }
    {
        const Unit& u = c.units[size_t(one)];
        check(there > 0 && std::abs(there - said.arrives - said.march) <= 30, "it is there about when it was said: hours", there);
        check(u.state == State::Mobilising && u.home && u.ready == Campaign::kNever && u.men >= men * 9 / 10 && u.district == from && g.apart(u.cell, to) <= 1 && trains > 0 && !u.been.empty(), "by train, and in garrison again as it was: men", u.men);
        check(u.been.back().kind == (u.tents ? Post::Rest : Post::Garrison), "barracks where somebody else has some, else tents", u.tents);
    }
    check(again(c, 20), "saved, read and gone on with for twenty days: the same", 1);
    {   // Called up there: a little later than those who stayed at home. And home again.
        Campaign a = c, b = quiet;
        hours(b, a.hour - b.hour);
        a.callUp(me, 9), b.callUp(me, 9);
        const int late = a.units[size_t(one)].ready - b.units[size_t(one)].ready;
        check(late > 0 && late < 96, "called up it fills up there, later than at home: hours", late);
        hours(a, a.units[size_t(one)].ready - a.hour + 2);
        check(a.units[size_t(one)].state == State::Ready && a.units[size_t(one)].men == a.units[size_t(one)].start && g.apart(a.units[size_t(one)].cell, to) <= 1, "and it is whole then, in its new garrison: men", a.units[size_t(one)].men);
        a.standDown(me), hours(a, 40 * 24);
        const Unit& u = a.units[size_t(one)];
        check(u.home && u.state == State::Mobilising && u.men == u.peace && u.cell == u.camp && u.district == from, "stood down, it lives in its new garrison again", u.men);
        a = c, a.release(one), hours(a, 15 * 24);
        const Unit& v = a.units[size_t(one)];
        check(v.camp == from && v.cell == from && v.district < 0 && v.home && !v.afoot, "let go, it is back in its old garrison", g.apart(v.cell, from));
    }
    {   // Called while it is on the way: it arrives, and then it is whole.
        Campaign a = quiet;
        a.station(one, to), hours(a, 30);
        a.callUp(me, 9), hours(a, std::max(35 * 24, a.units[size_t(one)].ready - a.hour + 24));
        const Unit& u = a.units[size_t(one)];
        check(u.state == State::Ready && u.men == u.start && !u.afoot && g.apart(u.cell, to) <= 1, "called up on the way it arrives and is whole", u.men);
    }
    if (std::string(w.me) == "Germany") {                   // The Rhineland has no soldiers before somebody marches in.
        Campaign a = quiet;
        const int cologne = town(a, "Köln"), k = a.hqs.empty() ? -1 : a.units[size_t(one)].hq;
        Directive d;
        d.stance = Stance::Hold, d.against = 1ull << id(a, "France");
        const auto pieces = a.border(me, d.against).pieces;
        if (!pieces.empty()) d.from = pieces[0].front(), d.to = pieces[0].back();
        check(cologne >= 0 && a.considerStation(one, cologne).answer == Answer::Treaty && a.consider(k, d).answer == Answer::Treaty, "no garrison and no front in the Rhineland by the treaty", double(a.forbidden(me).size()));
        hours(a, (calendar::dayOf(1936, 3, 12) - a.hour / 24) * 24);
        check(a.considerStation(one, cologne) && a.consider(k, d), "and both when Germany has marched in", 1);
    }
    {   // What the general staff gathers is no massing of his, whoever else he has moved before. Finding 185.
        Campaign a = c;
        int n = 0;
        std::vector<int32_t> edge;
        for (int q : g.landCells) if (a.owner[size_t(q)] == me && edge.size() < 1) for (int d = 0; d < 8; ++d) if (const int o = g.step(q, d); o >= 0 && g.land[size_t(o)] && a.owner[size_t(o)] && !a.friends(me, a.owner[size_t(o)])) { edge.push_back(q); break; }
        if (!edge.empty()) for (int i : all) if (i != one) { Unit& u = a.units[size_t(i)]; u.state = State::Ready, u.home = false, u.cell = u.target = edge[0], ++n; }
        const bool none = a.witnesses({}).empty();
        for (int i : all) if (i != one) a.units[size_t(i)].post = edge.empty() ? -1 : edge[0];
        check(none && (n < 5 || !a.witnesses({}).empty()), "divisions another hand has put at a border are not his doing, those on a front of his are: divisions there", n);
    }
    {   // What history does later finds it: a year and a half, and nobody is lost who was not lost at home.
        Campaign a = quiet, b = quiet;                          // where nobody has moved
        for (size_t k = 0; k < all.size(); k += 2) a.station(all[k], c.units[size_t(all[(k + 1) % all.size()])].cell, int(k) * 3);
        const int days = std::string(w.me) == "Germany" || std::string(w.me) == "France" ? 335 : 120;          // their economies raise divisions, those of the others change little
        hours(a, days * 24), hours(b, days * 24);
        auto count = [&](const Campaign& x, int64_t& m) { int n = 0; m = 0; for (auto& u : x.units) if (u.nation == me && !u.gone_()) ++n, m += u.men; return n; };
        int64_t ma = 0, mb = 0;
        const int na = count(a, ma), nb = count(b, mb);
        int astray = 0, renamed = 0;
        for (auto& u : a.units) if (u.nation == me && !u.gone_()) astray += u.afoot || u.bound >= 0 || (u.state == State::Mobilising && u.home && u.cell != u.camp && u.camp >= 0 && g.apart(u.cell, u.camp) > 1);
        for (size_t i = 0; i < b.units.size() && i < a.units.size(); ++i) renamed += a.units[i].name != b.units[i].name || a.units[i].gone_() != b.units[i].gone_();
        check(na == nb && !astray && !renamed, "half the army moved: months later as many divisions, names and ends as if nobody had moved", na);
        check(std::abs(ma - mb) * 50 < mb, "and as many men", double(ma - mb));
    }
    if (!him) return;

    // ---- The armies nearest to that border take it over, and an attack is prepared.
    c = quiet;
    const uint64_t foe = 1ull << him;
    std::vector<int32_t> own;                               // of all borders with him, an ally's too, the longest of our own
    for (auto& p : c.border(me, foe).pieces) if (std::count_if(p.begin(), p.end(), [&](int32_t q) { return c.owner[size_t(q)] == me; }) * 2 > long(p.size()) && p.size() > own.size()) own = p;
    if (own.empty()) { check(false, "a border with him", 0); return; }
    std::vector<int> staffs;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == me && q.level == 2 && under(c, int(h)).size() >= 3) staffs.push_back(int(h));
    if (staffs.empty()) for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == me && q.level == 1 && under(c, int(h)).size() >= 2) staffs.push_back(int(h));
    std::sort(staffs.begin(), staffs.end(), [&](int a, int b) { return g.metres(c.hqs[size_t(a)].cell, own[own.size() / 2]) < g.metres(c.hqs[size_t(b)].cell, own[own.size() / 2]); });
    staffs.resize(std::min<size_t>(staffs.size(), c.hqs[size_t(staffs[0])].level == 2 ? 2 : 4));
    Directive hold;
    hold.stance = Stance::Hold, hold.against = foe, hold.from = own.front(), hold.to = own.back();
    bool yes = true;
    for (int h : staffs) yes &= bool(c.direct(h, hold));
    const float thin = c.battalions(staffs, -1), part = c.battalions(staffs, 1), full = c.battalions(staffs, 9);
    tell("      %zu staffs, %s first; battalions %.1f now, %.1f after a partial call-up, %.1f after a full one\n", staffs.size(), c.hqs[size_t(staffs[0])].name.c_str(), thin, part, full);
    check(yes && thin > 0 && part >= thin && full > thin * 1.2f, "what it is and what it would be", full / thin);
    hours(c, 21 * 24);
    auto look = [&](const Campaign& a, float& each) { const FrontView v = a.front(staffs[0]); int gaps = 0; for (auto& p : v.parts) gaps += p.unit < 0; each = v.need / std::max(0.1f, v.men); return v.pieces.empty() ? 99 : gaps; };
    float before = 0, after = 0;
    const int gaps = look(c, before);
    int posted = 0, at = 0, lost = 0;
    for (int h : staffs) for (int i : under(c, h)) if (const Unit& u = c.units[size_t(i)]; c.types[size_t(u.type)].kind != Type::Fortress && !c.types[size_t(u.type)].local && u.peace > 0) { posted += u.post >= 0, at += u.post >= 0 && g.apart(u.cell, u.post) <= 1, lost += u.post >= 0 && !u.afoot; if (talk && (u.post < 0 || g.apart(u.cell, u.post) > 1)) tell("        %s: home %d peace %d cut %d wave %d held %d, post %d, at %s, afoot %d, train %d, state %d, detached %d\n", u.name.c_str(), u.home, u.peace, u.cut, u.wave, u.held, u.post, c.place(u.cell).c_str(), u.afoot, int(u.train), int(u.state), u.detached - c.hour); }
    check(!gaps && posted > 0 && at >= posted - 1 && !lost, "after three weeks they stand there as covering troops: divisions", at);
    tell("      a battalion for %.1f km\n", before);
    const int mark = town(c, him == id(c, "Germany") ? "Saarbrücken" : "");
    int goal = mark;
    if (goal < 0 || c.owner[size_t(goal)] != him) { double d = 1e18; for (auto& t : g.cities) if (c.owner[size_t(t.cell)] == him && t.people >= 15) for (int q : own) if (const double m = g.metres(q, t.cell); m < d) d = m, goal = t.cell; }
    Directive strike;
    strike.stance = Stance::Attack, strike.objective = goal;
    const Reply plan = c.direct(staffs[0], strike);
    check(plan && c.hqs[size_t(staffs[0])].prepared && c.painted(c.hqs[size_t(staffs[0])]), "an attack on " + c.place(goal) + " is prepared, and the front stays", 1);
    check(again(c, 15), "saved, read and gone on with for a fortnight: the same", 1);
    int alarm = 0;
    if (c.cabinets && c.cabinets.power[him] >= 0 && c.cabinets.power[me] >= 0) {
        Campaign b = quiet;
        hours(b, c.hour - b.hour);
        Campaign a = c;
        hours(a, 40 * 24), hours(b, 40 * 24);
        alarm = a.cabinets.states.alarm(a.cabinets.power[him], a.cabinets.power[me]) - b.cabinets.states.alarm(b.cabinets.power[him], b.cabinets.power[me]);
        int seen = 0, covers = 0;
        for (auto& k : a.covers) if (k.nation == him) seen = k.size, covers = k.on;
        tell("      %s sees %d tenths of divisions that were not there before; its alarm %+d; covers its own border: %d, called %d\n", w.him, seen, alarm, covers, a.called(him));
        check((seen >= 30) == (alarm > 0) && (!covers || a.called(him) >= 0 || b.called(him) >= 0), "who sees three divisions more is alarmed, and nobody else: tenths of points", alarm);
        check(quiet.witnesses({}).empty() && b.covers.empty(), "garrisons as they always were provoke nobody", 0);
    }
    {   // A crisis: the front thickens where it is; and thins again.
        Campaign a = c;
        a.callUp(me, 9), hours(a, 30 * 24), look(a, after);
        check(after < before * 0.8f, "called up, the front is thicker: km a battalion", after);
        a.standDown(me), hours(a, 30 * 24);
        float thinner = 0;
        look(a, thinner);
        check(thinner > after * 1.1f, "stood down, the covering troops stay and the others go home: km a battalion", thinner);
        for (int h : staffs) a.releaseHq(h);
        hours(a, 40 * 24);
        int out = 0;
        for (auto& u : a.units) if (u.nation == me && !u.gone_()) { out += u.afoot || (u.home && u.state == State::Mobilising && g.apart(u.cell, u.camp) > 5); if (talk && (u.afoot || (u.home && u.state == State::Mobilising && g.apart(u.cell, u.camp) > 1))) tell("        still out: %s at %s, home %s, train %d, path %zu\n", u.name.c_str(), a.place(u.cell).c_str(), a.place(u.camp).c_str(), int(u.train), u.path.size()); }
        check(!out, "let go, everybody is in his garrison again: still out", out);
    }
    {   // Released long after the stand-down, and at once after it. Findings 183 and 184.
        for (const int wait : {57, 3}) {
            Campaign a = c;
            a.callUp(me, 9), hours(a, 30 * 24);
            a.standDown(me), hours(a, wait * 24);
            for (int h : staffs) a.releaseHq(h);
            hours(a, 40 * 24);
            if (a.called(me) >= 0) { for (int d = 0; d < 90 && a.called(me) >= 0; ++d) hours(a, 24); }
                hours(a, 40 * 24);                              // whoever a crisis of its own had called is home again too
            int out = 0, whole = 0;
            for (int i : all) if (const Unit& u = a.units[size_t(i)]; !u.gone_() && u.camp >= 0) out += u.afoot || g.apart(u.cell, u.camp) > 5, whole += u.men > u.peace;
            check(!out && !whole && a.called(me) < 0, "let go " + std::to_string(wait) + " days after the stand-down, all are at home with the men of peace: not so", out + whole);
        }
    }
    {   // A new garrison signed, then a front, then let go: home, and not a garrison in the trench. Finding 183.
        Campaign a = quiet;
        const auto mine = under(a, staffs[0]);
        int who = -1;
        for (int i : mine) if (field(a, i) && a.considerStation(i, to)) { who = i; break; }
        if (who >= 0) {
            const int was = a.units[size_t(who)].camp;
            a.station(who, to), hours(a, 30), a.direct(staffs[0], hold), hours(a, 45 * 24), a.releaseHq(staffs[0]), hours(a, 60 * 24);
            const Unit& u = a.units[size_t(who)];
            check(!u.afoot && u.home && (g.apart(u.cell, was) <= 1 || g.apart(u.cell, to) <= 1), "sent off, then laid on a front, then let go: it has a roof", g.apart(u.cell, was));
        }
    }
    {   // Garrison and front signed in one breath, the clock standing: the one he gave a garrison goes there. Finding 222.
        Campaign a = quiet;
        int who = -1;
        for (int i : under(a, staffs[0])) if (field(a, i) && a.considerStation(i, to)) { who = i; break; }
        if (who >= 0 && a.direct(staffs[0], hold)) {
            a.station(who, to), hours(a, 14 * 24);
            const Unit& u = a.units[size_t(who)];
            check(u.lodged && u.post < 0 && u.home && g.apart(u.camp, to) <= 5 && a.painted(a.hqs[size_t(staffs[0])]), "a garrison signed while the front is on its way holds", g.apart(u.camp, to));
        }
    }
    {   // One turned into another kind in a crisis that is over before that is done: one of peace, on the front or at home. Finding 221.
        Campaign a = c;
        a.callUp(me, 9), hours(a, 30 * 24);
        const auto can = a.turnable(me);
        int who = -1;
        for (auto& w_ : can) for (int h : staffs) for (int i : under(a, h)) if (who < 0 && a.units[size_t(i)].formation == w_.formation && (a.units[size_t(i)].post >= 0 || a.units[size_t(i)].spare) && a.build(me, w_) >= 0) who = i;
        if (who >= 0) {
            hours(a, 48), a.standDown(me), hours(a, 100 * 24);
            for (int d = 0; d < 60 && a.called(me) >= 0; ++d) hours(a, 24);
            const Unit& u = a.units[size_t(who)];
            check(a.called(me) < 0 && u.ready == Campaign::kNever && u.men <= u.peace, "turned in a crisis and done after it, a division counts as one of peace: men", u.men);
        }
    }
    {   // An attack without a place is no plan, and the front stays. Finding 190.
        Campaign a = c;
        Directive e;
        e.stance = Stance::Attack;
        const Reply r = a.direct(staffs[0], e);
        // The same to the staff above the armies: it says what they say, and takes nothing. Finding 199.
        for (int up = a.hqs[size_t(staffs[0])].parent; up >= 0; up = -1) if (a.hqs[size_t(up)].level > 2) {
            const Reply all_ = a.direct(up, e);
            Directive home_;
            home_.stance = Stance::Hold;
            check(!all_ && !a.hqs[size_t(up)].held && !a.direct(staffs[0], home_), "nor by the staff above it, nor to hold where it stands: a front is not lost by a word", int(all_.answer));
        }
        hours(a, 48);
        check(r.answer == Answer::Where && a.painted(a.hqs[size_t(staffs[0])]) && a.hqs[size_t(staffs[0])].prepared, "an attack without a place is refused in peace; front and plan stay", 1);
        int turns = 0;
        for (int h : staffs) for (int i : under(a, h)) turns += a.units[size_t(i)].afoot && a.considerRest(i);
        check(!turns, "and none of the covering troops can be taken for turning: divisions", turns);
    }
    if (c.cabinets && c.cabinets.power[him] >= 0) {         // Whom he has called up himself stays when ours go. Finding 186.
        Campaign a = c;
        for (int h : staffs) a.releaseHq(h);
        a.callUp(him, 0), hours(a, 12 * 24);
        std::erase_if(a.covers, [&](auto& k) { return k.nation == him; });
        Campaign::Cover k;
        k.nation = him, k.on = true, k.since = k.seen = a.hour - 40 * 24, k.gone = a.hour - 22 * 24;           // ours went three weeks ago
        Campaign b = a;
        a.covers.push_back(k), k.called = true, b.covers.push_back(k);
        hours(a, 48), hours(b, 48);
        bool on = false;
        for (auto& o : a.covers) on |= o.nation == him && o.on;
        check(a.called(him) == 0 && !on && b.called(him) < 0, "ours leave: whom he called up against them goes home, whom he called up for something else stays", a.called(him));
    }
    if (c.cabinets && c.cabinets.power[him] >= 0) {             // We go to war with a third one: he does not disarm beside it. Finding 219.
        Campaign a = c;
        uint8_t third = 0;
        for (int o = 1; o < kNations; ++o) if (a.nations[size_t(o)].name == "Portugal") third = uint8_t(o);
        Campaign::Cover k;
        k.nation = him, k.on = k.called = true, k.size = 90, k.since = k.seen = k.last = a.hour - 10 * 24;
        std::erase_if(a.covers, [&](auto& o) { return o.nation == him; });
        a.covers.push_back(k), a.callUp(him, 0);
        a.nations[me].foes |= 1ull << third, a.nations[third].foes |= 1ull << me, a.nations[me].warSince = a.nations[third].warSince = a.hour;
        hours(a, 26 * 24);
        check(third && a.called(him) >= 0, "beside a war of ours with somebody else he keeps his border covered", a.called(him));
    }
    {   // He has been at war with somebody else for months: our attack still waits for our men. Finding 187.
        Campaign a = c;
        a.setWaits(true);
        Turn t;
        t.hour = a.hour / 24 * 24 + 24, t.nation = me, t.against = him, t.what = Turn::Enter, t.text = "Attacks", t.choice = 1;
        a.timeline.push_back(t), hours(a, 48), a.nations[him].warSince = a.hour - 200 * 24;
        float share = 0;
        for (int h = 0; h < 30 * 24; ++h) {
            int64_t whole = 0, up = 0;
            for (int i : under(a, staffs[0])) if (const Unit& u = a.units[size_t(i)]; !u.held && a.types[size_t(u.type)].kind != Type::Fortress && !a.types[size_t(u.type)].local) whole += u.start, up += u.state == State::Ready && !u.afoot ? u.start : 0;
            if (!a.hqs[size_t(staffs[0])].prepared) break;
            share = whole ? float(up) / float(whole) : 0, hours(a, 1);
        }
        check(!a.hqs[size_t(staffs[0])].prepared && share > 0.3f, "against one long at war it waits for our own men too: share of them", share);
    }
    for (const bool his : {false, true}) {                  // The war, begun by one and by the other, with armies that wait for him.
        Campaign a = c;
        a.setWaits(true);
        Turn t;
        t.hour = a.hour / 24 * 24 + 24, t.nation = his ? me : him, t.against = his ? him : me, t.what = Turn::Enter, t.text = "Attacks", t.choice = 1;
        a.timeline.push_back(t);
        hours(a, 48);
        const Hq& q = a.hqs[size_t(staffs[0])];
        const bool waits = q.prepared && !q.asks && q.wants == Hq::Nothing;
        int began = -1, asked = 0, stay = 0;
        for (int h = 0; h < 40 * 24 && began < 0; ++h) { hours(a, 1); asked += a.hqs[size_t(staffs[0])].wants == Hq::Begins; if (const Hq& k = a.hqs[size_t(staffs[0])]; k.runs && k.running.stance == Stance::Attack && k.running.objective == goal) began = h + 48; }
        int go = 0, hold = 0;                                   // out of the front they hold: strike.cpp
        for (int h = 0; h < 48 && !go; ++h) { hours(a, 1); for (int i : under(a, staffs[0])) if (const Unit& u = a.units[size_t(i)]; u.inField()) go += u.goes; }
        for (int i : under(a, staffs[0])) if (const Unit& u = a.units[size_t(i)]; u.inField()) hold += u.post >= 0;
        if (const Hq& f = a.hqs[size_t(staffs[0])]; began > 0 && f.running.against && !f.ended) check(go > 0 && hold > 0, "some of them go, and some keep the front they held: divisions", hold);
        hours(a, 20 * 24);
        for (auto& u : a.units) if (u.nation == me && u.afoot && !u.gone_()) { ++stay; if (talk) tell("        without its men: %s at %s, post %d, bound %d, train %d, state %d, ready in %d h\n", u.name.c_str(), a.place(u.cell).c_str(), u.post, u.bound, int(u.train), int(u.state), u.ready - a.hour); }
        if (talk) tell("        waits %d, asked %d, still out %d\n", waits, asked, stay);
        check(waits && began > 48 && !asked && !stay, std::string(his ? "we attack" : "he attacks") + ": called up first, then what was prepared begins by itself: days", began / 24.0);
    }
    for (const bool front : {true, false}) {                    // Prepared by an army without a front. In the war he gives it one, or tells it to wait: what he says last counts.
        Campaign a = c;
        const int h = staffs[0];
        const Directive plan_ = a.hqs[size_t(h)].plan_, line_ = a.hqs[size_t(h)].order;
        a.setWaits(true), a.releaseHq(h);
        const bool kept = bool(a.direct(h, plan_)) && a.hqs[size_t(h)].prepared;
        Turn t;
        t.hour = a.hour / 24 * 24 + 24, t.nation = me, t.against = him, t.what = Turn::Enter, t.text = "Attacks", t.choice = 1;
        a.timeline.push_back(t);
        hours(a, 48);
        if (front) a.direct(h, line_); else a.stay(h);
        bool out = false, any = false;
        int hold = 0;
        for (int k = 0; k < 30 * 24 && !out && a.war(me); ++k) {
            hours(a, 1);
            const Hq& q = a.hqs[size_t(h)];
            any |= q.runs && q.running.stance == Stance::Attack;
            if (a.striking(q) && q.running.against && q.menThen) { out = true; for (int i : under(a, h)) hold += a.units[size_t(i)].post >= 0; }
        }
        if (front && !out && a.friends(me, a.owner[size_t(goal)])) tell("      %s was taken before the prepared attack could begin: nothing to see\n", a.place(goal).c_str());          // France 1936: its covering troops are in Saarbrücken on the third day
        else if (front) check(kept && out && hold > 0, "a front signed in the war stays manned when the prepared attack begins: divisions that hold it", hold);
        else check(kept && !any && !a.hqs[size_t(h)].prepared, "told to wait after all, it does not begin what was prepared", any);
    }
}

int main(int argc, char** argv) {
    std::vector<std::string> only;
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--talk") talk = true; else only.push_back(argv[i]);
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    std::vector<Who> all;
    std::vector<Campaign> starts;
    for (const Who w : {Who{"France", "Germany"}, {"Germany", "Poland"}, {"United Kingdom", ""}, {"Soviet Union", "Poland"}, {"Italy", "France"}}) {
        if (!only.empty() && std::find(only.begin(), only.end(), w.me) == only.end()) continue;
        Campaign c;
        std::vector<std::string> notes;
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1936-01-01", w.me)) return printf("FAIL  %s\n", error.c_str()), 1;
        all.push_back(w), starts.push_back(std::move(c));
    }
    std::vector<std::string> out(all.size());
    std::vector<int> bad(all.size());
    std::vector<std::thread> crew;
    for (size_t k = 0; k < all.size(); ++k) crew.emplace_back([&, k] { country(starts[k], all[k]), out[k] = said, bad[k] = failures; });
    int sum = 0;
    for (size_t k = 0; k < all.size(); ++k) crew[k].join(), printf("---- %s, January 1936\n%s", all[k].me, out[k].c_str()), fflush(stdout), sum += bad[k];
    printf(sum ? "%d failed\n" : "all good\n", sum);
    return sum != 0;
}
