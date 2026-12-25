// The war above the battles: the same table with other papers. Which armies there are and what they are about, the war
// diary with what matters at the height one looks from, the books of losses, the report every morning, and the end.
#include "ui.hpp"
#include "states/phrase.hpp"
#include <array>
#include "sound/cue.hpp"
#include <cstdlib>
#include <utility>
#include <SDL3/SDL.h>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 304, kEdge = 12;
static std::string low(std::string s) { if (!s.empty()) s[0] = char(std::tolower(static_cast<unsigned char>(s[0]))); return s; }

std::string thousands(int64_t n) {
    std::string s = std::to_string(n);
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return s;
}
static std::string about(int64_t n) { return n < 100 ? "few" : "about " + thousands(n < 5000 ? (n + 50) / 100 * 100 : (n + 500) / 1000 * 1000); }       // of the enemy, one never knows it to the man
static bool starts(const std::string& s, const std::string& w) { return s.compare(0, w.size(), w) == 0; }

static std::string bare(std::string s) { if (size_t i = s.find(" ("); i != std::string::npos && s.back() == ')') s.resize(i); return s; }        // the sign shows the wheels
// "Polish 15th Infantry Division": their numbers are the same as ours.
std::string people(const std::string& nation) {
    for (auto [a, b] : {std::pair{"Poland", "Polish"}, {"France", "French"}, {"United Kingdom", "British"}, {"Soviet Union", "Soviet"}, {"Slovakia", "Slovak"}, {"Belgium", "Belgian"}, {"Netherlands", "Dutch"}, {"Norway", "Norwegian"}, {"Denmark", "Danish"}, {"Italy", "Italian"}, {"Finland", "Finnish"}, {"Romania", "Romanian"}, {"Yugoslavia", "Yugoslav"}, {"Greece", "Greek"}, {"Hungary", "Hungarian"}, {"Germany", "German"}, {"Spain", "Spanish"}, {"Portugal", "Portuguese"}, {"Sweden", "Swedish"}, {"Switzerland", "Swiss"}, {"Turkey", "Turkish"}, {"Bulgaria", "Bulgarian"}, {"Austria", "Austrian"}, {"Czechoslovakia", "Czechoslovak"}, {"Estonia", "Estonian"}, {"Latvia", "Latvian"}, {"Lithuania", "Lithuanian"}, {"Albania", "Albanian"}, {"Ireland", "Irish"}})
        if (nation == a) return b;
    return nation;
}
// ---- Words --------------------------------------------------------------------------------------------------------
std::string Ui::near(const app::Game& g, double x, double y) const {
    const City* best = nullptr;
    double d = 1e12;
    for (auto& c : g.war->ground->cities) {
        if (c.people < 15 || c.suburb) continue;
        const double e = std::hypot(g.war->ground->mapX(c.cell) - x, g.war->ground->mapY(c.cell) - y) * (c.people < 60 ? 1.6 : 1);     // rather by a place one knows
        if (e < d) d = e, best = &c;
    }
    if (!best) return "the field";
    const double dx = x - g.war->ground->mapX(best->cell), dy = y - g.war->ground->mapY(best->cell);
    d = std::hypot(dx, dy) / 1000;
    if (d < 7) return campaign::english(best->name);
    static const char* way[] = {"E", "NE", "N", "NW", "W", "SW", "S", "SE"};
    return say("%d km %s of %s", d < 30 ? int(std::lround(d)) : int(std::lround(d / 5)) * 5, way[int(std::lround(std::atan2(dy, dx) / 0.785398)) & 7], campaign::english(best->name).c_str());
}
static std::string at(const std::string& place) { return place.starts_with("the ") ? "in " + place : (place[0] >= '0' && place[0] <= '9') || (place[0] >= 'a' && place[0] <= 'z') ? place : "at " + place; }
static std::string to(const std::string& place) { return place[0] >= '0' && place[0] <= '9' ? "a point " + place : place; }

std::string Ui::doing(const app::Game& g, const Unit& u) const {
    const Campaign& c = *g.war;
    const Ground& r = *c.ground;
    const Progress k = c.progress(int(&u - c.units.data()));
    const std::string here = u.cell >= 0 ? at(near(g, r.mapX(u.cell), r.mapY(u.cell))) : "";
    const std::string there = k.target >= 0 ? to(near(g, r.mapX(k.target), r.mapY(k.target))) : here;
    std::string s;
    if (const std::string s_ = app::crossingNow(g, int(&u - c.units.data())); !s_.empty()) return s_;
    if (u.nation == g.nation && !c.war(u.nation) && c.cadre(u) && (u.home || (u.train == Rail::None && u.next < 0 && u.path.empty()))) {        // in peace: station.cpp
        bool border_ = false;                                   // or a line inside the country
        for (int h = u.hq, n = 0; h >= 0 && n < 8; h = c.hqs[size_t(h)].parent, ++n) border_ |= c.painted(c.hqs[size_t(h)]) && c.hqs[size_t(h)].running.against;
        const std::string home_ = u.district >= 0 && u.bound < 0 ? " Its home garrison is " + c.place(u.district) + "." : "", called = u.ready < Campaign::kNever ? " Its reservists arrive by " + dateOf(u.ready / 24) + "." : "";
        if (u.bound >= 0 && u.home) return "In garrison " + here + ". Leaves for " + c.place(u.bound) + " on " + dateOf(u.leaves / 24) + "." + called;
        if (u.bound >= 0) return "On its way to a new garrison: " + c.place(u.bound) + "." + called;
        return (u.home ? u.tents ? "In camp " : "In garrison " : u.post >= 0 ? u.spare ? "In reserve behind its army's front " : border_ ? "Guarding the border " : "Holding its front " : "Standing ") + here + (u.parts && u.men > u.peace ? ", with its reservists until " + dateOf(u.parts / 24) + "." : std::string(", at peacetime strength.")) + home_ + called;
    }
    if (u.state == State::Mobilising) return "Mobilising " + here + (u.ready > c.hour ? ", ready on " + dateOf(u.ready / 24) : "") + ".";
    if (u.state == State::Routed) s = "Routed " + here + ".";
    else if (u.state == State::Withdrawing) s = "Falling back " + here + ".";
    else switch (k.doing) {
    case Progress::Gone: return "It no longer exists.";
    case Progress::InBattle: s = "Fighting " + here + "."; break;
    case Progress::ByRail: s = "By rail to " + there + (k.hours > 0 ? ", " + hours(k.hours) + " to go." : "."); break;
    case Progress::Fighting: s = "Attacking " + (u.assault >= 0 ? to(near(g, r.mapX(u.assault), r.mapY(u.assault))) : there) + "."; break;
    case Progress::Marching: s = std::string(k.mission == Mission::Attack ? "Advancing on " : k.mission == Mission::Withdraw ? "Withdrawing to " : "Marching to ") + there + (k.hours > 0 ? ", " + hours(k.hours) + " to go." : "."); break;
    case Progress::Resting: s = "Resting " + here + ": " + campaign::words(k.reason) + "."; break;
    case Progress::Stuck: s = "Held up " + here + ": " + campaign::words(k.reason) + "."; break;
    default: s = (k.mission == Mission::Reserve ? "In reserve " : c.hostileNear(u.cell, u.nation) ? "Holding " : "Standing ") + here + "."; break;
    }
    if (k.nextTarget >= 0) s += std::string(k.nextMission == Mission::Attack ? " Ordered to attack " : k.nextTarget == u.cell ? " Ordered to hold " : " Ordered to ") + to(near(g, r.mapX(k.nextTarget), r.mapY(k.nextTarget))) + say(", from %02d:00.", (c.hour + k.arrives) % 24);
    if (u.cut >= 24) s += say(" Cut off for %d day%s.", u.cut / 24, u.cut >= 48 ? "s" : "");
    return s;
}
std::string Ui::doing(const app::Game& g, int hq) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(hq)];
    const std::string goal = q.objective >= 0 ? to(near(g, c.ground->mapX(q.objective), c.ground->mapY(q.objective))) : "";
    if (!c.war(q.nation)) {                                     // the order may have been signed, and the clock not have run yet
        for (auto& t : c.timeline) if (!t.done && t.choice >= 0 && t.nation == q.nation && t.against && t.hour <= c.hour + 24 && t.what != Turn::Note && q.stance == Stance::Attack)
            return "Ready to attack" + (q.legs.empty() ? std::string() : " towards " + c.place(q.legs[0].cell)) + ".";
        if (c.painted(q)) return std::string("Guarding its front in peacetime.") + (q.prepared ? " An attack is planned." : "");
        return q.prepared ? "At peace. An attack is planned." : "At peace.";
    }
    if (c.striking(q)) {                                        // his attack, strike.cpp: it may stand still
        const std::string there = to(c.place(q.running.objective));
        if (q.phase == Hq::Halted) return "Stopped by your order on the way to " + there + ".";
        if (q.phase == Hq::Stands) return q.began < 0 ? "Cannot attack " + there + " as things stand." : "Its attack on " + there + " has stopped.";
        if (q.running.begins > c.hour) return (q.began < 0 ? "Attacks " + there + " on " : "Resting, then moves on to " + there + " on ") + dateOf(q.running.begins / 24).substr(0, dateOf(q.running.begins / 24).rfind(' ')) + say(", %02d:00.", q.running.begins % 24);
    }
    switch (q.plan) {
    case Hq::Drive: if (const March m = q.nation == g.nation && q.level == 2 ? advance(g, hq) : March{}; m.stuck) return "Held up" + (goal.empty() ? "" : " on the way to " + goal) + (m.why.empty() ? "." : ": " + low(m.why) + "."); return goal.empty() ? "Advancing." : "Advancing on " + goal + ".";
    case Hq::Trap: return goal.empty() ? "Closing a pocket." : "Closing a pocket behind " + goal + ".";
    case Hq::Broad: if (const March m = q.nation == g.nation && q.level == 2 ? advance(g, hq) : March{}; m.stuck) return "Ordered to attack along its whole front, but it does not move" + (m.why.empty() ? "." : ": " + low(m.why) + "."); return "Attacking along its whole front.";
    case Hq::Halt: return "Halted to rest and bring up supplies.";
    case Hq::Line: return "Holding its front.";
    case Hq::Strike: return goal.empty() ? "Counter-attacking." : "Counter-attacking at " + goal + ".";
    case Hq::FallBack: return "Falling back.";
    case Hq::Flee: return "Trying to reach the border.";
    default: return q.stance == Stance::Attack ? "About to attack." : "Holding its front.";
    }
}

std::vector<int> Ui::under(const app::Game& g, int hq) const {
    std::vector<int> out;
    const Campaign& c = *g.war;
    for (size_t i = 0; i < c.units.size(); ++i) {
        const bool ours = c.friends(g.nation, c.units[i].nation);
        const Sighting* k = ours ? nullptr : sighted(int(i));
        if (ours ? c.units[i].gone_() : !k) continue;
        int h = ours ? c.units[i].hq : k->hq;
        while (h >= 0 && h != hq) h = c.hqs[size_t(h)].parent;
        if (h == hq) out.push_back(int(i));
    }
    return out;
}
const battlefield::Clash* Ui::fight(const app::Game&, int unit) const {
    for (auto& k : clashes_) if (std::find(k.attackers.begin(), k.attackers.end(), unit) != k.attackers.end() || std::find(k.defenders.begin(), k.defenders.end(), unit) != k.defenders.end()) return &k;
    return nullptr;
}
Spot Ui::middle(const app::Game& g, const std::vector<int>& units) const {
    Spot s{};
    double n = 0;
    for (int i : units) if (double x, y; !sighted(i) && app::aboard(g, i, x, y)) s.x += x, s.y += y, ++n;
    else if (int cell = sighted(i) ? sighted(i)->cell : g.war->units[size_t(i)].cell; cell >= 0) s.x += g.war->ground->mapX(cell), s.y += g.war->ground->mapY(cell), ++n;
    if (n) s.x /= n, s.y /= n;
    return s;
}
bool Ui::commanded(const app::Game& g, int key) const {
    if (key < 0) return false;
    if (key >= kStaff) return size_t(key - kStaff) < g.war->hqs.size() && g.war->hqs[size_t(key - kStaff)].nation == g.nation;
    return size_t(key) < g.war->units.size() && g.war->units[size_t(key)].nation == g.nation && !g.war->units[size_t(key)].gone_();
}

// ---- What happens ---------------------------------------------------------------------------------------------------
void Ui::warBegin(app::Game& g) {
    joins_.clear(), pencils_.clear(), painted_.clear(), undo_.clear(), live_ = {}, course_ = asking_ = -1;
    skies_ = waters_ = tonight_ = couldOpen_ = pathsOpen_ = false, lanes_.clear(), pathsDay_ = bareDay_ = worksDay_ = -1, land_ = 0, landsAt_ = deed_ = -1, landHeard_.clear(), works_ = {}, weeks_.clear(), weeksAt_ = earlyDay_ = -1, finished_.clear(), couldDay_ = -1, couldAt_ = 0, helpsAt_ = -1, airHq_ = -1, flights_.clear(), harbour_.clear(), offers_.clear();
    if (g.squadron >= 0) g.squadron = -1;
    noAir_.clear(), noGuns_.clear(), help_.clear();
    heardOut_.clear(), noes_.clear(), couldSeen_.clear(), turn_ = {}, turnHour_ = turnWar_ = warWord_ = -1, turnFrom_ = 0, abroad_ = {}, theirLead_ = 0;
    slips_.clear(), lodge_ = {}, band_ = {}, intel_ = {}, stoodAt_ = -1, posts_.clear(), thinFor_.clear();
    ask_ = pool_ = ordersOpen_ = false, askAt_ = askOver_ = coursesAt_ = -1, askHour_ = poolHour_ = -1000, askLater_.clear(), courses_.clear();
    wentOn_.clear(), evening_.anew(), toStaffs_ = false, lullAt_ = -1000, calledFor_.clear(), owed_.clear(), stoodStill_ = -1, nowAt_ = -1, lessonAsked_ = false, asked_.clear(), newsAt_ = -1, paperRan_ = false, dutyOf_.clear(), leadRan_ = clockRan_ - 1e6;
    if (crisisWas_ >= 0) g.pace.notch[2] = crisisWas_, crisisWas_ = -1;
    groundWas_.clear(), bouts_.clear(), ends_.clear(), stories_.clear(), told_.clear(), clips_.clear(), news_.clear(), mornings_.clear(), warHeard_ = 0, morning_ = end_ = endShown_ = over_all_ = accountDue_ = false, account_ = {}, warScroll_ = 0;
    warHour_ = g.war ? g.war->hour : -1, seenHour_ = -2;
    aimsBegin(g);
    warOld_ = g.war ? g.war->events.size() : 0, warOldHour_ = g.war ? g.war->hour : -1;
}

// Whether an event is news for the player's country: what it does and suffers, and what its enemies do to it; of all others only what a newspaper has.
static bool concerns(const Campaign& c, uint8_t me, const Event& e) {
    // Whoever is at war with London is at war with Canberra: Italy had one line for each dominion.
    if (e.what == Event::War && (e.nation != me || e.text.ends_with(" as well")) && e.other != me && e.other) if (const uint8_t lead = c.leader(e.other); lead && lead != e.nation && c.enemies(lead, e.nation)) return false;
    if (e.nation == me || e.other == me) return true;
    const bool foe = c.enemies(me, e.nation), third = e.other && !c.enemies(me, e.other);          // an enemy of ours, busy with somebody else
    // Of the wars that the governors of China's provinces declare on Manchukuo, one after the other, no paper in Europe has a line.
    if (e.what == Event::War && c.cabinets && e.nation && e.other && c.cabinets.power[e.nation] < 0 && c.cabinets.power[e.other] < 0) return foe || c.friends(me, e.nation);
    switch (e.what) {
    case Event::War: case Event::Fallen: case Event::Demand: case Event::Treaty: case Event::Exile: case Event::Freed: case Event::Broken: return true;
    case Event::TownFalls: return e.weight >= 2 || (e.other && c.enemies(me, e.other));
    case Event::Sea: case Event::Raid: return e.weight >= (foe || c.friends(me, e.nation) ? 2 : 3) || (foe && !third);        // of strangers' ships only the great ones
    case Event::Shore: return foe || c.friends(me, e.nation) || e.weight >= 3;
    case Event::Note: return e.cell < 0 || foe;                 // word of a government, not of a bridge
    case Event::Lost: case Event::Interned: return foe || (e.weight && c.friends(me, e.nation));
    case Event::Person: return foe || (e.weight > 1 && c.friends(me, e.nation));
    default: return foe;
    }
}

