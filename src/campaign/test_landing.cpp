// Landings on the map (landing.cpp): one situation at a time, set up on a date and run for some days, and at every hour each man who has sailed is ashore, drowned, fallen, taken or back.
//   test_landing sketch PLACE NATION [N]          what a staff lays out
//   test_landing island|beach|storm|away|save [SEED [PLACE [N]]]
//   test_landing north|shores [SEED]              what the staffs of the computer do
//   test_landing norway [SEED]                    and what becomes of the country, from where north has left it
// Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include "savefile.hpp"
#include "shores.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-110s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const std::string& name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
int town(const Campaign& c, const std::string& name) { double lon, lat, x, y; if (std::sscanf(name.c_str(), "%lf:%lf", &lon, &lat) == 2) return map::project(lon, lat, x, y), c.ground->cellAt(x, y); for (auto& t : c.ground->cities) if (t.name == name || english(t.name) == name) return t.cell; return -1; }
// So many of its best divisions that stand nowhere near an enemy.
std::vector<int> divisions(const Campaign& c, uint8_t n, int many) {
    std::vector<std::pair<int, int>> all;
    for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == n && u.state == State::Ready && c.big(u) && !c.types[size_t(u.type)].local && c.types[size_t(u.type)].kind != Type::Fortress && c.types[size_t(u.type)].kind != Type::Panzer && !c.hostileNear(u.cell, n) && c.seat(n) >= 0 && c.ground->byLand(u.cell, c.seat(n))) all.push_back({-u.experience, int(i)});
    std::sort(all.begin(), all.end());
    std::vector<int> out;
    for (auto& [v, i] : all) if (int(out.size()) < many) out.push_back(i);
    return out;
}
void tell(const Campaign& c, const Campaign::Sketch& s) {
    if (!s.ok) { printf("      no: %s\n", s.no.c_str()); return; }
    if (s.away) { printf("      away from %s: %d men, %d a day, home by %s, the line holds %d days, %d stay; %d guns %d tanks; sky %d to %d\n", c.place(s.place).c_str(), s.men, s.perDay, dateOf(s.hour / 24).c_str(), s.stays, s.leaves, s.guns, s.tanks, s.skyOurs, s.skyTheirs); return; }
    printf("      %s, %s, harbour %s (%d); %s %02d:00 (before %s, after %s) after %d days; moon %.0f %%, tide %.1f m\n", c.place(s.place).c_str(), shores::words(shores::Kind(s.kind)), s.port >= 0 ? c.place(s.port).c_str() : "none", s.portSize, dateOf(s.hour / 24).c_str(), s.hour % 24, s.sooner < 0 ? "-" : dateOf(s.sooner / 24).c_str(), s.later < 0 ? "-" : dateOf(s.later / 24).c_str(), s.days, 100 * s.moon, s.tide);
    printf("      %zu divisions first, %zu follow, %zu by air; %d ships, %d hours at sea; craft for %d, first wave %d, %d ashore in a day\n", s.units.size(), s.follow.size(), s.fly.size(), s.ships, s.atSea, s.craft, s.wave, s.ashoreDay);
    for (size_t k = 0; k < s.from.size() && k < 6; ++k) if (s.from[k] >= 0) printf("      %s sails from %s\n", c.units[size_t(s.units[k])].name.c_str(), c.sea.book->ports[size_t(s.from[k])].name.c_str());
    printf("      there: %d divisions (%d men), %d more within three days, works %d; sea %.0f to %.0f, sky %d to %d; lost on the way %d and %d in 1,000\n", s.divisions, s.men, s.coming, s.works, s.seaOurs, s.seaTheirs, s.skyOurs, s.skyTheirs, s.risk, s.lost);
    printf("      second week: needs %d t, beaches %d, harbour %d, feeds %d; ashore %d %%, stays %d %%\n", s.needs, s.beachBrings, s.portBrings, s.feeds, s.chance, s.stays);
    const auto& q = s.sum;
    printf("      sum %d: worth %d chance %d (%d to %d, then %d to %d) ships %d sea %d sky %d food %d surprise %d price %d\n", q.all() / 10, q.aim / 10, q.chance / 10, s.coast.ours, s.coast.theirs, s.coast.oursLater, s.coast.theirsLater, q.ships / 10, q.sea / 10, q.sky / 10, q.food / 10, q.surprise / 10, q.price / 10);
}
// War with somebody who takes up arms, whatever his government would do.
void attack(Campaign& c, uint8_t by, uint8_t on) { c.player = on, c.declare(by, on), c.step(), c.player = 0; for (int h = 1; h < 24; ++h) c.step(); }
size_t heard = 0;
void news(const Campaign& c) { for (; heard < c.events.size(); ++heard) if (const auto& e = c.events[heard]; e.what == Event::Shore || (e.what == Event::Sea && e.text.find("sunk") != std::string::npos && e.squadron < 0 && e.weight > 1)) printf("      %s %02d:00  %d  %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.weight, e.text.c_str()); }
// Everybody who set out for it is somewhere.
int adrift(const Campaign& c, const Landing& l) {
    int off = 0;
    for (auto& p : l.parts) if (p.men > 0 && !c.units[size_t(p.unit)].gone_() && p.is != Landing::Part::OnLand) if (const Unit& u = c.units[size_t(p.unit)]; true) {
        const navy::Voyage* v = c.sea.voyage(p.unit);
        const int now = u.men + p.fallen + p.drowned + p.taken + (l.away && p.is == Landing::Part::Waits ? p.ashore : 0);
        if (std::abs(now - p.men) > p.men / 8 + 200 && !v) off += std::abs(now - p.men);
    }
    return off;
}
void state(const Campaign& c, const Landing& l) {
    static const char* const phases[] = {"gathers", "sails", "storms", "ashore", "over"};
    int on = 0, men = 0;
    for (auto& p : l.parts) if (p.is == Landing::Part::OnLand && !c.units[size_t(p.unit)].gone_()) ++on, men += c.units[size_t(p.unit)].men;
    printf("      %s  %-8s %d divisions on land, %d men; fallen %d drowned %d taken %d; %d of %d t; harbour %s\n", dateOf(c.hour / 24).c_str(), phases[l.phase], on, men, l.sum(&Landing::Part::fallen), l.sum(&Landing::Part::drowned), l.sum(&Landing::Part::taken), l.brings, l.needs, l.portAt >= 0 ? "ours" : "not ours");
}
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    const std::string what = argc > 1 ? argv[1] : "island";
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", what == "scene" && argc > 6 ? argv[6] : "")) return printf("FAIL  %s\n", error.c_str()), 1;
    c.player = 0, c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    if (what != "sketch" && argc > 2) c.seed = std::strtoull(argv[2], nullptr, 10);
    const uint8_t gb = id(c, "United Kingdom"), it = id(c, "Italy"), de = id(c, "Germany");
    auto run = [&](Campaign& w, int days) { for (int h = 0; h < 24 * days; ++h) w.step(); };
    // The first weeks are the same each time: kept in a file beside the programs, and made anew when it does not fit.
    auto weeks = [&](int days) {                              // of the seed
        const std::string file = "out/landing-" + std::to_string(days) + "-" + std::to_string(c.seed) + ".kept";
        if (std::ifstream f(file, std::ios::binary); f) if (c.load(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {})) && !std::getenv("AFRESH")) return;
        run(c, days);
        const auto b = c.save();
        std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), long(b.size()));
    };
    if (what == "sketch") {
        const uint8_t n = id(c, argc > 3 ? argv[3] : "United Kingdom");
        const int cell = town(c, argc > 2 ? argv[2] : "Catania"), many = argc > 4 ? std::atoi(argv[4]) : 3;
        weeks(3);
        if (cell < 0) return printf("no such town\n"), 1;
        if (!c.enemies(n, c.owner[size_t(cell)])) attack(c, n, c.owner[size_t(cell)]);
        tell(c, c.considerLanding(n, divisions(c, n, many), cell));
        return 0;
    }
    if (what == "scene") {
        // Out of a saved war of the game: the player's divisions land; written as saves at sea, on the first morning, and two days later, for pictures. test_landing scene FILE OUT PLACE N COUNTRY
        savefile::File f;
        std::string why;
        if (argc < 5 || !savefile::read(argv[2], f, why) || !f.find("theatre") || !c.load(f.find("theatre")->bytes)) return printf("FAIL  %s\n", why.c_str()), 1;
        const auto all = divisions(c, c.player, argc > 5 ? std::atoi(argv[5]) : 2);
        const auto s = c.considerLanding(c.player, all, town(c, argv[4]));
        tell(c, s);
        const int k = c.orderLanding(s);
        if (k < 0) return 1;
        for (Landing& l : c.landings) l.hour = c.hour + s.atSea + 60;
        int kept = 0;
        for (int h = 0; h < 24 * 14 && kept < 3; ++h) {
            c.step();
            const Landing& l = *c.landing(k);
            const bool now = kept == 0 ? l.phase == Landing::Sails && c.hour >= l.hour - s.atSea / 3 : kept == 1 ? l.phase == Landing::Storms && c.hour >= l.begun + 3 : l.phase == Landing::Ashore && c.hour >= l.begun + 50;
            if (!now) continue;
            for (auto& p : f.parts) if (p.name == "theatre") p.bytes = c.save(); else if (p.name == "clock") { const auto at = uint32_t((c.hour - 1) * 3600 + 60); for (int b = 0; b < 4; ++b) p.bytes[size_t(b)] = uint8_t(at >> 8 * b); }
            f.head.minutes = int64_t(c.hour) * 60, f.head.written += 60;
            const std::string to = std::string(argv[3]) + "/" + "sea" + std::to_string(++kept) + ".war";
            printf("      %s %s\n", to.c_str(), savefile::write(to, f, why) ? "written" : why.c_str()), state(c, l);
        }
        news(c);
        return 0;
    }
    if (what == "north" || what == "shores" || what == "norway") {
        // Seven weeks from the first shot, and then the armies of October on another day, as test_supreme has it. north: spring of 1940, and Germany's government left to itself: does it go to Norway, and how?
        // shores: France has fallen; every staff lays out the best shore of its enemies'.
        const std::string kept = "out/landing-norway-" + std::to_string(c.seed) + ".kept";         // norway: from the morning of the landing on, as `north` has left it
        bool told = false;                                      // nothing has been left, or by an older state of the code: this test lays the landings out itself, and leaves that morning for the next run
        if (what == "norway") { std::ifstream f(kept, std::ios::binary); Campaign t = c; told = !f || !t.load(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {})); if (!told) c = t; }
        if (what != "norway" || told) weeks(46);
        Campaign w = c;
        const uint8_t fr = id(c, "France"), no_ = id(c, "Norway");
        if (what != "norway" || told) w.hour = calendar::dayOf(1940, what == "shores" ? 7 : 3, 1) * 24 + 1;
        for (auto& u : w.units) if (u.state != State::Mobilising) u.ready = std::min(u.ready, w.hour);
        if (what == "shores") w.stops(fr, true, true, "France: asks for an armistice");
        heard = w.events.size();
        if (what != "norway" || told) run(w, what == "shores" ? 8 : 1);
        if (told) {
            const auto free = w.freeDivisions(de, 3, true);
            const char* at[] = {"Oslo", "Bergen", "Trondheim"};
            for (size_t i = 0; i < free.size() && i < 3; ++i) { const auto s = w.considerLanding(de, {free[i]}, town(w, at[i]), w.hour + 9 * 24, true); tell(w, s); if (s.ok) w.orderLanding(s); }
        }
        if (what == "shores") for (uint8_t n : {de, gb, it}) { printf("      %s, %s\n", w.nations[n].name.c_str(), dateOf(w.hour / 24).c_str()); tell(w, w.shoreFor(n)); }
        if (what != "shores") {
            auto can = [&] { printf("      %s: over the sea to Norway: odds %d, %zu divisions free", dateOf(w.hour / 24).c_str(), w.overWater(de, no_), w.freeDivisions(de, 8).size()); const states::View v = w.view(); if (const auto* a = v.answer(w.cabinets.power[de], w.cabinets.power[no_])) printf(", it has said %d", a->odds); puts(""); };
            if (what == "north") can();
            if (const auto f = w.freeDivisions(de, 1); !f.empty()) tell(w, w.considerLanding(de, f, w.seat(no_), w.hour + 21 * 24, true));
            const auto said = w.events.size();
            int day = -1;
            for (int d = 0; d < 75 && (day < 0 || (d < day + (what == "north" || told ? 1 : 70) && !w.nations[no_].fallen)); ++d) {
                if (told && !w.enemies(de, no_) && std::any_of(w.landings.begin(), w.landings.end(), [&](auto& l) { return l.nation == de && l.hour - w.hour < 24; })) w.declare(de, no_);
                run(w, 1);
                if (day < 0 && w.enemies(de, no_)) { day = d; if (what == "north" || told) { const auto b = w.save(); std::ofstream(kept, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), long(b.size())); } }
                if (std::getenv("DEBUG") && w.enemies(de, no_)) for (auto& u : w.units) if (u.nation == no_ && !u.gone_()) printf("        %s  %s: %s, state %d mission %d, %d men, cohesion %d supply %d cut %d\n", dateOf(w.hour / 24).c_str(), u.name.c_str(), w.place(u.cell).c_str(), int(u.state), int(u.mission), u.men, u.cohesion, u.supply, u.cut);
                if (!told && day < 0 && d % 7 == 6) { can(); if (const auto f = w.freeDivisions(de, 1, true); !f.empty()) tell(w, w.considerLanding(de, f, w.seat(no_), w.hour + 21 * 24, true)); }
                if (day < 0 && std::any_of(w.landings.begin(), w.landings.end(), [&](auto& l) { return l.nation == de; }) && d % 7 == 0) state(w, w.landings.back());
            }
            for (size_t e = said; e < w.events.size(); ++e) if (const auto& v = w.events[e]; v.what == Event::Shore || (v.nation == no_ && v.weight > 0) || (v.other == no_ && v.weight > 0) || v.text.find("Norw") != std::string::npos) printf("      %s %02d:00  %d  %s\n", dateOf(v.hour / 24).c_str(), v.hour % 24, v.weight, v.text.c_str());
            printf("      Norway %s; %d days after the first shot\n", w.nations[no_].fallen ? "has given up" : "fights on", (w.hour - std::max(0, w.nations[no_].warSince)) / 24);
            for (auto& l : w.landings) state(w, l);
            int taken = 0, all = 0;
            for (int k : ground->landCells) if (w.law[size_t(k)] == no_) ++all, taken += w.owner[size_t(k)] == de;
            printf("      of Norway %d of %d squares are Germany's\n", taken, all);
            check(!w.enemies(de, no_) || std::any_of(w.landings.begin(), w.landings.end(), [&](auto& l) { return l.nation == de && l.begun >= 0; }), "whoever declares war on a country over the sea lands there", w.landings.size());
        }
        for (size_t f = 0; f < w.sea.fleets.size(); ++f) if (const auto& q = w.sea.fleets[f]; q.order.what != navy::Charge::None) printf("      %s: %s\n", q.name.c_str(), navy::words(q.order.what));
        for (auto& q : w.airHqs) if (q.held) printf("      %s: %d at %s\n", q.name.c_str(), int(q.order.what), q.order.cell >= 0 ? w.place(q.order.cell).c_str() : "-");
        puts(failures ? "FAILED" : "all good");
        return failures != 0;
    }
    if (what != "sketch") {
        // Britain against Italy, eleven days into the war: three divisions go for a harbour on an island. For the beach, somebody stands there.
        weeks(10);
        attack(c, gb, it);
        const int cell = town(c, argc > 3 ? argv[3] : what == "beach" || what == "storm" ? "Palermo" : what == "away" ? "Napoli" : "Cagliari");
        const auto s = c.considerLanding(gb, divisions(c, gb, argc > 4 ? std::atoi(argv[4]) : 3), cell);
        tell(c, s);
        check(s.ok, "the staff has a plan", s.ok);
        const int k = c.orderLanding(s);
        check(k > 0, "and it is ordered", k);
        if (k < 0) return 1;
        for (Landing& l : c.landings) l.hour = c.hour + (what == "save" ? 9 : 12) * 24;          // three weeks of trains spared
        int worst = 0, bad = 0;
        if (what == "storm") {                                  // one of theirs is moved to the beach, dug in
            int best = -1;
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == it && c.big(u) && !u.gone_() && u.inField() && c.ground->byLand(u.cell, s.place) && (best < 0 || c.ground->apart(u.cell, s.place) < c.ground->apart(c.units[size_t(best)].cell, s.place))) best = int(i);
            if (best >= 0) { Unit& u = c.units[size_t(best)]; u.cell = u.target = c.landings[0].parts[0].beach, u.state = State::Ready, u.men = u.start, u.dug = 700, u.held = true, u.mission = Mission::Hold; printf("      %s waits for them, %d men\n", u.name.c_str(), u.men); }
        }
        int away = 0;
        for (int d = 0; d < (what == "save" ? 14 : what == "away" ? 24 : 40); ++d) {
            if (what == "away" && !away && c.landing(k)->phase == Landing::Ashore && c.hour > c.landing(k)->begun + 48) {        // and away again
                std::vector<int> all;
                for (auto& p : c.landing(k)->parts) all.push_back(p.unit);
                for (Landing& l : c.landings) if (l.id == k) l.phase = Landing::Over, l.end = Landing::Joined;
                const auto q = c.considerAway(gb, all, -1);
                tell(c, q), away = c.orderLanding(q);
                check(away > 0, "coming away is ordered", away);
                if (away < 0) break;
            }
            if (away) { if (!c.landing(away)->live()) break; worst = std::max(worst, adrift(c, *c.landing(away))); if (d % 2) state(c, *c.landing(away)); }
            for (int h = 0; h < 24; ++h) { c.step(); if (std::getenv("HOURS") && c.landing(k)->phase == Landing::Storms) for (auto& p : c.landing(k)->parts) { const Unit& u = c.units[size_t(p.unit)]; printf("        %02d:00 %s: %d, %d men, %d ashore, cohesion %d\n", c.hour % 24, u.name.c_str(), int(p.is), u.men, p.ashore, u.cohesion); } if (c.landing(k)->live()) worst = std::max(worst, adrift(c, *c.landing(k))); if (what == "save" && d >= 7 && h % 12 == 3) { Campaign a = c, b = c; if (!b.load(c.save()) || b.save() != c.save()) { ++bad; continue; } for (int x = 0; x < 9; ++x) a.step(), b.step(); bad += a.hash() != b.hash(); } }
            news(c);
            if (d % 4 == 3) state(c, *c.landing(k));
            if (std::getenv("FLEETS")) {
                for (auto& q : c.sea.fleets) if (q.order.what != navy::Charge::None) printf("        %s (%s): %s\n", q.name.c_str(), c.nations[q.nation].name.c_str(), navy::words(q.order.what));
                for (auto& p : c.landing(k)->parts) if (const auto* v = c.sea.voyage(p.unit)) {
                    int guards = 0, near = 0;
                    const navy::Merchant m = c.sea.steamer(*v, 0, c.hour);
                    for (size_t j = 0; j < c.sea.squadrons.size(); ++j) if (const auto& q = c.sea.squadrons[j]; q.sea() && !q.ships.empty() && c.friends(gb, q.nation)) { const auto at = c.sea.lead(int(j), 0); const double d = std::hypot(at.x - m.x, at.y - m.y) / 1000; guards += d < 25, near += d < 120; }
                    double lon, lat; map::unproject(m.x, m.y, lon, lat);
                    printf("        %s: leg %d at %.1f %.1f, %d of %d sunk; %d squadrons of ours within 25 km, %d within 120\n", v->what.name.c_str(), int(v->leg), lon, lat, std::popcount(v->sunk), v->ships, guards, near);
                }
            }
            if (std::getenv("DEBUG")) for (auto& p : c.landing(k)->parts) { const Unit& u = c.units[size_t(p.unit)]; printf("        %s: %d, %d men, cohesion %d, supply %d, ammo %d\n", u.name.c_str(), int(p.is), u.men, u.cohesion, u.supply, u.ammo); }
            if (!c.landing(k)->live() && !away) break;
        }
        const Landing& l = *c.landing(k);
        state(c, l);
        for (auto& p : l.parts) { const Unit& u = c.units[size_t(p.unit)]; printf("      %s: %d, %s, %d men, cohesion %d, supply %d, cut %d\n", u.name.c_str(), int(p.is), c.place(u.cell).c_str(), u.men, u.cohesion, u.supply, u.cut); }
        check(worst == 0, "men who are nowhere, at the worst hour", worst);
        if (what == "save") check(!bad, "saved and read while ships sail and men land: another war", bad);
        else check(l.begun >= 0, "somebody has set foot on that shore", l.begun);
    }
    (void)de;
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
