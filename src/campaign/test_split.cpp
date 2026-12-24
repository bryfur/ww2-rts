// A country at war with itself (split.cpp, levy.cpp, docs/civil-war.md): it splits, both halves have what the tables say, others are neutral, the war is the same out of a file, one is left at the
// end under the old number; and a country without a table splits by the rule. Some seconds. Needs the map: WW2_DATA.
//   out/test_split                              the test
//   out/test_split walk 1936-07-18 60 [seed]    the war of Spain from that day, so many days, a line a week. SPLIT_SAVE=file, SPLIT_LOAD=file: in pieces. MONTH: the books of a month by army; GONE: how each formation ended; HELP: when others began
//                                               to help; PAPER, with SPLIT_PLAYER=state or other: what lies on the desk of whoever leads that half
#include "campaign.hpp"
#include "map/world.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "chancellery.hpp"
#include <map>
#include <set>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const char* what, double got = 0) { printf("%s  %-96s %.0f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
struct Of { int squares = 0, units = 0, men = 0, guns = 0, big = 0, planes = 0, ships = 0; };
Of of(const Campaign& c, uint8_t n) {
    Of o;
    for (int q : c.ground->landCells) o.squares += c.owner[size_t(q)] == n && !(c.ground->south() && c.ground->desert[size_t(q)]);
    for (auto& u : c.units) if (u.nation == n && !u.gone_()) ++o.units, o.men += u.men, o.guns += u.guns, o.big += c.types[size_t(u.type)].men >= 7000;
    for (auto& w : c.wings) if (w.nation == n) o.planes += w.planes;
    for (auto& s : c.sea.ships) o.ships += s.nation == n && !s.gone() && s.state != navy::State::Building && s.state != navy::State::Refit;
    return o;
}
uint8_t id(const Campaign& c, const std::string& name) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
std::string holds(const Campaign& c, const std::string& town) { for (auto& t : c.ground->cities) if (t.name == town) return c.nations[c.owner[size_t(t.cell)]].name; return "?"; }
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    const auto began = std::chrono::steady_clock::now();
    auto seconds = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count(); };
    if (!ground || !readStart(findFiles(argv[0]), world, ground, start, error, notes, "1936-01-01")) return printf("FAIL  %s\n", error.c_str()), 1;
    for (auto& n : notes) if (n.find("split") != std::string::npos || n.find("no governments") != std::string::npos) return printf("FAIL  %s\n", n.c_str()), 1;
    if (argc > 3 && std::string(argv[1]) == "walk") {
        Campaign c = start;
        int day = 0;
        calendar::read(argv[2], day);
        if (argc > 4) c.seed = uint64_t(std::atoi(argv[4]));
        c.riseOn = day;
        if (const char* f = std::getenv("SPLIT_LOAD")) { std::ifstream in(f, std::ios::binary); std::vector<uint8_t> b((std::istreambuf_iterator<char>(in)), {}); if (!c.load(b)) return printf("cannot load %s\n", f), 1; }
        else c.hour = c.start = (day - 1) * 24;                 // peace before that day is of no matter here: nobody has moved
        const int until = c.hour / 24 + std::atoi(argv[3]);
        const char* towns[] = {"Madrid", "Barcelona", "València", "Bilbao", "Málaga", "Sevilla", "Zaragoza", "Badajoz", "Toledo", "Oviedo", "San Sebastián", "Teruel", "Santander", "Gijón"};
        size_t heard = c.events.size();
        // The books of the month, by army: what each lost, which of its formations are no more. Said on the first of the next.
        struct Month { int64_t lost = 0; int gone = 0, guns = 0; int64_t men = 0; };
        std::map<std::pair<int, std::string>, Month> month;
        struct Was { int32_t toll = 0, guns = 0, men = 0; int cut = 0, supply = 0, cohesion = 0, dug = 0, cell = -1; Mission mission = Mission::Hold; };
        std::vector<Was> then;                                  // of each unit, yesterday
        auto as = [](const Unit& u) { return Was{u.toll, u.guns, u.men, u.cut, u.supply, u.cohesion, u.dug, u.cell, u.mission}; };
        for (auto& u : c.units) then.push_back(as(u));
        int64_t was[2][4] = {};                                 // dead, taken, guns, aircraft on the first of the month
        auto sum = [&](int k, int64_t (&v)[4]) { const Split& s = c.splits[0]; const Of o = of(c, s.half[k]); const Nation& n = c.nations[s.half[k]]; v[0] = n.dead, v[1] = n.prisoners, v[2] = o.guns + s.chest[k].guns, v[3] = o.planes; };
        if (!c.splits.empty()) for (int k : {0, 1}) sum(k, was[k]);
        // Whose papers lie on the desk of whoever leads this half, and how often his armies ask: SPLIT_PLAYER=state or other. Nobody answers.
        std::set<std::string> laid;
        const char* const plays = std::getenv("SPLIT_PLAYER");
        if (plays && !c.splits.empty()) c.player = c.splits[0].half[plays[0] == 'o'], c.cabinets.states.player = c.cabinets.power[c.player], c.splits[0].asked = 1, Campaign::playerDecides = true;
        while (c.hour / 24 < until && seconds() < 115) {
            c.step();
            if (plays && !c.splits.empty() && c.hour % 24 == 12) for (auto& m : memos(c)) if (laid.insert(m.id).second) printf("  PAPER %s: %s (%zu answers) [%s]\n", dateOf(c.hour / 24).c_str(), m.title.c_str(), m.answers.size(), m.id.c_str());
            if (!c.splits.empty() && c.hour % 24 == 0) {
                const Split& s = c.splits[0];
                then.resize(c.units.size());
                for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; true) {
                    const int side = s.side(u.nation);
                    if (side >= 0) {
                        Month& m = month[{side, u.hq >= 0 ? c.hqs[size_t(u.hq)].name : "-"}];
                        m.lost += u.toll >= then[i].toll ? u.toll - then[i].toll : u.toll;
                        if (u.gone_() && u.state != State::Disbanded && c.hour - u.endHour <= 24 && c.hour > u.endHour) {
                            const Was& w = then[i];
                            ++m.gone, m.guns += w.guns, m.men += u.start;
                            printf("  GONE %s %s %s: %d of %d men, cut %d h, supply %d, cohesion %d, dug %d, %s, at %s, land by right %s\n", dateOf(c.hour / 24).c_str(), side ? "other" : "state", u.name.c_str(), w.men, u.start, w.cut, w.supply, w.cohesion, w.dug, w.mission == Mission::Attack ? "attack" : w.mission == Mission::Hold ? "hold" : "other", w.cell >= 0 ? c.place(w.cell).c_str() : "-", w.cell >= 0 && c.law[size_t(w.cell)] == u.nation ? "own" : "the other's");
                        }
                    }
                    then[i] = as(u);
                }
                if (calendar::dateOf(c.hour / 24).day == 1 && s.runs()) for (int k : {0, 1}) {
                    int64_t now[4];
                    sum(k, now);
                    printf("  MONTH to %s, %s: dead and hurt %lld, taken %lld, guns %+lld to %lld, aircraft %+lld to %lld;", dateOf(c.hour / 24).c_str(), k ? "other" : "state", (long long)(now[0] - was[k][0]), (long long)(now[1] - was[k][1]), (long long)(now[2] - was[k][2]), (long long)now[2], (long long)(now[3] - was[k][3]), (long long)now[3]);
                    for (auto& [who, m] : month) if (who.first == k && (m.lost > 200 || m.gone)) printf(" %s %lld lost, %d gone (%d guns);", who.second.c_str(), (long long)m.lost, m.gone, m.guns);
                    printf("\n");
                    for (int j = 0; j < 4; ++j) was[k][j] = now[j];
                }
                if (calendar::dateOf(c.hour / 24).day == 1) month.clear();
            }
            for (; heard < c.events.size(); ++heard) if (auto& e = c.events[heard]; !c.splits.empty() && c.splits[0].side(e.nation) >= 0 && (e.weight >= (std::getenv("SPLIT_ALL") ? 0 : 2) || e.what == Event::TownFalls)) printf("    %s %02d h  %s: %s\n", dateOf(c.hour / 24).c_str(), c.hour % 24, c.nations[e.nation].name.c_str(), e.text.c_str());
            if (c.hour % 24 || c.splits.empty() || ((c.hour / 24 - c.splits[0].since) % 7 && c.hour / 24 != until)) continue;
            const Split& s = c.splits[0];
            printf("%s (%.0f s)", dateOf(c.hour / 24).c_str(), seconds());
            for (int k : {0, 1}) { const Of o = of(c, s.half[k]); const Nation& n = c.nations[s.half[k]]; printf(" | %s: %d squares, %d units (%d big), %d men, %d guns, %d aircraft, %d ships, lost %d+%d, depot %d/%d", k ? "other" : "state", o.squares, o.units, o.big, o.men, o.guns, o.planes, o.ships, n.dead, n.prisoners, s.chest[k].men, s.chest[k].guns); }
            printf("\n    ");
            for (int k : {0, 1}) for (auto& l : c.inStore(s.half[k])) printf("%s ", l.c_str());
            printf("\n    ");
            for (auto* t : towns) printf("%s %c  ", t, holds(c, t)[0]);
            printf("\n");
        }
        if (const Schism* r = c.splits.empty() ? nullptr : c.rowOf(c.splits[0])) {        // when others began to help, and what of it has come
            std::set<std::string> said;
            for (auto& x : r->aid) said.insert(x.act);
            for (auto& x : r->stream) { said.insert(x.act); if (!x.unless.empty()) said.insert(x.unless); }
            printf("  HELP");
            for (auto& act : said) { const int row = c.cabinets.data->row(act), d = row < 0 ? -1 : c.cabinets.states.doneOn(row); printf(" %s %s;", act.c_str(), d < 0 ? "-" : dateOf(d).c_str()); }
            int here[2] = {}, all[2] = {};
            for (size_t i = 0; i < r->aid.size(); ++i) ++all[r->aid[i].side], here[r->aid[i].side] += i < c.splits[0].aided.size() && c.splits[0].aided[i] != -1;
            printf(" units come: state %d of %d, other %d of %d\n", here[0], all[0], here[1], all[1]);
        }
        if (std::getenv("SPLIT_UNITS") && !c.splits.empty()) for (auto& u : c.units) if (c.splits[0].side(u.nation) >= 0 && !u.id.empty() && u.id.starts_with("split:") && (!u.gone_() || std::getenv("SPLIT_GONE"))) {
            static const char* const states_[] = {"mobilising", "ready", "withdrawing", "routed", "away", "train", "ship", "destroyed", "captured", "interned", "disbanded"}, *const missions[] = {"stand", "hold", "attack", "reserve", "withdraw", "refuge"};
            const Hq& q = c.hqs[size_t(std::max<int>(0, u.hq))];
            printf("  %d %-36s %-24s %6d men %3d guns  coh %4d sup %4d ammo %4d cut %3d  %-10s %-8s to %-24s | %s, stance %d plan %d objective %s\n", c.splits[0].side(u.nation), u.name.c_str(), c.place(u.gone_() ? u.endCell : u.cell).c_str(), u.men, u.guns, u.cohesion, u.supply, u.ammo, u.cut, states_[int(u.state)], missions[int(u.mission)], c.place(u.target).c_str(), q.name.c_str(), int(q.stance), int(q.plan), c.place(q.objective).c_str());
        }
        if (const char* f = std::getenv("SPLIT_SAVE")) { auto b = c.save(); std::ofstream(f, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), long(b.size())); }
        if (const char* f = std::getenv("SPLIT_MAP"); f && !c.splits.empty()) {      // a picture for us: P6, one pixel a square, enlarged
            const Ground& g = *c.ground;
            int x0 = g.w, x1 = 0, y0 = g.h, y1 = 0;
            const uint8_t a = c.splits[0].half[0], b = c.splits[0].half[1];
            for (int q : g.landCells) if ((c.law[size_t(q)] == a || c.law[size_t(q)] == b) && !(g.south() && g.desert[size_t(q)])) x0 = std::min(x0, g.x(q)), x1 = std::max(x1, g.x(q)), y0 = std::min(y0, g.y(q)), y1 = std::max(y1, g.y(q));
            x0 = std::max(0, x0 - 4), y0 = std::max(0, y0 - 4), x1 = std::min(g.w - 1, x1 + 4), y1 = std::min(g.h - 1, y1 + 4);
            const int z = 6, w = (x1 - x0 + 1) * z, h = (y1 - y0 + 1) * z;
            std::vector<uint8_t> px(size_t(w * h * 3));
            std::vector<uint8_t> men(g.size());
            for (auto& u : c.units) if (!u.gone_() && u.inField() && (u.nation == a || u.nation == b)) men[size_t(u.cell)] = u.nation == a ? 1 : 2;
            for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
                const int q = (y1 - y / z) * g.w + x0 + x / z;
                const uint8_t o = c.owner[size_t(q)];
                uint32_t v = !g.land[size_t(q)] ? 0xa8c4d8 : o == a ? 0xd98c8c : o == b ? 0xd8c070 : 0xd8d4c8;
                if (men[size_t(q)] && x % z > 0 && x % z < 5 && y % z > 0 && y % z < 5) v = men[size_t(q)] == 1 ? 0x8a1010 : 0x4a3a10;
                for (auto& t : g.cities) if (t.cell == q && t.people >= 100 && x % z >= 2 && x % z <= 3 && y % z >= 2 && y % z <= 3) v = 0;
                auto* p = &px[size_t((y * w + x) * 3)];
                p[0] = uint8_t(v >> 16), p[1] = uint8_t(v >> 8), p[2] = uint8_t(v);
            }
            std::ofstream out(f, std::ios::binary);
            out << "P6\n" << w << " " << h << "\n255\n", out.write(reinterpret_cast<const char*>(px.data()), long(px.size()));
        }
        return 0;
    }
    // ---- Spain splits on the second day
    Campaign c = start;
    c.riseOn = c.start / 24 + 1;
    while (c.hour < c.start + 32) c.step();
    check(c.splits.size() == 1 && c.splits[0].runs(), "the state has split", double(c.splits.size()));
    if (c.splits.empty()) return 1;
    const uint8_t a = id(c, "Spain"), b = c.splits[0].half[1];
    check(a && a == c.splits[0].half[0] && b && c.nations[b].name == "Nationalist Spain" && b != a, "one keeps the name, the other has a number of its own", b);
    check(c.enemies(a, b) && c.nations[a].foes == Nations{b} && c.nations[b].foes == Nations{a}, "they are at war with each other and with nobody else");
    const Of A = of(c, a), B = of(c, b);
    check(A.squares * 100 > (A.squares + B.squares) * 40 && A.squares * 100 < (A.squares + B.squares) * 62, "per cent of the land with the government", 100.0 * A.squares / (A.squares + B.squares));
    check(A.men > 85000 && A.men < 140000, "men of the government", A.men), check(B.men > 95000 && B.men < 160000, "men of the rising", B.men);
    check(A.ships >= B.ships * 4, "ships of the government", A.ships);
    int turned = 0;
    for (auto [t, who] : std::map<std::string, uint8_t>{{"Madrid", a}, {"Barcelona", a}, {"València", a}, {"Bilbao", a}, {"Málaga", a}, {"Sevilla", b}, {"Zaragoza", b}, {"Burgos", b}, {"Valladolid", b}, {"Pamplona", b}, {"Granada", b}, {"Cádiz", b}}) if (const std::string h = holds(c, t); h != "?" && h != c.nations[who].name) ++turned, printf("      %s is held by %s\n", t.c_str(), h.c_str());
    check(turned <= 3, "of twelve towns so many went the other way: those that hung on hours", turned);
    int stray = 0;
    for (auto& u : c.units) if (!u.gone_() && (u.nation == a || u.nation == b) && u.inField() && c.owner[size_t(u.cell)] != u.nation) ++stray;
    check(!stray, "nobody stands on the other's land", stray);
    // Out of a file, and three days on.
    const auto bytes = c.save();
    Campaign d = start;
    const bool there = d.load(bytes);
    check(there && d.hash() == c.hash(), "opened from a file it is the same");
    if (const auto again = d.save(); there && again != bytes) { size_t k = 0; while (k < again.size() && k < bytes.size() && again[k] == bytes[k]) ++k; printf("      %zu and %zu bytes, apart from byte %zu on: %d and %d\n", bytes.size(), again.size(), k, bytes[k], again[k]); }
    for (int h = 0, apart = -1; h < 72; ++h) {
        c.step(); if (there) d.step();
        if (there && apart < 0 && d.hash() != c.hash()) {       // where they part, for whoever has to look for it
            apart = h;
            printf("      apart after %d hours", h + 1);
            for (size_t i = 0; i < c.units.size() && i < d.units.size(); ++i) if (const Unit &x = c.units[i], &y = d.units[i]; x.men != y.men || x.cell != y.cell || x.target != y.target || x.nextTarget != y.nextTarget || x.cohesion != y.cohesion || x.supply != y.supply || x.theatre != y.theatre || x.hq != y.hq) { printf(": %s, men %d %d, cell %d %d, target %d %d, next %d %d, cohesion %d %d, supply %d %d, theatre %d %d", x.name.c_str(), x.men, y.men, x.cell, y.cell, x.target, y.target, x.nextTarget, y.nextTarget, x.cohesion, y.cohesion, x.supply, y.supply, x.theatre, y.theatre); break; }
            for (size_t i = 0; i < c.officers.size() && i < d.officers.size(); ++i) if (const Officer &x = c.officers[i], &y = d.officers[i]; x.state != y.state || x.hq != y.hq || x.unit != y.unit || x.other != y.other || x.nation != y.nation || x.since != y.since || x.past.size() != y.past.size()) printf(": %s, state %d %d, staff %d %d, unit %d %d, other %d %d, nation %d %d, since %d %d", c.roll->men[i].id.c_str(), int(x.state), int(y.state), x.hq, y.hq, x.unit, y.unit, x.other, y.other, x.nation, y.nation, x.since, y.since);
            const auto p = c.save(), q = d.save();
            if (const char* f = std::getenv("SPLIT_SAVE")) for (auto* b : {&p, &q}) std::ofstream(std::string(f) + (b == &p ? ".1" : ".2"), std::ios::binary).write(reinterpret_cast<const char*>(b->data()), long(b->size()));
            size_t k = 0;
            while (k < p.size() && k < q.size() && p[k] == q[k]) ++k;
            printf("; %zu and %zu bytes, from byte %zu on\n", p.size(), q.size(), k);
        }
    }
    check(there && d.hash() == c.hash(), "and three days later still");
    // A file from before anybody split opens onto a war in which somebody has.
    const auto early = start.save();
    Campaign e = c;
    check(e.load(early) && e.splits.empty() && e.hash() == start.hash() && e.cabinets.data->powers.size() == start.cabinets.data->powers.size(), "a file of before opens onto it, and nobody has split");
    // A program whose tables have three powers more opens the same war, and it goes on as it would have. The three stand behind those of today, beyond the chart, and do nothing yet.
    {
        Campaign wide = start;
        auto more = std::make_shared<states::Data>(*start.cabinets.data);
        for (int i = 0; i < 3; ++i) {
            const uint8_t n = uint8_t(kNations - 1 - i);
            states::Power p;
            p.id = "NEW" + std::to_string(i), p.name = "New state " + std::to_string(i), p.will = 60;
            wide.nations[n].name = p.name, wide.cabinets.nation.push_back(n), wide.cabinets.power[n] = int8_t(more->add(p));
        }
        wide.cabinets.data = more, wide.cabinets.plain = nullptr, wide.cabinets.gives.resize(more->questions.size());
        Campaign was = start;
        was.load(bytes);
        const bool opens = wide.load(bytes);
        const auto &S = was.cabinets, &W = wide.cabinets;
        const int p = was.splits[0].power;
        check(opens && wide.splits.size() == 1 && wide.splits[0].power == p && W.nation[size_t(p)] == b && W.power[b] == p && W.data->powers[size_t(p)].id == S.data->powers[size_t(p)].id && W.data->own() == S.data->own() + 3, "with three powers more in its tables a program opens it: the place of the new state", p);
        if (opens) {
            auto alike = [&] {
                int apart = 0;
                for (int x = 0; x < int(S.data->powers.size()); ++x) if (S.nation[size_t(x)]) {
                    for (int y = 0; y < int(S.data->powers.size()); ++y) if (S.nation[size_t(y)]) apart += S.states.alarm(x, y) != W.states.alarm(x, y) || S.states.pledged(x, y, -1) != W.states.pledged(x, y, -1);
                    apart += S.states.view().side[x].foes != W.states.view().side[x].foes || S.states.view().side[x].beaten != W.states.view().side[x].beaten || S.states.crisis(S.data->on(x)).stage != W.states.crisis(W.data->on(x)).stage;
                }
                for (size_t i = 0; i < was.units.size() || i < wide.units.size(); ++i) apart += i >= was.units.size() || i >= wide.units.size() || was.units[i].cell != wide.units[i].cell || was.units[i].men != wide.units[i].men || was.units[i].nation != wide.units[i].nation || was.units[i].cohesion != wide.units[i].cohesion;
                return apart + (was.owner != wide.owner);
            };
            check(!alike(), "its governments, its troops and its land are the same", alike());
            for (int h = 0; h < 72; ++h) was.step(), wide.step();
            check(!alike(), "and three days later still", alike());
            const auto again = wide.save();
            Campaign third = wide;
            check(third.load(again) && third.hash() == wide.hash(), "what that program writes it opens again");
        }
    }
    // The rising wins: the old number, the old name, one country, nobody at war; and nothing of what the old state had signed.
    Campaign w = c;
    w.unite(0, true);
    check(!w.splits[0].runs() && w.nations[a].name == "Spain" && !w.nations[a].foes && !w.nations[a].fallen && w.cabinets.power[b] < 0 && w.cabinets.states.replaced(w.cabinets.power[a]) >= 0, "one is left, under the old number, with another government");
    int left = 0;
    for (int q : ground->landCells) left += w.owner[size_t(q)] == b || w.law[size_t(q)] == b;
    for (auto& u : w.units) left += u.nation == b && !u.gone_();
    check(!left && of(w, a).men > 90000, "all land and the victor's army are its own", left);
    for (int h = 0; h < 48; ++h) w.step();
    Campaign x = start;
    check(x.load(w.save()) && x.hash() == w.hash(), "and it goes on, and opens from a file");
    // The government wins.
    w = c, w.unite(0, false);
    for (int h = 0; h < 24; ++h) w.step();
    check(!w.nations[a].fallen && w.cabinets.states.replaced(w.cabinets.power[a]) < 0 && of(w, b).units == 0, "the government wins: the same government");
    // A country of no table splits by the rule.
    Campaign r = start;
    const uint8_t hu = id(r, "Poland");
    std::string why;
    const int k = r.split(hu, nullptr, "", &why);
    check(k >= 0, why.empty() ? "a country without a table splits by the rule" : why.c_str());
    if (k >= 0) {
        const uint8_t o = r.splits[size_t(k)].half[1];
        const Of P = of(r, hu), Q = of(r, o);
        printf("      %s: %d squares, %d units, %d men; %s: %d, %d, %d\n", r.nations[hu].name.c_str(), P.squares, P.units, P.men, r.nations[o].name.c_str(), Q.squares, Q.units, Q.men);
        check(P.units > 5 && Q.units > 5 && P.squares > 100 && Q.squares > 100, "both halves have land and an army");
        for (int h = 0; h < 72; ++h) r.step();
        Campaign z = start;
        check(z.load(r.save()) && z.hash() == r.hash(), "its war goes on and opens from a file");
    }
    // The government that a step of a path has overthrown does not give in (docs/civil-war.md): the row of the officers' coup, on the army of 1936, with a war of the old state in it.
    for (auto& row : *start.schisms) if (row.regime) {
        Campaign q = start;
        const uint8_t de = id(q, row.country), fr = id(q, "France");
        q.nations[de].foes.add(fr), q.nations[fr].foes.add(de), q.nations[de].warSince = q.nations[fr].warSince = q.hour;
        const int at = q.split(de, &row, row.text, &why);
        check(at >= 0, at >= 0 ? "the overthrown government fights on: its part of the divisions, per cent" : why.c_str(), at < 0 ? 0 : 100.0 * of(q, q.splits[0].half[1]).units / std::max(1, of(q, q.splits[0].half[1]).units + of(q, de).units));
        if (at < 0) continue;
        const uint8_t o = q.splits[0].half[1];
        const Of P = of(q, de), Q = of(q, o);
        printf("      %s: %d squares, %d units, %d men; %s: %d, %d, %d, seat %s\n", q.nations[de].name.c_str(), P.squares, P.units, P.men, q.nations[o].name.c_str(), Q.squares, Q.units, Q.men, q.city(o).c_str());
        check(P.units > Q.units && Q.units > 3 && P.squares > 200 && Q.squares > 100, "both have land and an army, and the new one the larger");
        check(q.enemies(de, o) && q.enemies(fr, o) && q.enemies(fr, de), "whoever was at war with the state is at war with both");
        check(!q.choice(), "nobody is asked whether he will lead it");
        for (int h = 0; h < 72; ++h) q.step();
        Campaign z = start;
        check(z.load(q.save()) && z.hash() == q.hash() && z.cabinets.data->rifts[0].regime, "it opens from a file");
    }
    printf("%.0f seconds, %d failures\n", seconds(), failures);
    return failures != 0;
}