// Of the war at sea the diary has what counts: great ships, our own, troops, a new state of things. Single shots, torpedo boats of others and the daily sum of tonnes stand on the page Navy.
static bool seaCounts(const Campaign& c, uint8_t me, const Event& e) {
    if (e.weight >= 3) return true;
    if (e.squadron < 0 && !e.other) return e.weight >= 1 && e.cell >= 0;        // a voyage of troops; the daily sums have no place on the map
    return e.weight == 2 && (e.nation == me || (e.other == me && c.enemies(me, e.nation)) || e.text.find("troops") != std::string::npos);
}
// A warship that is lost is told with her men first.
static std::string menFirst(const Campaign& c, const Event& e, std::string t) {
    for (size_t i = c.sea.losses.size(); i-- > 0 && c.sea.losses[i].hour >= e.hour - 1;) if (const auto& l = c.sea.losses[i]; l.ship >= 0 && l.nation == e.nation && l.hour <= e.hour + 1) {
        const auto& s = c.sea.ships[size_t(l.ship)];
        if (!starts(t, s.name + " ")) continue;
        const auto m = c.sea.men(l.ship);
        if (s.state != navy::State::Sunk || !m.dead) return t;
        // Nobody comes home from under water to tell. Her staff knows that she no longer answers, where she was, and how many were aboard; not what became of her.
        const bool below = s.kind == navy::Kind::Submarine && c.friends(c.player, e.nation) && t.find(" at ") == std::string::npos;       // in harbour everybody saw it: "Cérès no longer answers. She was at Toulon"
        for (auto [was, now] : {std::pair{" strikes a mine and sinks ", "she struck a mine "}, {" is torpedoed and sinks ", "she was torpedoed "}, {" is sunk by aircraft ", "she was sunk by aircraft "}, {" is sunk ", "she was sunk "}}) if (const size_t k = t.find(was); k == s.name.size())
            return below ? s.name + " no longer answers. She was " + t.substr(k + std::string(was).size()) + ", with " + thousands(m.aboard) + " men aboard"
                : c.friends(c.player, e.nation) ? thousands(m.dead) + " of the " + thousands(m.aboard) + " men of " + s.name + " are lost: " + now + t.substr(k + std::string(was).size())
                : "The " + people(c.nations[e.nation].name) + " " + t + ". " + thousands(m.aboard) + " men were aboard";       // how many of them were saved the enemy does not tell us
    }
    return t;
}

// The places in it as a reader of English knows them, but a ship named after a town keeps her name: Köln, Nürnberg.
static std::string harbours(const Campaign& c, const std::string& t) {
    size_t at = 0;
    if (c.sea) for (auto& s : c.sea.ships) if (s.name.size() > at && t.size() > s.name.size()) if (const size_t k = t.find(s.name + " "); k != std::string::npos && k < 60 && (k == 0 || t[k - 1] == ' ') && !(k >= 4 && (!t.compare(k - 4, 4, " of ") || !t.compare(k - 4, 4, " at ") || !t.compare(k - 4, 4, "off ")))) at = std::max(at, k + s.name.size());
    return t.substr(0, at) + english(t.substr(at));
}

void Ui::hear(app::Game& g, const Event& e) {
    const Campaign& c = *g.war;
    const uint8_t me = g.nation;
    if (!c.hears(me, e) || !concerns(c, me, e) || (e.what == Event::Sea && !seaCounts(c, me, e))) return;
    if (e.what == Event::Fallen && std::any_of(c.affairs.treaties.begin(), c.affairs.treaties.end(), [&](auto& t) { return t.id == e.squadron; })) return;          // the treaty tells it
    if (e.what == Event::Raid && !e.weight && e.text.find(" aircraft bomb the works of ") != std::string::npos) return;         // one more of many: it stands on the page Air
    std::string t = e.text;
    if (e.what == Event::Sea && e.weight >= 2 && c.sea) t = menFirst(c, e, t);
    t = e.what == Event::Sea ? harbours(c, t) : english(t);
    News n{e.hour, "", 0, e.weight, e.cell >= 0, {}};
    if (e.what == Event::War || e.what == Event::Note || e.what == Event::Fallen || e.what == Event::Demand) n.country = e.nation != me ? e.nation : e.other;
    if (n.placed) n.at = {c.ground->mapX(e.cell), c.ground->mapY(e.cell)};
    if (size_t i = t.find(" at "); i != std::string::npos && i + 8 < t.size() + 1 && t[i + 6] == ':') t.erase(i, 9);          // it happens in the engine's own hour
    const std::string whose = c.nations[e.nation].name;
    if (!whose.empty() && starts(t, whose + ": ")) {            // "France: Declares war" reads better as a sentence
        const size_t verb = whose.size() + 2, end = std::min(t.find(' ', verb), t.size());
        const std::string word = t.substr(verb, end - verb);
        if (word == "Is" || word == "Has" || (t[end - 1] == 's' && end > verb + 3)) t = whose + " " + char(t[verb] | 32) + t.substr(verb + 1);
    }
    const bool ours = c.friends(me, e.nation), foe = c.enemies(me, e.nation);
    int kind = -1;
    bool told = false, great = false;                           // a slip, and the clock goes on; or it stands: slips.hpp
    switch (e.what) {
    case Event::War: n.weight = 3, n.mark = e.other == me ? 2 : 0, kind = follows(c, e) ? -1 : e.other == me || (!ours && c.enemies(me, e.other)) ? WarDeclared : -1, told = kind < 0 && e.nation != me && (e.other == me || (!c.war(me) && idOf(c, me) != "DE" && !follows(c, e) && (c.seat(e.nation) >= 0 || c.seat(e.other) >= 0))); break;       // two from beyond the map: the diary has it. Wars among others go into the diary only, but whoever is at peace himself is told
    case Event::TownFalls: n.mark = ours ? 1 : foe ? 2 : 0, kind = ours ? TownTaken : foe ? TownLost : -1; great = heed(Matter::CapitalFalls) == Heed::Stops && std::any_of(c.ground->cities.begin(), c.ground->cities.end(), [&](auto& k) { return k.capital && k.cell == e.cell; }) && !(e.nation != c.law[size_t(e.cell)] && c.nations[c.law[size_t(e.cell)]].fallen); break;
    case Event::Lost: case Event::Interned:
        // Where: "31st Infantry Division Calabria lays down its arms" said it in Rome, and nobody could guess that it was in the desert. A sector of works bears the name of its place.
        if (e.nation == me && e.cell >= 0 && e.unit >= 0 && c.types[size_t(c.units[size_t(e.unit)].type)].kind != Type::Fortress) { const std::string at = english(c.place(e.cell)); t += (at.find(" of ") == std::string::npos ? " at " : " ") + at; }
        n.mark = ours ? 2 : foe ? 1 : 0, kind = e.nation == me ? FormationLost : foe ? EnemyLost : -1;
        if (e.nation != me && e.unit >= 0) if (const std::string who = people(whose); t.find(who) == std::string::npos) t = who + " " + t;       // their numbers are the same as ours
        break;
    case Event::FallsBack: case Event::Stuck: n.mark = 2, told = e.nation == me && e.weight >= 2 && e.cell >= 0 && c.ground->south() && c.ground->desert[size_t(e.cell)]; break;      // in the desert bread is a matter of days: a slip, not a line in the diary
    case Event::Fallen:
        if (t.starts_with("The war in ")) { n.weight = 3, n.mark = 0; break; }              // a country is one again: split.cpp
        n.mark = foe ? 1 : 2, t = whose + (c.nations[e.nation].foes ? " lays down its arms" : " signs an armistice"), great = heed(Matter::CountryFalls) == Heed::Stops && !(idOf(c, me) == "DE" && whose == "Poland"); break;        // that one has a sheet of its own
    case Event::Treaty: n.mark = 1, n.weight = 3, great = true; break;
    case Event::Exile: case Event::Freed: n.mark = ours ? 1 : 2, n.weight = 3, told = true; break;         // the front page, if it concerns us: moments.cpp
    case Event::Broken: n.mark = 2, n.weight = 3, told = true; break;
    case Event::Done:                                           // an army where he sent it: always a slip, whatever he has set for the rest
        n.mark = 1, kind = OrderDone;
        if (e.hq >= 0 && e.nation == me && c.hqs[size_t(e.hq)].level > 0 && t.find(" has reached ") != std::string::npos && !warHolds_[OrderDone]) kind = -1, told = true;
        break;
    case Event::Line:                                           // lull.cpp: what patrols and raids bring has a slip of its own; the week of each army stands on the sheet of quiet fronts
        if (e.cell < 0 || e.nation != me) return;               // an ally's patrols are his business
        n.weight = e.weight;                                    // the week of each army stands on the sheet of quiet fronts, and here for whoever looks closely
        break;
    case Event::Front: n.mark = 2, told = true, great = heed(matterOf(c, e)) == Heed::Stops; break;          // campaign/front.cpp: a hole, a pocket, or no front any more
    case Event::Asks:
        if (c.waits && (e.weight == 0 || (e.hq >= 0 && c.hqs[size_t(e.hq)].wants != Hq::Nothing))) {      // orders.cpp lays it before him; whatever else asks does so as ever
            if (!e.weight) return;                   // it only waits: the slip says so
            if (t.find(" has reached ") != std::string::npos) n.mark = 1, g.report("slip: " + t);
            break;
        }
        kind = StaffAsks, asking_ = e.hq;
        break;
    case Event::Shore:                                          // landing.cpp: our own preparations, and what happens on the beaches
        n.mark = ours ? e.weight >= 3 ? 1 : 0 : foe ? 2 : 0, told = e.weight >= 2, great = e.weight >= 3 && (e.nation == me || e.other == me);
        break;
    case Event::Arrives: told = e.other == me && e.nation != me && ours && e.weight >= 2; break;       // an ally's troops: that they come, the first ashore, and that they go. allies.cpp
    case Event::Note: told = e.nation == me && e.weight >= 2 && e.text.starts_with("The manoeuvres "); break;
    case Event::Secret:                                         // service.cpp: what our own service has heard; its small news stand in the diary
        if (e.nation != me) return;
        n.weight = e.weight, told = e.weight >= 2;
        break;
    case Event::Person: n.mark = foe ? 1 : e.nation == me ? 2 : 0, told = e.nation == me && e.weight >= 2; if (t.find(" takes command ") != std::string::npos || t.find(" promoted ") != std::string::npos || t.find(" now commands ") != std::string::npos) n.mark = 0; break;      // people.cpp: one of ours lost has a slip; what he has decided himself stands in the diary
    case Event::Word: told = true; break;                       // an ally's answer to what he has asked: allies.cpp
    case Event::Demand: n.mark = 2, kind = WarDeclared; break;
    default: break;
    }
    if (t.find("Historical date of the attack") != std::string::npos) {       // a note of whoever made the table
        if (!e.other) return;
        t = whose + " attacks " + the(c.nations[e.other].name);
    }
    // What did not come about: the player knows what he called off, and of others only what they do is news.
    if (t.find(" does not act, for the condition does not hold: ") != std::string::npos) return;
    if (const size_t no = t.find(" does not: "); no != std::string::npos) {
        if (e.nation != me) return;
        t = e.other ? "The attack on " + the(c.nations[e.other].name) + " is called off" : "The order is not given: " + t.substr(no + 11);
    }
    // Its word to one we are at war with already comes before all other reasons.
    auto stands = [&]() -> std::string {
        const int by = c.cabinets ? c.cabinets.power[e.nation] : -1, us = c.cabinets ? c.cabinets.power[me] : -1;
        if (by < 0 || us < 0) return "";
        std::string whom;                                       // those we have attacked; France fights as well, but not for that is Britain at war
        const auto& d = *c.cabinets.data;
        for (size_t q = 0; q < d.questions.size(); ++q) if (const auto& k = c.cabinets.states.crisis(int(q)); k.claimant == us && k.fought && d.questions[q].target >= 0) if (const int p = d.questions[q].target; p != by && c.cabinets.states.stands(by, p, us)) if (const std::string name = the(d.powers[size_t(p)].name); whom.find(name) == std::string::npos) whom += (whom.empty() ? "" : " and ") + name;
        return whom;
    };
    // What a government makes ready for: "France will fight: it trusts Germany no longer; ..." does not say for whom.
    if (const size_t fights = t.find(" will fight: "); fights != std::string::npos) if (const std::string whom = stands(); !whom.empty()) t = t.substr(0, fights) + " will fight for " + whom + ", as it promised.";
    // A war: who, against whom, and why, for somebody who does not know the summer of 1939.
    std::string why, reason;                                    // reason: its own, for the front page; why also says how it stands to us
    if (e.what == Event::War) {
        // "France declares war on Germany: it has given ...; it trusts ...", or the older "... on Germany. France will fight: it trusts ..."
        const size_t dot = t.find(". "), first = t.find(": ");
        if (const size_t cut = std::min(dot, first); cut != std::string::npos) {
            why = capital(t.substr(cut + 2)), t.resize(cut);
            // "Italy: Italy attacks Greece from Albania" is its own sentence, and was "Italy goes to war" with the deed behind it.
            if (t == whose && (starts(why, whose + " attacks ") || starts(why, whose + " invades "))) { t = why.back() == '.' ? why.substr(0, why.size() - 1) : why, why.clear(); }
            if (t == whose) t += " goes to war";                    // "Szechwan: fight Japan beside Chiang": a name alone says nothing
            if (const size_t colon = why.find(": "); cut == dot && colon != std::string::npos) why = capital(why.substr(colon + 2));
            if (!why.empty() && why.back() != '.') why += '.';
        }
        reason = why;
        const int by = c.cabinets ? c.cabinets.power[e.nation] : -1, us = c.cabinets ? c.cabinets.power[me] : -1;
        if (e.other == me) { if (const std::string whom = stands(); why.find(" its word") == std::string::npos && !whom.empty()) why = "It promised to defend " + whom + "."; }
        else if (e.nation == me) {                              // our own word: for whom, and no reasons of state
            if (starts(t, whose + " attacks ")) t = "We attack " + t.substr(whose.size() + 9);
            else if (starts(t, whose + " invades ")) t = "We invade " + t.substr(whose.size() + 9);
            else if (t.find(" declares war on ") != std::string::npos) {
                t = "We declare war on " + the(c.nations[e.other].name), why.clear(), kind = WarDeclared;
                const int him = c.cabinets ? c.cabinets.power[e.other] : -1;
                if (us >= 0 && him >= 0) for (size_t q = 0; q < c.cabinets.data->questions.size(); ++q) if (const auto& k = c.cabinets.states.crisis(int(q)); k.claimant == him && k.fought)
                    if (const int p = c.cabinets.data->questions[q].target; p >= 0 && p != us && c.cabinets.states.vouched(us, int(q), him)) why = "We have promised to defend " + the(c.cabinets.data->powers[size_t(p)].name) + ".";
            }
        }
        else if (by >= 0 && us >= 0 && c.enemies(me, e.other) && !c.enemies(me, e.nation)) why = std::string(c.cabinets.states.since("pactberlin") >= 0 && c.nations[e.nation].name == "Soviet Union" && idOf(c, me) == "DE" ? "It is taking the land east of the line that Berlin and Moscow agreed on. It is not at war with us." : "We have the same enemy now.");
    }
    // Our own country is "we".
    if (e.what == Event::Note && e.nation == me && starts(t, whose + " ")) t = "We" + phrase::ours(t.substr(whose.size()));
    if (e.what == Event::Note && e.nation == me && starts(t, whose + ": ") && t.size() > whose.size() + 2) t = capital(t.substr(whose.size() + 2));       // his own diary: whose it is he knows
    if (e.what == Event::TownFalls && e.nation == me) for (auto [by, we] : {std::pair{" falls to ", "We take "}, {" is retaken by ", "We retake "}}) if (const size_t i = t.find(by + whose); i != std::string::npos) t = we + t.substr(0, i);
    if (e.what == Event::Treaty) for (auto [does, we] : {std::pair{" signs an armistice with ", "We sign an armistice with "}, {" signs a peace treaty with ", "We sign a peace treaty with "}}) if (const size_t i = t.find(does); i != std::string::npos) {
        const std::string whom = t.substr(i + std::string(does).size()), own = the(c.nations[me].name);
        if (e.nation == me) t = we + whom;
        else if (whom == own) t = we + the(whose);
    }
    if (const std::string own = " is freed by " + c.nations[me].name; e.what == Event::TownFalls && t.ends_with(own)) t = "We free " + t.substr(0, t.size() - own.size());
    // Ghent fell and Liège fell, two days after Belgium had laid down its arms.
    if (e.what == Event::TownFalls && e.cell >= 0 && e.nation != c.law[size_t(e.cell)] && c.nations[c.law[size_t(e.cell)]].fallen) {
        if (const size_t i = t.find(" falls to "); i != std::string::npos) t = whose + " occupies " + t.substr(0, i);
        else if (e.nation == me && t.starts_with("We take ")) t = "We occupy " + t.substr(8);
    }
    if (e.what == Event::War || e.what == Event::Note || e.what == Event::TownFalls || e.what == Event::Fallen) {
        for (const char* w : {"United Kingdom", "Soviet Union", "Netherlands"}) for (size_t i = 0; (i = t.find(w, i)) != std::string::npos; i += 5) if (i < 4 || (t.compare(i - 4, 4, "the ") && t.compare(i - 4, 4, "The "))) t.insert(i, i ? "the " : "The ");
    }
    if (e.what == Event::Note && e.cell < 0 && e.nation != me && !whose.empty() && t.find(whose) == std::string::npos && t.find(people(whose)) == std::string::npos) t = whose + ": " + t;       // whose law it is
    n.text = why.empty() ? t : t + ". " + why;
    n.text = capital(plain(n.text)), n.small = e.weight == 0 && (e.what == Event::Line || e.what == Event::Sea || e.what == Event::Raid || e.what == Event::FallsBack);
    if (g.front && t.find(": the record is on the page") != std::string::npos) return;       // it comes as a paper, record.cpp
    if (e.what == Event::Arrives && t.find(" flies supplies to ") != std::string::npos) return;       // every morning, by every group: that is the air force's paper, not the diary
    if (g.trace && c.hour - e.hour < 24 && warHeard_ >= warOld_ && ((kind == WarDeclared && (e.other == me || e.nation == me) && warHolds_[WarDeclared] == 2) || (matterOf(c, e) != Matter::kAll && e.what != Event::Asks && e.nation == me && heed(matterOf(c, e)) == Heed::Stops))) owed_.push_back({c.hour, n.text});
    if (e.what == Event::Sea && t.find(" mines laid ") != std::string::npos) n.weight = 0, n.small = true;
    n.others = e.nation != me && e.other != me && (e.what == Event::Sea || e.what == Event::Raid || e.what == Event::Note || e.what == Event::Lost || e.what == Event::Interned);
    if (e.what == Event::Note && e.nation >= kFar && e.other != me) n.afar = t.find(" million people live under ") != std::string::npos ? 2 : 1;
    // A town that changes hands again within two days is fought over: one line that says so, in the place of three that take each other back.
    bool again = false;
    if (e.what == Event::TownFalls && e.cell >= 0) {
        n.town = e.cell;
        for (auto old = c.events.rbegin(); old != c.events.rend() && old->hour > e.hour - 48; ++old) again |= old->what == Event::TownFalls && old->cell == e.cell && old->nation != e.nation && old->hour <= e.hour;
        if (again) {
            for (auto& o : news_) if (o.town == e.cell && o.hour > e.hour - 72) o.weight = 0, o.small = true;
            const std::string town = c.townAt(e.cell);
            n.text = english(town.empty() ? c.place(e.cell) : town) + " is fought over, and in " + (e.nation == me ? "our" : c.adjective(e.nation)) + " hands since " + say("%02d:00", e.hour % 24), kind = -1, great = false, n.weight = std::min(n.weight, 1);
        }
    }
    // One attack on three countries is three wars and one line: "We attack France through Belgium, the Netherlands and Luxembourg" stood there three times.
    if (e.what != Event::War || std::none_of(news_.rbegin(), news_.rbegin() + std::min<ptrdiff_t>(ptrdiff_t(news_.size()), 6), [&](const News& o) { return o.hour == n.hour && o.text == n.text; })) news_.push_back(n);
    const bool fresh = warHeard_ >= warOld_ && c.hour - e.hour < 24;       // not read up after a war has been opened
    if (e.what == Event::Fought && fresh && e.nation == me) boutOver(g, e);
    if (e.what == Event::Line && fresh) lullHear(g, e);         // what he had not read then lies in the file: desk.cpp
    if (n.mark == 2 && n.weight > 1 && aloft_ && fresh) sound::play(sound::Cue::Telephone);
    else if (n.weight > 1 && aloft_ && fresh) typed();
    if (fresh && !again && this->great(g, e, e.what == Event::War && e.other != me && e.nation != me ? reason : why)) {                      // on the front page, moments.cpp; at a battle a slip says so, and the page lies there when he is back
        if (!owed_.empty() && owed_.back().second == n.text) owed_.pop_back();
        hush(g);
        if (aloft_) g.report("war held: " + t); else tellNow(g, t, why, n.at);
    }
    else if (great && fresh) tellNow(g, t, why, n.at);
    else if (kind >= 0) { if (fresh) warHappens(g, WarHappening(kind), t, n.at, why); }       // what was there when this war was opened has been told
    else if (told && fresh) t = capital(t), call(g, t, why, n.at), sound::play(sound::Cue::Telegram), g.report("slip: " + t);
}

