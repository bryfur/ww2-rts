#include "aims.hpp"
#include "calendar.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <utility>

namespace aims {
using namespace campaign;
namespace {
constexpr int kDay = 24;
constexpr int kDivision = 8000;                                 // men it has when it is whole; what is smaller is a brigade and not counted
std::vector<std::string> cut(const std::string& l, char at) {
    std::vector<std::string> v;
    for (size_t i = 0; i <= l.size();) { const size_t e = std::min(l.find(at, i), l.size()); v.push_back(l.substr(i, e - i)), i = e + 1; }
    return v;
}
std::string many(int64_t n) { std::string s = std::to_string(std::abs(n)); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return (n < 0 ? "-" : "") + s; }
std::string dated(int hour) { const std::string s = calendar::words(hour / kDay); return s.substr(0, s.rfind(' ')); }          // "14 September"
bool whole(const Unit& u) { return u.start >= kDivision; }
double lon(const Campaign& c, int cell) { double a = 0, b = 0; if (cell >= 0) map::unproject(c.ground->mapX(cell), c.ground->mapY(cell), a, b); return a; }
bool under(const Campaign& c, int hq, const std::string& id) { for (int k = 0; hq >= 0 && k < 8; ++k, hq = c.hqs[size_t(hq)].parent) if (c.hqs[size_t(hq)].id == id) return true; return false; }
const Test* first(const Tests& t, std::initializer_list<Test::Kind> kinds) { for (auto& line : t) for (auto& q : line) for (auto k : kinds) if (q.kind == k) return &q; return nullptr; }
// Those near the first of them, for a pocket is one place.
std::vector<int32_t> about(const Campaign& c, const std::vector<int32_t>& all) {
    std::vector<int32_t> out;
    for (int32_t i : all) if (c.ground->apart(c.units[size_t(i)].cell, c.units[size_t(all[0])].cell) <= 6) out.push_back(i);
    return out;
}
std::string divisions(int n) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"}; return (n >= 0 && n < 10 ? w[n] : std::to_string(n)) + (n == 1 ? " division" : " divisions"); }
std::string big(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
std::string filled(std::string s, const std::string& what, const std::string& by) { for (size_t at; (at = s.find(what)) != s.npos;) s.replace(at, what.size(), by); return s; }
}  // namespace

bool parse(const std::string& words, const Campaign& c, uint8_t me, Tests& out, std::string& error) {
    out.clear();
    std::istringstream in(words);
    std::vector<Test> line;
    bool no = false;
    auto country = [&](std::string n) {
        std::replace(n.begin(), n.end(), '_', ' ');
        for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == n) return int(i);
        return error = "no country " + n, -1;
    };
    for (std::string w; in >> w;) {
        if (w == "no") { no = true; continue; }
        if (w == "|") { if (line.empty()) return error = "nothing before |", false; out.push_back(std::move(line)), line.clear(); continue; }
        Test t;
        t.word = w, t.no = std::exchange(no, false);
        const size_t colon = w.find(':');
        const std::string what = w.substr(0, colon), rest = colon == w.npos ? "" : w.substr(colon + 1), who = rest.substr(0, rest.find('*'));
        if (const size_t star = rest.find('*'); star != rest.npos) t.n = std::atoi(rest.c_str() + star + 1);
        if (what == "hold") {
            std::string town = who;
            std::replace(town.begin(), town.end(), '_', ' ');
            t.kind = Test::Hold;
            for (auto& q : c.ground->cities) if (q.name == town) t.cell = q.cell;
            if (t.cell < 0) return error = "no town " + town, false;
        } else if (what == "entered") {
            const size_t to = who.find('>');
            t.kind = Test::Entered;
            if (to == who.npos) return error = "who enters where? " + w, false;
            if ((t.a = country(who.substr(0, to))) < 0 || (t.b = country(who.substr(to + 1))) < 0) return false;
        } else if (what == "fallen" || what == "war") {
            t.kind = what == "war" ? Test::War : Test::Fallen;
            if ((t.a = who == "us" ? me : country(who)) < 0) return false;
        } else if (what == "on" || what == "works") {
            t.kind = what == "on" ? Test::On : Test::Works;
            if ((t.b = country(who)) < 0) return false;
        } else if (what == "west") {
            t.kind = Test::West;
            if ((t.a = country(who)) < 0) return false;
        } else if (what == "cut") {
            t.kind = Test::Cut, t.hq = who;
            if (std::none_of(c.hqs.begin(), c.hqs.end(), [&](auto& q) { return q.id == who; })) return error = "no headquarters " + who, false;
        } else if (what == "dead") t.kind = Test::Dead, t.n = std::atoi(rest.c_str());
        else if (what == "towns") t.kind = Test::Towns;
        else return error = "no such test: " + w, false;
        if ((t.kind == Test::On || t.kind == Test::West || t.kind == Test::Cut || t.kind == Test::Dead) && t.n <= 0) return error = "how many? " + w, false;
        line.push_back(std::move(t));
    }
    if (!line.empty()) out.push_back(std::move(line));
    return true;
}

std::vector<Row> readRows(const std::string& file, const Campaign& c, uint8_t me, std::string& errors) {
    std::vector<Row> out;
    std::ifstream in(file);
    int n = 0;
    for (std::string l; std::getline(in, l);) {
        ++n;
        if (l.empty() || l[0] == '#' || l.starts_with("id\t")) continue;
        const auto v = cut(l, '\t');
        auto bad = [&](const std::string& why) { errors += file + ", line " + std::to_string(n) + ": " + why + "\n"; };
        if (v.size() < 13) { bad("too few columns"); continue; }
        Row r;
        std::string error;
        r.id = v[0], r.title = v[8], r.text = v[9], r.won = v[10], r.missed = v[11], r.source = v[12];
        if (!v[1].empty() && !calendar::read(v[1].c_str(), r.from)) { bad("no date: " + v[1]); continue; }
        if (!v[2].empty() && !calendar::read(v[2].c_str(), r.until)) { bad("no date: " + v[2]); continue; }
        if (c.start / kDay < r.from || c.start / kDay >= r.until) continue;       // of another start, whose countries and armies this one may not know
        if (!parse(v[3], c, me, r.offer, error) || !parse(v[4], c, me, r.win, error) || !parse(v[5], c, me, r.lose, error)) { bad(error); continue; }
        if (int day = 0; !v[6].empty()) { if (!calendar::read(v[6].c_str(), day)) { bad("no date: " + v[6]); continue; } r.by = (day + 1) * kDay; }
        r.keep = v[7] == "keep";
        if ((r.win.empty() && !r.keep) || (r.keep && !r.by)) { bad("it can never be reached"); continue; }
        out.push_back(std::move(r));
    }
    return out;
}

// ---- What is true --------------------------------------------------------------------------------------------------
int Book::count(const Campaign& c, const Test& t, const Aim& a) const {
    int n = 0;
    if (t.kind == Test::On) for (auto& u : c.units) n += u.nation == me && !u.gone_() && u.cell >= 0 && whole(u) && c.law[size_t(u.cell)] == t.b;
    if (t.kind == Test::West) for (int32_t i : a.units) if (const Unit& u = c.units[size_t(i)]; !u.gone_() && u.cell >= 0 && lon(c, u.cell) < 9.5) ++n;
    if (t.kind == Test::Armed) {                                // guns and tanks they have, per cent of what they should have
        int64_t has = 0, should = 0;
        for (auto& u : c.units) if (u.nation == me && !u.gone_() && whole(u)) { const auto& k = c.types[size_t(u.type)]; has += std::min<int>(u.guns, k.guns) + std::min<int>(u.tanks, k.tanks), should += k.guns + k.tanks; }
        n = should ? int(has * 100 / should) : 100;
    }
    if (t.kind == Test::Drilled) for (auto& d : c.drilled) n += d.hour >= a.since;
    if (t.kind == Test::Cut && a.men > 0) {                     // out of the fight: cut off, taken, lost, or gone home
        int64_t left = 0;
        for (int32_t i : a.units) if (const Unit& u = c.units[size_t(i)]; !u.gone_() && u.cut == 0) left += u.men;
        n = int(std::clamp<int64_t>(100 - left * 100 / a.men, 0, 100));
    }
    return n;
}
bool Book::holds(const Campaign& c, const Test& t, const Aim& a) const {
    auto is = [&] {
        switch (t.kind) {
        case Test::Hold: return c.owner[size_t(t.cell)] == me;
        case Test::Entered:
            for (auto& u : c.units) if (u.nation == t.a && u.inField() && u.cell >= 0 && c.ground->home[size_t(u.cell)] == t.b) return true;
            for (int k : c.ground->landCells) if (c.owner[size_t(k)] == t.a && c.ground->home[size_t(k)] == t.b) return true;
            return false;
        case Test::Fallen: return c.nations[size_t(t.a)].fallen;
        case Test::War: return c.enemies(me, uint8_t(t.a));
        case Test::Dead: return c.nations[me].dead - a.dead > t.n;
        case Test::AtWar: return c.war(me);
        case Test::On: case Test::West: case Test::Cut: case Test::Armed: case Test::Drilled: return count(c, t, a) >= t.n;
        case Test::Works:
            for (int k : c.ground->landCells) if (c.owner[size_t(k)] == me && c.ground->home[size_t(k)] == t.b && c.fort(k) > 20) return true;
            return false;
        case Test::Towns:
            for (auto& q : c.ground->cities) if (c.ground->home[size_t(q.cell)] == me && c.enemies(me, c.owner[size_t(q.cell)])) return true;
            return false;
        case Test::Gone: {
            int gone = 0;
            for (int32_t i : a.units) gone += c.units[size_t(i)].gone_();
            return gone >= (t.n ? t.n : int(a.units.size()));
        }
        case Test::Loose: return std::any_of(a.units.begin(), a.units.end(), [&](int32_t i) { return !c.units[size_t(i)].gone_() && c.units[size_t(i)].cut == 0; });
        case Test::Supplied: return std::all_of(a.units.begin(), a.units.end(), [&](int32_t i) { return !c.units[size_t(i)].gone_() && c.units[size_t(i)].cut == 0; });
        }
        return false;
    };
    return is() != t.no;
}
bool Book::holds(const Campaign& c, const Tests& t, const Aim& a) const {
    return std::any_of(t.begin(), t.end(), [&](auto& line) { return std::all_of(line.begin(), line.end(), [&](auto& q) { return holds(c, q, a); }); });
}

// ---- What there is to choose from ------------------------------------------------------------------------------------
bool Book::had(const std::string& id) const { return std::any_of(all.begin(), all.end(), [&](auto& a) { return a.id == id; }); }
int Book::running() const { return int(std::count_if(all.begin(), all.end(), [](auto& a) { return a.state == Aim::Runs; })); }

// The words of an aim that grew out of the war, by the first of its name. Days and numbers are ours.
Row Book::row(const Campaign& c, const Aim& a) const {
    for (auto& r : rows) if (r.id == a.id) return r;
    Row r;
    r.id = a.id;
    auto test = [](Test::Kind k, int n = 0) { Test t; t.kind = k, t.n = n; return t; };
    std::string town = "the town";
    for (auto& q : c.ground->cities) if (q.cell == a.cell) town = english(q.name);
    const std::string at = a.cell >= 0 ? c.place(a.cell) : "", n = divisions(int(a.units.size())), day = dated(a.by - 1);
    Test here = test(Test::Hold);
    here.cell = std::max(0, a.cell);
    if (a.id.starts_with("town:")) {
        r.title = "Retake " + town + " by " + day, r.text = "The enemy has taken " + town + ". Take it back by that day.";
        r.win = {{here}}, r.won = "We retook " + town + " on {day}.", r.missed = town + " is still in enemy hands.";
    } else if (a.id.starts_with("guard:")) {
        here.no = true;
        r.title = "Hold " + town + " until " + day, r.text = "The enemy is a day's march from " + town + ". It must not fall before that day.";
        r.lose = {{here}}, r.keep = true, r.won = town + " was still ours on {day}.", r.missed = town + " was lost on {day}.";
    } else if (a.id.starts_with("take:")) {
        r.title = "Take " + town + " by " + day, r.text = town + " is " + many(std::max<int64_t>(1, a.men)) + " km ahead of our foremost troops. It must be ours by that day.";
        r.win = {{here}}, r.won = "We took " + town + " on {day}.", r.missed = town + " is still in enemy hands.";
    } else if (a.id.starts_with("keep:")) {
        r.title = "Lose no town until " + day, r.text = "Every town of our own country that is ours today must still be ours on that day.";
        r.lose = {{test(Test::Towns)}}, r.keep = true, r.won = "By {day} we had not lost a single town.", r.missed = "The first of our towns was lost on {day}.";
    } else if (a.id.starts_with("armed:")) {
        const int want = std::atoi(a.id.c_str() + 6);
        r.title = "Arm the divisions to " + std::to_string(want) + " % by " + day, r.text = "Our divisions have " + std::to_string(a.men) + " % of the guns and tanks they should have. More comes from the factories: Production.";
        r.win = {{test(Test::Armed, want)}}, r.won = "On {day} the divisions had " + std::to_string(want) + " % of their guns and tanks.", r.missed = "The divisions did not have " + std::to_string(want) + " % of their guns and tanks by that day.";
    } else if (a.id.starts_with("drill:")) {
        const int want = std::atoi(a.id.c_str() + 6);
        r.title = "Send " + divisions(want) + " to manoeuvres by " + day, r.text = "An army that has never been out of its barracks together learns it under fire. Six divisions go at a time: Decisions, Hold manoeuvres.";
        r.win = {{test(Test::Drilled, want)}}, r.won = "By {day} " + divisions(want) + " had been to manoeuvres.", r.missed = "Fewer than " + divisions(want) + " had been to manoeuvres by that day.";
    } else if (a.id.starts_with("peace:")) {
        r.title = "Stay out of war until " + day, r.text = "Whatever the others do, we must be at peace on that day.";
        r.lose = {{test(Test::AtWar)}}, r.keep = true, r.won = "On {day} we were still at peace.", r.missed = "We were at war on {day}.";
    } else if (a.id.starts_with("pocket:")) {
        r.title = "Close the pocket (" + at + ")", r.text = big(n) + " of the enemy are cut off there. All of them must be out of the fight by " + day + ", and none may escape.";
        r.win = {{test(Test::Gone)}}, r.lose = {{test(Test::Loose)}}, r.won = "On {day} the last of the " + n + " was out of the fight.", r.missed = "Some of them got away.";
    } else {
        r.title = "Relieve our troops (" + at + ")", r.text = (a.units.size() == 1 ? "One of our divisions is" : big(n) + " of ours are") + " cut off there. Open the way to " + (a.units.size() == 1 ? "it" : "all of them") + " by " + day + ".";
        r.win = {{test(Test::Supplied)}}, r.lose = {{test(Test::Gone, 1)}}, r.won = "On {day} the way to them was open again.", r.missed = "We did not reach them in time.";
    }
    return r;
}

std::vector<Offer> Book::offers(const Campaign& c) const {
    std::vector<Offer> out;
    if (c.nations[me].fallen) return out;
    const int day = c.hour / kDay;
    for (auto& r : rows) {
        if (day < r.from || day >= r.until || had(r.id) || (r.by && c.hour >= r.by - kDay)) continue;
        Aim a;
        a.id = r.id, a.by = r.by, a.since = c.hour, a.dead = c.nations[me].dead, a.prisoners = c.nations[me].prisoners;
        if (const Test* t = first(r.win, {Test::Cut, Test::West})) for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            if (u.gone_() || u.cell < 0) continue;
            if (t->kind == Test::Cut ? under(c, u.hq, t->hq) : u.nation == t->a && whole(u) && lon(c, u.cell) > 13) a.units.push_back(int32_t(i)), a.men += u.men;
        }
        if ((!r.offer.empty() && !holds(c, r.offer, a)) || holds(c, r.lose, a) || (!r.keep && holds(c, r.win, a))) continue;       // decided already
        out.push_back({a, r});
    }
    auto grown = [&](std::string id, int cell, int days, std::vector<int32_t> units) {
        if (had(id)) return;
        Aim a;
        a.id = std::move(id), a.cell = cell, a.since = c.hour, a.by = (day + days + 1) * kDay, a.units = std::move(units), a.dead = c.nations[me].dead, a.prisoners = c.nations[me].prisoners;
        out.push_back({a, row(c, a)});
    };
    const size_t fixed = out.size();
    const calendar::Date today = calendar::dateOf(day);
    auto runs = [&](const char* kind) { return std::any_of(all.begin(), all.end(), [&](auto& a) { return a.state == Aim::Runs && a.id.starts_with(kind); }); };
    auto month = [&](int more) { const int m = today.month - 1 + more; return calendar::dayOf(today.year + m / 12, m % 12 + 1, 1); };        // the first of the month, so many later
    if (!c.war(me)) {                                           // the years before a war: ours, both
        const int until = calendar::dayOf(today.year + (today.month > 9), 12, 31);
        // Not on the day on which somebody whom we have given our word is attacked: then a paper asks for war or peace.
        const auto& k = c.cabinets;
        bool called = false;
        for (size_t n = 1; k && n < c.nations.size() && k.power[me] >= 0; ++n) if (k.power[n] >= 0 && c.war(uint8_t(n)) && !c.nations[n].fallen) for (size_t o = 1; o < c.nations.size(); ++o) called |= k.power[o] >= 0 && c.enemies(uint8_t(n), uint8_t(o)) && k.states.pledged(k.power[me], k.power[n], k.power[o]) >= 12;
        if (!runs("peace:") && !called && c.hour >= c.start + kDay && until - day > 60) grown("peace:" + std::to_string(until), -1, until - day, {});
        Test t;
        t.kind = Test::Armed;
        if (const int have = count(c, t, {}), want = have + 12; !runs("armed:") && have > 0 && want <= 95) {
            grown("armed:" + std::to_string(want) + ":" + std::to_string(month(7)), -1, month(7) - 1 - day, {});
            if (!out.empty() && out.back().aim.id.starts_with("armed:")) out.back().aim.men = have, out.back().row = row(c, out.back().aim);
        }
        if (!runs("drill:") && std::count_if(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == me && c.cadre(u) && whole(u); }) >= 8 && until - day > 100) grown("drill:12:" + std::to_string(until), -1, until - day, {});
        return out;
    }
    // The next town of theirs before our front, and the greatest within a week's march behind it. Not in the week in which his staff says that the front is broken: "Take Karlsruhe by 25 May" stood beside "the enemy has broken through west of Metz".
    const bool torn = c.counsel.relief && c.counsel.said >= 0 && c.hour < c.counsel.said + 7 * kDay;
    if (c.warAge() >= 2 * kDay && !torn) {
        std::vector<int32_t> mine;
        // Whoever has lain in his trenches for weeks opposite works and a river takes no town in three: Strasbourg was proposed all through October 1939.
        std::map<int, bool> quiet;
        auto still = [&](int h) { if (!quiet.count(h)) { const auto k = c.calm(h); const Hq& q = c.hqs[size_t(h)]; quiet[h] = k.quiet || (!k.faced && !c.striking(q) && q.leave != Hq::ByCourse && q.stance != Stance::Attack); } return quiet[h]; };       // or in reserve behind those
        bool stirs = false, armies = false;                     // who belongs to no army lies as still as all of them together
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == me && c.hqs[h].level == 2 && c.calm(int(h)).divisions) armies = true, stirs |= !still(int(h));
        auto lies = [&](const Unit& u) { const int h = c.ends(u.hq); return h < 0 ? armies && !stirs : still(h); };
        for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && u.inField() && u.cell >= 0 && whole(u) && u.train == Rail::None && u.cut < kDay && !lies(u)) mine.push_back(int32_t(i));
        // Nor is a town behind concrete one that is taken in a fortnight, whoever stands before it.
        auto behind = [&](int cell) { if (c.fort(cell) >= 60) return true; for (int d = 0; d < 8; ++d) if (const int q = c.ground->step(cell, d); q >= 0 && c.fort(q) >= 60 && c.enemies(me, c.owner[size_t(q)])) return true; return false; };
        const City* pick[2] = {};
        int far[2] = {};
        float best[2] = {-1e9f, -1e9f};
        for (auto& q : c.ground->cities) if (q.people >= 20 && !q.suburb && c.enemies(me, c.owner[size_t(q.cell)]) && !had("take:" + std::to_string(q.cell)) && !behind(q.cell)) {
            int near = 99;
            for (int32_t i : mine) if (c.ground->byLand(c.units[size_t(i)].cell, q.cell)) near = std::min(near, c.ground->apart(c.units[size_t(i)].cell, q.cell));
            if (near > 25) continue;
            const float people = std::min(90.0f, float(q.people) / 12);
            if (const float v = people / 3 - 6 * float(near); near <= 8 && v > best[0]) best[0] = v, pick[0] = &q, far[0] = near;
            if (const float v = people + (q.capital ? 60.0f : 0.0f) - 2.5f * float(near); near >= 6 && v > best[1]) best[1] = v, pick[1] = &q, far[1] = near;
        }
        for (int k = 0; k < 2; ++k) if (pick[k] && !(k && pick[k] == pick[0]) && std::count_if(all.begin(), all.end(), [&](auto& a) { return a.state == Aim::Runs && a.id.starts_with("take:"); }) < 2) {
            if (std::any_of(out.begin(), out.end(), [&](auto& o) { const Test* t = first(o.row.win, {Test::Hold}); return t && t->cell == pick[k]->cell; })) continue;        // his country's table has it
            grown("take:" + std::to_string(pick[k]->cell), pick[k]->cell, 14 + far[k] * 3 / 2, {});
            if (!out.empty() && out.back().aim.cell == pick[k]->cell) out.back().aim.men = far[k] * 8, out.back().row = row(c, out.back().aim);
        }
    }
    if (Test t; !runs("keep:") && c.warAge() >= 3 * kDay) {     // for those whose own land is whole
        t.kind = Test::Towns;
        const bool held = std::any_of(all.begin(), all.end(), [&](auto& a) { if (a.state != Aim::Runs) return false; const Row r = row(c, a); return first(r.lose, {Test::Towns}) != nullptr; }) || std::any_of(out.begin(), out.end(), [&](auto& o) { return first(o.row.lose, {Test::Towns}) != nullptr; });
        if (!held && !holds(c, t, {})) grown("keep:" + std::to_string(month(3)), -1, month(3) - 1 - day, {});
    }
    // A town of ours that fell in the last week and is still the enemy's: the largest.
    const City* lost = nullptr;
    for (auto e = c.events.rbegin(); e != c.events.rend() && e->hour > c.hour - 7 * kDay; ++e) if (e->what == Event::TownFalls && c.enemies(me, e->nation))
        for (auto& q : c.ground->cities) if (q.cell == e->cell && c.law[size_t(q.cell)] == me && c.enemies(me, c.owner[size_t(q.cell)]) && (!lost || q.people > lost->people) && !had("town:" + std::to_string(q.cell))) lost = &q;
    if (lost) grown("town:" + std::to_string(lost->cell), lost->cell, 7, {});
    // The enemy near one that is ours, as far as we have seen him.
    const City* guard = nullptr;
    const auto seen = c.sightings(me);
    if (c.warAge() >= 3 * kDay) for (auto& q : c.ground->cities) if (q.people >= 50 && !q.suburb && c.law[size_t(q.cell)] == me && c.owner[size_t(q.cell)] == me && (!guard || q.people > guard->people) && !had("guard:" + std::to_string(q.cell))
        && std::any_of(seen.begin(), seen.end(), [&](auto& s) { return c.enemies(me, s.nation) && !s.peacetime && s.cell >= 0 && c.hour - s.hour <= kDay && c.ground->apart(s.cell, q.cell) <= 3; })
        && std::any_of(c.ground->landCells.begin(), c.ground->landCells.end(), [&](int k) { return c.ground->apart(k, q.cell) <= 3 && c.law[size_t(k)] == me && c.enemies(me, c.owner[size_t(k)]); })
        && std::none_of(all.begin(), all.end(), [&](auto& a) { if (a.state != Aim::Runs) return false; const Row r = row(c, a); const Test* t = first(r.lose, {Test::Hold}); return t && t->cell == q.cell; })) guard = &q;      // on our ground already, and not what another aim says
    if (guard) grown("guard:" + std::to_string(guard->cell), guard->cell, 7, {});
    // Whoever has been cut off for a day: at least two divisions of the enemy, of those we have seen; or anybody of ours.
    std::vector<int32_t> his, ours;
    for (auto& s : seen) if (s.unit >= 0 && c.enemies(me, s.nation) && c.hour - s.hour <= 2 * kDay) if (const Unit& u = c.units[size_t(s.unit)]; !u.gone_() && u.cell >= 0 && u.cut >= kDay && u.siege >= 12 && whole(u)) his.push_back(s.unit);
    for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && u.inField() && u.cell >= 0 && u.cut >= kDay && whole(u)) ours.push_back(int32_t(i));
    std::sort(his.begin(), his.end());
    auto taken = [&](const char* kind, const std::vector<int32_t>& l) { return std::any_of(all.begin(), all.end(), [&](auto& a) { return a.id.starts_with(kind) && std::any_of(a.units.begin(), a.units.end(), [&](int32_t i) { return std::find(l.begin(), l.end(), i) != l.end(); }); }); };
    if (his.size() >= 2) if (const auto l = about(c, his); l.size() >= 2 && !taken("pocket:", l)) grown("pocket:" + std::to_string(l[0]) + ":" + std::to_string(day), c.units[size_t(l[0])].cell, 10, l);
    if (!ours.empty()) if (const auto l = about(c, ours); !taken("free:", l)) grown("free:" + std::to_string(l[0]) + ":" + std::to_string(day), c.units[size_t(l[0])].cell, 5, l);
    std::rotate(out.begin(), out.begin() + long(fixed), out.end());     // what has just happened stands first
    return out;
}
bool Book::sign(const Campaign& c, const Offer& o) {
    if (running() >= kMost || had(o.aim.id)) return false;
    all.push_back(o.aim), all.back().since = c.hour;
    return true;
}
void Book::close(const Campaign& c, Aim& a, Aim::State s) {
    for (const Row r = row(c, a); auto& line : r.win) for (auto& t : line) { if (t.kind == Test::West) a.west = count(c, t, a); if (t.kind == Test::Works) a.works = holds(c, t, a); }
    a.state = s, a.over = c.hour, a.dead = c.nations[me].dead - a.dead, a.prisoners = c.nations[me].prisoners - a.prisoners;
}
void Book::aside(const Campaign& c, size_t i) { if (i < all.size() && all[i].state == Aim::Runs) close(c, all[i], Aim::Aside); }
std::vector<size_t> Book::step(const Campaign& c) {
    std::vector<size_t> done;
    for (size_t i = 0; i < all.size(); ++i) if (Aim& a = all[i]; a.state == Aim::Runs) {
        const Row r = row(c, a);
        const bool lost = c.nations[me].fallen || holds(c, r.lose, a), won = !lost && !r.keep && holds(c, r.win, a), due = a.by && c.hour >= a.by;
        if (lost || won || due) close(c, a, won || (due && !lost && r.keep) ? Aim::Reached : Aim::Missed), done.push_back(i);
    }
    return done;
}

