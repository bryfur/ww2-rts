// Governments in the war on the real map: who declares war and when, a war called off that brings no other, an attack of the player's own, and
// all of it out of a file. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <atomic>
#include <functional>
#include <mutex>
#include <set>
#include <thread>
#include <cstdlib>
#include <map>
#include <string>
using namespace campaign;

namespace {
std::atomic<int> failures{0};
thread_local std::string* page = nullptr;                       // what this part has to say, printed in one piece when it is done
template <class... T> void tell(const char* how, T... v) { char l[4000]; snprintf(l, sizeof l, how, v...); if (page) *page += l; else fputs(l, stdout); }
void check(bool ok, const char* what, double got) { tell("%s  %-84s %.0f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
std::mutex door;                                                // the map is read by one at a time
std::shared_ptr<Ground> readLand(map::World& world, std::string& error) { std::lock_guard l(door); return readGround(world, error); }
template <class... T> bool readWar(T&&... v) { std::lock_guard l(door); return readStart(std::forward<T>(v)...); }
}

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, start, error, notes)) return printf("FAIL  %s\n", error.c_str()), 1;
    for (auto& n : notes) if (n.find("no governments") != std::string::npos) return printf("FAIL  %s\n", n.c_str()), 1;
    std::vector<std::function<void()>> parts;
    std::function<void()> afterwards;
    auto id = [&](const char* name) { for (size_t i = 0; i < start.nations.size(); ++i) if (start.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    const uint8_t de = id("Germany"), fr = id("France"), gb = id("United Kingdom"), pl = id("Poland"), su = id("Soviet Union"), no = id("Norway"), be = id("Belgium"), it = id("Italy");
    parts.push_back([&] {      // Before the first shot his diplomats say who would fight. Asking changes nothing.
        std::string error;
        const uint64_t before = start.hash();
        const auto would = start.wouldFight(de, pl), sweden = start.wouldFight(de, id("Sweden"));
        check(would.size() == 2 && std::count(would.begin(), would.end(), fr) && std::count(would.begin(), would.end(), gb) && start.hash() == before, "for Poland France and Britain would fight, as the diplomats see it", double(would.size()));
        check(sweden.empty(), "for Sweden nobody", double(sweden.size()));
    });
    Campaign a = start;
    std::vector<uint8_t> middle;
    uint64_t later = 0;
    while (a.since() < 45 * 24) {
        a.step();
        if (a.since() == 3 * 24) check(a.enemies(fr, de) && a.enemies(gb, de) && !a.enemies(it, fr) && !a.enemies(su, pl) && !a.enemies(fr, id("Slovakia")), "by the evening of 3 September France and Britain are at war with Germany, and with nobody else", 1);
        if (a.since() == 20 * 24) middle = a.save();
        if (a.since() == 24 * 24) later = a.hash();
    }
    check(a.enemies(su, pl) || a.nations[pl].fallen, "the Soviet Union has marched, or Poland was gone before", a.pactHour < 0 ? -1 : (a.pactHour - a.midnight()) / 24 + 1);
    check(!a.enemies(su, de) && !a.enemies(su, fr), "and is at war neither with Germany nor with France", 1);
    parts.push_back([&] {      // Opened from a file, with everything the governments have in mind.
        std::string error;
        Campaign b = start;
        const bool there = b.load(middle);
        while (there && b.since() < 24 * 24) b.step();
        check(there && b.hash() == later, "opened after twenty days, the same war four days on", there);
    });
    parts.push_back([&] {      // Called off: no war, and nobody declares one over it. Three weeks later he attacks Norway instead.
        std::string error;
        Campaign b = start;
        for (auto& d : b.decisions()) if (d.hour <= b.midnight() + 24) b.decide(d.turn, false);
        while (b.since() < 21 * 24) b.step();
        int wars = 0;
        for (auto& n : b.nations) wars += n.foes != 0;
        check(!wars, "the invasion called off: nations at war three weeks later", wars);
        check(b.declare(de, no) == Answer::Yes, "he declares war on Norway", 1);
        while (b.since() < 27 * 24) b.step();
        check(b.enemies(de, no) && b.enemies(de, gb) && !b.enemies(de, be), "and has Britain against him, not Belgium", 1);
    });
    parts.push_back([&] {      // How a country leaves the war. Denmark does not take up arms; an armistice leaves everybody where he stands; whoever lays down his arms is gone from the field.
        std::string error;
        Campaign b = start;
        const uint8_t dk = id("Denmark");
        while (b.since() < 5 * 24) b.step();
        b.declare(de, dk);
        for (int h = 0; h < 48; ++h) b.step();
        check(b.nations[dk].fallen && b.enemies(de, dk) && b.nations[dk].dead == 0, "Denmark gives way within hours, and nobody there is shot: its dead", b.nations[dk].dead);
        Campaign f = b;
        int mine = 0, his = 0, left = 0;
        for (size_t c = 0; c < f.owner.size(); ++c) mine += f.owner[c] == de, his += f.owner[c] == fr;
        f.stops(fr, true, true, "France signs an armistice");
        for (size_t c = 0; c < f.owner.size(); ++c) mine -= f.owner[c] == de, his -= f.owner[c] == fr;
        for (auto& u : f.units) left += u.nation == fr && !u.gone_();
        check(!f.enemies(fr, de) && f.nations[fr].fallen && !left && !mine && !his && f.enemies(gb, de), "an armistice with France: at peace, no army, no square changes hands, Britain fights on: divisions left", left);
        const auto bytes = f.save();
        Campaign g = start;
        for (int h = 0; h < 72; ++h) f.step();
        check(g.load(bytes), "and out of a file", 1);
        for (int h = 0; h < 72; ++h) g.step();
        check(g.hash() == f.hash() && !f.enemies(fr, de), "it stays so", 1);
        b.declare(de, id("Belgium"));                          // arms are laid down before an enemy
        for (int h = 0; h < 6; ++h) b.step();
        b.stops(id("Belgium"), false, false, "Belgium lays down its arms");
        for (int h = 0; h < 2; ++h) b.step();
        left = 0;
        for (auto& u : b.units) left += u.nation == be && !u.gone_();
        check(!left && b.nations[be].prisoners > 100000, "whoever lays down his arms is taken prisoner: men", b.nations[be].prisoners);
    });
    parts.push_back([&] {      // Somebody else leads France, or the United Kingdom. Silence keeps his country's word on the day it would have been kept without him; he can stay out, and the others act on it.
        std::string error;
        Campaign alone = start;
        while (alone.since() < 4 * 24) alone.step();
        for (const char* name : {"France", "United Kingdom"}) {
            auto land = readLand(world, error);
            Campaign mine;
            std::vector<std::string> n;
            if (!land || !readWar(findFiles(argv[0]), world, land, mine, error, n, "", name)) { check(false, error.c_str(), 0); continue; }
            const uint8_t me = id(name), other = me == fr ? gb : fr;
            Campaign quiet = mine, out = mine;
            std::string title;
            int asked = -1, war = -1, unled = -1;
            for (auto& e : alone.events) if (e.what == Event::War && e.nation == me && e.other == de) unled = (e.hour - alone.midnight()) / 24;
            while (quiet.since() < 6 * 24 && war < 0) {
                if (asked < 0) for (auto& m : memos(quiet)) if (m.id.find(":stand:") != std::string::npos) asked = quiet.since(), title = m.title, tell("      %s\n      %s\n", m.title.c_str(), m.text.c_str()), [&] { for (auto& a : m.answers) tell("        - %s: %s\n", a.word.c_str(), a.price.c_str()); }();
                quiet.step();
                if (quiet.enemies(me, de)) war = (quiet.hour - quiet.midnight()) / 24;
            }
            check(asked >= 0 && war == unled && war == 2, (std::string(name) + " led by a player who is silent: asked on the first day, war on day (0: 1 September)").c_str(), war);
            bool told = false;
            while (out.since() < 12 * 24) {
                for (auto& m : memos(out)) if (m.id.find(":stand:") != std::string::npos) told |= sign(out, m.id, int(m.answers.size()) - 1);
                out.step();
            }
            check(told && !out.enemies(me, de) && out.enemies(other, de), (std::string(name) + " stays out: at peace twelve days later, and the other fights").c_str(), told);
            check(out.declare(me, de) == Answer::Yes, "he can change his mind", 1);
            for (int h = 0; h < 3; ++h) out.step();
            check(out.enemies(me, de) && !out.enemies(me, su) && !out.enemies(me, it), "and is at war with Germany alone", 1);
        }
    });
    parts.push_back([&] {      // What the answers do to France's economy: over the whole time each dial is above or below what it would be with silence by about what the paper says (FINDINGS2, 46 and 47).
        std::string error;
        auto land = readLand(world, error);
        Campaign c;
        std::vector<std::string> n;
        if (!land || !readWar(findFiles(argv[0]), world, land, c, error, n, "1936-01-01", "France") || !c.books(fr)) check(false, "France keeps books in 1936", 0);
        else {
            int looked = 0, wrong = 0;
            const auto& files = *c.books(fr)->files;
            for (auto& m : c.cabinets.data->matters) if (m.power == c.cabinets.power[fr] && m.from < calendar::dayOf(1939, 7, 1)) for (auto& a : m.answers) for (auto& e : a.effects) if (e.kind == states::Effect::Dial && e.key[0] != '=') {
                nation::Economy mine = c.books(fr)->economy;
                nation::Replay run(files);
                const int from = m.from, until = from + e.quarters * 91;
                int days = 0, off = 0;
                double with = 0, without = 0;
                for (int day = calendar::dayOf(1936, 1, 1); day < std::min(until + 2, calendar::dayOf(1939, 9, 1)); ++day) {
                    if (day == from) nation::tilt(mine, e.key, e.value, until);
                    auto want = run.day(mine);
                    nation::decide(files, mine);
                    if (day >= from && day < until) { const auto [now, silent] = nation::dial(mine, e.key); ++days, with += double(now), without += double(silent); off += silent >= 10 && std::abs(double(now) * 100 / double(silent) - e.value) > 12; }
                    if (day == until + 1) { const auto [now, silent] = nation::dial(mine, e.key); wrong += now != silent; }
                    mine.day(want);
                }
                const bool good = without <= 0 || std::abs(with - without * e.value / 100) / days < std::max(0.6, without / days * .12);      // small shares move by whole numbers
                ++looked, wrong += !good;
                if (!good) tell("      %s, %s: %s %d per cent on the paper, %.0f in truth, days far from it %d of %d\n", m.topic.c_str(), a.word.c_str(), e.key.c_str(), e.value, with * 100 / without, off, days);
            }
            check(looked > 15 && !wrong, "dials turned by answers, over the whole time: beside what the paper says", wrong);
        }
    });
    parts.push_back([&] {      // A loan to Poland without weapons: its new divisions stand later, those already begun too (48).
        std::string error;
        auto land = readLand(world, error);
        Campaign c;
        std::vector<std::string> n;
        if (!land || !readWar(findFiles(argv[0]), world, land, c, error, n, "1936-01-01", "France")) check(false, error.c_str(), 0);
        else {
            auto asked = [&] { const auto b = c.cabinets.states.before(); return b.matter >= 0 && c.cabinets.data->matters[size_t(b.matter)].topic == "A loan to Poland"; };
            while (c.since() < 500 * 24 && !asked()) c.step();
            Campaign other = c;
            const bool there = asked();
            const int m = c.cabinets.states.before().matter;
            if (there) c.cabinets.states.settle(m, 0), other.cabinets.states.settle(m, 1);
            for (int h = 0; h < 200 * 24; ++h) c.step(), other.step();
            int64_t sooner = 0, later = 0;
            for (size_t i = 0; i < c.growth.size() && i < other.grown.size(); ++i) if (c.growth[i].unit.nation == pl && c.growth[i].wave < 0) sooner += c.grown[i] == -2 ? 0 : c.grown[i], later += other.grown[i] == -2 ? 0 : other.grown[i];
            check(there && later > sooner, "money and no weapons for Poland: its divisions stand later, days in all", double(later - sooner));
        }
    });
    parts.push_back([&] {      // France in the years before the war: calling men up in somebody else's crisis is on the desk, and what is refused does not happen.
        std::string error;
        auto land = readLand(world, error);
        Campaign c;
        std::vector<std::string> n;
        if (!land || !readWar(findFiles(argv[0]), world, land, c, error, n, "1936-01-01", "France")) check(false, error.c_str(), 0);
        else {
            int papers = 0, steps = 0, last = c.since(), gap = 0, up = 0;
            std::set<std::string> seen;
            while (c.since() < 4 * 365 * 24 && !c.nations[fr].foes && !(steps && c.since() > 900 * 24)) {
                if (c.hour % 24 == 7) for (auto& m : memos(c)) if (seen.insert(m.id).second) {
                    ++papers, gap = std::max(gap, (c.since() - last) / 24), last = c.since();
                    if (const bool case_ = m.id.find(":case:") != std::string::npos; case_ || m.id.find(":raise:") != std::string::npos) {
                        if (!steps++) { tell("      %s, %s\n      %s\n", dateOf(c.hour / 24).c_str(), m.title.c_str(), m.text.c_str()); for (auto& a : m.answers) tell("        - %s: %s\n", a.word.c_str(), a.price.c_str()); }
                        sign(c, m.id, case_ ? 0 : 1);           // no further than the border
                    }
                }
                c.step();
                for (auto& a : c.acts) up += a.day == c.hour / 24 && a.by >= 0 && c.cabinets.nation[size_t(a.by)] == fr && a.question >= 0 && (a.what == states::What::Partial || a.what == states::What::General);
            }
            tell("      as France from 1936: %d papers until %s, the longest time without one %d days\n", papers, dateOf(c.hour / 24).c_str(), gap);
            // And what he could do of his own accord: in March 1936 mobilise, though his government only wants to man the border.
            Campaign r;
            auto land2 = readLand(world, error);
            readWar(findFiles(argv[0]), world, land2, r, error, n, "1936-01-01", "France");
            int listed = 0;
            bool rhine = false, took = false;
            while (r.since() < 200 * 24 && !took) {
                const auto l = could(r);                        // once a day
                if (r.since() % (24 * 40) == 0) for (auto& x : l) tell("      %s: could do %s (%d days): %s\n", dateOf(r.hour / 24).c_str(), x.title.c_str(), x.days, x.price.c_str()), ++listed;
                for (auto& x : l) if (x.id == "mobilise:rhineland") {
                    rhine = true;
                    tell("      %s: %s\n      %s\n      %s\n", dateOf(r.hour / 24).c_str(), x.title.c_str(), x.text.c_str(), x.price.c_str());
                    took = undertake(r, x.id) && !undertake(r, x.id);
                    break;
                }
                for (int h = 0; h < 24; ++h) r.step();
            }
            const int before = r.called(fr);
            for (int h = 0; h < 48; ++h) r.step();
            check(rhine && took && before >= 0, "France can mobilise over the Rhineland without being asked, once: waves under orders", before + 1);
            check(steps > 0 && !up, "France before the war: asked how far to go, never further than the border, and nobody is called: times asked", steps);
        }
    });
    parts.push_back([&] {      // The leaning towards history is one number, and the game runs without it.
        std::string error;
        Campaign b = start;
        b.cabinets.states.leaning = 0;
        while (b.since() < 40 * 24) b.step();
        check(b.enemies(fr, de) && (b.enemies(su, pl) || b.nations[pl].fallen) && b.hash() != a.hash(), "with the leaning at 0 the same powers come in: day of the Soviet entry", b.pactHour < 0 ? -1 : (b.pactHour - b.midnight()) / 24 + 1);
    });
    for (const char* who : {"France", "United Kingdom"}) parts.push_back([&, who] {   // played: its own books beside Germany's, which go on by themselves. Its divisions are the ones the books man and arm.
        std::string error;
        auto land = readLand(world, error);
        Campaign f;
        if (!land || !readWar(findFiles(argv[0]), world, land, f, error, notes, "", who)) { check(false, error.c_str(), 0); return; }
        const uint8_t me = id(who), other = me == fr ? gb : fr;
        const Country* own = f.books(me);
        check(own && f.home.nation == de && f.books(de) == &f.home && !f.books(other) && start.lands.empty(), (std::string(who) + " keeps books when it is played, Germany always, the other ally not").c_str(), double(f.lands.size()));
        if (own) {
            int linked = 0, all = 0;
            for (auto& u : f.units) if (u.nation == me && !u.gone_()) ++all, linked += u.formation >= 0;
            check(linked == all && all > (me == fr ? 80 : 20), "every division of it is one of the books'", linked);
            const int64_t before = own->economy.shells(nation::LightGun);
            const int first = own->economy.now().divisions;
            Unit& u = *std::find_if(f.units.begin(), f.units.end(), [&](auto& x) { return x.nation == me && x.men > 8000; });
            u.men -= 3000, u.toll += 3000, u.guns = int16_t(u.guns - 10);
            const int hurt = int(&u - f.units.data()), men = u.men;
            const Campaign saved = f;
            // What he orders comes: the numbers in its books are numbers in Germany's as well, and its new divisions were taken for those and lost.
            Country& books = *f.books(me);
            const size_t had = books.economy.formations().size();
            if (me == fr) check(nation::set(books.economy.policy, *books.files->data, "raise.seriesb", 3) && nation::set(books.economy.policy, *books.files->data, "half", 1), "three divisions are ordered, to be sent half trained", 3);
            while (f.since() < 45 * 24) f.step();
            check(f.units[size_t(hurt)].men > men + 1000, "a division that lost men gets them out of the depots", f.units[size_t(hurt)].men - men);
            check(own->economy.shells(nation::LightGun) != before && own->economy.months().size() == 1 && own->economy.now().divisions >= first, "its works and depots move; divisions that joined are in its books", own->economy.now().divisions);
            Campaign again = saved;
            const bool read = again.load(f.save());
            check(read && again.hash() == f.hash(), "saved with both books", 1);
            {                                                   // A division he raises comes besides those the calendar brings.
                Campaign more = f;
                Country* its = more.books(me);
                const int type = its->files->data->type(me == fr ? "seriesb" : "garrison");
                its->following = false, its->economy.policy.raise[type] = 1;
                while (f.since() < 45 * 24 + 24 * 160) f.step(), more.step();
                auto count = [&](const Campaign& c, bool raised) { return std::count_if(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == me && (!raised || u.id.starts_with("raised:")); }); };
                tell("      raised %d, in all %d and %d\n", int(count(more, true)), int(count(more, false)), int(count(f, false)));
                check(count(more, true) == 1 && count(f, true) == 0 && count(more, false) == count(f, false) + 1, "a division he raises comes besides those that were coming anyway", double(count(more, false)));
            }
            Campaign g2 = start;
            check(!g2.load(f.save()), "a war with other books is not opened as Germany's", 1);
            if (me != fr) return;
            int ready = 0, there = 0;
            auto look = [&] { ready = there = 0; for (size_t i = had; i < books.economy.formations().size(); ++i) if (books.economy.formations()[i].stage == nation::Formation::Field) {
                ++ready, there += std::any_of(f.units.begin(), f.units.end(), [&](auto& x) { return x.nation == fr && x.formation == int(i); }); } };
            for (look(); ready < int(books.economy.formations().size() - had) && f.since() < 85 * 24; look()) for (int h = 0; h < 24; ++h) f.step();
            check(ready >= 3 && there + int(books.waiting.size()) == ready, "the divisions France orders are on the map: new ones", ready), check(there > 0, "so many of them are", there);
        }
    });
    parts.push_back([&] {      // France in 1936 with its own books: in peace, and a war that comes three years too early.
        std::string error;
        auto land = readLand(world, error);
        Campaign f;
        if (!land || !readWar(findFiles(argv[0]), world, land, f, error, notes, "1936-01-01", "France")) { check(false, error.c_str(), 0); return; }
        const Country* own = f.books(fr);
        check(own && own->economy.peace() && own->economy.trades(), "France of 1936 keeps books, and they are those of a peace", own ? double(own->economy.now().exchange) / 1000 : 0);
        if (own) {
            int linked = 0, all = 0;
            for (auto& u : f.units) if (u.nation == fr && !u.gone_()) ++all, linked += u.formation >= 0;
            check(linked == all && all == own->economy.now().divisions, "every division of it is one of the books'", linked);
            while (f.since() < 40 * 24) f.step();
            const int64_t men = own->economy.strength(nation::Army);
            f.declare(fr, de);
            const Campaign saved = f;
            while (f.since() < 100 * 24) f.step();
            int now = 0;
            int64_t have = 0, full = 0;
            for (auto& u : f.units) if (u.nation == fr && !u.gone_()) ++now, have += u.men, full += u.start;
            check(!own->economy.peace() && own->economy.strength(nation::Army) > men + 1500000, "war calls up its reserve: thousand men", double(own->economy.strength(nation::Army)) / 1000);
            check(now > all + 30 && have > full * 85 / 100, "and its divisions stand and have their men: per cent", 100.0 * double(have) / double(std::max<int64_t>(1, full)));
            check(own->economy.trades() && !own->economy.running(own->files->data->route("coal_ruhr")), "it still buys abroad, and no coal comes from the Ruhr", 1);
            Campaign again = saved;
            check(again.load(f.save()) && again.hash() == f.hash(), "saved", 1);
        }
    });
    parts.push_back([&] {      // 1936: what the own government wants lies on the desk before it is done.
        std::string error;
        auto land = readLand(world, error);
        Campaign peace;
        if (!land || !readWar(findFiles(argv[0]), world, land, peace, error, notes, "1936-01-01")) { check(false, error.c_str(), 0); return; }
        auto until = [](Campaign& c, auto&& what, int days) { for (int h = 0; h < days * 24; ++h) { c.step(); if (what()) return true; } return false; };
        auto on = [](const Campaign& c, const std::string& id) { for (auto& m : memos(c)) if (m.id.starts_with(id)) return m; return Memo{}; };
        Campaign c = peace;
        check(until(c, [&] { return !on(c, "act:rhineland").id.empty(); }, 700), "the Chancellery wants to march into the Rhineland: day", c.hour / 24);
        const Memo m = on(c, "act:rhineland");
        const uint64_t before = c.hash();
        check(m.answers.size() == 3 && m.standing == 0 && m.due > c.hour && m.text.find("France") != std::string::npos && memos(c).size() && c.hash() == before, "a paper with three answers; writing it changes nothing: days until then", (m.due - c.hour) / 24);
        auto marched = [&](Campaign& x) { const auto stage = x.cabinets.states.crisis(x.cabinets.data->question("rhineland")).stage; return stage == states::States::Marched || stage == states::States::Taken; };
        Campaign silent = c, yes = c, later = c, no = c, told = c;
        check(sign(yes, m.id, 0) && sign(later, m.id, 1) && sign(no, m.id, 2) && !sign(no, "act:rhineland:0", 2), "signed", 1);
        check(on(yes, "act:rhineland").id.empty() && on(later, "act:rhineland").id.empty() && on(no, "act:rhineland").id.empty(), "and off the desk", 1);
        const int wait = m.due - c.hour + 24;
        for (Campaign* x : {&silent, &yes, &later, &no}) until(*x, [] { return false; }, wait / 24 + 1);
        check(marched(silent) && marched(yes) && !marched(later) && !marched(no), "without an answer and with a yes it is done on its day, with the others not", 1);
        afterwards = [told, m, wait]() mutable {                // one switch for the whole program: when nobody else is at it
            auto until = [](Campaign& c, int days) { for (int h = 0; h < days * 24; ++h) c.step(); };
            const auto stage = [&] { return told.cabinets.states.crisis(told.cabinets.data->question("rhineland")).stage; };
            Campaign::playerDecides = false;
            bool gone = true;
            for (auto& x : memos(told)) if (x.id.starts_with("act:rhineland")) gone = x.answers.empty();
            check(gone && !sign(told, m.id, 2), "the switch: he is told and not asked", 1);
            told.answer(told.cabinets.data->row("rhineland"), states::Reply::No), until(told, wait / 24 + 1);
            Campaign::playerDecides = true;
            check(stage() == states::States::Marched || stage() == states::States::Taken, "and it is done whatever he says", 1);
        };
        // The others: a call-up makes divisions that are only lists in peace, and they go home again.
        const auto count = [](const Campaign& x, uint8_t n) { int k = 0; for (auto& u : x.units) k += u.nation == n && !u.gone_(); return k; };
        Campaign up = peace;
        const int was = count(up, fr), could = up.view().side[up.cabinets.power[fr]].day30;
        up.callUp(fr, 9);
        check(count(up, fr) > was + 25 && std::abs(up.view().side[up.cabinets.power[fr]].day30 - could) < could / 5, "France called up has more divisions than in peace, as was reckoned", count(up, fr));
        until(up, [] { return false; }, 40);
        int ready = 0;
        for (auto& u : up.units) ready += u.nation == fr && !u.gone_() && u.state == State::Ready && u.men == u.start;
        check(ready > was + 25, "and forty days later they are there", ready);
        Campaign again = up;
        check(again.load(up.save()) && again.hash() == up.hash(), "saved with them", 1);
        up.standDown(fr), until(up, [] { return false; }, 60);
        check(count(up, fr) <= was + 2, "sent home they are lists again", count(up, fr));
        up.callUp(fr, 9);
        check(count(up, fr) > was + 25, "and can be called again", count(up, fr));
        // Who grows by himself does so out of causes: years on there are more of them, and no id twice.
        until(silent, [] { return false; }, 900);
        std::map<std::string, int> seen;
        int twice = 0;
        for (auto& u : silent.units) if (!u.gone_()) twice += seen[u.id]++ == 1;
        check(count(silent, su) > count(peace, su) && count(silent, pl) > count(peace, pl) && !twice, "Soviet and Polish divisions after two and a half years, none twice", count(silent, su));
    });
    // Side by side: each has a war of its own.
    std::vector<std::string> pages(parts.size());
    std::atomic<size_t> next{0};
    std::vector<std::thread> crew;
    for (int t = 0; t < 5; ++t) crew.emplace_back([&] { for (size_t k; (k = next++) < parts.size();) page = &pages[k], parts[k](), page = nullptr, fprintf(stderr, "part %zu\n%s", k + 1, pages[k].c_str()); });
    for (auto& t : crew) t.join();
    if (afterwards) afterwards();
    printf("%d failures\n", failures.load());
    return failures != 0;
}