// Something that stops the clock at once. What comes in the same hour is written below what lies there already: none of it is lost.
void Ui::tellNow(app::Game& g, const std::string& text, const std::string& why, Spot at) {
    hush(g);
    const bool same = !wire_.empty() && nowAt_ == g.minutes() && wireOpens_ == Nothing;
    const std::string was = same ? wire_ : "", below = same ? wireSays_ : "";
    call(g, was.empty() ? text : was + (was.back() == '.' ? " " : ". ") + text, below.empty() || below == why ? why : why.empty() ? below : below + " " + why, at);
    nowAt_ = g.minutes(), sound::play(sound::Cue::Telephone), g.report("war held: " + text);
}
// It has been read, and nothing else lies there: the clock that ran before goes on.
void Ui::newsDone(app::Game& g) { if (g.paused && newsAt_ == g.minutes() && !modal() && !ask_ && !pool_ && !lull_ && !slips_.his() && found_.empty() && step_ < 0) g.paused = false; }
void Ui::hush(app::Game& g) { if (!g.paused) newsAt_ = g.minutes(); g.paused = true; }
void Ui::warHappens(app::Game& g, WarHappening k, const std::string& text, Spot at, const std::string& why) {
    // The report of each morning is under its button from the fourth on: a slip a day says nothing any more.
    if (k == MorningReport && !warHolds_[k] && mornings_.size() > 4) { g.report("slip: " + text); return; }
    const int hold = warHolds_[k];
    if (k == WarDeclared && hold == 2) return tellNow(g, text, why, at);          // each of them, also when the last news has only just stopped the clock
    if (g.paused && k != MorningReport) return;
    if (hold == 2) hush(g);
    else if (hold == 1 && g.pace.hold(60)) {}                   // a minute a second for a moment, and on
    else if (k != MorningReport && k != StaffAsks) return;
    call(g, text, k == StaffAsks && asking_ >= 0 ? "Until you answer it follows its own plan." : why, at, k == MorningReport ? MorningPaper : k == StaffAsks ? StaffPaper : Nothing);
    sound::play(sound::Cue::Telegram);
    g.report((hold ? "war held: " : "slip: ") + text);
}

// How it ended for him.
static const char* ending(int end) {
    static const char* const how[] = {"", "it has surrendered", "it has signed an armistice", "it has made peace", "it has no enemies left"};
    return how[end];
}
void Ui::warUpdate(app::Game& g) {
    // The account of his own war, when another sheet has been put away: the campaign in Poland may end in the same hour. The long one comes after it, and not over the front page.
    if (g.war && accountDue_ && !end_ && stories_.empty() && !modal()) accountDue_ = false, reviewOpen(g, 0);
    g.reckoned = !account_.open && !accountDue_ && !end_ && !fronts();
    if (!g.war) return;
    Campaign& c = *g.war;
    if (c.hour < warHour_ || c.events.size() < warHeard_) warBegin(g);         // it was begun again
    for (; warHeard_ < c.events.size(); ++warHeard_) hear(g, Event(c.events[warHeard_]));
    // The years of peace have their own speeds. While a crisis of ours lasts the days go by a little more slowly, a day in eight seconds at the most, and as before when it is over:
    // at the speeds of a war the two weeks after the Rhineland took ten minutes in which nobody asked him anything.
    const bool still = calm(g), war = c.war(g.nation);
    g.pace.peace = !war;
    if (!war && !still && crisisWas_ < 0) crisisWas_ = g.pace.notch[2], g.pace.notch[2] = std::min(1, g.pace.notch[2]);
    if ((still || war) && crisisWas_ >= 0) { if (g.pace.notch[2] == std::min(1, crisisWas_)) g.pace.notch[2] = crisisWas_; crisisWas_ = -1; }
    if (seenHour_ != c.hour) {
        seen_.clear(), seenHour_ = c.hour;
        for (auto& k : c.sightings(g.nation)) seen_[k.unit] = k;
        clashes_ = battlefield::clashes(c, g.nation);
        boutsHour(g);
    }
    std::erase_if(g.formations, [&](int k) { return k < kStaff && (c.friends(g.nation, c.units[size_t(k)].nation) ? c.units[size_t(k)].gone_() : !sighted(k)); });
    if (mornings_.empty()) mornings_.push_back({c.hour, c.nations, c.frozen});
    decisions(g), landsHear(g), seaWatch(g);
    if (aimsAt_ != c.hour && g.front) aimsHour(g);
    weeksTell(g), labTell(g);
    storyLay(g);
    slips_.tend(around(g));                                     // before anybody lays another
    staffsAsk(g), lullHour(g);
    if (c.hour == warHour_) return;
    storyHour(g);
    // Every hour that has passed.
    for (int h = std::max(warHour_ + 1, c.start); h <= c.hour; ++h) if (h % 24 == morningAt_) {
        mornings_.push_back({h, c.nations, c.frozen});
        const bool war = c.war(g.nation);
        if (h == c.hour) dayDone(g, h);
        bool any = war && c.warAge() < 40 * 24;                            // in the quiet months only when there is something to say
        for (auto& n : news_) any |= war && n.hour > h - 24 && n.hour <= h && n.weight > 0;        // in peace the papers say what there is to say
        if (any && c.hour - h < 24) warHappens(g, MorningReport, "Morning report, " + dateOf(h / 24), {});
    }
    if (c.hour % 24 == 5 && c.since() > 24) autosave(g, say("auto-%d", c.hour / 24 % 3));
    warHour_ = c.hour;
    if (account_.step(c.nations, g.nation, c.hour)) accountDue_ = true, g.report(std::string("war over: ") + ending(account_.end));
    if (endShown_ || idOf(c, g.nation) != "DE") return;         // Germany after Poland: what comes next is asked of him then, desk.cpp and crisis.cpp
    for (auto& n : c.nations) if (n.name == "Poland" && n.fallen) endShown_ = true, g.report("campaign over");
}