// ---- In words --------------------------------------------------------------------------------------------------------
std::string Book::how(const Campaign& c, const Aim& a) const {
    const Row r = row(c, a);
    std::string s;
    for (auto& line : r.keep ? r.lose : r.win) {
        if (line.empty()) continue;
        const Test& t = line[0];
        std::string one;
        if (t.kind == Test::Hold) {
            std::string town;
            for (auto& q : c.ground->cities) if (q.cell == t.cell) town = english(q.name);
            double near = 1e18;
            for (auto& u : c.units) if (u.nation == me && u.inField() && u.cell >= 0) near = std::min(near, c.ground->metres(u.cell, t.cell));
            if (c.owner[size_t(t.cell)] == me) one = town + " is ours.";
            else if (near < 12e3) one = "Our troops are just outside " + town + ".";
            else if (near < 1e17) one = "Our nearest troops are " + many(int64_t(std::lround(near / 1e4)) * 10) + " km from " + town + ".";
        } else if (t.kind == Test::On) { const int n = count(c, t, a); one = "We have " + (n ? divisions(n) : std::string("no divisions")) + (c.nations[size_t(t.b)].name == "Germany" ? std::string(" on German soil.") : " in " + c.nations[size_t(t.b)].name + "."); }
        else if (t.kind == Test::Works) one = holds(c, t, a) ? "We hold part of the enemy's fortified line." : "We have not broken into the enemy's fortified line.";
        else if (t.kind == Test::West) {                        // only what has been seen
            int n = 0;
            for (auto& q : c.sightings(me)) n += q.nation == t.a && !q.peacetime && c.hour - q.hour < 4 * kDay && lon(c, q.cell) < 9.5 && std::find(a.units.begin(), a.units.end(), q.unit) != a.units.end();
            one = n ? "We have reports of " + divisions(n) + " arriving from the east." : "No troops are reported to have come from the east.";
        } else if (t.kind == Test::Cut) {                       // only what has been seen, and by divisions: his men are for the verdict
            int gone = 0, held = 0;
            const auto seen = c.sightings(me);
            for (int32_t i : a.units) if (const Unit& u = c.units[size_t(i)]; whole(u))
                gone += u.gone_(), held += !u.gone_() && u.cut > 0 && std::any_of(seen.begin(), seen.end(), [&](auto& q) { return q.unit == i && !q.peacetime && c.hour - q.hour <= 2 * kDay; });
            one = gone + held ? (gone ? big(divisions(gone)) + " out of the fight" + (held ? ", " + divisions(held) + " reported cut off." : std::string(".")) : big(divisions(held)) + " reported cut off.") : "None of its divisions is reported cut off.";
        }
        else if (t.kind == Test::Armed) one = "They have " + std::to_string(count(c, t, a)) + " % now.";
        else if (t.kind == Test::Drilled) one = "So far " + divisions(count(c, t, a)) + (count(c, t, a) == 1 ? " has" : " have") + " been out.";
        else if (t.kind == Test::AtWar) one = "We are at peace.";
        else if (t.kind == Test::Towns) one = "We have not lost one so far.";
        else if (t.kind == Test::Gone) { int n = 0; for (int32_t i : a.units) n += c.units[size_t(i)].gone_(); one = n ? big(divisions(n)) + " of " + divisions(int(a.units.size())).substr(0, divisions(int(a.units.size())).find(' ')) + (n == 1 ? " is" : " are") + " out of the fight." : "None of them is out of the fight."; }
        else if (t.kind == Test::Supplied) { int n = 0; for (int32_t i : a.units) n += !c.units[size_t(i)].gone_() && c.units[size_t(i)].cut > 0; one = big(divisions(n)) + (n == 1 ? " is" : " are") + " still cut off."; }
        else if (t.kind == Test::Fallen) one = c.nations[size_t(t.a)].name + " is still fighting.";
        else if (t.kind == Test::War) one = "We are not at war with " + c.nations[size_t(t.a)].name + ".";
        if (!one.empty() && s.find(one) == s.npos) s += (s.empty() ? "" : " ") + one;
    }
    if (const Test* t = first(r.lose, {Test::Dead})) s += (s.empty() ? "" : " ") + many(c.nations[me].dead - a.dead) + " killed, wounded or missing so far, of " + many(t->n) + ".";
    return s;
}
std::string Book::verdict(const Campaign& c, const Aim& a) const {
    const Row r = row(c, a);
    std::string s = a.state == Aim::Reached ? r.won : a.state == Aim::Missed ? r.missed : "Given up on {day}.";
    s = filled(filled(s, "{west}", big(divisions(a.west))), "{works}", a.works ? "we held part of the German line" : "we had not broken into the German line");
    s = filled(s, "{day}", dated(std::max(0, a.by && a.over >= a.by ? a.by - 1 : a.over)));       // the last hour that counted, not the one after it
    if (a.state != Aim::Runs) s += " " + (a.dead > 0 ? many(a.dead) + " of our men killed, wounded or missing since you set this objective" : std::string("We have lost no men since you set it")) + (a.prisoners > 0 ? ", and " + many(a.prisoners) + " taken prisoner." : ".");
    return s;
}

