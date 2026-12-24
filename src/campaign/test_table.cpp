// Peace on the real map: each situation set up at one date and run for some days. An armistice with a part unoccupied, a peace with borders that move and a country that is free again, a government that
// goes abroad, a land under foreign troops, help that arrives; and all of it out of a file. Needs the map: WW2_DATA.
//   out/test_table [show]          show: the sheets, and the lines of the day
//   out/test_table war START DAYS [SEED]      one war in which nobody plays, by these rules: what was signed, who went abroad, which lands resist. A war of 100 days takes three quarters of a minute.
//                                 TABLE_SAVE=FILE keeps it at the end, TABLE_LOAD=FILE goes on from there
#include "calendar.hpp"
#include "campaign.hpp"
#include "diplomacy.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
using namespace campaign;

namespace {
int faults = 0;
bool show = false;
void check(bool ok, const std::string& what, double got = 0) { printf("%s  %-108s %g\n", ok ? "ok  " : "FAIL", what.c_str(), got), faults += !ok; }
void days(Campaign& c, int n) { for (int i = 0; i < n * 24; ++i) c.step(); }
void lose(Campaign& c, uint8_t n, uint8_t to, int percent, double km) {        // so much of its army, and the land round its capital
    Nation& a = c.nations[n];
    int64_t men = 0;
    for (auto& u : c.units) if (u.nation == n && !u.gone_()) { const int out = u.men * percent / 100; u.men -= out, men += out; }
    a.dead += int(men / 2), a.prisoners += int(men - men / 2);
    if (const int seat = c.seat(n); seat >= 0) for (int q : c.ground->landCells) if (c.law[size_t(q)] == n && c.ground->metres(q, seat) < km * 1000 && c.at(q).empty()) c.owner[size_t(q)] = to;
    c.owner[size_t(c.seat(n))] = to, ++c.version;
}
void tell(const Campaign& c, size_t from) { if (show) for (size_t i = from; i < c.events.size(); ++i) if (c.events[i].weight >= 1 && (c.events[i].what == Event::Note || c.events[i].what == Event::Treaty || c.events[i].what == Event::Fallen || c.events[i].what == Event::War || c.events[i].what == Event::Asks)) printf("      %s  %s\n", dateOf(c.events[i].hour / 24).c_str(), c.events[i].text.c_str()); }
bool again(const Campaign& c, const Campaign& start, int n) {                  // out of a file, and the same days after it
    Campaign a = c, b = start;
    if (!b.load(c.save()) || b.hash() != a.hash()) return printf("      it does not read what it wrote\n"), false;
    for (int h = 1; h <= n * 24; ++h) if (a.step(), b.step(); h % 6 == 0 && a.hash() != b.hash()) {
        const auto x = a.save(), y = b.save();
        size_t at = 0;
        while (at < std::min(x.size(), y.size()) && x[at] == y[at]) ++at;
        return printf("      not the same after %d hours: byte %zu of %zu and %zu\n", h, at, x.size(), y.size()), false;
    }
    return true;
}
}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    show = argc > 1 && !std::strcmp(argv[1], "show");
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    std::vector<std::string> notes;
    auto ground = readGround(world, error);
    Campaign start;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, start, error, notes, "", "United Kingdom")) return printf("FAIL  %s\n", error.c_str()), 1;
    for (auto& n : notes) if (n.find("peace table") != std::string::npos) return printf("FAIL  %s\n", n.c_str()), 1;
    if (argc > 1 && !std::strcmp(argv[1], "ways")) {              // ways [START]: how goods would go from every country to every other on the first morning
        Campaign w;
        if (!readStart(findFiles(argv[0]), world, ground, w, error, notes, argc > 2 ? argv[2] : "", "Portugal")) return printf("FAIL  %s\n", error.c_str()), 1;
        for (size_t a = 1; a < size_t(w.here()); ++a) for (size_t b = 1; b < size_t(w.here()); ++b) if (a != b && w.cabinets.power[a] >= 0 && w.cabinets.power[b] >= 0 && !w.nations[a].fallen && !w.nations[b].fallen)
            if (const auto l = w.laneTo(uint8_t(a), uint8_t(b)); true) printf("%s to %s: %s\n", w.nations[a].name.c_str(), w.nations[b].name.c_str(), !l.days ? "no way" : l.sea ? "by ship" : ("by rail, " + std::to_string(l.days) + " days").c_str());
        return 0;
    }
    if (argc > 3 && !std::strcmp(argv[1], "war")) {
        Campaign w;
        if (!readStart(findFiles(argv[0]), world, ground, w, error, notes, argv[2], "Portugal")) return printf("FAIL  %s\n", error.c_str()), 1;
        w.affairs.on = true;
        if (argc > 4) w.seed = uint64_t(std::atoi(argv[4]));
        if (const char* from = std::getenv("TABLE_LOAD")) {
            std::ifstream in(from, std::ios::binary);
            const std::vector<uint8_t> b((std::istreambuf_iterator<char>(in)), {});
            if (!w.load(b)) return printf("FAIL  cannot go on from %s\n", from), 1;
        }
        size_t at_ = w.events.size();
        for (int d = 0; d < std::atoi(argv[3]); ++d) {
            days(w, 1);
            for (; at_ < w.events.size(); ++at_) if (const Event& e = w.events[at_]; e.what == Event::Treaty || e.what == Event::Exile || e.what == Event::Freed || e.what == Event::Broken || e.what == Event::Fallen || e.what == Event::War || e.what == Event::Asks || (e.what == Event::Note && (e.text.find(" for terms") != e.text.npos || e.text.find("sends ") != e.text.npos || e.text.find("olunteers") != e.text.npos || e.text.find("terms, and the war") != e.text.npos || e.text.find("stop all") != e.text.npos))) {
                printf("%s  %s\n", dateOf(e.hour / 24).c_str(), e.text.c_str());
                if (e.what == Event::Treaty) for (auto& l : w.affairs.last()->lines) printf("      | %s\n", l.c_str());
                if (e.text.find("do not agree") != e.text.npos) {       // why not: the last draft, and what each of them made of it
                    peace::View v = w.tableView(e.nation, e.other);
                    int chair = -1;
                    for (auto& q : v.parties) if (!q.side && !q.fallen && (chair < 0 || q.strength > v.parties[size_t(chair)].strength)) chair = int(&q - v.parties.data());
                    peace::Table t;
                    if (chair >= 0) { const int by = v.parties[size_t(chair)].power; t.open(*w.affairs.data, w.cabinets.states, std::move(v), by), t.settle(); }
                    for (auto& a : t.draft) printf("      | %s\n", t.line(a).c_str());
                    for (auto& a : t.answers) printf("      %s: %d of %d (firm %d, odds %d, lost %d, land %d, rival %d), %s %s\n", w.cabinets.states.the(a.power).c_str(), a.sum, a.needs, t.party(a.power)->firm, t.party(a.power)->odds, t.party(a.power)->lost, t.party(a.power)->land, t.party(a.power)->rival, a.why.c_str(), a.wish.c_str());
                }
                if (e.text.find("sends guns") != e.text.npos) for (auto& c : w.wouldGive(e.nation, e.other, Help::Guns, Help::Given)) printf("      %5d %s\n", c.weight, c.text.c_str());
            }
            if (d % 60 == 59) for (auto& h : w.affairs.holds) printf("      %s held by %s for %d days: anger %d, needs %d, there %d, cuts %d, %s\n", w.cabinets.states.the(h.of).c_str(), w.cabinets.states.the(h.by).c_str(), w.hour / 24 - h.since, h.anger, h.need, h.there, h.cuts, peace::mood(h));
        }
        if (const char* to = std::getenv("TABLE_SAVE")) { const auto b = w.save(); std::ofstream(to, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size())); }
        return 0;
    }
    auto id = [&](const char* name) { for (size_t i = 0; i < start.nations.size(); ++i) if (start.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    const uint8_t de = id("Germany"), fr = id("France"), gb = id("United Kingdom"), pl = id("Poland"), se = id("Sweden");
    check(!start.affairs, "without being told to a war knows nothing of all this: an unplayed one is what it was");
    Campaign c = start;
    c.affairs.on = true;
    {   // The first morning: nobody has declared war yet, and all the same nothing goes from Poland to France through Germany.
        const auto coal = c.laneTo(pl, fr), steel = c.laneTo(id("Belgium"), fr);
        check(coal.days && coal.sea && steel.days && !steel.sea, "Polish coal goes to France by sea, Belgian steel by rail, days", steel.days);
    }
    while (c.since() < 4 * 24) c.step();
    check(c.enemies(fr, de) && c.enemies(gb, de) && bool(c.affairs), "4 September 1939: France and Britain are at war with Germany, and there is a table");
    {   // Nobody sits down in the first week of a war that he thinks to win.
        std::string why;
        const bool comes = c.wouldTalk(gb, de, &why);
        check(!comes, "in the first week nobody comes to a table: " + why);
    }
    {   // France alone asks. Britain fights on: an armistice, part of the country stays free, some divisions with it, nothing by right.
        Campaign a = c;
        const size_t from = a.events.size();
        lose(a, fr, de, 45, 330);
        a.nations[gb].start = std::min(a.nations[gb].start, a.nations[fr].start / 8);         // however few divisions London has: it has a fleet, and goes nobody's way
        const auto v = a.tableView(fr, de);
        check(v.armistice && v.parties.size() >= 2, "France asks and Britain fights on: only an armistice can be had, parties", double(v.parties.size()));
        a.openTable(fr, de);
        const auto* t = a.truce(fr);
        if (show && t) for (auto& l : t->lines) printf("      | %s\n", l.c_str());
        int all = 0, held = 0, right = 0, left = 0;
        for (int q : a.ground->landCells) if (c.law[size_t(q)] == fr && !(a.ground->south() && a.ground->desert[size_t(q)])) ++all, held += a.owner[size_t(q)] == de, right += a.law[size_t(q)] != fr;
        for (auto& u : a.units) left += u.nation == fr && !u.gone_();
        check(t && !a.enemies(fr, de) && a.enemies(gb, de) && !right, "it is signed: no war between the two, no land by right, Britain fights on", t ? double(t->draft.size()) : 0);
        check(held * 100 > all * 25 && held * 100 < all * 85, "part of the country is held, per cent", held * 100.0 / std::max(1, all));
        check(left > 0 && left <= 40, "and some divisions stay under arms in the rest", left);
        days(a, 4);
        int after = 0;
        for (auto& u : a.units) after += u.nation == fr && !u.gone_();
        check(after == left, "they are still there four days later", after);
        const auto* h = a.holdOf(fr, de);
        check(h && h->rule == peace::Hold::Offices && h->need > 0, "the land that is held has an administration: its own offices, watched; tenths of divisions it takes", h ? h->need : 0);
        check(again(a, start, 3), "out of a file it goes on the same");
        tell(a, from);
    }
    {   // Germany beaten: Poland is free again, land goes over by right, and nobody of theirs is left on it after some weeks.
        Campaign a = c;
        const size_t from = a.events.size();
        a.player = 0, a.cabinets.states.player = -1;
        lose(a, de, fr, 60, 200);
        const auto v = a.tableView(de, fr);
        check(!v.armistice, "nobody fights on beside Germany: a peace can be made, parties", double(v.parties.size()));
        a.openTable(de, fr);
        const auto* t = a.affairs.last();
        check(t && !t->armistice && !a.enemies(fr, de) && !a.enemies(pl, de), "it is signed by all who fought it", t ? double(t->draft.size()) : 0);
        if (show && t) for (auto& l : t->lines) printf("      | %s\n", l.c_str());
        days(a, 25);
        int foreign = 0, all = 0;
        for (int q : a.ground->landCells) if (a.law[size_t(q)] == pl && c.ground->pact[size_t(q)] == 0) ++all, foreign += a.owner[size_t(q)] == de;
        check(all && foreign * 50 < all, "three weeks later Poland's land is its own, squares still held", foreign);
        check(again(a, start, 2), "out of a file it goes on the same");
        tell(a, from);
    }
    {   // Moscow and Helsinki make peace while London fights on for Poland: nobody speaks of Poland there.
        Campaign a = c;
        a.player = 0, a.cabinets.states.player = -1;
        const uint8_t su = id("Soviet Union"), fi = id("Finland");
        a.nations[pl].fallen = true, a.goAbroad(pl, true);
        for (auto [x, y] : {std::pair{su, fi}, {su, pl}}) a.nations[x].foes.add(y), a.nations[y].foes.add(x);
        const auto v = a.tableView(fi, su);
        check(v.parties.size() == 2, "a table of two about their own war: whoever fights on elsewhere is not spoken of there, parties", double(v.parties.size()));
    }
    {   // Beaten to the last man, with nobody left beside it: the victors sit down, and it is a country again afterwards, at peace.
        Campaign a = c;
        const size_t from = a.events.size();
        a.player = 0, a.cabinets.states.player = -1;
        lose(a, de, fr, 90, 500), a.stops(de, false, false, "Germany: the last organised resistance ends");
        for (int q : a.ground->landCells) if (a.law[size_t(q)] == de) a.owner[size_t(q)] = a.ground->metres(q, a.seat(fr)) < 700e3 ? fr : gb;
        days(a, 4);
        const auto* t = a.affairs.last();
        check(t && !t->armistice && !a.nations[de].fallen && !a.enemies(fr, de) && !a.enemies(gb, de), "beaten to the last man: the victors sit down, and there is peace; articles", t ? double(t->draft.size()) : 0);
        if (show && t) for (auto& l : t->lines) printf("      | %s\n", l.c_str());
        tell(a, from);
    }
    {   // A hard peace, two years on: whoever had to sign it is strong again and the other is busy elsewhere. First he does what it forbids, then he tears it up.
        Campaign a = c;
        const size_t from = a.events.size();
        a.player = 0, a.cabinets.states.player = -1;
        lose(a, de, fr, 60, 200), a.openTable(de, fr), days(a, 1);
        auto& t = a.affairs.treaties.back();
        const bool was = !t.armistice && t.broke < 0 && t.cost[a.cabinets.power[de]] >= 200;
        t.day -= 700;
        for (size_t i = 0; i < a.units.size(); ++i) if (auto& u = a.units[i]; u.nation == fr && i % 8) u.men = 0, u.state = State::Disbanded;
        for (auto& n : a.nations) n.foes.drop(de);
        a.nations[de].foes = {};                                 // whoever did not sign has gone home as well
        a.nations[fr].foes.add(id("Italy")), a.nations[id("Italy")].foes.add(fr);
        days(a, 9);
        const auto& now = a.affairs.treaties.back();
        if (show) printf("      over %d broke %d cost %d signed by %x and %x, %d days ago; his army %d, the other's %d, men once %d, fallen %d %d, foes %d\n", now.over, now.broke, now.cost[a.cabinets.power[de]], unsigned(now.first.word(0)), unsigned(now.second.word(0)), a.hour / 24 - now.day, a.cabinets.states.view().side[a.cabinets.power[de]].day30, a.cabinets.states.view().side[a.cabinets.power[fr]].day30, a.nations[de].start, a.nations[de].fallen, a.nations[fr].fallen, bool(a.nations[fr].foes));
        check(was && now.broke == a.cabinets.power[de], "a hard peace is broken when he is strong again and the other is busy; it cost him, tenths of points", now.cost[a.cabinets.power[de]]);
        check(std::none_of(now.draft.begin(), now.draft.end(), [&](auto& x) { return x.kind == peace::Article::Army; }), "and his army has no limit any more");
        // The victor breaks an armistice.
        Campaign b = c;
        lose(b, fr, de, 45, 330), b.openTable(fr, de), days(b, 1);
        const bool free = b.truce(fr) != nullptr;
        b.breakTruce(fr, de);
        int own = 0;
        for (int q : b.ground->landCells) own += c.law[size_t(q)] == fr && b.owner[size_t(q)] == fr;
        check(free && !b.truce(fr) && !own, "an armistice is broken: nothing of the country is left free, squares", own);
        tell(a, from);
    }
    {   // Poland falls: its government goes to its ally, its land has a commissioner, resistance grows and binds divisions.
        Campaign a = c;
        const size_t from = a.events.size();
        a.nations[pl].dead += 20000;
        a.goAbroad(pl, true), a.stops(pl, false, false, "Poland: the last organised resistance ends");
        for (int q : a.ground->landCells) if (a.law[size_t(q)] == pl && !a.ground->pact[size_t(q)]) a.owner[size_t(q)] = de;
        const auto* e = a.exileOf(pl);
        check(e && e->lawful && (e->host == a.cabinets.power[fr] || e->host == a.cabinets.power[gb]), "the government of Poland goes to an ally, men who follow it", e ? e->men : 0);
        days(a, 2);
        const auto* h = a.holdOf(pl, de);
        const int first = h ? h->anger : 0, need = h ? h->need : 0;
        check(h && h->rule == peace::Hold::Commissioner, "a commissioner governs there");
        days(a, 40);
        h = a.holdOf(pl, de);
        check(h && h->anger > first && h->need > need, "forty days later resistance has grown, tenths of points", h ? h->anger : 0);
        check(h && h->there * 2 >= h->need, "and the General Staff has sent divisions to hold it, tenths; it takes", h ? h->there : 0);
        if (h && show) printf("      anger %d, order %d, trains %d, works %d, need %d, there %d, cuts %d, lost %d, %s\n", h->anger, h->order, h->trains, h->works, h->need, h->there, h->cuts, h->lost, peace::mood(*h));
        for (auto& u : a.units) if (!u.gone_() && u.cell >= 0 && a.law[size_t(u.cell)] == pl && u.nation != pl) u.state = State::Disbanded, u.men = 0;       // and is free: nobody of theirs is left there
        for (int q : a.ground->landCells) if (a.law[size_t(q)] == pl) a.owner[size_t(q)] = pl;
        for (auto& n : a.nations) n.foes.drop(pl);
        a.nations[pl].foes = {}, days(a, 1);
        check(!a.affairs.freed.empty() && !a.nations[pl].fallen && !a.exileOf(pl), "free again: its government comes home");
        check(again(a, start, 2), "out of a file it goes on the same");
        tell(a, from);
    }
    {   // Help: guns from Sweden, a brigade of volunteers, ore by treaty, and no trade at all.
        Campaign a = c;
        const size_t from = a.events.size();
        const auto l = a.laneTo(se, gb);
        check(l.days > 0 && l.sea, "there is a way from Sweden to Britain by sea, of a thousand so many come through", l.safe);
        check(a.help(se, gb, Help::Guns, Help::Sold), "Sweden sells Britain guns");
        days(a, 30);
        check(!a.affairs.help.empty() && a.affairs.help[0].sent > 0 && a.affairs.help[0].arrived > 0, "after a month some have arrived", a.affairs.help.empty() ? 0 : a.affairs.help[0].arrived);
        a.embargo(se, gb, true);
        check(a.embargoed(se, gb) && again(a, start, 2), "trade is stopped, and out of a file it goes on the same");
        tell(a, from);
    }
    {   // The page and what can be done from it, for every country: nothing empty, nothing twice.
        int bad = 0, many = 0;
        for (size_t n = 1; n < c.nations.size(); ++n) if (c.cabinets.power[n] >= 0) {
            std::set<std::string> ids;
            for (auto& d : deeds(c, uint8_t(n))) ++many, bad += d.title.empty() || d.price.empty() || !ids.insert(d.id).second;
        }
        check(!bad && many > 20, "what can be done with each country has a title, a price and a name of its own", many);
    }
    printf("%d faults\n", faults);
    return faults != 0;
}