// ---- Mouse and keys ---------------------------------------------------------------------------------------------------
int Ui::counterAt(const app::Game& g, float x, float y) const {
    for (size_t i = g.counters.size(); i-- > 0;) if (auto& k = g.counters[i]; Rect{k.x0, k.y0, k.x1, k.y1}.has(x, y)) return int(i);
    return -1;
}
bool Ui::warDown(float x, float y, int button, app::View& v, app::Game& g) {
    if (tool_ == Tool::WarAttack || tool_ == Tool::WarLine || tool_ == Tool::WarFront) {   // with a tool in hand both buttons paint
        Spot at;
        if (!drawing_ && v.pick(x, y, at.x, at.y)) paintBegin(v, g, at);
        return true;
    }
    if (button == SDL_BUTTON_RIGHT) return rightDown_ = true;
    if (int n; countries_ && papers_ && tool_ == Tool::None && landAt(v, g, x, y, n)) { openLand(g, n), onPaper_ = true; return true; }       // the map is a picture of countries now
    if (tool_ == Tool::Air) { Spot at; if (v.pick(x, y, at.x, at.y)) seaBegin(at); return true; }
    if (tool_ == Tool::Sea) { Spot at; if (v.pick(x, y, at.x, at.y)) seaBegin(at); return true; }
    Spot at;
    const bool land = v.pick(x, y, at.x, at.y);
    if (tool_ == Tool::Stretch) { if (land) stretchPoint(g, at); tool_ = Tool::None, onPaper_ = true; return true; }
    if (tool_ == Tool::Raid) { if (land) raidPoint(g, at); tool_ = Tool::None, onPaper_ = true; return true; }
    if (tool_ == Tool::Move || tool_ == Tool::Attack || tool_ == Tool::Rail) {
        if (land) sendDivisions(g, tool_ == Tool::Attack ? Mission::Attack : Mission::Hold, at, tool_ == Tool::Rail);
        tool_ = Tool::None, onPaper_ = true;
        return true;
    }
    if (const Grip k = warGripAt(v, g, x, y)) { remember(), grip_ = k; return true; }
    return boxing_ = true;
}
bool Ui::warUp(float x, float y, int button, int clicks, app::View& v, app::Game& g) {
    Campaign& c = *g.war;
    const int on = counterAt(g, x, y);
    if (drawing_) { paintEnd(g); return true; }
    if (seaDraws_ && tool_ == Tool::Air) {                      // a click, or a stroke round some land
        seaDraws_ = false;
        if (moved_ && length(seaStroke_) > 25000) airStroke(g, seaStroke_); else airPoint(g, x, y, airWhat_);
        seaStroke_.clear(), tool_ = Tool::None;
        return true;
    }
    if (seaDraws_) { seaEnd(g); return true; }
    if (button == SDL_BUTTON_RIGHT) {
        if (!rightDown_) {                                      // on the paper of the armies: divisions in hand go to that one
            if (const Hot* h = hot(x, y); onPaper_ && h && h->hq >= 0 && !bandOf(g).empty()) joinsAt(g, h->hq);
            return onPaper_;
        }
        rightDown_ = false;
        if (moved_) return true;
        if (tool_ != Tool::None) { tool_ = Tool::None; return true; }
        if (openAir(g) >= 0) return airPoint(g, x, y, Sortie::Rest);
        if (openSea(g) >= 0) return seaPoint(g, x, y);
        if (openFleet(g) >= 0) return fleetPoint(g, x, y);
        if (on >= 0 && g.counters[size_t(on)].key >= kStaff && commanded(g, g.counters[size_t(on)].key) && !(mod_ & SDL_KMOD_CTRL) && joinsAt(g, g.counters[size_t(on)].key - kStaff)) return true;       // divisions on an army: they join it
        Spot to;
        if (!v.pick(x, y, to.x, to.y)) return true;
        if (on >= 0) if (auto& k = g.counters[size_t(on)]; k.key < kStaff && sighted(k.units[0])) to = spot(g, sighted(k.units[0])->cell);
        const int cell = square(g, to);
        if (!(mod_ & SDL_KMOD_CTRL) && cell >= 0 && c.passes(g.nation, c.owner[size_t(cell)]) && lodge(g, to)) return true;        // in peace
        if (landPoint(g, to)) return true;                     // over the sea: landing.cpp
        const bool enemy = (mod_ & SDL_KMOD_CTRL) || (cell >= 0 && c.against(g.nation, c.owner[size_t(cell)]));
        if (const int h = openHq(g); h >= 0) {                  // for a headquarters it is a pencil mark, to be signed
            if (cell < 0) { refusal_ = "There is no land there", refusedAt_ = -1; return true; }
            remember();
            Directive& d = pencil(g, h);
            d.against = {}, d.from = d.to = -1;                  // another order than the front it held
            if (enemy) { const double wide = width(g, d); d.stance = Stance::Attack, d.objective = cell, d.axis.clear(), d.line.clear(), bounds(g, h, d, wide); }
            else {
                const Base b = base(g, h);
                const double dx = to.x - b.at.x, dy = to.y - b.at.y, l = std::hypot(dx, dy) + 1, w = b.wide * 0.6;
                const int e0 = square(g, {to.x - dy / l * w, to.y + dx / l * w}), e1 = square(g, {to.x + dy / l * w, to.y - dx / l * w});
                d = {}, d.stance = Stance::Hold, d.line = {e0 >= 0 ? e0 : cell, e1 >= 0 ? e1 : cell};
            }
            sound::play(sound::Cue::Pencil);
            return true;
        }
        if (inHand(g).size() > 1) { refusal_ = "Draw one line for all of them: X to attack, C to hold", refusedAt_ = -1; return true; }
        sendDivisions(g, enemy ? Mission::Attack : Mission::Hold, to, false);
        return true;
    }
    if (button == SDL_BUTTON_LEFT && grip_) { grip_ = NoGrip; return true; }
    if (button != SDL_BUTTON_LEFT) return false;
    if (!boxing_) return onPaper_;
    boxing_ = false;
    const bool add = (mod_ & SDL_KMOD_SHIFT) != 0;
    auto& chosen = g.formations;
    // Several at once only of our own country: of the others we have a report each, and no sum.
    auto toggle = [&](int k) { if (!commanded(g, k)) { chosen = {k}; return; } std::erase_if(chosen, [&](int o) { return !commanded(g, o); }); if (auto it = std::find(chosen.begin(), chosen.end(), k); it != chosen.end()) chosen.erase(it); else chosen.push_back(k); };
    if (moved_) {
        const Rect r{std::min(x, pressX_), std::min(y, pressY_), std::max(x, pressX_), std::max(y, pressY_)};
        if (!add) chosen.clear();
        for (auto& k : g.counters) {
            if (!r.has((k.x0 + k.x1) / 2, (k.y0 + k.y1) / 2)) continue;
            if (k.key >= kStaff) { if (commanded(g, k.key) && std::find(chosen.begin(), chosen.end(), k.key) == chosen.end()) chosen.push_back(k.key); }
            else for (int i : k.units) if (commanded(g, i) && std::find(chosen.begin(), chosen.end(), i) == chosen.end()) chosen.push_back(i);
        }
        return true;
    }
    if (const int ship = on < 0 ? seaAt(g, x, y, true) : -1; ship >= 0) {       // the fleet it belongs to; once that is in hand, the squadron itself
        const auto& q = c.sea.squadrons[size_t(ship)];
        if (q.nation == g.nation && q.fleet >= 0 && openFleet(g) != q.fleet && g.squadron < 0) takeFleet(g, q.fleet); else chooseSea(g, ship);
        return true;
    }
    if (g.squadron >= 0) chooseSea(g, -1);
    if (on < 0) {
        if (apart_ && !unitsAt(v, g, x, y).empty()) { apart_ = false; return true; }        // back to the battle beside it
        if (const Other o = otherAt(v, g, x, y); o.stand >= 0 && takeOther(g, o, add)) return true;
        if (!add) chosen.clear();
        Paint p(v);                                             // a cross on the map: whoever of ours fights there
        if (v.camera.dist < 900e3) for (auto& k : clashes_) if (const Pixel q = p.at(spot(g, k.cell)); q.ok && std::hypot(q.x - x, q.y - y) < 14 * v.scale)
            for (auto* l : {&k.attackers, &k.defenders}) for (int i : *l) if (chosen.empty() && commanded(g, i)) chosen = {i};
        return true;
    }
    const auto& k = g.counters[size_t(on)];
    if (k.key >= kStaff) {
        if (add) toggle(k.key); else chosen = {k.key};
        return true;
    }
    if (clicks >= 2 && k.units.size() > 1 && commanded(g, k.units[0])) { chosen.assign(k.units.begin(), k.units.end()); return true; }          // the whole stack
    if (add) { toggle(k.units[0]); return true; }
    // The next one of the stack, each time it is clicked.
    size_t next = 0;
    if (chosen.size() == 1) for (size_t i = 0; i < k.units.size(); ++i) if (k.units[i] == chosen[0]) next = (i + 1) % k.units.size();
    chosen = {k.units[next]};
    return true;
}
// Divisions in hand and one of his staffs pointed at: the slip for its army.
bool Ui::joinsAt(app::Game& g, int hq) {
    const Campaign& c = *g.war;
    const auto all = bandOf(g);
    if (all.empty() || std::find(g.formations.begin(), g.formations.end(), kStaff + hq) != g.formations.end()) return false;
    const int army = c.hqs[size_t(hq)].level > 2 ? -1 : c.ends(hq);
    if (army < 0) { refusal_ = "That is an army group. Choose one of its armies", refusedAt_ = -1; return true; }
    if (!c.considerGroup(all, army)) { refusal_ = c.considerGroup(all, army).answer == Answer::Fortress ? "Fortress and frontier troops stay in their district" : "They already belong to that army", refusedAt_ = -1; return true; }
    bandOpen(g, army);
    return true;
}
bool Ui::letGo(app::Game& g) {                                  // back to their staffs
    bool any = false;
    Campaign& c = *g.war;
    if (const int k = openSea(g); k >= 0) {
        offers_.clear();
        if (c.sea.squadrons[size_t(k)].nation == g.nation && c.sea.squadrons[size_t(k)].held) app::releaseSea(g, k);
        return true;
    }
    if (openFleet(g) >= 0) return leaveFleet(g);
    if (const int h = openAir(g); h >= 0) {
        flights_.erase(h);
        if (c.airHqs[size_t(h)].held) c.releaseAir(h), g.report("air " + c.airHqs[size_t(h)].name + ": released");
        return true;
    }
    if (lodge_.open) { closeLodge(g); return true; }
    if (band_.open) { bandClose(g); return true; }
    if (raidAt_ >= 0) { slips_.close(kRaid, around(g)); return true; }
    auto let = [&](int h) { if (c.hqs[size_t(h)].held || c.hqs[size_t(h)].prepared) c.releaseHq(h), pencils_.erase(h), any = true, g.report("directive " + c.hqs[size_t(h)].name + ": released"); };
    for (int k : g.formations) if (k >= kStaff && commanded(g, k)) {
        let(k - kStaff);
        if (c.hqs[size_t(k - kStaff)].level > 2) for (auto& w : inHand(g)) for (int up = c.hqs[size_t(w.hq)].parent, n = 0; up >= 0 && n < 8; up = c.hqs[size_t(up)].parent, ++n) if (up == k - kStaff) { let(w.hq); break; }      // a group has given it to its armies
    }
    if (c.waits) for (int k : g.formations) if (k >= kStaff && commanded(g, k) && waitsOrRuns(g, k - kStaff)) c.trust(k - kStaff), dutyOf_.erase(k - kStaff), any = true, g.report("directive " + c.hqs[size_t(k - kStaff)].name + ": to its staff");
    for (int k : g.formations) for (int i : k < kStaff ? std::vector<int>{k} : under(g, k - kStaff))
        if (commanded(g, i) && (c.units[size_t(i)].held || (!c.war(g.nation) && c.displaced(c.units[size_t(i)])))) {
            if (const Reply r = c.release(i); !r) refusal_ = capital(r.answer == Answer::Neutral ? "its old garrison is no longer ours" : campaign::words(r.answer)), refusedAt_ = -1, any = true; else any = true, g.report("division " + c.units[size_t(i)].name + ": released");
        }
    return any;
}
// Home: first to where the war is, and from there to all of Europe.
bool Ui::toFront(app::Game& g) {
    double x = 0, y = 0, n = 0;
    const Campaign& c = *g.war;
    for (auto& q : c.hqs) if (q.nation == g.nation && q.level == 2 && q.stance == Stance::Attack && c.war(g.nation)) if (const Base b = base(g, int(&q - c.hqs.data())); b.divisions) x += b.at.x, y += b.at.y, ++n;
    if (!n) {                                                   // nobody attacks: to his own country, and from there to all of Europe
        if (lookDist_ < 3.2e6 && lookDist_ > 9e5) return false;
        g.formations.clear(), overOwn(g);
        return true;
    }
    x /= n, y /= n;
    if (std::fabs(std::log(lookDist_ / 1.15e6)) < 0.25 && std::hypot(x - lookX_, y - lookY_) < 250e3) return false;       // there already
    g.formations.clear(), g.lookAt(x, y, 1.15e6);
    return true;
}
bool Ui::warKey(int code, int k, app::View& v, app::Game& g) {
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9 && (mod_ & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT))) return true;
    if (mod_ & SDL_KMOD_CTRL) return k == SDLK_Z && undo();
    switch (k) {
    case SDLK_HOME: return toFront(g);
    case SDLK_ESCAPE:
        if (tool_ != Tool::None || drawing_) tool_ = Tool::None, drawing_ = false, live_ = {};
        else if (lodge_.open) closeLodge(g);
        else if (beach_.open) landClose(g);
        else if (band_.open) bandClose(g);
        else if (course_ >= 0) course_ = -1;
        else if (dropHand(g)) {}
        else if (seaPage_ || airPage_) seaPage_ = airPage_ = false;
        else if (openSea(g) >= 0) { if (offers_.empty()) chooseSea(g, -1); else offers_.clear(); }
        else if (const int f = openFleet(g); f >= 0) { if (giving_) giving_ = false; else if (!standings_.erase(f)) takeFleet(g, -1); }
        else if (const int a = openAir(g); a >= 0) { if (giving_) giving_ = false; else if (!flights_.erase(a)) airHq_ = -1, airPick_.clear(); }
        else if (!g.formations.empty()) g.formations.clear();
        else if (raidAt_ >= 0) slips_.close(kRaid, around(g));
        else if (lull_) lullClose(g);
        else if (aims_) aims_ = aimsCame_ = false;
        else if (countries_ && land_) land_ = 0;
        else if (skies_ || waters_ || countries_) skies_ = waters_ = countries_ = false;
        else openMenu();
        return true;
    case SDLK_RETURN: if (slips_.his()) { if (!signLodge(g) && !landSign(g)) bandSign(g); return true; }       // the slip that lies there, if he sees it, and nothing under it
        if (const int h = openHq(g); h >= 0 && g.war->hqs[size_t(h)].level > 2 && pencils_.count(h) && sign(g)) return true;
        return signSea(g) || signFleet(g) || signAir(g) || (course_ < 0 && signHand(g)) || sign(g);
    case SDLK_X: if (inHand(g).empty()) return false; tool_ = tool_ == Tool::WarAttack ? Tool::None : Tool::WarAttack; return true;
    case SDLK_Z: if ((mod_ & SDL_KMOD_SHIFT) || inHand(g).empty()) return false; tool_ = tool_ == Tool::WarFront ? Tool::None : Tool::WarFront; return true;       // Shift: back to where he was
    case SDLK_J: if (g.formations.empty() || openAir(g) >= 0 || openSea(g) >= 0) return false; if (band_.open) bandClose(g); else bandOpen(g, Band::New); return true;
    case SDLK_O: plans_ = (plans_ + 1) % 3; return true;
    case SDLK_M: case SDLK_T: case SDLK_H: {
        bool any = false;
        for (int i : g.formations) any |= (i < kStaff || (k == SDLK_M && !g.war->war(g.nation))) && commanded(g, i);          // in peace a whole army changes its garrisons
        if (!any) return false;
        if (k == SDLK_H) haltDivisions(g); else tool_ = k == SDLK_M ? Tool::Move : Tool::Attack;
        return true;
    }
    case SDLK_TAB: papers_ = !papers_; return true;
    case SDLK_L: case SDLK_BACKSPACE: return letGo(g);
    case SDLK_C: {
        if (!(mod_ & SDL_KMOD_SHIFT) && !inHand(g).empty()) { tool_ = tool_ == Tool::WarLine ? Tool::None : Tool::WarLine; return true; }        // with armies in hand it is a tool, and Shift goes to them
        std::vector<int> all;
        for (int i : g.formations) if (i < kStaff) all.push_back(i); else for (int u : under(g, i - kStaff)) all.push_back(u);
        if (all.empty()) return false;
        const Spot s = middle(g, all);
        g.lookAt(s.x, s.y, v.camera.dist > 600e3 ? 300e3 : 0);
        return true;
    }
    default: return false;
    }
}

// ---- The papers -------------------------------------------------------------------------------------------------------
void Ui::division(Paint& p, float x, float y, float h, int i, const app::Game& g, uint32_t c) const {
    const Unit& u = g.war->units[size_t(i)];
    const Sighting* k = g.war->friends(g.nation, u.nation) ? nullptr : sighted(i);
    sim::Branch b = sim::Branch::Rifle;
    switch (k ? k->kind : g.war->types[size_t(u.type)].kind) {
    case Type::Cavalry: b = sim::Branch::Cavalry; break;
    case Type::Motor: b = sim::Branch::MotorRifle; break;
    case Type::Panzer: b = sim::Branch::Tank; break;
    case Type::Fortress: b = sim::Branch::Engineer; break;
    default: break;
    }
    p.unit(x, y, h, b, c, alpha(kPaper, 0), k && !k->known);
}
static float share(const Unit& u) { return float(u.men) / float(std::max(1, u.start)); }

void Ui::warOverlay(Paint& p, app::Game& g) {
    seatTell(g);
    if (seat_.open) { seatPage(p, g), modals(p, g); return; }        // the peace table: nothing else lies there while he sits at it
    const int on = inside_ && !busy() && !hot(mx_, my_) ? counterAt(g, mx_, my_) : -1;         // hot(): the papers of the last frame are gone, so this looks at none
    g.pointed = on >= 0 ? g.counters[size_t(on)].key : -1;
    if (boxing_ && moved_) {
        const float x0 = std::min(mx_, pressX_), y0 = std::min(my_, pressY_), x1 = std::max(mx_, pressX_), y1 = std::max(my_, pressY_), s = p.s;
        const Text::Pen pen{kBlue, kHalo, 1.2f * s, 9 * s, false};
        p.t.box(x0, y0, x1, y1, alpha(kBlue, 0.10f));
        p.t.line(x0, y0, x1, y0, 1.6f * s, 1.6f * s, pen), p.t.line(x1, y0, x1, y1, 1.6f * s, 1.6f * s, pen);
        p.t.line(x0, y1, x1, y1, 1.6f * s, 1.6f * s, pen), p.t.line(x0, y0, x0, y1, 1.6f * s, 1.6f * s, pen);
    }
    landsTell(g);
    groupMarks(p, g), drawOthers(p, g), drawExercises(p, g), drawAims(p, g), drawLetters(p, g), drawBouts(p, g), drawWarGrips(p, g);
    if (drawing_) hint_ = live_.why.empty() ? live_.say : live_.why;
    clockSheet(p, g), traySheet(p, g), weeksSlip(p, g), skyTicket(p, g), daysTab(p, g), pencilSlip(p, g), telegram(p, g);
    hudBar(p, g), hudViews(p, g), groundKey(p, g);
    if (papers_) {
        armySheet(p, g);
        if (!landOf(g)) warDiary(p, g);
        landSheet(p, g);
        if (!g.formations.empty()) formationSheet(p, g);
        const auto hand = inHand(g);
        const int single = openHq(g);
        // One slip for all in hand, also when it is one army with loose divisions beside it. A mark of the staff above them has the slip of that staff, or nothing could sign or drop it.
        if (lodge_.open) lodgeSheet(p, g);
        else if (band_.open) bandSheet(p, g);
        else if (single < 0 && hand.size() == 1) handSheet(p, g);
        else if (hand.size() > 1 && !(single >= 0 && pencils_.count(single)) && (drawing_ || g.formations.size() > 1 || std::any_of(hand.begin(), hand.end(), [&](auto& w) { return pencils_.count(w.hq) || paintedFor(g, w.hq) || (w.hq != single && g.war->hqs[size_t(w.hq)].held && g.war->hqs[size_t(w.hq)].order.against); }))) handSheet(p, g);
        else if (single >= 0 && !landShown(g)) orderSheet(p, g);
        brushStrip(p, g), askSheet(p, g), poolSheet(p, g), lullSheet(p, g), raidSheet(p, g), foundSheet(p, g), labSlip(p, g);
        flightSheet(p, g);
        seaSheet(p, g), seaOrderSheet(p, g), fleetSlip(p, g), seaFightSlip(p, g);
        beachSheet(p, g), landStatus(p, g);
        if (aims_ && !labLies(g)) aimsSheet(p, g);             // a slip that asks something goes before it: it comes back after the answer
        stepsSheet(p, g), proposeSheet(p, g);
    }
    if (hot(mx_, my_)) g.pointed = -1;
    // What an order would do, while it waits for its place.
    previewUnit_ = -1;
    if ((tool_ == Tool::Move || tool_ == Tool::Attack || tool_ == Tool::Rail) && inside_ && !hot(mx_, my_)) {
        Spot at;
        for (int k : g.formations) if (k < kStaff && commanded(g, k) && previewUnit_ < 0) previewUnit_ = k;
        const int cell = previewUnit_ >= 0 && p.v.pick(mx_, my_, at.x, at.y) ? g.war->ground->cellAt(at.x, at.y) : -1;
        if (cell != previewCell_) previewCell_ = cell, preview_ = g.war->consider(previewUnit_, tool_ == Tool::Attack ? Mission::Attack : Mission::Hold, cell), oversea_ = !preview_ && preview_.answer == Answer::NoWay && cell >= 0 ? app::crossing(g, g.formations, cell) : app::Crossing{};
    } else previewCell_ = -1;
    warTag(p, g);
    modals(p, g);
}
void Ui::modals(Paint& p, app::Game& g) {
    if (morning_) morningSheet(p, g);
    if (end_) endSheet(p, g);
    if (day_) daySheet(p, g);
    if (tonight_) tonightSheet(p, g);
    if (pathsOpen_ || couldOpen_) governmentSheet(p, g);
    if (abroad_.ally) abroadSheet(p, g);
    if (person_.open) { personSheet(p, g); if (person_.open && !hint_.empty()) warTag(p, g); }           // what a line of it means, over the sheet and not under it
    if (works_.open) worksSheet(p, g);
    if (seaPage_) seaBooksSheet(p, g);
    if (airPage_) airBillSheet(p, g);
    if (lab_.open) labSheet(p, g);
    if (intel_.open) intelSheet(p, g);
    if (ordersOpen_) ordersPage(p, g);
    if (!open_.empty()) paperSheet(p, g);
    if (attack_ > 0) attackSheet(p, g);
    storySheet(p, g);
}