// ---- Kept --------------------------------------------------------------------------------------------------------------
std::string Book::save() const {
    std::ostringstream o;
    for (auto& a : all) {
        o << "aim " << a.id << ' ' << a.since << ' ' << a.by << ' ' << a.over << ' ' << int(a.state) << ' ' << a.cell << ' ' << a.dead << ' ' << a.prisoners << ' ' << a.men << ' ' << a.west << ' ' << a.works << ' ' << a.units.size();
        for (int32_t u : a.units) o << ' ' << u;
        o << '\n';
    }
    return o.str();
}
bool Book::load(const std::string& line, const Campaign& c) {
    std::istringstream in(line);
    std::string what;
    Aim a;
    int state = 0;
    size_t n = 0;
    if (!(in >> what >> a.id >> a.since >> a.by >> a.over >> state >> a.cell >> a.dead >> a.prisoners >> a.men >> a.west >> a.works >> n) || what != "aim" || state < 0 || state >= Aim::kStates || n > c.units.size() || had(a.id)) return false;
    if (a.cell < -1 || a.cell >= int(c.ground->size())) return false;
    if (a.id.find(':') == a.id.npos && std::none_of(rows.begin(), rows.end(), [&](auto& r) { return r.id == a.id; })) return false;       // of a file that has changed
    a.state = Aim::State(state), a.units.resize(n);
    for (int32_t& u : a.units) if (!(in >> u) || u < 0 || size_t(u) >= c.units.size()) return false;
    all.push_back(std::move(a));
    return true;
}
}  // namespace aims
