// Fronts on which nothing moves (quiet.cpp): what an army does with the weeks makes it another army; nothing of it is there without the switch; the save. Needs the map: WW2_DATA.
//   test_still --talk COUNTRY DAYS [dig|train|patrol|rest|usual]       the weeks of one country's armies, told
//   test_still --same [WEEKS]                          three armies' choices, then the same attack on each and out of each: a table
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
void check(bool ok, const std::string& what, double got) { printf("%s  %-110s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
std::vector<int> armies(const Campaign& c, uint8_t n) { std::vector<int> out; for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == n && c.hqs[h].level == 2 && c.calm(int(h)).divisions) out.push_back(int(h)); return out; }
const char* const kName[] = {"usual", "dig", "train", "patrol", "rest"};
void run(Campaign& c, int days) { for (int k = 0; k < days * 24; ++k) c.step(); }
void show(const Campaign& c, uint8_t n) {
    for (int h : armies(c, n)) { const auto k = c.calm(h); if (k.faced || c.hqs[size_t(h)].duty != Duty::Usual) printf("    %-26s %-7s%s %2d div %2d in line  works %3d heart %3d skill %3d weary %3d nose %4d away %3d  opposite %2d, named %2d\n", c.hqs[size_t(h)].name.c_str(), kName[int(c.hqs[size_t(h)].duty)], k.quiet ? " " : "!", k.divisions, k.faced, k.made, k.heart, k.skill, k.weary, k.nose, k.away, k.foes, k.named); }
}
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto begin = [&](const char* country) {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        c.setWaits(true), c.setCalm(true);
        return c;
    };
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--talk") {
        Campaign c = begin(argc > 2 ? argv[2] : "France");
        const int days = argc > 3 ? atoi(argv[3]) : 90;
        Duty d = Duty::Usual;
        for (int k = 0; k < 5; ++k) if (argc > 4 && std::string(argv[4]) == kName[k]) d = Duty(k);
        size_t heard = 0;
        for (int n = 0; n < days; ++n) {
            run(c, 1);
            for (int h : armies(c, c.player)) if (c.hqs[size_t(h)].wish == Hq::Idle && d != Duty::Usual) c.tell(h, d);
            for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.what == Event::Line) printf("  %s %02d:00 [%d] %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.weight, e.text.c_str());
            if (n % 14 == 13) { printf("%s\n", dateOf(c.hour / 24).c_str()), show(c, c.player); for (int k = 1; k < kNations; ++k) if (c.enemies(c.player, uint8_t(k))) show(c, uint8_t(k)); fflush(stdout); }
        }
        return 0;
    }
    if (mode == "--alarms") {                                   // COUNTRY DAYS SEEDS [FIRST]: every warning of an attack, and whether one came there in the time it spoke of, and half as long again
        const int days = argc > 3 ? atoi(argv[3]) : 90, seeds = argc > 4 ? atoi(argv[4]) : 3, first = argc > 5 ? atoi(argv[5]) : 1;
        int right = 0, all = 0, mute = 0, attacks = 0;
        for (int seed = first; seed < first + seeds; ++seed) {
            Campaign c = begin(argc > 2 ? argv[2] : "France");
            c.seed = uint64_t(seed);
            if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);         // the governments of another world too
            if (std::getenv("PLAIN")) c.setCalm(false), c.setWaits(false);        // the war without any of it
            struct Told { int hour, cell, until; bool came; std::string text; Campaign::Signs was; };
            std::vector<Told> told;
            std::map<int, int> last;                            // [square of ours]: the hour it was last attacked
            size_t heard = 0;
            int great = -1;                                     // the hour in which an attack that armies had gathered for began: resolve.cpp
            for (int n = 0; n < days * 24; ++n) {
                c.step();
                for (auto& r : c.resolves) if (great < 0 && r.begun >= 0 && r.foe == c.player) great = r.begun;
                if (std::getenv("FIGHTS")) for (size_t k = heard; k < c.events.size(); ++k) if (c.events[k].what == Event::War || c.events[k].what == Event::Fallen) printf("    %s: %s\n", dateOf(c.hour / 24).c_str(), c.events[k].text.substr(0, 100).c_str());
                if (n % 360 == 7 && std::getenv("FIGHTS")) for (auto& d : c.deployments) { printf("    %s: %s for %s:", dateOf(c.hour / 24).c_str(), c.nations[d.nation].name.c_str(), dateOf(d.hour / 24).c_str()); for (size_t k = 0; k < d.hqs.size(); ++k) printf(" %s at %s,", c.hqs[size_t(d.hqs[k])].name.c_str(), c.place(d.place[k]).c_str()); printf("\n"); }
                if (n % 24 == 7) for (int h : armies(c, c.player)) if (c.hqs[size_t(h)].wish != Hq::Content) c.tell(h, Duty::Patrol), c.nod(h);
                for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.what == Event::Line && e.nation == c.player && e.text.find("is gathering opposite") != std::string::npos) printf("    %s: %s\n", dateOf(e.hour / 24).c_str(), e.text.c_str()); else if (e.what == Event::Line && e.nation == c.player && e.text.find("hear lorries") != std::string::npos) {
                    const int in = e.text.find("within days") != std::string::npos ? 4 : e.text.find("about a week") != std::string::npos ? 10 : e.text.find("two weeks") != std::string::npos ? 18 : 28;
                    told.push_back({e.hour, e.cell, e.hour + in * 36, false, e.text, c.looming(e.cell, c.player)});
                }
                for (auto& u : c.units) if (u.assault >= 0 && c.enemies(c.player, u.nation)) for (int j : c.at(u.assault)) if (const Unit& v = c.units[size_t(j)]; v.nation == c.player) {
                    for (auto& t : told) t.came |= c.hour <= t.until && c.ground->apart(t.cell, v.cell) <= 8;
                    if (auto it = last.find(u.assault); it == last.end() || c.hour - it->second > 14 * 24) {        // an attack on a place that had been quiet for two weeks: had anybody spoken of it?
                        if (std::none_of(last.begin(), last.end(), [&](auto& q) { return c.hour - q.second <= 14 * 24 && c.ground->apart(q.first, u.assault) <= 8; }))
                            ++attacks, mute += std::none_of(told.begin(), told.end(), [&](auto& t) { return c.ground->apart(t.cell, u.assault) <= 8 && c.hour <= t.until; }), printf("    attack at %s, %s\n", c.place(u.assault).c_str(), dateOf(c.hour / 24).c_str());
                    }
                    last[u.assault] = c.hour;
                }
            }
            for (auto& t : told) ++all, right += t.came, printf("  %d %s %-5s (signs then: days %d) %s\n", seed, dateOf(t.hour / 24).c_str(), t.came ? "TRUE" : "false", t.was.days, t.text.substr(0, 90).c_str());
            if (great > 0) {
                int before = 0, ahead = -1, none = 0, ghosts = 0;
                for (auto& t : told) if (t.hour < great) { if (t.was.days >= 0 && great - t.hour <= 40 * 24) ++before, ahead = std::max(ahead, (great - t.hour) / 24); else ++ghosts; }
                for (auto& e : c.events) none += e.what == Event::Line && e.nation == c.player && e.hour < great && great - e.hour <= 40 * 24 && e.text.find("They expect to attack") != std::string::npos;
                printf("  %d the great attack came %s: %d warnings that meant it, the first %d days before; %d prisoners who spoke of it; %d warnings of nothing until then\n", seed, dateOf(great / 24).c_str(), before, ahead, none, ghosts);
            } else printf("  %d no great attack in these days\n", seed);
            fflush(stdout);
        }
        printf("%d warnings, %d of them true; %d attacks on a front quiet for two weeks, %d of them without a word before\n", all, right, attacks, mute);
        return 0;
    }
    if (mode == "--same") {
        const int weeks = argc > 2 ? atoi(argv[2]) : 8;
        Campaign base = begin("France");
        run(base, 9);
        const uint8_t fr = base.player, de = id(base, "Germany");
        printf("%-7s | works heart skill nose named | German attack on Metz and Strasbourg, ten days: French men, German men, squares lost | French attack on Saarbruecken and Kaiserslautern, eighteen days: French men, German men, squares won\n", "");
        const int only = argc > 3 ? atoi(argv[3]) : -1, seeds = argc > 4 ? atoi(argv[4]) : 3;
        for (int d = 0; d < 5; ++d) if (only < 0 || d == only) {
            Campaign c = base;
            for (int n = 0; n < weeks * 7; ++n) { run(c, 1); for (int h : armies(c, fr)) if (c.hqs[size_t(h)].wish != Hq::Content) c.tell(h, Duty(d)), c.nod(h); }
            Campaign::Calm k;
            for (int h : armies(c, fr)) if (const auto q = c.calm(h); q.faced) k.divisions += q.faced, k.made += q.made * q.faced, k.heart += q.heart * q.faced, k.skill += q.skill * q.faced, k.nose += q.nose * q.faced, k.named += q.named, k.foes += q.foes;
            printf("%-7s | %5d %5d %5d %4d %2d/%2d |", kName[d], k.made / k.divisions, k.heart / k.divisions, k.skill / k.divisions, k.nose / k.divisions, k.named, k.foes);
            if (d && argc > 5 && std::string(argv[5]) == "same") {                                // the same positions and the same Germans for all: what his men have become, laid upon the war in which they did nothing
                Campaign same = base;
                run(same, weeks * 7);
                for (size_t i = 0; i < same.units.size() && i < c.units.size(); ++i) if (Unit &u = same.units[i], &v = c.units[i]; u.nation == fr && u.id == v.id && !u.gone_() && !v.gone_()) u.experience = v.experience, u.cohesion = v.cohesion, u.weary = v.weary, u.away = v.away, u.nose = v.nose, u.men = v.men, u.ammo = v.ammo;
                std::erase_if(same.earth, [&](auto& e) { return e.nation == fr; });
                for (auto& e : c.earth) if (e.nation == fr) same.earth.push_back(e);
                std::sort(same.earth.begin(), same.earth.end(), [](auto& a, auto& b) { return a.cell < b.cell; });
                c = std::move(same);
            }
            // Local: divisions that lie alone in the line, eight of them, each in a war of its own attacked by the same two divisions of the other side, brought beside it for that. Hours until it
            // gives way, ten days at most, and the men of both sides. way 1: five of his, as eight weeks have made them, at one German.
            for (int way = 0; way < 2 && argc > 6 && std::string(argv[6]) == "local"; ++way) {
                const uint8_t by = way ? fr : de, of = way ? de : fr;
                auto fine = [&](const Unit& u) { return c.still(u) && c.types[size_t(u.type)].kind == Type::Infantry && !c.types[size_t(u.type)].local && u.men * 10 > u.start * 9; };
                std::vector<int> targets, three;
                for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& v = c.units[i]; v.nation == of && fine(v) && c.at(v.cell).size() == 1 && c.faced(v) && (v.hq >= 0) && c.hqs[size_t(c.ends(v.hq))].nation == of) { bool open = false; for (int k = 0; k < 8; k += 2) if (const int q = c.ground->step(v.cell, k); q >= 0 && c.ground->land[size_t(q)] && c.enemies(of, c.owner[size_t(q)]) && !(c.ground->great[size_t(v.cell)] >> k & 1)) open = true; if (open) targets.push_back(int(i)); }
                for (size_t i = 0; i < c.units.size() && three.size() < (way ? 5 : 2); ++i) if (const Unit& u = c.units[i]; u.nation == by && fine(u) && c.faced(u) == bool(way) && (way ? u.experience > 420 : u.id.find("inf") != std::string::npos || u.experience > 480)) three.push_back(int(i));
                double hours_ = 0, own = 0, his = 0, away = 0;
                int n = 0;
                for (int t : targets) for (int seed = 1; seed <= 4 && n < 8 * 4; ++seed, ++n) {
                    Campaign w = c;
                    w.seed = uint64_t(seed);
                    w.units.reserve(w.units.size() + 400);                       // so that this stays where it is
                    Unit& v = w.units[size_t(t)];
                    int from = -1;
                    for (int k = 0; k < 8 && from < 0; k += 2) if (const int q = w.ground->step(v.cell, k); q >= 0 && w.ground->land[size_t(q)] && w.enemies(of, w.owner[size_t(q)]) && !(w.ground->great[size_t(v.cell)] >> k & 1)) from = q;
                    const int cell = v.cell;
                    if (seed == 1 && std::getenv("FIGHTS")) printf("\n      %s at %s: made %d fort %d dug %d skill %d heart %d men %d shield %.2f, before it %s", v.name.c_str(), c.place(cell).c_str(), c.made(cell, of), c.fort(cell), v.dug, v.experience, v.cohesion, v.men, c.shield(c.units[size_t(t)]), c.units[size_t(three[0])].name.c_str());
                    for (int u_ : three) { Unit& u = w.units[size_t(u_)]; u.cell = from, u.next = -1, u.path.clear(), u.post = -1, u.held = true, u.told = true, u.mission = Mission::Attack, u.target = cell, u.nextTarget = -1, u.assault = cell; if (!way) u.experience = 520, u.cohesion = 980, u.men = u.start, u.dug = 0; }
                    int men[2] = {0, v.men}, h = 0;
                    for (int u_ : three) men[0] += w.units[size_t(u_)].men;
                    while (h < 240 && v.cell == cell && !v.gone_()) { w.step(), ++h; for (int u_ : three) if (Unit& u = w.units[size_t(u_)]; u.cell == from && u.assault < 0 && u.cohesion > 700) u.assault = cell; }
                    int left = 0;
                    for (int u_ : three) left += w.units[size_t(u_)].men;
                    hours_ += h; if (std::getenv("FIGHTS")) printf(" %d", h);
                    own += men[1] - v.men, his += men[0] - left, away += v.cell != cell || v.gone_();
                }
                n = std::max(1, n);
                printf(" %s: gives way in %3.0f %% of %d, after %4.0f hours; it loses %5.0f, they %5.0f |", way ? "five of ours at a German" : "two Germans at one of ours", 100 * away / n, n, hours_ / n, own / n, his / n), fflush(stdout);
            }
            for (int way = 0; way < 2 && !(argc > 6 && std::string(argv[6]) == "local"); ++way) {
                double own = 0, his = 0, land = 0;
                std::string each;
                for (uint64_t seed = 1; seed <= uint64_t(seeds); ++seed) {
                    const double was_ = land;
                    Campaign a = c;
                    a.player = 0, a.seed = seed;                // so that he can give the Germans an order
                    const uint8_t by = way ? fr : de, of = way ? de : fr;
                    std::vector<std::pair<int, int>> near;
                    auto town = [&](const char* name) { for (auto& t : a.ground->cities) if (t.name == name) return t.cell; printf("no town %s\n", name); return -1; };
                    const int goals[2] = {town(way ? "Saarbr\u00fccken" : "Metz"), town(way ? "Kaiserslautern" : "Strasbourg")};
                    const std::vector<uint8_t> was = a.owner;
                    const int own0 = a.nations[fr].dead + a.nations[fr].prisoners, his0 = a.nations[de].dead + a.nations[de].prisoners;
                    std::vector<std::pair<int, int>> who;       // the armies of the attacker with the most divisions in the line
                    for (int h : armies(a, by)) who.push_back({-a.calm(h).faced, h});
                    std::sort(who.begin(), who.end());
                    const size_t many = argc > 6 ? size_t(atoi(argv[6])) : 3;
                    for (size_t i = 0; i < many && i < who.size(); ++i) { Directive o; o.stance = Stance::Attack, o.objective = goals[i % 2]; const Reply r = a.direct(who[i].second, o); if (seed == 1 && (!r || !d)) printf(" [%s: %s, odds %d]", a.hqs[size_t(who[i].second)].name.c_str(), words(r.answer), r.odds); }
                    const int left0 = a.hour;
                    a.player = fr;                               // the others of his armies hold what they have, as if he were not there
                    std::map<int, int> first;
                    for (int n = 0; n < (way ? 18 : 10) * 24; ++n) {
                        a.step();
                        if (seed <= 2 && std::getenv("FIGHTS")) for (auto& u : a.units) if (u.inField() && u.assault >= 0 && !first[u.assault]++) for (int j : a.at(u.assault)) { const Unit& v = a.units[size_t(j)]; if (a.enemies(u.nation, v.nation)) printf("\n      +%3d h %s against %s, made %d fort %d dug %d skill %d heart %d men %d", a.hour - left0, u.name.c_str(), v.name.c_str(), a.made(v.cell, v.nation), a.fort(v.cell), v.dug, v.experience, v.cohesion, v.men); }
                    }
                    own += a.nations[fr].dead + a.nations[fr].prisoners - own0, his += a.nations[de].dead + a.nations[de].prisoners - his0;
                    for (int q : a.ground->landCells) land += was[size_t(q)] == of && a.owner[size_t(q)] == by;
                    each += " " + std::to_string(int(land - was_));
                }
                printf(" %7.0f %7.0f %5.1f (%s) |", own / seeds, his / seeds, land / seeds, each.c_str()), fflush(stdout);
            }
            printf("\n"), fflush(stdout);
        }
        return 0;
    }
    // ---- The rules
    Campaign base = begin("France");
    {
        Campaign c = base;
        c.setCalm(false), run(c, 20);
        bool any = !c.earth.empty();
        for (auto& u : c.units) any |= u.weary || u.away || u.nose;
        for (auto& e : c.events) any |= e.what == Event::Line && e.text.rfind("The General Staff", 0) != 0;       // that one speaks without it, general.cpp
        for (auto& h : c.hqs) any |= h.duty != Duty::Usual || h.week.hour >= 0;
        check(!any, "without the switch nothing of it is there after twenty days", any);
    }
    run(base, 12);
    const uint8_t fr = base.player, de = id(base, "Germany");
    int asked = 0;
    for (int h : armies(base, fr)) asked += base.hqs[size_t(h)].wish == Hq::Idle;
    check(asked >= 5, "twelve days into the war armies on quiet fronts ask what to do", asked);
    struct Now { double made = 0, skill = 0, weary = 0, away = 0, named = 0, foes = 0, lost = 0, still = 0; };
    auto look = [&](const Campaign& c) { Now r; double n = 0; for (int h : armies(c, fr)) { const auto k = c.calm(h); if (k.faced < 2) continue; ++n, r.made += k.made, r.skill += k.skill, r.weary += k.weary, r.away += k.away, r.named += k.named, r.foes += k.foes; } r.made /= n, r.skill /= n, r.weary /= n, r.away /= n, r.lost = c.nations[fr].dead; return r; };
    std::vector<Campaign> after;
    std::vector<Now> are;
    double named_[5] = {}, foes_[5] = {};                       // of those who lie still in the next square, in the fifth and sixth week after all names have been forgotten. Farther than that no patrol gets
    for (int d = 0; d < 5; ++d) {
        Campaign c = base;
        for (auto& r : c.known[fr]) r.flags &= uint8_t(~Report::Named);
        for (int n = 0; n < 42; ++n) { run(c, 1); for (int h : armies(c, fr)) if (c.hqs[size_t(h)].wish != Hq::Content) c.tell(h, Duty(d)), c.nod(h); if (n >= 28) for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == de && c.still(u) && std::any_of(c.units.begin(), c.units.end(), [&](const Unit& v) { return v.nation == fr && c.still(v) && c.ground->apart(u.cell, v.cell) == 1; })) ++foes_[d], named_[d] += c.known[fr][i].cell == u.cell && (c.known[fr][i].flags & Report::Named); }
        are.push_back(look(c)), after.push_back(std::move(c));
    }
    check(are[1].made > 2.5 * are[0].made && are[1].made > 3 * are[2].made, "who digs has works after six weeks, thousandths", are[1].made);
    check(are[2].skill > are[0].skill + 25 && are[1].skill < are[0].skill + 10, "who trains knows more", are[2].skill - are[0].skill);
    check(are[2].away > 100 && are[1].away < 1, "and has men behind the line for it, thousandths", are[2].away);
    const auto known = [&](int d) { return named_[d] * 100 / std::max(1.0, foes_[d]); };
    check(foes_[3] >= 70 && known(3) > known(0) + 10, "who patrols knows more of them by name: of a hundred in the next square, " + std::to_string(int(known(0))) + " for who does nothing", known(3));
    check(are[3].lost > are[0].lost + 100, "and pays for it: men more than who does nothing", are[3].lost - are[0].lost);
    check(are[4].weary < are[0].weary / 2 && are[3].weary > are[0].weary, "who rests is fresh, who patrols is tired: thousandths", are[3].weary);
    int chose = 0;
    for (int h : armies(after[0], de)) chose += after[0].hqs[size_t(h)].duty != Duty::Usual;
    check(chose >= 3, "the enemy's staffs do the same by their own judgement: armies", chose);
    int came = 0, words_ = 0;
    for (auto& e : after[1].events) came += e.what == Event::Line && e.nation == fr && (e.text.find("An enemy raid") != std::string::npos || e.text.find("A raid on") != std::string::npos);
    check(came >= 2, "and they raid him too: raids in six weeks", came);
    for (auto& e : after[1].events) words_ += e.what == Event::Line && e.text.find("digs: field works") != std::string::npos;
    check(words_ >= 10, "once a week a sentence for each army", words_);
    {                                                           // a raid
        Campaign c = after[3];
        int won = 0, went = 0, named = 0, off = 0;
        const int32_t dead = c.nations[fr].dead;
        size_t heard = c.events.size();
        for (int n = 0; n < 14; ++n) {
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; went < 12 && u.nation == de && c.still(u) && c.faced(u)) if (const auto v = c.foray(u.cell, went % 2)) {
                ++went;
                check(!c.considerForay(v.cell, false) || c.considerForay(v.cell, false).unit != v.unit, "whoever goes tonight is not sent twice, odds", v.odds);
            }
            for (int hour = 0; hour < 24; ++hour) for (size_t k = (c.step(), heard); k < c.events.size(); ++k, ++heard) if (const Event& e = c.events[k]; e.what == Event::Line && e.weight == 2) {         // looked at in the same hour: a later report may take the place of this one
                if (e.text.find("brought back") != std::string::npos) { ++won; for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].nation == de && c.known[fr][i].cell == c.units[i].cell && (c.known[fr][i].flags & Report::Named) && c.known[fr][i].hour == e.hour) { ++named; break; } }
                off += e.text.find("called off") != std::string::npos;
                if (won + off < 4) printf("      %s\n", e.text.c_str());
            }
        }
        check(went >= 6 && won >= went / 4 && won < went, "raids: of so many some come off", won);
        check(named >= won * 9 / 10, "and prisoners name their division", named);
        check(c.nations[fr].dead > dead, "they cost men", c.nations[fr].dead - dead);
    }
    {                                                           // the division is taken away before the night
        Campaign c = after[3];
        for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == de && c.still(u) && c.faced(u)) if (const auto v = c.foray(u.cell, false)) {
            Unit& w = c.units[size_t(v.unit)];
            w.target = c.hqs[size_t(c.ends(w.hq))].cell;
            const size_t heard = c.events.size();
            w.dug = 0, w.state = State::Withdrawing, run(c, 2);
            bool said = false;
            for (size_t k = heard; k < c.events.size(); ++k) said |= c.events[k].text.find("was called off") != std::string::npos;
            check(said && c.forays.empty(), "a raid of a division that has gone is called off, and he is told", said);
            break;
        }
    }
    {                                                           // an attack that is being prepared
        int heard[2] = {};
        for (int real = 0; real < 2; ++real) {
            Campaign c = after[3];
            int cell = -1;
            for (int h : armies(c, fr)) if (c.calm(h).faced >= 3 && cell < 0) for (auto& u : c.units) if (cell < 0 && u.nation == fr && c.still(u) && c.faced(u) && c.ends(u.hq) == h) cell = u.cell;
            for (auto& h : c.hqs) h.warned = -1;
            if (real) { Deployment d; d.hour = c.hour + 20 * 24, d.nation = de, d.against = Nations{fr}, d.hqs = {armies(c, de)[0]}, d.place = {cell}, c.deployments.push_back(d); }
            const size_t was = c.events.size();
            run(c, 14);
            for (size_t k = was; k < c.events.size(); ++k) heard[real] += c.events[k].what == Event::Line && c.events[k].text.find("hear lorries") != std::string::npos;
        }
        check(heard[1] > heard[0] && heard[0] <= 1, "patrols hear an attack that is being prepared, and hardly ever one that is not", heard[1]);
    }
    {                                                           // his word is for quiet weeks: when the front moves it is over
        Campaign c = after[1];
        int army = -1;
        for (int h : armies(c, fr)) if (c.hqs[size_t(h)].ordered && c.calm(h).faced > 1) army = h;
        for (auto& u : c.units) if (c.ends(u.hq) == army && u.nation == fr) u.lost = 5;
        run(c, 1);
        check(army >= 0 && !c.hqs[size_t(army)].ordered && c.hqs[size_t(army)].duty == Duty::Usual, "when it has been fought over the order to dig is gone", 1);
        run(c, 8);
        check(c.hqs[size_t(army)].wish == Hq::Idle, "and it asks again when it is quiet again", 1);
    }
    {
        Campaign a = after[3], b = base;
        for (size_t i = 0; i < a.units.size() && a.forays.empty(); ++i) if (const Unit& u = a.units[i]; u.nation == de && a.still(u) && a.faced(u)) a.foray(u.cell, true);
        check(!a.forays.empty(), "a raid is ordered when it is saved", double(a.forays.size()));
        bool same = true;
        for (int k = 0; k < 6; ++k) { same &= b.load(a.save()) && a.hash() == b.hash(); for (int n = 0; n < 7; ++n) a.step(), b.step(); same &= a.hash() == b.hash(); }
        check(same, "saved and opened again it is the same war, and goes on as the same", 1);
        auto old = a.save();
        old[7] = 'l';
        check(!b.load(old), "a file of the version before is refused", 1);
    }
    {                                                           // findings 303 to 323: each of these failed before
        Campaign c = after[3];
        int a = -1, one = -1;
        for (size_t i = 0; i < c.units.size() && one < 0; ++i) if (const Unit& u = c.units[i]; u.nation == fr && c.still(u) && c.faced(u) && u.nose > 800 && c.ends(u.hq) >= 0 && c.hqs[size_t(c.ends(u.hq))].ordered) one = int(i), a = c.ends(u.hq);
        const int from = c.units[size_t(one)].cell;
        int far = -1;
        for (int q : c.ground->landCells) if (c.ground->apart(q, from) == 9) { far = q; break; }
        check(c.knows(c.units[size_t(one)], from) > 800 && c.knows(c.units[size_t(one)], far) == 0, "what its patrols know is worth nothing at another place", c.knows(c.units[size_t(one)], far));
        Campaign d = c;
        check(d.news(a, from, 60) && !d.news(a, from, 65) && d.news(a, from, 80) && d.news(a, far, 60), "it may ask him for the same attack again only if its chances are better, or for another place", 1);
        d = c, d.trust(a);
        check(!d.hqs[size_t(a)].ordered && d.hqs[size_t(a)].duty == Duty::Usual && d.hqs[size_t(a)].wish == Hq::Content, "an army he lets go is no longer about what he told it to do with the weeks", 1);
        d = c, d.hqs[size_t(a)].wish = Hq::Idle;
        Directive o;
        o.stance = Stance::Attack;
        for (int s = 1; s < 4 && o.objective < 0; ++s) for (int k = 0; k < 8 && o.objective < 0; ++k) { const int q = (c.ground->y(from) + kDy[k] * s) * c.ground->w + c.ground->x(from) + kDx[k] * s; if (c.ground->land[size_t(q)] && c.owner[size_t(q)] == de) o.objective = q; }
        check(bool(d.direct(a, o)) && d.hqs[size_t(a)].wish == Hq::Content && !d.calm(a).quiet, "an army that has been told to attack does not ask what to do with a quiet front", o.objective);
        int foe = -1;
        for (size_t i = 0; i < c.units.size() && foe < 0; ++i) if (const Unit& v = c.units[i]; v.nation == de && c.still(v) && c.at(v.cell).size() == 1 && c.considerForay(v.cell, true) && c.considerForay(v.cell, true).cell == v.cell) foe = int(i);
        const int there = c.units[size_t(foe)].cell, odds = c.considerForay(there, true).odds;
        d = c, d.foray(there, true);
        if (const auto v = d.considerForay(there, true)) check(v.cell != there || v.odds < odds, "a second raid on the same place in the same night is told as what it is: odds", v.odds);
        bool sound = true;
        int won = 0;
        for (uint64_t seed = 1; seed <= 12; ++seed) {           // a handful of men, and a battalion comes over
            d = c, d.seed = seed, d.units[size_t(foe)].men = 40, d.units[size_t(foe)].start = 215, d.foray(there, true), run(d, 2);
            for (auto& v : d.units) sound &= v.men >= 0;
            Campaign e = c;
            sound &= e.load(d.save()), won += d.units[size_t(foe)].gone_();
        }
        check(sound && won, "a raid on a few men leaves nobody less than none, and the war can be saved; gone for good: times", won);
        d = c, d.foray(there, false);
        for (int k = 1; k < kNations; ++k) if (d.enemies(fr, uint8_t(k))) d.peace(fr, uint8_t(k));
        run(d, 3);
        bool clean = d.forays.empty();
        for (auto& h : d.hqs) if (h.nation == fr) clean &= h.duty == Duty::Usual && !h.ordered && h.wish == Hq::Content && h.week.hour < 0 && h.stirred < 0;
        check(clean, "with the war its quiet weeks are over", clean);
        d.declare(fr, de), run(d, 2);
        int quiet = 0;
        for (int h : armies(d, fr)) quiet += d.calm(h).quiet;
        check(d.war(fr) && !quiet, "and no front is quiet on the first mornings of the next war", quiet);
    }
    for (int how = 0; how < 2; ++how) {                         // his armies in the west while he fights elsewhere: they do not come with the same attack every few days
        Campaign c = begin("Germany");
        std::map<int, int> asks;
        size_t heard = 0;
        for (int n = 0; n < 80; ++n) {
            run(c, 1);
            for (int h : armies(c, c.player)) { Hq& q = c.hqs[size_t(h)]; if (q.wants != Hq::Nothing) { if (q.wants == Hq::Pressed) c.goOn(h); else c.stay(h); } if (how && q.wish != Hq::Content) c.tell(h, Duty::Dig), c.nod(h); }
            for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.what == Event::Asks && e.nation == c.player && e.hq >= 0 && e.text.find("could counter-attack") != std::string::npos) ++asks[e.hq];
        }
        int most = 0;
        for (auto& [h, n] : asks) if (const std::string& name = c.hqs[size_t(h)].name; name == "1st Army" || name == "5th Army" || name == "7th Army") most = std::max(most, n);
        check(most <= 5, how ? "an army in the west that digs does not ask for the same attack again and again: most in eighty days" : "nor does one that was only told to wait", most);
    }
    return failures;
}