// A long name as people say it, for a list that has no room: "Ardennes Detachment", "Dzerzhinsk Group". The whole one stands under the pointer and on the army's own paper.
static std::string shorter(std::string n) {
    for (auto [a, b] : {std::pair{" Cavalry-Mechanised Group", " Group"}, {" Military District", " District"}, {" Expeditionary Force", " Force"}}) if (const size_t k = n.find(a); k != n.npos) return n.replace(k, std::string(a).size(), b);
    if (n.starts_with("Army Detachment of the ")) return n.substr(23) + " Detachment";
    if (n.starts_with("Army Detachment ")) return "Detachment " + n.substr(16);
    return n;
}
// The army groups and armies, and the corps of the one that is chosen.
void Ui::armySheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    struct Row { int hq, depth; };
    std::vector<Row> rows;
    int open = -1;                                              // the army whose corps are shown
    if (!g.formations.empty()) {
        int h = g.formations[0] >= kStaff ? g.formations[0] - kStaff : c.units[size_t(g.formations[0])].hq;
        while (h >= 0 && c.hqs[size_t(h)].level < 2) h = c.hqs[size_t(h)].parent;
        open = h;
    }
    bool alone = false;
    auto child = [&](int parent, int level, int depth, auto&& self) -> void {
        for (bool his : {true, false}) for (size_t i = 0; i < c.hqs.size(); ++i) {        // his own armies first
            const Hq& q = c.hqs[i];
            if (q.own != his || q.nation != g.nation || q.parent != parent || q.level < level) continue;
            const size_t at = rows.size();
            rows.push_back({int(i), depth});
            if (under(g, int(i)).empty()) { rows.resize(at); continue; }                         // dissolved, or not formed yet
            if (q.level == 3) { self(int(i), 2, depth + 1, self); if (rows.size() == at + 1 && (alone || int(i) == open)) self(int(i), 1, depth + 1, self); }       // without armies: its corps
            else if (int(i) == open) self(int(i), 1, depth + 1, self);
        }
    };
    child(-1, 2, 0, child);
    if (rows.size() == 1) {                                     // all its corps are under the ministry, as before a war
        alone = true, open = open < 0 ? rows[0].hq : open;
        rows.clear(), child(-1, 2, 0, child);
    }
    const float s = p.s, l = std::max(1.0f, s), e = kEdge * s, step = 25 * s;
    const bool land = !countries_ && !skies_ && !waters_;
    float weekLean = 0;
    const std::string week = land && c.war(g.nation) ? weekSays(g, weekLean) : "";
    // The answer first, as with the air force and the navy: how many we are, and whether they are whole.
    std::vector<Figure> top;
    bool others = false;                                        // some army has brigades or garrisons beside its divisions: they are counted beside them
    bool lacks = false;                                         // some army is short of men or shaken: only then a column for it
    if (land) {
        const Tally us = c.tally(g.nation);
        if (us.bodies()) {
            const std::string sort = c.formation(g.nation) + "s";
            top = {{us.smaller ? say("%d + %d", us.divisions, us.smaller) : std::to_string(us.divisions), us.smaller ? sort + ", others" : sort}, {thousands(us.men >= 100000 ? us.men / 1000 * 1000 : us.men), "men"}, {say("%d %%", us.percent()), "of full strength", us.percent() < 70}};
        }
        for (auto& w : rows) {
            float now = 0, full = 0, firm = 0;
            const auto all = under(g, w.hq);
            for (int k : all) now += float(c.units[size_t(k)].men), full += float(c.units[size_t(k)].start), firm += float(c.units[size_t(k)].cohesion);
            lacks |= !all.empty() && (now < full * 0.9f || firm < 700 * float(all.size()));
            others |= c.hqs[size_t(w.hq)].level < 3 && c.tally(all).smaller > 0;
        }
    }
    const float head = top.empty() ? 0 : 43 * s;
    const float line = head + (week.empty() ? 0 : 20 * s) + (land ? 43 * s : 0);      // the answer, the row of links, how the week went, and his aims beside what the column is, above the first army
    const auto& stood = stoodIdle(g);
    const size_t idle = countries_ || skies_ || waters_ ? 0 : std::min<size_t>(stood.size(), 3);
    const float below = idle ? float(idle) * step + 18 * s : 0;                                    // who stands idle, below the last army
    const size_t most = size_t(std::max(4.0f, ((g.formations.empty() || !land ? p.v.h * 0.88f : std::min(p.v.h * 0.66f, p.v.h - (unitLeast_ > 0 ? unitLeast_ : 266 * s) - 40 * s)) - (46 + kHud - 6) * s - line - below - (land && g.formations.empty() ? stepsHigh_ > 0 ? stepsHigh_ : turnHigh_ : 0)) / step)), all_ = rows.size();
    // More than there is room for: the wheel, and a line at the foot that says who is not seen, so that the numbers above it add up to the one at the head.
    const size_t shown = all_ > most ? most - 1 : most;
    armyTop_ = std::clamp(armyTop_, 0, all_ > most ? int(all_ - shown) : 0);
    std::string unseen;
    if (all_ > most && land) {
        std::vector<char> seen(c.units.size());
        std::vector<int> rest;
        int armies = 0;
        for (size_t i = 0; i < all_; ++i) if (const Hq& q = c.hqs[size_t(rows[i].hq)]; q.level < 3) { if (i >= size_t(armyTop_) && i < size_t(armyTop_) + shown) for (int k : under(g, rows[i].hq)) seen[size_t(k)] = 1; else ++armies; }
        for (size_t k = 0; k < c.units.size(); ++k) if (!seen[k] && c.units[k].nation == g.nation && !c.units[k].gone_()) rest.push_back(int(k));
        const Tally t = c.tally(rest);
        unseen = say(armies == 1 ? "%d more army: " : "%d more armies: ", armies) + std::to_string(t.divisions) + (t.smaller ? say(" +%d", t.smaller) : "");
    }
    rows.erase(rows.begin(), rows.begin() + armyTop_);
    if (rows.size() > shown) rows.resize(shown);
    float tall = float(rows.size()) * step + line + below + (unseen.empty() ? 0 : step);
    if (countries_) {                                           // as long as the list, as far as there is room
        const int n = std::max(4, landRows_);
        tall = 46 * s + std::min(float(n) * 22 * s, std::floor((p.v.h - (200 + kHud) * s) / (22 * s)) * 22 * s);
    }
    if (waters_ && !countries_) {
        tall = layFleets(p, g, kWide * s, p.v.h * (g.squadron >= 0 ? 0.55f : 0.9f) - (kHud + 6) * s);
        if (harbours_ && openFleet(g) < 0) tall = float(std::clamp<size_t>(seaList(g).size(), 1, most)) * 22 * s + 24 * s;
    }
    if (skies_ && !countries_) tall = layAir(p, g, kWide * s, p.v.h * 0.9f - (kHud + 6) * s);
    const float under_ = (kHud + 6) * s;                        // under the buttons: hud.cpp
    army_ = {e, under_, e + kWide * s, under_ + 46 * s + tall};
    const Laid laid = lay(p, 2);
    p.sheet(army_, 2);
    hots_.push_back({army_, {}, [this](int d) { armyTop_ -= d; }});
    const float x = army_.x0 + 12 * s;
    const std::string& whose = c.nations[size_t(countries_ && land_ ? land_ : int(g.nation))].name;
    p.emblem(x + 12 * s, army_.y0 + 19 * s, 12 * s, whose);
    p.title(x + 31 * s, army_.y0 + 27 * s, skies_ ? "Air force" : waters_ ? "Navy" : countries_ ? whose + " and the others" : "Army", 23, kInk, army_.x1 - x - 46 * s);
    p.t.box(x, army_.y0 + 35 * s, army_.x1 - 12 * s, army_.y0 + 35 * s + l, alpha(kInk, 0.6f));
    if (land) {
        if (!top.empty()) figures(p, {army_.x0 + 5 * s, army_.y0 + 40 * s, army_.x1 - 5 * s, army_.y0 + 81 * s}, top, [this] { tonight_ = true, sound::play(sound::Cue::Paper); }, "army:strength", capital(c.tally(g.nation).words()) + ". A click: what each side could field if war came tonight");
        deskRow(p, g, {army_.x0 + 5 * s, army_.y0 + 40 * s + head, army_.x1 - 5 * s, army_.y0 + 62 * s + head});
        hots_.push_back({{x - 4 * s, army_.y0 + 8 * s, army_.x1 - 8 * s, army_.y0 + 33 * s}, [this] { tonight_ = true, sound::play(sound::Cue::Paper); }, {}, "tonight"});
    }
    if (countries_) return countriesPage(p, g, army_);
    if (skies_) return drawFleetItems(p, army_);
    if (waters_) {
        drawFleetItems(p, army_);
        if (harbours_ && openFleet(g) < 0) seaRowsPage(p, g, {army_.x0, army_.y0 + 22 * s, army_.x1, army_.y1});
        return;
    }
    float y = army_.y0 + 38 * s + line;
    if (aimsLine(g)) drawAimsLine(p, g, {army_.x0 + 5 * s, y - 19 * s, army_.x1 - (lacks ? 126 : 62) * s, y + 2 * s});
    if (!week.empty()) {                                        // is he winning?
        const float wy = y - 24 * s;
        p.t.disc(x + 4 * s, wy - 4 * s, 4 * s, weekLean > 0.2f ? kWell : weekLean < -0.2f ? kRed : kAmber, 0), p.sign(x + 13 * s, wy, "Last 7 days: " + week, 12.5f, kInk);
    }
    const float bx = army_.x1 - 68 * s, be = army_.x1 - 12 * s, ox = lacks ? bx - 10 * s : be, nx = others ? ox - 26 * s : ox, mx = nx - 44 * s;        // the bars; what is no division ends; the divisions do; the arrow of an attack
    p.sign(ox, y - 3 * s, c.formation(g.nation) + "s", 12, kFaint, Right);
    if (lacks) p.sign(be, y - 3 * s, "strength", 12, kFaint, Right);
    for (auto& w : rows) {
        const Hq& q = c.hqs[size_t(w.hq)];
        const Rect r{army_.x0 + 5 * s, y, army_.x1 - 5 * s, y + step};
        const bool on = std::find(g.formations.begin(), g.formations.end(), kStaff + w.hq) != g.formations.end();
        if (on) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.09f));
        float men = 0, start = 0, sound = 0;
        const auto all = under(g, w.hq);
        std::array<int, 8> kinds{}, one{};
        for (int i : all) {
            const Unit& u = c.units[size_t(i)];
            men += float(u.men), start += float(u.start), sound += float(u.cohesion);
            const auto k = size_t(c.types[size_t(u.type)].kind) & 7;
            ++kinds[k], one[k] = i;
        }
        const float cy = y + step / 2, tx = x + float(w.depth) * 10 * s;
        const bool group = q.level == 3 && rows.size() > 1;     // a heading for the armies under it
        if (q.own) p.t.box(r.x0 + 1 * s, y + 3 * s, r.x0 + 5 * s, y + step - 3 * s, hue(q));
        if (group) {
            const float n = p.sign(tx, y + 17 * s, bare(q.name), 12.5f, all.empty() ? alpha(kFaint, 0.6f) : kFaint);
            p.t.box(tx + n + 8 * s, cy + 1 * s, be, cy + 1 * s + l, alpha(kRule, 0.9f));
        } else {
            const bool planned = q.level < 3 && q.plan != Hq::Plan::None, idle_ = noOrder(g, w.hq);
            if (!all.empty()) division(p, tx + 8 * s, cy, 10.5f * s, one[size_t(std::max_element(kinds.begin(), kinds.end()) - kinds.begin())], g, on ? kBlue : kInk);
            std::string name = bare(q.name);
            float size = 14;
            const float room = (planned || idle_ ? mx - 4 * s : nx - 22 * s) - tx - 21 * s;
            while (size > 12 && p.t.width(name, {size * s, 0, 0, 0.012f, Text::Sign}) > room) size -= 0.5f;
            if (p.t.width(name, {size * s, 0, 0, 0.012f, Text::Sign}) > room) { name = shorter(name); if (over(r)) hint_ = bare(q.name); }
            if (p.t.width(name, {size * s, 0, 0, 0.012f, Text::Sign}) > room) {
                while (name.size() > 6 && p.t.width(name + "\u2026", {size * s, 0, 0, 0.012f, Text::Sign}) > room) chop(name);
                name += "\u2026";
                if (over(r)) hint_ = bare(q.name);
            }
            p.sign(tx + 21 * s, y + 17 * s, name, size, all.empty() ? alpha(kFaint, 0.6f) : on ? kBlue : kInk);
            if (idle_) { p.t.disc(mx + 9 * s, cy, 5 * s, kPaper, kBlue); if (Rect{mx, y, mx + 18 * s, y + step}.has(mx_, my_)) hint_ = "It has no orders from you"; }
        }
        if (!group && !all.empty()) {
            using P = Hq::Plan;
            if (q.plan == P::Drive || q.plan == P::Trap || q.plan == P::Broad || q.plan == P::Strike) {
                const March m = q.level == 2 ? advance(g, w.hq) : March{};
                const std::string how = m.line + (m.why.empty() ? "" : ". " + m.why);
                const uint32_t ink = m.stuck ? kRed : kBlue;
                p.t.line(mx, cy, mx + 9 * s, cy, 2.5f * s, 2.5f * s, {ink}), p.t.line(mx + 8 * s, cy, mx + 17 * s, cy, 10 * s, 0, {ink});
                if (!m.line.empty() && Rect{mx - 4 * s, y, mx + 20 * s, y + step}.has(mx_, my_)) hint_ = capital(how);
            }
            else if (q.plan == P::FallBack || q.plan == P::Flee) p.t.line(mx + 17 * s, cy, mx + 8 * s, cy, 2.5f * s, 2.5f * s, {kRed}), p.t.line(mx + 9 * s, cy, mx, cy, 10 * s, 0, {kRed});
            const Tally t = c.tally(all);
            p.sign(nx, y + 17 * s, t.divisions || !t.smaller ? std::to_string(t.divisions) : "-", 13.5f, t.divisions ? kInk : kFaint, Right);
            if (t.smaller) p.sign(ox, y + 17 * s, "+" + std::to_string(t.smaller), 12, kFaint, Right);
            // Above how many of its men it has, below how firmly it holds together.
            const float part = std::clamp(men / std::max(1.0f, start), 0.0f, 1.0f), firm = std::clamp(sound / (1000 * float(all.size())), 0.0f, 1.0f);
            const bool full = part >= 0.9f, holds = firm >= 0.7f;           // nothing to see to: the number alone; the eye is to find the others
            if (!full || !holds) {
                p.t.box(bx, cy - 5 * s, be, cy + 1.5f * s, alpha(kInk, 0.13f)), p.t.box(bx, cy - 5 * s, bx + (be - bx) * part, cy + 1.5f * s, part < 0.5f ? kRed : part < 0.8f ? kAmber : full ? alpha(kInk, 0.35f) : kWell);
                p.t.box(bx, cy + 3 * s, be, cy + 5.5f * s, alpha(kInk, 0.13f)), p.t.box(bx, cy + 3 * s, bx + (be - bx) * firm, cy + 5.5f * s, firm < 0.45f ? kRed : firm < 0.7f ? kAmber : alpha(kBlue, 0.7f));
            }
            if (over(r) && mx_ > nx - 22 * s) hint_ = capital(t.words()) + say(": %s men, %.0f %% of full strength; it holds together at %.0f %%", thousands(int64_t(men)).c_str(), 100 * part, 100 * firm);
        }
        hots_.push_back({r, [this, &g, h = w.hq, view = p.v.camera.dist] {
            if (mod_ & SDL_KMOD_SHIFT) {                        // one more, or one less, as on the map
                std::erase_if(g.formations, [&](int k) { return !commanded(g, k); });
                if (!std::erase(g.formations, kStaff + h)) g.formations.push_back(kStaff + h);
                sound::play(sound::Cue::Paper);
                return;
            }
            const bool again = g.formations == std::vector<int>{kStaff + h};
            g.formations = {kStaff + h};
            if (again) { const Spot m = middle(g, under(g, h)); if (m.x != 0) g.lookAt(m.x, m.y, view > 1.2e6 ? 700e3 : 0); }
            sound::play(sound::Cue::Paper);
        }, [this](int d) { armyTop_ -= d; }, "army:" + q.name, w.hq});
        y += step;
    }
    if (!unseen.empty()) {
        const Rect r{army_.x0 + 5 * s, y, army_.x1 - 5 * s, y + step};
        if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f)), hint_ = "The wheel shows them";
        p.sign(x, y + 16 * s, unseen, 12.5f, over(r) ? kBlue : kFaint);
        const bool end = armyTop_ + int(shown) >= int(all_);
        hots_.push_back({r, [this, end, shown] { armyTop_ = end ? 0 : armyTop_ + int(shown); }, [this](int d) { armyTop_ -= d; }, "army:more"});
        y += step;
    }
    if (all_ > most) for (bool up : {true, false}) if (up ? armyTop_ > 0 : armyTop_ + int(shown) < int(all_)) {        // a small arrow where there are more
        const float ax = army_.x1 - 7 * s, ay = up ? army_.y0 + 41 * s + line : y - 6 * s, dy = (up ? -3.5f : 3.5f) * s;
        p.t.line(ax - 4 * s, ay, ax, ay + dy, 1.6f * s, kFaint), p.t.line(ax, ay + dy, ax + 4 * s, ay, 1.6f * s, kFaint);
    }
    if (!idle) return;
    p.t.box(x, y + 3 * s, army_.x1 - 12 * s, y + 3 * s + l, kRule), p.sign(x, y + 15 * s, "Waiting where you sent them", 11.5f, kFaint), y += 18 * s;
    for (size_t k = 0; k < idle; ++k, y += step) {
        const Stood& w = stood[k];
        const Rect r{army_.x0 + 5 * s, y, army_.x1 - 5 * s, y + step};
        if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
        std::string t = (w.units.size() == 1 ? bare(c.units[size_t(w.units[0])].name) : say("%zu divisions", w.units.size())) + ", " + near(g, c.ground->mapX(w.cell), c.ground->mapY(w.cell));
        while (t.size() > 4 && p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}) > army_.x1 - 12 * s - x) chop(t);
        p.sign(x, y + 15.5f * s, t, 13, kBlue);
        hots_.push_back({r, [this, &g, w] { g.formations = w.units; const Spot m = spot(g, w.cell); g.lookAt(m.x, m.y, 300e3), sound::play(sound::Cue::Paper); }, {}, say("idle:%zu", k + 1)});
    }
}

void Ui::formationSheet(Paint& p, app::Game& g) {
    if (g.formations.size() > 1) std::erase_if(g.formations, [&](int k) { return !commanded(g, k); });       // however they came together
    if (g.formations.empty()) return;
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 24 * s;
    const int first = g.formations[0];
    std::string title, small;
    std::vector<std::string> words;
    std::vector<int> all;                                       // the divisions listed
    const Unit* one = g.formations.size() == 1 && first < kStaff ? &c.units[size_t(first)] : nullptr;
    bool foe = false, held = false;
    if (one) {
        foe = !c.friends(g.nation, one->nation), title = bare(one->name);
        if (foe) {
            const Sighting& k = *sighted(first);
            static const char* const kinds[] = {"infantry", "cavalry", "mountain troops", "motorised troops", "tanks", "fortress troops"};
            title = k.name.empty() ? people(c.nations[k.nation].name) + (k.known ? std::string(" ") + kinds[int(k.kind)] : " troops") : bare(k.name), small = c.nations[k.nation].name + (k.brigade ? ", a brigade" : k.men ? ", a division" : "");
            // Who says so, and how long ago: "about" and "said to be" wherever nobody of ours has stood before it.
            static const char* const by[] = {"", ", from the air", "", ", by its wireless", ", from a message we have read", "", ", by prisoners", ""};
            const std::string where = at(near(g, c.ground->mapX(k.cell), c.ground->mapY(k.cell)));
            const int days = (c.hour - k.hour) / 24;
            std::string t = k.peacetime ? "In peacetime " + where : k.by == Report::Letter || k.by == Report::Rumour ? (k.by == Report::Letter ? "Said to be " : "Rumoured to be ") + where + (k.by == Report::Letter ? ", by an agent, on " : ", on ") + dateOf(k.hour / 24)
                : days >= 3 ? say("Last known %s, %d days ago", where.c_str(), days) + by[k.by] : say("Seen %s at %02d:00%s", where.c_str(), k.hour % 24, k.hour / 24 == c.hour / 24 ? "" : (", " + dateOf(k.hour / 24)).c_str()) + by[k.by];
            static const char* const way[] = {"east", "north-east", "north", "north-west", "west", "south-west", "south", "south-east"};
            if (k.heading >= 0) t += std::string(", marching ") + way[k.heading & 7];
            words = p.wrap(t + (k.men ? ", about " + thousands(k.men) + " men." : "."), 13.5f, inner);
        } else {
            for (int h = one->hq; h >= 0; h = c.hqs[size_t(h)].parent) if (c.hqs[size_t(h)].level < 3) small += (small.empty() ? "" : ", ") + c.hqs[size_t(h)].name;
            if (one->nation != g.nation) small = c.nations[one->nation].name;
            words = p.wrap(doing(g, *one), 13.5f, inner), held = one->held;
            if (one->nation == g.nation && hollow(g, *one)) for (auto& q : p.wrap("You took it out of the front " + at(near(g, c.ground->mapX(one->post), c.ground->mapY(one->post))) + ". Release (L) sends it back to the front.", 13.5f, inner)) words.push_back(q);
            if (one->nation == g.nation && one->origin >= 0) for (auto& q : p.wrap("It came from " + bare(c.hqs[size_t(one->origin)].name) + ".", 13.5f, inner)) words.push_back(q);
            if (unfought(g, first)) for (auto& q : p.wrap("In contact with the enemy, but there is no battle you could lead.", 13.5f, inner)) words.push_back(q);
            if (const std::string who = standing(g, first); !who.empty()) for (auto& q : p.wrap(who, 13.5f, inner)) words.push_back(q);
        }
    } else if (g.formations.size() == 1) {
        const Hq& q = c.hqs[size_t(first - kStaff)];
        foe = !c.friends(g.nation, q.nation), title = bare(q.name), small = q.own && !foe ? c.hour < q.settled ? "formed by you; its staff is settling in until " + dateOf(q.settled / 24).substr(0, dateOf(q.settled / 24).rfind(' ')) : "formed by you" : !c.persons ? q.commander.empty() ? c.nations[q.nation].name : q.commander : c.hour < q.settled && !foe ? "its staff is settling in until " + dateOf(q.settled / 24).substr(0, dateOf(q.settled / 24).rfind(' ')) : q.parent >= 0 && !foe ? "part of " + bare(c.hqs[size_t(q.parent)].name) : c.nations[q.nation].name;
        all = under(g, first - kStaff);
        words = p.wrap(foe ? say("We know of %zu of its ", all.size()) + c.formation(q.nation) + "s." : doing(g, first - kStaff), 13.5f, inner);
        if (!foe && !all.empty()) for (auto& line : p.wrap(capital(c.tally(all).words()) + ".", 13.5f, inner)) words.push_back(line);
    } else {
        for (int k : g.formations) if (k < kStaff) all.push_back(k); else for (int i : under(g, k - kStaff)) all.push_back(i);
        const Tally t = c.tally(all);
        title = t.divisions && t.smaller && !t.columns ? say("%d divisions, %d brigades", t.divisions, t.smaller) : t.smaller ? say("%d brigades", t.smaller) : say("%d ", t.divisions) + c.formation(g.nation) + "s";
    }
    int men = 0, start = 0, tanks = 0, broken = 0, guns = 0;
    float food = 0, ammo = 0, fuel = 0, sound = 0, rest = 0;
    for (int i : one ? std::vector<int>{first} : all) {
        const Unit& u = c.units[size_t(i)];
        men += u.men, start += u.start, tanks += u.tanks, broken += u.broken, guns += u.guns, held |= u.held || (!c.war(g.nation) && u.nation == g.nation && c.displaced(u));
        food += float(u.supply) / 1000, ammo += float(u.ammo) / 1000, fuel += float(u.fuel) / 1000, sound += float(u.cohesion) / 1000, rest += 1 - float(u.fatigue) / 1000;
    }
    const float n = float(std::max<size_t>(1, one ? 1 : all.size()));
    // A division that fights can be led in person: down to its companies.
    // Only what is lacking gets a bar; one line when nothing is.
    struct Need { const char* name; float v; bool bad; };
    std::vector<Need> needs;
    for (const Need& k : {Need{"Cohesion", sound / n, sound / n < 0.55f}, Need{"Food", food / n, food / n < 0.4f}, Need{"Shells", ammo / n, ammo / n < 0.4f}, Need{"Fuel", fuel / n, fuel / n < 0.3f}, Need{"Rested", rest / n, rest / n < 0.35f}}) if (k.v < 0.9f) needs.push_back(k);
    const bool well = needs.empty();
    if (one && one->dug) needs.push_back({"Dug in", float(one->dug) / 1000, false});
    const float stands = float(needs.size() + well) * 16 + (tanks + broken ? 38 : 21);
    const bool away = one && !foe && one->state == State::Away;
    const battlefield::Clash* clash = one && !foe && one->nation == g.nation && !away ? fight(g, first) : nullptr;
    const auto* open = one && !foe ? this->battle(g, first) : nullptr;
    const bool battle = open || (g.fights.empty() && (away || clash));
    const bool down = one && !foe && !battle && one->inField() && p.v.camera.dist > 15000;                    // every division can be looked at on the ground
    const bool seaward = !foe && landAway(g, one ? std::vector<int>{first} : all);         // with their back to the sea: landing.cpp
    const int whose = !one && g.formations.size() == 1 ? first - kStaff : -1;
    const float man = (one || whose >= 0) && plated(g, whose, one ? first : -1) ? 42 : 0;       // the plate of its commander: people.cpp
    const float space = (p.v.h - army_.y1) / s - 19 - man - (seaward ? 28 : 0) - (54 + float(words.size()) * 16 + 8 + (foe ? 6 : stands + 44)) - 20;        // under the list of armies
    const size_t show = one ? 0 : std::min<size_t>(all.size(), size_t(std::clamp(space / 20, 0.0f, 8.0f))), more = all.size() - (one ? 0 : show);
    const float h = (54 + man + float(words.size()) * 16 + 8 + (foe ? 0 : stands + (battle || down ? 30 : 0) + (seaward ? 28 : 0)) + float(show + (!one && more)) * 20 + (foe ? 6 : 44)) * s;
    unitLeast_ = h - float(show) * 20 * s + kEdge * s;
    const float x0 = kEdge * s, y0 = p.v.h - kEdge * s - h;
    unit_ = {x0, y0, x0 + w, y0 + h};
    const Laid laid = lay(p, 3);
    p.sheet(unit_, 3);
    hots_.push_back({unit_, {}, {}});
    const float x = x0 + 12 * s, r = x0 + w - 12 * s;
    if (one) division(p, x + 14 * s, y0 + 27 * s, 20 * s, first, g, foe ? kRed : kInk);
    const float tx = one ? x + 38 * s : x;
    p.title(tx, y0 + 27 * s, title, 23, foe ? kRed : kInk, r - tx - 14 * s), p.sign(tx, y0 + 41 * s, small, 12.5f, kFaint);
    if (held) p.t.frame(r - 11 * s, y0 + 14 * s, r, y0 + 25 * s, 1.5f * s, kBlue), p.t.box(r - 8 * s, y0 + 17 * s, r - 3 * s, y0 + 22 * s, kBlue);
    p.t.box(x, y0 + 49 * s, r, y0 + 49 * s + l, alpha(kInk, 0.6f));
    if (man > 0) plate(p, g, {x, y0 + 56 * s, r, y0 + 91 * s}, whose, one ? first : -1);
    float y = y0 + (66 + man) * s;
    for (auto& q : words) p.type(x, y, q, 13.5f, foe ? kInk : kBlue), y += 16 * s;
    y += 5 * s;
    if (!foe) {
        p.sign(x, y, thousands(men) + (men < start ? " of " + thousands(start) : "") + " men, " + std::to_string(guns) + " guns", 13), y += 17 * s;
        if (tanks + broken) p.sign(x, y, say("%d tanks ready", tanks) + (broken ? say(", %d under repair", broken) : ""), 13), y += 17 * s;
        y += 2 * s;
        if (well) p.sign(x, y, "Rested, fed and supplied", 13, kWell), y += 16 * s;
        for (auto& k : needs) p.sign(x, y, k.name, 13), p.gauge({x + 98 * s, y - 8 * s, r, y}, k.v, k.bad ? kRed : kWell), y += 16 * s;
        y += 4 * s;
    }
    memberTop_ = std::clamp(memberTop_, 0, int(all.size() - show));
    const bool leaves = !foe && all.size() > 1 && commanded(g, all[0]);
    for (size_t k = 0; k < show; ++k) {
        const int i = all[k + size_t(memberTop_)];
        const Unit& u = c.units[size_t(i)];
        const Rect row{x0 + 5 * s, y - 13 * s, r + 7 * s, y + 7 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        division(p, x + 9 * s, y - 3 * s, 11 * s, i, g, kInk);
        std::string name = foe ? bare(sighted(i)->name.empty() ? "Unidentified" : sighted(i)->name) : bare(u.name);
        while (name.size() > 4 && p.t.width(name, {13 * s, 0, 0, 0.012f, Text::Sign}) > r - x - (foe ? 30 : 84) * s) chop(name);
        p.sign(x + 25 * s, y + 1.5f * s, name, 13, u.held ? kBlue : kInk);
        if (const float whole = share(u) * (0.4f + 0.6f * float(u.cohesion) / 1000); !foe && (whole < 0.9f || u.cut >= 24)) p.gauge({r - 46 * s, y - 7 * s, r, y + 1 * s}, whole, u.cohesion < 450 || u.cut >= 24 ? kRed : kWell);
        if (leaves && over(row)) hint_ = "Shift and click: select the others without this one";
        hots_.push_back({row, [this, &g, i, all, leaves] {
            if (!(mod_ & SDL_KMOD_SHIFT) || !leaves) { g.formations = {i}; return; }
            g.formations.clear();                               // the others, one by one: what he wants an army of
            for (int k : all) if (k != i && commanded(g, k)) g.formations.push_back(k);
        }, [this](int d) { memberTop_ -= d; }, "member:" + u.name});
        y += 20 * s;
    }
    if (!one && more) p.sign(x + 25 * s, y + 1.5f * s, (show ? say("and %zu more", more) : say("%zu ", more) + c.formation(g.nation) + (more == 1 ? "" : "s")), 12, kFaint);
    if (foe) return;
    if (const float up = battle || down ? 90 : 62; seaward) button(p, {x, y0 + h - up * s, r, y0 + h - (up - 22) * s}, "Take them off by sea", 0, false, [this, &g, who = one ? std::vector<int>{first} : all] { landOpen(g, who, -1, true); }, kBlue, "button:Away");
    if (down) button(p, {x, y0 + h - 62 * s, r, y0 + h - 40 * s}, "Show its companies", 0, false, [this, &g, first] {
        const Spot at = middle(g, {first});
        g.lookAt(at.x, at.y, 9000), stood_ = {};
    }, kBlue, "button:Companies");
    if (open) button(p, {x, y0 + h - 62 * s, r, y0 + h - 40 * s}, "Go to its companies", 0, false, [this, &g, key = open->key] {
        for (auto& q : g.fights) if (q.key == key) { goTo(g, q); break; }
    }, kRed, "button:Lead");
    else if (battle) {
        const std::string word = away ? "Go to the battle" : clash->hours > 0 ? "Lead it " + at(c.place(clash->cell)) + say(", in %d h", clash->hours) : "Lead it " + at(c.place(clash->cell));
        const Rect lead{x, y0 + h - 62 * s, r, y0 + h - 40 * s};
        if (!away && g.now() && lead.has(mx_, my_)) hint_ = "The battle at " + g.place + " goes back to its own staff";       // one battle at a time
        button(p, lead, word.c_str(), 0, false, [&g, away, first] {
            if (away && g.now()) g.lookAt(extent(g).x + extent(g).w / 2, extent(g).y + extent(g).h / 2, 14000);
            else g.takeOver = first;
        }, kRed, "button:Lead");
    }
    const bool led = !one && g.formations.size() == 1 && first >= kStaff;
    if (led) {                                                  // a headquarters gets its orders on the slip opposite
        bool mine = c.hqs[size_t(first - kStaff)].held || c.hqs[size_t(first - kStaff)].prepared || held || waitsOrRuns(g, first - kStaff);
        if (c.hqs[size_t(first - kStaff)].level > 2) for (auto& w : inHand(g)) mine |= c.hqs[size_t(w.hq)].held;
        if (const Hq& q = c.hqs[size_t(first - kStaff)]; q.own && q.nation == g.nation) button(p, {x, y0 + h - 34 * s, x + 80 * s, y0 + h - 11 * s}, "Dissolve", 0, band_.open && band_.to == Band::Dissolve, [this, &g] { if (band_.open && band_.to == Band::Dissolve) bandClose(g); else bandOpen(g, Band::Dissolve); }, kBlue, "button:Dissolve");
        button(p, {r - 80 * s, y0 + h - 34 * s, r, y0 + h - 11 * s}, "Release", 'l', false, mine ? std::function<void()>([this, &g] { letGo(g); }) : std::function<void()>{}, kBlue);
        return;
    }
    const float gap = 4 * s, bw = (r - x - gap * 4) / 5;
    auto place = [&](int i) { return Rect{x + float(i) * (bw + gap), y0 + h - 34 * s, x + float(i) * (bw + gap) + bw, y0 + h - 11 * s}; };
    bool mine = false;
    for (int k : g.formations) mine |= k < kStaff && commanded(g, k);
    auto f = [&](std::function<void()> k) { return mine ? k : std::function<void()>{}; };
    button(p, place(0), "Move", 'm', tool_ == Tool::Move, f([this] { tool_ = Tool::Move; }), kBlue), button(p, place(1), "Attack", 't', tool_ == Tool::Attack, f([this] { tool_ = Tool::Attack; }), kBlue);
    button(p, place(2), "Hold", 'h', false, f([this, &g] { haltDivisions(g); }), kBlue), button(p, place(3), "By rail", 0, tool_ == Tool::Rail, f([this] { tool_ = Tool::Rail; }), kBlue);
    button(p, place(4), "Release", 'l', false, held ? std::function<void()>([this, &g] { letGo(g); }) : std::function<void()>{}, kBlue);
}

// ---- War diary, and its other pages ---------------------------------------------------------------------------------
void Ui::warDiary(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s);
    const Laid laid = lay(p, 5);
    const Rect r = diary_, seen = diaryPaper(p);
    hots_.push_back({seen, {}, [this](int d) { warScroll_ = std::max(0, warScroll_ + d * 2); }});
    static const char* const title[] = {"War diary", "Losses", "When to pause", "Battles now"};
    const float x = r.x0 + 12 * s, rule = r.x0 + 55 * s;
    p.title(x, r.y0 + 27 * s, title[page_], 23);
    if (mornings_.size() > 1) {                                 // the latest morning report
        const Rect q{r.x1 - 106 * s, r.y0 + 10 * s, r.x1 - 82 * s, r.y0 + 32 * s};
        if (over(q)) p.t.box(q.x0, q.y0, q.x1, q.y1, alpha(kInk, 0.10f)), hint_ = "The latest morning report";
        Paint small = p;
        small.s *= 0.9f, glyph(small, r.x1 - 94 * s, r.y0 + 21 * s, Sign::Page, kInk, kPaper);
        hots_.push_back({q, [this] { morning_ = true, sound::play(sound::Cue::Paper); }, {}, "hud:report"});
    }
    pageIcon(p, r.x1 - 70 * s, r.y0 + 21 * s, 2, page_ == 3, [this] { page_ = page_ == 3 ? 0 : 3; }, "fights");
    pageIcon(p, r.x1 - 46 * s, r.y0 + 21 * s, 0, page_ == 1, [this] { page_ = page_ == 1 ? 0 : 1; }, "losses");
    pageIcon(p, r.x1 - 22 * s, r.y0 + 21 * s, 1, page_ == 2, [this] { page_ = page_ == 2 ? 0 : 2; }, "holds");
    p.t.box(x, r.y0 + 34 * s, r.x1 - 12 * s, r.y0 + 34 * s + l, alpha(kInk, 0.6f));
    if (page_ == 1) return lossesPage(p, g);
    if (page_ == 2) return warEventsPage(p, g);
    if (page_ == 3) return fightsPage(p, g);

    const float head = marchRows(p, g, r.y0 + 36 * s);          // first what he has ordered himself
    const bool war = g.war->war(g.nation);
    // From high up only what shakes Europe; lower down what the theatre hears, and close by what the neighbours do. In a war of ours the ships and patrols of others only from near.
    const double dist = p.v.camera.dist, reach = std::max(120e3, dist * 0.8);
    std::vector<const News*> shown;
    for (auto& n : news_) {
        const bool close = n.placed && std::hypot(n.at.x - p.v.camera.x, n.at.y - p.v.camera.y) < reach;
        if (n.afar ? n.afar == 2 || (n.weight >= 1 && (!war || dist > 2.6e6)) : n.weight >= (war && n.others ? 3 : dist > 2.6e6 ? 2 : 1) || (dist < (n.small || n.others ? 1.5e5 : 1.2e6) && close)) shown.push_back(&n);
    }
    warScroll_ = std::clamp(warScroll_, 0, std::max(0, int(shown.size()) - 3));
    const float room = r.y1 - head - 14 * s, wide = r.x1 - 12 * s - rule - 8 * s;
    std::vector<std::vector<std::string>> written;
    int last = int(shown.size()) - warScroll_, first = last;
    float used = 24 * s;
    while (first > 0) {
        auto lines = p.wrap(shown[size_t(first) - 1]->text, 13, wide);
        float h = (float(lines.size()) * 16 + 11) * s;
        if (first < last && shown[size_t(first) - 1]->hour / 24 != shown[size_t(first)]->hour / 24) h += 24 * s;       // a new day begins below it
        if (used + h > room) break;
        written.push_back(std::move(lines)), used += h, --first;
    }
    if (shown.empty()) p.sign(x, head + 18 * s, "Nothing yet.", 14, kFaint);
    else if (first < last) p.t.box(rule, head - 1 * s, rule + l, seen.y1 - 10 * s, alpha(kRed, 0.30f));
    float y = r.y0 + 40 * s + (head - r.y0 - 36 * s);
    diaryNeed_ = (shown.empty() ? 66 * s : used + 44 * s) + (head - r.y0 - 36 * s);
    for (int k = first; k < last; ++k) {
        const News& n = *shown[size_t(k)];
        if (k == first || shown[size_t(k) - 1]->hour / 24 != n.hour / 24) {
            std::string day = dateOf(n.hour / 24);
            p.title(rule + 9 * s, y + 17 * s, day.substr(0, day.rfind(' ')), 16, alpha(kInk, 0.62f)), y += 24 * s;
        } else p.t.box(rule + 9 * s, y, r.x1 - 12 * s, y + l, alpha(kRule, 0.8f));       // each stands by itself
        auto& lines = written[size_t(last - 1 - k)];
        const float h = (float(lines.size()) * 16 + 11) * s;
        const Rect row{r.x0 + 5 * s, y + l, r.x1 - 5 * s, y + h};
        const bool leads = !n.placed && n.country > 0 && g.front;             // to the page of whoever it is about
        if ((n.placed || leads) && over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        if (n.day) p.t.box(row.x0, y + l, row.x1, y + h, alpha(n.mark == 2 ? kRed : kBlue, 0.08f));
        if (n.mark) p.t.box(rule - 1 * s, y + 5 * s, rule + 3 * s, y + h - 4 * s, n.mark == 2 ? kRed : kBlue);        // whose doing it is: a stroke of the pencil at the margin
        p.sign(x, y + 17 * s, say("%02d:%02d", n.hour % 24, n.hour == g.war->start ? 45 : 0), 12.5f, kFaint);       // a war begins at a quarter to: Game::eve()
        for (size_t q = 0; q < lines.size(); ++q) p.type(rule + 9 * s, y + (17 + 16 * float(q)) * s, lines[q], 13, kInk);
        if (n.placed) hots_.push_back({row, [&g, at = n.at, far = dist > 400e3 ? 250e3 : 0.0] { g.lookAt(at.x, at.y, far); }, [this](int d) { warScroll_ = std::max(0, warScroll_ + d * 2); }, say("news:%d", last - k)});
        if (leads) hots_.push_back({row, [this, &g, who = n.country] { openLand(g, who); }, [this](int d) { warScroll_ = std::max(0, warScroll_ + d * 2); }, say("news:%d", last - k)});
        y += h;
    }
}

void Ui::lossesPage(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), x = diary_.x0 + 12 * s, r = diary_.x1 - 12 * s;
    float y = diary_.y0 + 52 * s;
    const float c1 = r - 122 * s, c2 = r - 46 * s;
    p.sign(c1, y, "men", 12, kFaint, Right), p.sign(c2, y, "prisoners", 12, kFaint, Right), p.sign(r, y, "tanks", 12, kFaint, Right);
    y += 5 * s;
    std::vector<int> at;
    for (size_t i = 1; i < c.nations.size(); ++i) if ((i < kFar && c.war(uint8_t(i))) || c.nations[i].dead + c.nations[i].prisoners > 0) at.push_back(int(i));
    std::stable_sort(at.begin(), at.end(), [&](int a, int b) { return (a == g.nation) > (b == g.nation) || ((a == g.nation) == (b == g.nation) && c.nations[size_t(a)].dead + c.nations[size_t(a)].prisoners > c.nations[size_t(b)].dead + c.nations[size_t(b)].prisoners); });
    for (int i : at) {
        const Nation& n = c.nations[size_t(i)];
        if (y + 24 * s > diary_.y1 - 26 * s) break;
        const bool ours = i == g.nation || c.friends(g.nation, uint8_t(i));
        p.t.box(x, y, r, y + l, kRule), y += 17 * s;
        auto figure = [&](int64_t v) { return v <= 0 ? std::string("-") : ours ? thousands(v) : v < 100 ? "few" : thousands(v < 5000 ? (v + 50) / 100 * 100 : (v + 500) / 1000 * 1000); };
        p.emblem(x + 7 * s, y - 4.5f * s, 6.5f * s, n.name), p.sign(x + 19 * s, y, n.name, 13, i == g.nation ? kInk : c.enemies(g.nation, uint8_t(i)) ? kRed : kInk);
        p.type(c1, y, figure(n.dead), 12.5f, kInk, Right), p.type(c2, y, figure(n.prisoners), 12.5f, kInk, Right), p.type(r, y, figure(n.tanksLost), 12.5f, kInk, Right);
        y += 7 * s;
    }
    p.t.box(x, y, r, y + l, kRule);
    p.sign(x, y + 18 * s, "Enemy losses are estimates.", 12, kFaint), diaryNeed_ = y - diary_.y0 + 28 * s;
}

// Where divisions of ours are fighting, the greatest first; any of them can be led in person.
void Ui::fightsPage(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), x = diary_.x0 + 12 * s, r = diary_.x1 - 12 * s;
    float y = diary_.y0 + 38 * s;
    int all_ = 0, shown = 0;
    auto short_ = [&](std::string t, float size, float room) { while (t.size() > 4 && p.t.width(t, {size * s, 0, 0, 0, Text::Typewriter}) > room) chop(t); return t; };
    auto row = [&](const std::string& place, const std::string& who, const std::string& when, bool on, std::function<void()> click, const std::string& name) {
        if (++all_ <= fightTop_ || y + 38 * s > diary_.y1 - 28 * s) return;
        const Rect box{diary_.x0 + 5 * s, y, diary_.x1 - 5 * s, y + 37 * s};
        if (over(box)) p.t.box(box.x0, box.y0, box.x1, box.y1, alpha(kInk, 0.07f));
        p.cross(x + 5 * s, y + 13 * s, 4 * s, 1.8f * s, on ? kRed : alpha(kRed, 0.45f));
        const float room = r - x - 26 * s - (when.empty() ? 0 : p.t.width(when, {12 * s, 0, 0, 0.012f, Text::Sign}));
        p.type(x + 18 * s, y + 17 * s, short_(capital(place), 13.5f, room), 13.5f), p.sign(r, y + 17 * s, when, 12, kFaint, Right), p.sign(x + 18 * s, y + 31 * s, who, 12, kFaint);
        p.t.box(x, y + 37 * s, r, y + 37 * s + l, kRule);
        hots_.push_back({box, std::move(click), [this](int d) { fightTop_ = std::max(0, fightTop_ - d); }, name});
        y += 38 * s, ++shown;
    };
    auto names = [&](const std::vector<int>& all) {
        std::vector<std::string> who;
        for (int i : all) if (commanded(g, i)) who.push_back(bare(c.units[size_t(i)].name));
        for (size_t k = std::min<size_t>(who.size(), 2);; --k) {                  // as many as the line holds, and how many it does not
            std::string t;
            for (size_t i = 0; i < k; ++i) t += (t.empty() ? "" : ", ") + who[i];
            if (who.size() > k) t += say(" and %zu more", who.size() - k);
            const bool fits = p.t.width(t, {12 * s, 0, 0, 0.012f, Text::Sign}) <= r - x - 18 * s;
            if (!fits && k <= 1) while (t.size() > 4 && p.t.width(t, {12 * s, 0, 0, 0.012f, Text::Sign}) > r - x - 18 * s) chop(t);
            if (fits || k <= 1) return t;
        }
    };
    int k_ = 0;
    for (auto& f : g.fights) {                                  // every one goes on, whether we look or not
        if (!ownFight(g, f)) continue;
        const int lost = f.us.men - f.us.menNow;
        const std::string when = lost > 0 ? thousands(lost) + " lost" : "";
        row((f.mine ? "\u25a0 " : "") + capital(f.name), names(f.ours), when, true, [this, &g, key = f.key] { for (auto& q : g.fights) if (q.key == key) { goTo(g, q); break; } }, say("battle:%d", ++k_));
        if (!hots_.empty()) { Hot again = hots_.back(); again.name = "battle:" + capital(f.name), hots_.push_back(std::move(again)); }          // for scripts: by its name, wherever it stands in the list
    }
    if (g.now() && g.fights.empty()) {
        std::vector<int> ours;
        for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].state == State::Away) ours.push_back(int(i));
        row(g.place, names(ours), "open", true, [&g] { g.lookAt(extent(g).x + extent(g).w / 2, extent(g).y + extent(g).h / 2, 14000); }, "fight:here");
    }
    int n = 0;
    for (auto& k : clashes_) {
        std::vector<int> ours;
        for (auto* side : {&k.attackers, &k.defenders}) for (int i : *side) if (commanded(g, i)) ours.push_back(i);
        if (ours.empty() || (!g.fights.empty() && !k.hours)) continue;                  // those going on stand above
        const Spot at = spot(g, k.cell);
        row(c.place(k.cell), names(ours), k.hours ? say("in %d hours", k.hours) : "now", !k.hours, [&g, at, one = ours[0]] { g.formations = {one}, g.lookAt(at.x, at.y, 180e3); }, say("clash:%d", ++n));
    }
    if (!all_) p.type(x, y + 17 * s, "All quiet.", 13), y += 24 * s;
    fightTop_ = std::clamp(fightTop_, 0, std::max(0, all_ - shown));
    if (shown < all_) p.sign(x + 18 * s, y + 15 * s, fightTop_ ? say("%d to %d of %d", fightTop_ + 1, fightTop_ + shown, all_) : say("%d more", all_ - shown), 12, kFaint), y += 21 * s;
    diaryNeed_ = y - diary_.y0 + 6 * s;
}

void Ui::warEventsPage(Paint& p, app::Game&) {
    static const char* const what[] = {"A country enters the war", "We take a town", "We lose a town", "We lose a division", "An enemy division surrenders", "An order is carried out", "An army asks for a decision", "The morning report"};
    float y = diary_.y0 + 42 * p.s;
    for (int i = 0; i < kWarHappenings; ++i) holdRow(p, y, what[i], warHolds_[i], say("warhold:%d", i));
    const float s = p.s, r = diary_.x1 - 12 * s;
    diaryNeed_ = y - diary_.y0 + 34 * s;
    if (y + 26 * s > diary_.y1) return;
    p.sign(diary_.x0 + 12 * s, y + 17 * s, "arrives at", 13.5f), p.type(r - 56 * s, y + 17 * s, morningAt_ < 0 ? "never" : say("%02d:00", morningAt_), 13, kInk, Right);
    button(p, {r - 48 * s, y + 3 * s, r - 26 * s, y + 22 * s}, "-", 0, false, [this] { morningAt_ = morningAt_ < 0 ? 23 : morningAt_ - 1; }, kInk, "morning-");
    button(p, {r - 22 * s, y + 3 * s, r, y + 22 * s}, "+", 0, false, [this] { morningAt_ = morningAt_ >= 23 ? -1 : morningAt_ + 1; }, kInk, "morning+");
}

// ---- The morning report ----------------------------------------------------------------------------------------------
void Ui::morningSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = 760 * s, most = std::min(620 * s, p.v.h - 30 * s), h = std::clamp(morningNeed_, 260 * s, most), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    const Morning& now = mornings_.back();
    const Morning* before = mornings_.size() > 1 ? &mornings_[mornings_.size() - 2] : &mornings_[0];
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 70));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 12);
    p.sheet({x0, y0, x0 + w, y0 + h}, 12);
    const float x = x0 + 30 * s, e = x0 + w - 30 * s, mid = x0 + 396 * s;
    float y = y0 + 46 * s;
    p.title(x, y, "Morning report", 32), p.type(e, y, dateOf(now.hour / 24) + say(", %02d:00", now.hour % 24), 13, kFaint, Right);
    y += 12 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f));
    const float top = y + 26 * s;

    // Left: what the armies are about.
    y = top;
    p.sign(x, y, "The armies", 14, kRed), y += 8 * s;
    int shown = 0;
    for (size_t i = 0; i < c.hqs.size() && shown < 9; ++i) {
        const Hq& q = c.hqs[i];
        if (q.nation != g.nation || q.level != 2) continue;
        const auto all = under(g, int(i));
        if (all.empty()) continue;
        ++shown;
        p.t.box(x, y, mid - 24 * s, y + l, kRule), y += 16 * s;
        p.sign(x, y, q.name, 14.5f);
        float part = 0;
        for (int k : all) part += share(c.units[size_t(k)]) * (0.4f + 0.6f * float(c.units[size_t(k)].cohesion) / 1000) / float(all.size());
        p.gauge({mid - 70 * s, y - 8 * s, mid - 24 * s, y}, part, part < 0.55f ? kRed : kWell);
        y += 15 * s;
        auto words = p.wrap(doing(g, int(i)), 13, mid - 24 * s - x);
        for (size_t k = 0; k < std::min<size_t>(words.size(), 2); ++k) p.type(x, y, words[k], 13, kBlue), y += 14 * s;
        y -= 6 * s;
    }

    const float left = y;

    // Right: the last day, the price of it, and who is in trouble.
    y = top;
    p.sign(mid, y, "The last 24 hours", 14, kRed), y += 8 * s;
    std::vector<const News*> best;
    for (auto& n : news_) if (n.hour > now.hour - 24 && n.hour <= now.hour) best.push_back(&n);
    std::stable_sort(best.begin(), best.end(), [](auto* a, auto* b) { return a->weight > b->weight; });
    if (best.size() > 7) best.resize(7);
    std::stable_sort(best.begin(), best.end(), [](auto* a, auto* b) { return a->hour < b->hour; });
    if (best.empty()) p.type(mid, y + 16 * s, "Nothing to report.", 13), y += 22 * s;
    for (auto* n : best) {
        auto words = p.wrap(n->text, 13, e - mid);
        p.t.box(mid, y, e, y + l, kRule);
        if (n->mark) p.t.box(mid - 9 * s, y + 5 * s, mid - 6 * s, y + (6 + 16 * float(std::min<size_t>(words.size(), 2))) * s, n->mark == 2 ? kRed : kBlue);
        y += 17 * s;
        for (size_t k = 0; k < std::min<size_t>(words.size(), 2); ++k) p.type(mid, y, words[k], 13, kInk), y += 16 * s;
        y -= 9 * s;
    }
    y += 24 * s;
    p.sign(mid, y, "Losses", 14, kRed), p.sign(e - 86 * s, y, "last day", 12, kFaint, Right), p.sign(e, y, "total", 12, kFaint, Right), y += 6 * s;
    auto row = [&](const std::string& name, int64_t day, int64_t all, bool sure) {
        p.t.box(mid, y, e, y + l, kRule), y += 16 * s;
        p.sign(mid, y, name, 13), p.type(e - 86 * s, y, sure ? thousands(day) : about(day), 12.5f, kInk, Right), p.type(e, y, sure ? thousands(all) : about(all), 12.5f, kInk, Right), y += 7 * s;
    };
    const Nation &a = now.nations[g.nation], &b = before->nations[g.nation];
    row("Our men", a.dead + a.prisoners - b.dead - b.prisoners, a.dead + a.prisoners, true);
    auto cold = [&](const Morning& w) { return size_t(g.nation) < w.frozen.size() ? w.frozen[g.nation] : 0; };
    if (cold(now) > 0) row("of them by frost", cold(now) - cold(*before), cold(now), true);
    row("Our tanks", a.tanksLost - b.tanksLost, a.tanksLost, true);
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.enemies(g.nation, uint8_t(i)) && now.nations[i].dead + now.nations[i].prisoners > 100) {
        const Nation &t = now.nations[i], &u = before->nations[i];
        row(t.name + ", men", t.dead - u.dead, t.dead, false), row(t.name + ", prisoners", t.prisoners - u.prisoners, t.prisoners, false);
        if (y > y0 + most - 150 * s) break;
    }
    y += 18 * s;
    std::vector<int> worst;
    for (size_t i = 0; i < c.units.size(); ++i) if (auto& u = c.units[i]; u.nation == g.nation && !u.gone_() && u.state != State::Mobilising && (c.stores(u) < 300 || u.cohesion < 380 || u.cut >= 12)) worst.push_back(int(i));
    std::stable_sort(worst.begin(), worst.end(), [&](int k, int m) { return c.units[size_t(k)].cohesion < c.units[size_t(m)].cohesion; });
    if (!worst.empty() && y < y0 + most - 100 * s) {
        p.sign(mid, y, "In trouble", 13, kFaint), y += 17 * s;
        for (size_t k = 0; k < worst.size() && y < y0 + most - 62 * s; ++k) {
            const Unit& u = c.units[size_t(worst[k])];
            const Rect line{mid - 6 * s, y - 13 * s, e + 6 * s, y + 5 * s};
            if (line.has(mx_, my_)) p.t.box(line.x0, line.y0, line.x1, line.y1, alpha(kInk, 0.07f));
            p.sign(mid, y, u.name, 13), p.type(e, y, u.cut >= 12 ? "cut off" : c.stores(u) < 300 ? (u.supply < 300 ? "no food" : u.ammo < 300 ? "no shells" : "no fuel") : "exhausted", 12.5f, kRed, Right);
            hots_.push_back({line, [this, &g, i = worst[k]] { const Unit& q = g.war->units[size_t(i)]; g.formations = {i}, morning_ = false; if (q.cell >= 0) g.lookAt(g.war->ground->mapX(q.cell), g.war->ground->mapY(q.cell), 250e3); }, {}, say("need:%zu", k + 1)});
            y += 18 * s;
        }
    }
    morningNeed_ = std::max(left, y) - y0 + 52 * s;             // for the next frame
    ticket(p, {e - 150 * s, y0 + h - 54 * s, e, y0 + h - 18 * s}, "Continue", s * 0.82f, [this, &g] { morning_ = false, g.paused = false; }, "button:Continue");
}

// ---- The name at the pointer -------------------------------------------------------------------------------------------
void Ui::warTag(Paint& p, app::Game& g) {
    const float s = p.s;
    std::string a, b;
    uint32_t ink = kInk;
    if (p.v.time - refusedAt_ < 1.8 && !refusal_.empty()) a = refusal_, ink = kRed;
    else if (!hint_.empty()) a = capital(std::exchange(hint_, ""));
    else if (previewUnit_ >= 0 && previewCell_ >= 0) {
        if (!preview_ && oversea_.ok) a = oversea_.title, b = oversea_.words;
        else if (!preview_) a = capital(oversea_.no.empty() ? campaign::words(preview_.answer) : oversea_.no), ink = kRed;
        else {
            a = capital(g.war->place(previewCell_)), b = "sets off in " + hours(preview_.arrives) + ", " + (preview_.odds > 0 ? hours(std::max(1, preview_.contact)) + " to the enemy" : hours(preview_.march) + " on the road");
            if (preview_.odds > 0) b += ", " + odds(preview_.odds);
            if (preview_.foe > 0) b += ", " + about(preview_.foe) + " men there" + (preview_.works ? " in fortifications" : ""); else if (preview_.works) b += ", fortified";
            // Rough: reckoned by the rules above the battles, and a battle of companies costs more. So no figure.
            if (preview_.lose > 0 && preview_.odds > 0) { const float part = float(preview_.lose) / float(std::max(1, g.war->units[size_t(previewUnit_)].men)); b += part < 0.01f ? ", few losses" : part < 0.04f ? ", heavy losses" : ", very heavy losses"; }
            if (preview_.lack != Reason::None) b += ", " + std::string(campaign::words(preview_.lack));
            if (std::string t = livesAt(g, previewCell_); !t.empty()) b += ". " + t.substr(0, t.find(':'));
        }
    }
    else if (tool_ == Tool::Air && inside_ && !hot(mx_, my_) && (airTag(g, a, b), !a.empty())) {}
    else if (tool_ == Tool::Stretch && inside_ && !hot(mx_, my_)) {
        Spot at;
        const int cell = p.v.pick(mx_, my_, at.x, at.y) ? g.war->ground->cellAt(at.x, at.y) : -1;
        if (cell != stretchCell_) {
            stretchCell_ = cell;
            if (pointing_.starts_with("drill")) {               // who would come
                const auto who = g.war->exercisers(cell);
                stretchSays_ = who.size() < 2 ? "Too few divisions can come there" : say("Manoeuvres here: %zu divisions, first ", who.size()) + bare(g.war->units[size_t(who[0])].name);
            }
            const bool dig = pointing_.starts_with("dig"), visit = pointing_.starts_with("visit");
            if (dig) { const auto o = g.war->digsAt(cell); stretchSays_ = !o.no.empty() ? o.no : [&] { const std::string w = g.war->place(cell); return (w.find(" of ") == w.npos ? "Works round " : "Works ") + w; }() + ", 26 km each way"; }
            if (visit) { const auto v = g.war->visitTo(at.x, at.y); stretchSays_ = !v.no.empty() ? v.no : v.place + ": " + v.ship + (v.days == 1 ? ", there in a day" : say(", there in about %d days", v.days)); }
            const auto ends = pointing_.starts_with("drill") || dig || visit ? std::vector<int32_t>{} : g.war->around(uint8_t(std::atoi(pointing_.c_str() + pointing_.find(':') + 1)), cell);
            if (!pointing_.starts_with("drill") && !dig && !visit) stretchSays_ = ends.empty() ? "Choose a place on our border or front" : "From " + g.war->place(ends[0]) + " to " + g.war->place(ends[1]);
        }
        a = stretchSays_;
    }
    else if (countries_ && papers_ && landTag(p, g)) return;
    else if (boutOver_ >= 0 && (boutTag(g, a, b, ink), !a.empty())) {}
    else if (const int on = g.pointed < 0 ? -1 : counterAt(g, mx_, my_); on >= 0) {
        const Campaign& c = *g.war;
        const auto& k = g.counters[size_t(on)];
        if (k.key >= kStaff) { const int h = k.key - kStaff; a = c.hqs[size_t(h)].name, b = !c.persons ? c.hqs[size_t(h)].commander : c.believedLeader(h) >= 0 ? c.titled(c.believedLeader(h)) : c.vacant(h) && c.friends(g.nation, c.hqs[size_t(h)].nation) ? "no commander" : ""; }
        else {
            const Unit& u = c.units[size_t(k.units[0])];
            const Sighting* seen = c.friends(g.nation, u.nation) ? nullptr : sighted(k.units[0]);
            a = seen ? (seen->name.empty() ? people(c.nations[u.nation].name) + " troops, unidentified" : bare(seen->name)) : bare(u.name);
            if (k.units.size() > 1) b = say("and %zu more", k.units.size() - 1);
            else if (u.nation != g.nation) b = c.nations[u.nation].name;
        }
        if (c.against(g.nation, k.key >= kStaff ? c.hqs[size_t(k.key - kStaff)].nation : c.units[size_t(k.units[0])].nation)) ink = kRed;
    } else if (const int ship = inside_ && !hot(mx_, my_) ? seaAt(g, mx_, my_) : -1; ship >= 0) {
        const app::SeaPaper q = app::seaPaper(g, ship);
        a = q.title, b = q.sub;
        if (!q.ours && !q.friendly) ink = g.war->against(g.nation, g.war->sea.squadrons[size_t(ship)].nation) ? kRed : kInk;
    } else if (over_.stand >= 0) otherTag(g, over_, a, b, ink);
    else if (skies_ && inside_ && !hot(mx_, my_) && (airTag(g, a, b), !a.empty())) {}
    else if (remembered_ >= 0) recordTag(g, a, b);
    else if (Spot at; g.supplyShown && inside_ && !hot(mx_, my_) && p.v.pick(mx_, my_, at.x, at.y)) {      // the map of supply answers why it is red there
        const int cell = g.war->ground->cellAt(at.x, at.y);
        if (std::string t = livesAt(g, cell); !t.empty()) a = capital(g.war->place(cell)), b = t.substr(0, t.size() - 1);
    }
    if (a.empty()) return;
    const float wa = p.t.width(a, {14 * s, 0, 0, 0.012f, Text::Sign}), wb = b.empty() ? 0 : p.t.width(b, {12 * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
    const float wide = wa + wb + 14 * s, y = std::min(my_ + 18 * s, p.v.h - 30 * s), right = std::min(mx_ + 16 * s, p.v.w - wide - 6 * s);
    if (papers_ && my_ < kHud * s && mx_ < barEnd_) {           // of the bar: under it, and not over the clock
        const float bx = std::clamp(mx_ - 20 * s, kEdge * s, std::max(kEdge * s, barEnd_ - 6 * s - wide)), by = (kHud + 4) * s;
        p.t.paper(std::floor(bx), std::floor(by), std::floor(bx + wide), std::floor(by + 22 * s), kPaper, 8 * s, s, 7), p.sign(bx + 7 * s, by + 15.5f * s, a, 14, ink);
        if (!b.empty()) p.sign(bx + 15 * s + wa, by + 15.5f * s, b, 12, kFaint);
        return;
    }
    if ((openFleet(g) >= 0 || openAir(g) >= 0) && slip_.has(mx_, my_)) {        // of the order slip: beside it, so that it does not lie on the words it explains
        const float bx = std::max(6 * s, slip_.x0 - wide - 6 * s), by = my_ - 11 * s;
        p.t.paper(std::floor(bx), std::floor(by), std::floor(bx + wide), std::floor(by + 22 * s), kPaper, 8 * s, s, 7), p.sign(bx + 7 * s, by + 15.5f * s, a, 14, ink);
        if (!b.empty()) p.sign(bx + 15 * s + wa, by + 15.5f * s, b, 12, kFaint);
        return;
    }
    const bool over_ = drawing_ && right + wide > slip_.x0 && y + 21 * s > slip_.y0;             // while he draws it does not lie on the slip that answers him
    const float x = over_ ? mx_ - 16 * s - wide : right;
    p.t.paper(std::floor(x), std::floor(y), std::floor(x + wa + wb + 14 * s), std::floor(y + 21 * s), kPaper, 8 * s, s, 7);
    p.sign(x + 7 * s, y + 15 * s, a, 14, ink);
    if (!b.empty()) p.sign(x + 7 * s + wa + 8 * s, y + 15 * s, b, 12, kFaint);
}
}  // namespace ui
