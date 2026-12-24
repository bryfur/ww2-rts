// A front on which nothing moves (docs/campaign.md, "A quiet front"). What an army does with the weeks: dig and build, train behind the line in turns, patrol and raid, or rest. Men
// cannot do all of it at once. Everything here is a number the war already fights with: experience, cohesion, men, shells, reports of the enemy; new are only the field works of a
// square, how tired of the line a division is, and how well its patrols know what lies opposite. Runs only where Campaign::calms is set, which a game with a player does; then for
// every country at war, the others by judge(). All rates are ours: they are set so that some two months of one thing make a difference that is felt, and never decide by themselves.
#include "campaign.hpp"
#include "states/phrase.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace campaign {
namespace {
constexpr int kDay = 24, kStill = 100;                          // Unit::dug from which a division counts as settled: ten hours in a place
constexpr int kQuietDays = 5;                                   // so long nobody has moved or fought before an army calls its front quiet
constexpr int kMost[] = {300, 1000, 200, 200, 200};             // by Duty: field works beyond which it does not build
constexpr float kBuild[] = {3.0f, 11.0f, 1.5f, 2.5f, 1.0f};     // thousandths a day, of a division of 15,000
constexpr int kTiresIn[] = {3, 4, -2, 5, -12}, kTiresOut[] = {1, 2, -2, 1, -20};        // in the line, and behind it
constexpr int kTeaches = 700, kTeachesPatrol = 560;             // experience beyond which there is nothing to learn so
constexpr int kSchool = 333, kLeave = 100;                      // of a division in the line, thousandths of its men that are away
constexpr int kCompany = 120, kBattalion = 700;                 // who goes on a raid
constexpr int kAgain = 5 * kDay;                                // before a division raids again
constexpr int kAwake = 14 * kDay;                               // so long whoever was raided is on his guard
constexpr float kGhosts = 0.0001f;                              // a day and division: engines at night that mean nothing
constexpr int kWornOut = 240;                                   // weary, at which an army says so
constexpr float kTheirs[] = {0.06f, 0.05f, 0.05f, 0.20f, 0.0f}; // a day: that a staff of the others sends a raid over, by what its army does
constexpr int kStale = 21 * kDay;                               // a report of somebody who lies still is kept so long without being confirmed

std::string plain(const std::string& s) { return s.substr(0, s.find(" (")); }
std::string count(int n) { std::string s = std::to_string(n); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
std::string divisions(int n) { static const char* w[] = {"no division", "one division", "two divisions", "three divisions", "four divisions", "five divisions", "six divisions"}; return n >= 0 && n < 7 ? w[n] : std::to_string(n) + " divisions"; }
std::string about(const std::string& place) { return place.empty() ? "there" : place[0] >= 'a' && place[0] <= 'z' ? place : "at " + place; }        // "north of Radom", "at Radom"
std::string men(int n) { return n >= 1000 ? "some " + count((n + 500) / 1000 * 1000) + " men" : n >= 100 ? "some " + count((n + 50) / 100 * 100) + " men" : "fewer than a hundred men"; }
std::string roughly(int days) { return days <= 4 ? "within days" : days <= 10 ? "in about a week" : days <= 18 ? "in about two weeks" : "in three or four weeks"; }
}  // namespace

const char* words(Duty d) {
    static const char* const w[] = {"a little of everything", "digs in", "trains", "patrols", "rests"};
    return d < Duty::kDuties ? w[int(d)] : "";
}

void Campaign::setCalm(bool on) {
    if (on == calms) return;
    calms = on;
    if (on) return;
    earth.clear(), forays.clear();
    for (Unit& u : units) u.weary = u.away = u.nose = 0, u.nosed = u.raided = u.foray = -1;
    for (Hq& h : hqs) h.duty = Duty::Usual, h.ordered = false, h.wish = Hq::Content, h.dutySince = h.stirred = h.wished = h.warned = h.shown = h.thin = -1, h.week = {}, h.word.clear(), h.foes = {}, h.chance = h.chanceAt = h.stoodAt = -1, h.chanceIs = 0;
}

void Campaign::lapse(int h, bool front) {
    if (!calms || h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    q.duty = Duty::Usual, q.ordered = false, q.wish = Hq::Content, q.wished = -1, q.dutySince = -1, q.word.clear(), q.week = {};
    if (front) q.stoodAt = q.warned = q.shown = q.thin = q.chance = q.chanceAt = -1, q.chanceIs = 0;
}

// The strongest attack it could make is no news as long as it is the same one, on the same place, with about the same chances.
bool Campaign::news(int h, int cell, int percent) {
    Hq& q = hqs[size_t(h)];
    if (!calms || (!q.ordered && q.leave != Hq::Stays)) return true;
    if (q.chance >= 0 && ground->apart(q.chance, cell) <= 6 && percent < q.chanceIs + 15 && hour < q.chanceAt + 28 * kDay) return false;
    q.chance = cell, q.chanceAt = hour, q.chanceIs = int16_t(percent);
    return true;
}

void Campaign::tell(int h, Duty d) {
    if (!calms || h < 0 || size_t(h) >= hqs.size() || d >= Duty::kDuties) return;
    Hq& q = hqs[size_t(h)];
    if (!war(q.nation) || quiet_[q.nation] || (q.level < 2 && ends(h) != h) || (q.level <= 2 && empty(h))) return;            // for the weeks of a war, and a corps does what its army does
    if (q.level > 2) { for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].parent == h && hqs[k].level >= 2) tell(int(k), d); return; }
    if (d == Duty::Patrol && !calm(h).faced) return;            // nobody of theirs to look for
    if (q.duty != d || q.dutySince < 0) q.dutySince = hour, q.week.hour = -1, week(h), q.word.clear();       // its week begins anew
    q.duty = d, q.ordered = d != Duty::Usual, q.wish = Hq::Content, q.wished = hour;
}

int Campaign::made(int cell, uint8_t nation) const {
    if (cell < 0) return 0;
    const auto it = std::lower_bound(earth.begin(), earth.end(), cell, [](const Earth& e, int c) { return e.cell < c; });
    return it != earth.end() && it->cell == cell && friends(nation, it->nation) ? it->made : 0;
}
bool Campaign::still(const Unit& u) const { return u.inField() && u.state == State::Ready && u.train == Rail::None && u.next < 0 && u.assault < 0 && u.lost == 0 && u.cut == 0 && u.dug >= kStill && !u.goes && u.stand < 0; }       // nor whoever goes with an attack, or is on his way to a place on a line
bool Campaign::faced(const Unit& u) const {
    const Ground& g = *ground;
    for (int y = -2; y <= 2; ++y) for (int x = -2; x <= 2; ++x) {
        const int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y;
        if (qx >= 0 && qy >= 0 && qx < g.w && qy < g.h && g.land[size_t(qy * g.w + qx)] && enemies(u.nation, owner[size_t(qy * g.w + qx)])) return true;
    }
    return false;
}
Duty Campaign::dutyOf(const Unit& u) const { const int h = calms ? ends(u.hq) : -1; return h < 0 ? Duty::Usual : hqs[size_t(h)].duty; }

Campaign::Calm Campaign::calm(int h) const {
    Calm r;
    if (h < 0 || size_t(h) >= under_.size()) return r;
    const uint8_t me = hqs[size_t(h)].nation;
    std::vector<int32_t> near;
    int64_t made_ = 0, skill = 0, heart = 0, weary = 0, nose = 0, away = 0;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && u.fresh < 0) {
        ++r.divisions, made_ += made(u.cell, me), skill += u.experience, heart += u.cohesion, weary += u.weary, away += u.away;
        if (faced(u)) ++r.faced, nose += knows(u, u.cell), near.push_back(u.cell);
    }
    if (!r.divisions) return r;
    r.made = int(made_ / r.divisions), r.skill = int(skill / r.divisions), r.heart = int(heart / r.divisions), r.weary = int(weary / r.divisions), r.away = int(away / r.divisions), r.nose = r.faced ? int(nose / r.faced) : 0;
    if (me < known.size()) for (size_t i = 0; i < known[me].size(); ++i) if (const Report& k = known[me][i]; k.fresh() && !(k.flags & Report::Peace) && enemies(me, units[i].nation) && std::any_of(near.begin(), near.end(), [&](int32_t c) { return ground->apart(c, k.cell) <= 3; })) ++r.foes, r.named += (k.flags & Report::Named) != 0;
    r.quiet = war(me) && !quiet_[me] && hqs[size_t(h)].stirred >= 0 && hour - hqs[size_t(h)].stirred >= kQuietDays * kDay;
    return r;
}

// ---- What the weeks do ---------------------------------------------------------------------------------------------
float Campaign::building(const Unit& u, int cell, Duty d) const {
    // Before concrete of peace there is less to do, and frozen or drowned ground is slow work.
    return kBuild[int(d)] * float(u.men) / 15000 * (fort(cell) >= 60 ? 0.5f : 1.0f) * digs(cell);
}
float Campaign::learning(const Unit& u, Duty d) const {
    const bool touched = faced(u), crew = types[size_t(u.type)].kind == Type::Fortress || types[size_t(u.type)].local;
    return d == Duty::Train ? std::max(0.0f, float(kTeaches - u.experience) / 100 * (touched ? 0.8f : 1.2f) * (crew ? 0.5f : 1.0f)) : d == Duty::Patrol && touched && u.experience < kTeachesPatrol ? 0.5f : 0.0f;
}
Campaign::Pace Campaign::pace(int h, Duty d) const {
    Pace p;
    float skill = 0;
    int n = 0;
    if (h < 0 || size_t(h) >= under_.size()) return p;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && u.fresh < 0) {
        const int left = std::max(0, kMost[int(d)] - made(u.cell, u.nation));
        p.works += std::min(float(left), 7 * building(u, u.cell, d)), p.better += 7 * learning(u, d), skill += float(500 + u.experience), ++n;
    }
    if (n) p.works /= float(n), p.better *= 100 / std::max(1.0f, skill);
    return p;
}
void Campaign::school(int i) {
    Unit& u = units[size_t(i)];
    const Duty d = dutyOf(u);
    const bool touched = faced(u), crew = types[size_t(u.type)].kind == Type::Fortress || types[size_t(u.type)].local;
    const int k = int(d);
    // Works belong to the square.
    auto build = [&](int cell, float part, int purpose) {
        auto it = std::lower_bound(earth.begin(), earth.end(), cell, [](const Earth& e, int c) { return e.cell < c; });
        const int now = it != earth.end() && it->cell == cell ? it->made : 0, n = now < kMost[k] ? std::min(kMost[k] - now, draw(building(u, cell, d) * part, i, purpose)) : 0;
        if (n <= 0) return;
        if (it == earth.end() || it->cell != cell) it = earth.insert(it, {cell, owner[size_t(cell)], 0});
        it->made = int16_t(it->made + n);
    };
    if (friends(u.nation, owner[size_t(u.cell)])) {
        build(u.cell, 1, 220);
        // Beside its own square two of those about it where nobody of ours lies, at half the pace: the ones that border on somebody else's land first, and when wire and mines are laid there,
        // a second position behind. They hold up whoever comes that way, and are ready for whoever of ours is sent into them.
        int next[2] = {-1, -1}, least[2] = {9999, 9999};
        for (int d = 0; d < 8 && !crew; ++d) if (const int c = ground->step(u.cell, d); c >= 0 && ground->land[size_t(c)] && friends(u.nation, owner[size_t(c)])) {
            bool edge = false, held = false;
            for (int e = 0; e < 8 && !edge; ++e) if (const int o = ground->step(c, e); o >= 0) edge = ground->land[size_t(o)] && owner[size_t(o)] && !friends(u.nation, owner[size_t(o)]);
            for (int j : at(c)) held |= friends(u.nation, units[size_t(j)].nation);
            if (held) continue;
            const int m = made(c, u.nation) + (edge ? 0 : 350);
            if (m < least[0]) next[1] = next[0], least[1] = least[0], next[0] = c, least[0] = m;
            else if (m < least[1]) next[1] = c, least[1] = m;
        }
        for (int s = 0; s < 2; ++s) if (next[s] >= 0) build(next[s], 0.5f, 222 + s);
    }
    u.weary = int16_t(std::clamp(u.weary + (touched ? kTiresIn : kTiresOut)[k] + (soil(u.cell).night < 0 && touched && d != Duty::Rest ? 2 : 0), 0, 900));
    u.experience = int16_t(u.experience + draw(learning(u, d), i, 221));
    if (d == Duty::Train && u.ammo > 400) u.ammo = int16_t(std::max(400, u.ammo - 12));       // live firing; the depots make it up as they can
    if (u.nosed < 0 || ground->apart(u.nosed, u.cell) > 2) u.nose = 0, u.nosed = u.cell;       // another front: what it knew of the last one is of no use here
    const int nose = !touched ? 0 : d == Duty::Patrol ? 1000 : 200;
    u.nose = int16_t(u.nose < nose ? std::min(nose, u.nose + (d == Duty::Patrol ? 70 : 30)) : std::max(nose, u.nose - 30));
    if (d == Duty::Rest && touched && u.men < u.start && u.supply > 400) {                       // out of the line in turns, it is filled up a little even there
        int n = std::min<int>(u.start - u.men, nations[u.nation].replace * crafts(u.nation, research::Heal) / 2000);
        if (Country* b = books(u.nation)) { auto& depot = b->depot[b->frontOf(u.cell)]; n = int(std::min<int64_t>(n, depot.men)), depot.men -= n; }
        u.men += n;
    }
}

void Campaign::calmly() {
    const bool noon = hour % kDay == 12;
    std::erase_if(earth, [&](const Earth& e) { return !friends(e.nation, owner[size_t(e.cell)]); });          // taken: they face the wrong way
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (u.gone_()) continue;
        const bool lies = war(u.nation) && !quiet_[u.nation] && still(u);
        if (!earth.empty() && u.inField() && u.next < 0 && u.assault < 0 && war(u.nation)) if (const int ready = made(u.cell, u.nation); u.dug < ready) u.dug = int16_t(std::min(ready, u.dug + 150));        // trenches that are there need only be manned
        if (!lies) {
            // Attacked, or on the march: whoever is at school or on leave comes up within a day; a front that moves again ends the waiting.
            u.away = int16_t(std::max(0, u.away - 28));
            if (noon) u.weary = int16_t(std::max(0, u.weary - 4)), u.nose = int16_t(std::max(0, u.nose - 60));
            if (u.state != State::Mobilising && u.inField() && (u.lost > 0 || u.assault >= 0 || u.state == State::Away || (u.next >= 0 && u.mission == Mission::Attack))) if (const int h = ends(u.hq); h >= 0) hqs[size_t(h)].stirred = hour;
            continue;
        }
        if (!noon) continue;
        school(int(i));
        const Duty d = dutyOf(u);
        const bool crew = types[size_t(u.type)].kind == Type::Fortress || types[size_t(u.type)].local;
        u.away = int16_t(!faced(u) || crew ? 0 : d == Duty::Train ? kSchool : d == Duty::Rest ? kLeave : 0);
    }
    // A war that is over, and another one: what was said and learnt was about the old front. Where a new enemy stands before an army it is not quiet from the first morning on.
    for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& q = hqs[h];
        if (!q.nation || q.level > 2) continue;
        if (toldOff(q)) if (const int a = ends(int(h)); a >= 0) {      // an attack out of its front, strike.cpp: from the hour in which the first are told off to its end
            if (Hq& o = hqs[size_t(a)]; o.duty != Duty::Usual || o.wish != Hq::Content || o.week.hour >= 0) lapse(a);
            hqs[size_t(a)].stirred = hour;
        }
        const Nations now = quiet_[q.nation] ? Nations{} : nations[q.nation].foes;
        if (now == q.foes) continue;
        const Nations fresh = now & ~q.foes;
        q.foes = now;
        if (!now) { lapse(int(h), true), q.stirred = -1; continue; }
        if (fresh && q.stirred >= 0) {
            bool near = false;
            for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && !near) for (int y = -12; y <= 12 && !near; y += 2) for (int x = -12; x <= 12 && !near; x += 2) {
                const int qx = ground->x(u.cell) + x, qy = ground->y(u.cell) + y;
                near = qx >= 0 && qy >= 0 && qx < ground->w && qy < ground->h && fresh.has(owner[size_t(qy * ground->w + qx)]);
            }
            if (near) lapse(int(h), true), q.stirred = hour;
        }
    }
    if (hour % kDay == 4 && !forays.empty()) {
        const std::vector<Foray> go = std::move(forays);
        forays.clear();
        for (const Foray& f : go) if (hour >= f.hour) raid(f); else forays.push_back(f);
    }
    if (hour % kDay != 6) return;
    for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& q = hqs[h];
        if (q.nation == 0 || q.level > 2 || !war(q.nation) || ends(int(h)) != int(h) || under_[h].empty()) continue;
        if (q.stirred < 0) q.stirred = hour;
        // An attack of it is on its way or runs, wherever it has got to.
        if ((q.runs && q.running.stance == Stance::Attack && !striking(q)) || (q.orderIn >= 0 && q.order.stance == Stance::Attack && q.order.begins < hour + 2 * kDay) || (q.leave == Hq::ByCourse && q.chosen.plan != Hq::Halt && q.chosen.plan != Hq::Line && q.chosen.plan != Hq::None)) q.stirred = hour;
        const Calm k = calm(int(h));
        if (!k.divisions) continue;
        if (!k.quiet) {                                         // his word was for quiet weeks; when they are over he is asked anew
            if (q.duty != Duty::Usual || q.wish != Hq::Content || q.week.hour >= 0) lapse(int(h));
            continue;
        }
        if (q.week.hour < 0) week(int(h));
        const bool his = q.nation == player && waits && q.leave != Hq::ByStaff;                 // his to say; the others by their staffs
        if (q.duty == Duty::Patrol && !k.faced) lapse(int(h));          // drawn back: there is nobody to look for, and it asks again
        const bool worn = q.duty != Duty::Rest && k.weary >= kWornOut, done = (q.duty == Duty::Dig && k.made >= 900) || (q.duty == Duty::Train && k.skill >= kTeaches - 25) || (q.duty == Duty::Rest && k.weary < 15);
        if (!his) q.wish = Hq::Content, q.ordered &= !worn && !done;    // its staff goes on where his word has nothing more to give
        if (!q.ordered && !his) judge(int(h)), sally(int(h));
        if (q.nation != player) continue;
        if (hour - q.week.hour >= 7 * kDay) week(int(h));
        finds(int(h));
        // It asks when nobody has told it, when there is no more to be had from what it does, and when its men have had enough.
        if (q.wish != Hq::Content || (q.wished >= 0 && hour < q.wished + 10 * kDay)) continue;
        if (!his) continue;
        if (!q.ordered) { if ((q.wished < 0 || hour >= q.wished + 28 * kDay) && (k.faced || k.divisions >= 4 || k.divisions * 8 >= std::count_if(units.begin(), units.end(), [&](const Unit& u) { return u.nation == player && u.inField() && u.state != State::Mobilising; }))) q.wish = Hq::Idle; }
        else if (worn) q.wish = Hq::Worn;
        else if (done) q.wish = Hq::Finished;
        if (q.wish == Hq::Content) continue;
        q.wished = hour;
        // Without a place: the interface lays the sheet before him, and nothing else tells of it.
        say(Event::Line, q.nation, -1, 0, q.name + (q.wish == Hq::Idle ? ": its front is quiet. What should it do?" : q.wish == Hq::Worn ? k.faced ? ": its men have been in the line too long" : ": its men are tired of the work" : ": it has nothing more to gain from what it is doing"), true).hq = int32_t(h);
    }
}

// The staffs of everybody else, and his own that he lets go by their judgement. They look at what they can know of themselves, and never at the calendar.
void Campaign::judge(int h) {
    Hq& q = hqs[size_t(h)];
    if ((hour / kDay + h) % 7) return;
    const Calm k = calm(h);
    bool soon = q.stance == Stance::Attack, woken = false;
    for (auto& d : deployments) if (d.nation == q.nation && d.hour > hour && d.hour < hour + 40 * kDay) soon |= std::find(d.hqs.begin(), d.hqs.end(), h) != d.hqs.end();
    for (int i : under_[size_t(h)]) woken |= units[size_t(i)].raided >= 0 && hour - units[size_t(i)].raided < kAwake;
    Duty d;
    if (k.weary > kWornOut + 40 || (q.duty == Duty::Rest && k.weary > 60)) d = Duty::Rest;
    else if (soon) d = k.faced && k.nose < 600 ? Duty::Patrol : Duty::Train;
    else if (woken && k.faced && k.nose < 500) d = Duty::Patrol;
    else if (k.faced && k.made < 450) d = Duty::Dig;
    else if (k.skill < 600) d = Duty::Train;
    else d = k.made < 900 ? Duty::Dig : Duty::Rest;
    if (d != q.duty) q.duty = d, q.dutySince = hour;
}

// Now and then it sends somebody over, by the same rules as the player: where its chances are best by what it knows, and never at bad ones.
void Campaign::sally(int h) {
    const Hq& q = hqs[size_t(h)];
    if (q.nation == player || unit(h, 260) >= kTheirs[int(q.duty)]) return;
    Venture best;
    std::vector<int> asked;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; still(u) && faced(u) && asked.size() < 6) {
        int foe = -1;
        for (size_t k = 0; k < known[q.nation].size() && foe < 0; ++k) if (const Report& r = known[q.nation][k]; r.fresh() && enemies(q.nation, units[k].nation) && ground->apart(r.cell, u.cell) <= 2) foe = r.cell;
        if (foe < 0 || std::find(asked.begin(), asked.end(), foe) != asked.end()) continue;
        asked.push_back(foe);
        if (const Venture v = considerForay(foe, false, q.nation); v && v.odds > best.odds) best = v;
    }
    if (best && float(best.odds) >= 45 * wary(h)) forays.push_back({best.unit, best.cell, best.hour, q.duty == Duty::Patrol && unit(h, 261) < 0.3f});
}

// Once a week, for the player's: one sentence with what has changed.
void Campaign::week(int h) {
    Hq& q = hqs[size_t(h)];
    const Calm k = calm(h);
    if (q.week.hour >= 0 && hour > q.week.hour && q.nation == player && k.divisions) {
        auto change = [](int now, int was) { const int d = (now + 5) / 10 - (was + 5) / 10; return d > 0 ? ", up " + std::to_string(d) + " in a week" : d < 0 ? ", down " + std::to_string(-d) + " in a week" : ", unchanged"; };
        const std::string works = "field works " + std::to_string((k.made + 5) / 10) + " %" + change(k.made, q.week.made), heart = "morale " + std::to_string((k.heart + 5) / 10) + " %" + change(k.heart, q.week.heart);
        const int better = int(std::lround((float(500 + k.skill) / float(500 + q.week.skill) - 1) * 1000));
        std::string s = q.name + " ";
        if (q.duty == Duty::Dig) s += "digs: " + works;
        else if (q.duty == Duty::Train) s += "trains: " + (better > 0 ? "its divisions fight " + std::to_string(better / 10) + "." + std::to_string(better % 10) + " % better than a week ago" : std::string("no progress this week")) + (k.away > 150 ? ", and up to a third of its men are out of the line" : "");
        else if (q.duty == Duty::Patrol) s += "patrols: " + (k.foes ? "it has found " + divisions(k.foes) + " opposite and identified " + (k.named >= k.foes ? k.foes == 1 ? "it" : "all of them" : k.named ? std::to_string(k.named) + " of them" : std::string("none")) : std::string("no enemy found opposite"));
        else if (q.duty == Duty::Rest) s += "rests: " + heart;
        else s += "waits: " + heart + ", " + works;
        if (q.week.lost > 0) s += "; " + count(q.week.lost) + (q.week.lost == 1 ? " man" : " men") + " lost on patrol and to enemy fire";
        q.word = s + ".";
        say(Event::Line, q.nation, q.cell, 0, q.word, true).hq = h;
    }
    q.week = {hour, 0, int16_t(k.made), int16_t(k.skill), int16_t(k.heart), int16_t(k.named)};
}

// ---- What is known of him ------------------------------------------------------------------------------------------
// An attack somebody at war with us is getting ready near there: armies that are brought up for a day, orders that go out now, or simply many more of them than of ours.
// On whom: whoever of those it is meant for, or we ourselves, has the nearest land; an army that is brought to our border for a war with others will go for us too.
Campaign::Signs Campaign::looming(int cell, uint8_t me) const {
    Signs r;
    const Ground& g = *ground;
    for (auto& d : deployments) if (enemies(me, d.nation) && d.hour > hour && d.hour < hour + 35 * kDay) for (int32_t p : d.place) if (g.apart(p, cell) <= 12) {
        const int in = (d.hour - hour) / kDay;
        if (r.days >= 0 && in >= r.days) continue;
        // An attack on a neutral neighbour is not one on us, though the armies for it may lie opposite.
        bool ours = false;
        for (int n = 1; n < here(); ++n) ours |= d.against.has(n) && friends(me, uint8_t(n));
        r.days = in;
        double far = 1e18;
        for (int y = -14; y <= 14; ++y) for (int x = -14; x <= 14; ++x) {
            const int qx = g.x(p) + x, qy = g.y(p) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            const int c = qy * g.w + qx;
            const uint8_t o = owner[size_t(c)];
            if (!g.land[size_t(c)] || !o || !(d.against.has(o) || (friends(me, o) && ours))) continue;
            if (const double m = g.metres(c, p); m < far) far = m, r.whom = friends(me, o) ? me : o;
        }
    }
    // Orders that are out: for a square of ours near here, by as many as its staffs want for it (drill() goes by the same). Whoever has such an order and has lain still with it for weeks will not come.
    std::map<int, float> aimed;
    for (auto& u : units) if (u.inField() && enemies(me, u.nation) && g.apart(u.cell, cell) <= 6) {
        const bool next = u.nextTarget >= 0 && u.nextMission == Mission::Attack;
        if (const int to = next ? u.nextTarget : u.mission == Mission::Attack && !still(u) ? u.target : -1; to >= 0 && friends(me, owner[size_t(to)]) && g.apart(to, cell) <= 6) aimed[to] += power(u, true) * 100 / float(std::max<int>(80, nations[u.nation].boldness));
    }
    for (auto& [to, p] : aimed) {
        float stands = 0;
        for (int j : at(to)) if (friends(me, units[size_t(j)].nation)) stands += power(units[size_t(j)], false) * shield(units[size_t(j)]);
        if (p >= stands) r.days = 0, r.whom = me;
    }
    return r;
}

// Of a division that lies still opposite troops that lie still, nobody sees more than some wire and smoke: what stands there is known from patrols and prisoners. One that has
// marched off at night is missed only after a while. look: the hour's watch on the square in question, as look() has it.
bool Campaign::dim(int by, const Unit& u, int look, Report& r, const std::vector<int16_t>& nose, int i) {
    const bool lies = still(u), away = r.cell >= 0 && (r.cell != u.cell || !u.inField());
    if (!look) return false;
    const int n = nose[size_t(away ? r.cell : u.cell)];
    if (n < 0 || n > 1000) return false;                        // nobody there, or somebody who marches or fights and sees what he meets
    if (away) {
        if (u.inField() && !lies && nose[size_t(u.cell)] >= 0 && ground->apart(u.cell, r.cell) <= 2) return false;             // on the march beside us: seen
        const float notice = look == 2 ? 0.01f + 0.12f * float(n) / 1000 : 0.005f + 0.04f * float(n) / 1000;
        if (hour - r.hour > kStale || unit(i, 55, by) < notice) {
            if (by == player && look == 2 && (r.flags & Report::Named) && !(r.flags & Report::Peace) && hour - r.hour < kStale) say(Event::Line, player, r.cell, 2, "The " + plain(u.name) + " has left its position " + about(place(r.cell)) + ". We do not know yet who has relieved it.", true).other = u.nation;
            if (r.flags & Report::Lie) unmasked(uint8_t(by), i, true);
            r = {};
        }
        return true;
    }
    if (!lies) return false;
    const float see = look == 2 ? 0.02f + 0.30f * float(n) / 1000 : 0.04f * float(n) / 1000, name = (look == 2 ? 0.002f : 0.0f) + (look == 2 ? 0.03f : 0.008f) * float(n) * float(n) / 1e6f;
    if (r.cell >= 0 && hour - r.hour > kStale) r.flags |= Report::Old;
    if (unit(i, 56, by) >= see) return true;
    const auto guess = [&](float v, int p) { return int16_t(std::min(30000.0f, v * (n > 600 ? 0.8f + 0.4f * unit(i, p, by) : 0.6f + 0.8f * unit(i, p, by)))); };
    const uint8_t flags = uint8_t((r.flags & (Report::Named | Report::Kind)) | (look == 2 ? Report::Kind : 0) | (unit(i, 53, by) < name ? Report::Named : 0));
    r = {u.cell, hour, guess(power(u, false) * 10, 52), guess(float(u.men) / 100, 54), -1, flags};
    return true;
}

// What the patrols of one of his armies bring home without being asked.
void Campaign::finds(int h) {
    Hq& q = hqs[size_t(h)];
    const uint8_t me = q.nation;
    const Calm k = calm(h);
    if (!k.faced) return;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; still(u) && faced(u) && (q.warned < 0 || hour > q.warned + 10 * kDay)) {
        const Signs near = looming(u.cell, me);
        const bool real = near && unit(i, 230) < (near.days ? 0.10f : 0.30f) * float(knows(u, u.cell)) / 1000, ghost = !near && unit(i, 231) < kGhosts;       // men in a trench hear engines that are not there, too
        if (!real && !ghost) continue;
        q.warned = hour;
        // Who listens in the dark knows neither for whom it is meant nor the day, and what is not so sounds the same.
        const int said = real ? std::max(0, int(std::lround(float(near.days) * (0.6f + 0.8f * unit(i, 232))))) : 3 + int(25 * unit(i, 232));
        auto& e = say(Event::Line, me, u.cell, 2, q.name + ": our patrols " + about(place(u.cell)) + " hear lorries and guns every night, more than in the past weeks. An attack may come " + roughly(said) + ".", true);
        e.hq = h, e.unit = i;
        return;
    }
    // How many of them really stand opposite, every three weeks: patrols and prisoners tell when many have come, though not for what.
    int stand = 0;
    const std::string since = dateOf(std::max(0, q.stoodAt) / kDay);       // three weeks ago at most: the day and the month say it
    for (auto& v : units) if (v.inField() && enemies(me, v.nation) && types[size_t(v.type)].kind != Type::Fortress && !types[size_t(v.type)].local) for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && ground->apart(u.cell, v.cell) <= 4 && faced(u)) { ++stand; break; }
    if (q.stoodAt < 0) q.stood = int16_t(stand), q.stoodAt = hour;
    else if (stand >= q.stood + 3 && stand * 2 >= q.stood * 3 && unit(h, 262) < 0.25f * float(k.nose) / 1000) {
        say(Event::Line, me, q.cell, 2, q.name + ": the enemy is gathering opposite us. " + phrase::big(divisions(stand)) + " are within a day's march of our line; on " + since.substr(0, since.rfind(' ')) + " there " + (q.stood == 1 ? "was" : "were") + " " + (!q.stood ? "none" : stand > 6 && q.stood > 1 ? std::to_string(q.stood) : divisions(q.stood).substr(0, divisions(q.stood).find(' '))) + ". We do not know why.", true).hq = h;
        q.stood = int16_t(stand), q.stoodAt = hour;
    } else if (hour - q.stoodAt >= 21 * kDay) q.stood = int16_t(stand), q.stoodAt = hour;
    if (k.nose < 450 || (q.shown >= 0 && hour < q.shown + 14 * kDay)) return;
    // The place where least is believed to stand, if it is much less than elsewhere before this army.
    float all = 0, least = 1e9f;
    int n = 0, weak = -1;
    std::vector<int> asked;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; still(u) && knows(u, u.cell) > 450) for (int d = 0; d < 8; ++d) {
        const int c = ground->step(u.cell, d);
        if (c < 0 || !ground->land[size_t(c)] || !enemies(me, owner[size_t(c)]) || std::find(asked.begin(), asked.end(), c) != asked.end()) continue;
        asked.push_back(c);
        const float s = expected(me, c, 1);
        all += s, ++n;
        if (const float v = s + 6.0f * float(fort(c)) / 100 + ((ground->great[size_t(u.cell)] >> d & 1) ? 6.0f : 0.0f); v < least) least = v, weak = c;
    }
    if (n < 4 || weak < 0 || expected(me, weak, 1) > 0.35f * all / float(n) || (q.thin >= 0 && ground->apart(q.thin, weak) <= 3 && hour < q.shown + 60 * kDay)) return;
    q.shown = hour, q.thin = weak;
    int near = 0;
    for (auto& s : seen_[me]) near += ground->apart(s.first, weak) <= 1;
    say(Event::Line, me, weak, 2, q.name + ": a weak spot in the enemy line " + about(place(weak)) + ". Our patrols have found " + (near ? "only " + divisions(near) : std::string("no troops")) + " within 12 km of it, far fewer than elsewhere on this front.", true).hq = h;
}

// ---- A raid --------------------------------------------------------------------------------------------------------
// Whose patrols have been in their wire knows the ways through and every loophole: that opens up to half of all they have dug, built and poured. Not as much where theirs are out every
// night too.
float Campaign::opened(int cell, uint8_t me) const {
    if (!calms) return 0;
    int know = 0, theirs = 0;
    for (int d = 0; d < 8; ++d) if (const int c = ground->step(cell, d); c >= 0) for (int j : at(c)) if (const Unit& u = units[size_t(j)]; u.assault == cell && enemies(me, u.nation)) know = std::max(know, knows(u, cell));
    for (int j : at(cell)) if (friends(me, units[size_t(j)].nation)) theirs = std::max(theirs, knows(units[size_t(j)], cell));
    return 0.5f * float(know) / 1000 * (1 - 0.5f * float(theirs) / 1000);
}
float Campaign::chances(const Unit& u, int cell, const Unit* foe, bool big) const {
    float p = 0.50f + 0.25f * float(knows(u, cell)) / 1000 + float(u.experience - 500) / 1000 + (big ? 0.12f : 0.0f) + 0.2f * float(u.cohesion - 900) / 1000 - 0.15f * float(fort(cell)) / 100;
    bool great = false, river = false;
    for (int c = u.cell, k = 0; c >= 0 && c != cell && k < 3; ++k) { const int d = ground->direction(c, cell); great |= ground->great[size_t(c)] >> d & 1, river |= ground->river[size_t(c)] >> d & 1, c = ground->step(c, d); }
    p -= great ? 0.15f : river ? 0.05f : 0.0f;
    if (foe) p -= 0.20f * float(made(foe->cell, foe->nation)) / 1000 + (foe->raided >= 0 && hour - foe->raided < kAwake ? 0.25f : 0.0f) + 0.12f * float(knows(*foe, foe->cell)) / 1000 + float(foe->experience - 500) / 2000;
    return std::clamp(p, 0.08f, 0.92f);
}
Campaign::Venture Campaign::considerForay(int cell, bool big, uint8_t nation) const {
    const uint8_t me = nation ? nation : player;
    Venture r;
    if (!calms || cell < 0 || !ground->land[size_t(cell)]) return r;
    if (!war(me)) { r.answer = Answer::NotNow; return r; }
    // A finger on a map is 8 km wide: the nearest square of his that one of ours lies beside.
    int best = -1;
    double far = 1e18;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == me && still(u) && u.fresh < 0 && ground->apart(u.cell, cell) <= 3) {
        const bool tired = u.foray >= 0 && hour < u.foray + kAgain, goes = std::any_of(forays.begin(), forays.end(), [&](auto& f) { return f.unit == int(i); });
        for (int k = 0; k < 25; ++k) {
            const int x = ground->x(u.cell) + k % 5 - 2, y = ground->y(u.cell) + k / 5 - 2, c = y * ground->w + x;
            if (x < 0 || y < 0 || x >= ground->w || y >= ground->h || !ground->land[size_t(c)] || !enemies(me, owner[size_t(c)]) || ground->apart(c, cell) > 1) continue;
            const double m = ground->metres(c, cell) + 0.3 * ground->metres(c, u.cell) + (tired || goes ? 5e5 : 0) - float(knows(u, c) + u.experience) * 2;
            if (m < far) far = m, best = int(i), r.cell = c, r.answer = goes || tired ? Answer::Worn : Answer::Yes;
        }
    }
    if (best < 0) return r;
    const Unit& u = units[size_t(best)];
    const Unit* foe = nullptr;                                  // as far as we know
    for (size_t i = 0; i < known[me].size(); ++i) if (const Report& k = known[me][i]; k.fresh() && enemies(me, units[i].nation) && ground->apart(k.cell, r.cell) <= 1 && (!foe || k.cell == r.cell)) foe = &units[i];
    Unit like;                                                  // what our staff takes him for: of what he is really worth it knows nothing
    if (foe) like.nation = foe->nation, like.cell = r.cell, like.raided = foe->raided;
    if (foe && std::any_of(forays.begin(), forays.end(), [&](auto& f) { return units[size_t(f.unit)].nation == me && ground->apart(f.cell, r.cell) <= 1; })) like.raided = hour;       // somebody of ours goes there the same night: they will be awake
    r.unit = best, r.nobody = !foe, r.men = big ? kBattalion : kCompany, r.odds = int(100 * chances(u, r.cell, foe ? &like : nullptr, big));
    r.lose = int(float(r.men) * (0.13f * float(r.odds) + 0.33f * float(100 - r.odds)) / 100);
    r.hour = hour + (28 - hour % kDay) % kDay;
    if (r.hour - hour < 3) r.hour += kDay;
    return r;
}
Campaign::Venture Campaign::foray(int cell, bool big) {
    const Venture v = considerForay(cell, big);
    if (v) forays.push_back({v.unit, v.cell, v.hour, big});
    return v;
}
bool Campaign::stopForay(int cell) { return std::erase_if(forays, [&](const Foray& f) { return f.cell == cell; }) > 0; }

void Campaign::raid(const Foray& f) {
    Unit& u = units[size_t(f.unit)];
    const uint8_t me = u.nation;
    const std::string who = plain(u.name), where = about(place(f.cell));
    const uint8_t held = owner[size_t(f.cell)];
    if (!enemies(me, held) && !friends(me, held)) return;       // at peace with him by now: everybody knows why nobody goes over
    bool fighting = false;                                      // he, or a neighbour, is in a battle there
    for (int d = -1; d < 8; ++d) if (const int c = d < 0 ? f.cell : ground->step(f.cell, d); c >= 0) for (int j : at(c)) fighting |= enemies(me, units[size_t(j)].nation) && (units[size_t(j)].state == State::Away || units[size_t(j)].assault >= 0);
    if (const char* why = u.gone_() ? " no longer exists." : !still(u) || ground->apart(u.cell, f.cell) > 2 ? " is no longer in position there." : nullptr; why || friends(me, held) || fighting) {
        say(Event::Line, me, f.cell, 2, "The raid " + where + " was called off: " + (why ? who + why : friends(me, held) ? "the enemy no longer holds that place." : "there is fighting there."), true).unit = f.unit;
        return;
    }
    const int size = std::min(f.big ? kBattalion : kCompany, u.men / 4), i = f.unit;
    int foe = -1;
    for (int d = -1; d < 8 && foe < 0; ++d) if (const int c = d < 0 ? f.cell : ground->step(f.cell, d); c >= 0) for (int j : at(c)) if (foe < 0 && enemies(me, units[size_t(j)].nation)) foe = j;
    if (u.nosed < 0 || ground->apart(u.nosed, u.cell) > 2) u.nose = 0, u.nosed = u.cell;
    u.foray = hour, u.ammo = int16_t(std::max(0, u.ammo - (f.big ? 80 : 15)));
    auto& mine = known[me];
    mine.resize(units.size());
    const int h = ends(u.hq);
    auto pay = [&](Unit& v, int men) { men = std::min(men, v.men); v.men -= men, v.toll += men, nations[v.nation].dead += men; if (&v == &u && h >= 0) hqs[size_t(h)].week.lost += men; return men; };
    std::string what;
    int came[3] = {};                                           // for whoever is visited: men taken, hurt; theirs lost
    if (foe < 0) {
        for (size_t k = 0; k < mine.size(); ++k) if (mine[k].cell >= 0 && ground->apart(mine[k].cell, f.cell) <= 1 && enemies(me, units[k].nation)) { if (mine[k].flags & Report::Lie) unmasked(me, int(k), true); mine[k] = {}; }
        const int lost = pay(u, draw(float(size) * 0.03f, i, 240));
        what = who + " crossed the lines " + where + " and found nobody: there are no enemy troops there or close by. " + (lost ? count(lost) + (lost == 1 ? " man" : " men") + " lost to mines." : "No losses.");
        u.nose = int16_t(std::min(1000, u.nose + 150));
    } else {
        Unit& v = units[size_t(foe)];
        const bool won = unit(i, 241) < chances(u, f.cell, &v, f.big);
        const int lost = pay(u, std::max(1, draw(float(size) * (won ? 0.08f + 0.10f * unit(i, 242) : 0.22f + 0.22f * unit(i, 242)), i, 243)));
        if (!won && me != player && h >= 0) hqs[size_t(h)].bled += lost;        // its staff remembers what gained nothing: restraint.cpp
        const int hurt = pay(v, std::min(v.men / 2, draw(float(size) * (won ? 0.10f + 0.12f * unit(i, 245) : 0.02f + 0.06f * unit(i, 245)), i, 246))), taken = won ? std::min(v.men, 3 + int(unit(i, 244) * (f.big ? 45 : 12))) : 0;
        came[0] = taken, came[1] = hurt, came[2] = lost;
        v.men -= taken, v.toll += taken, nations[v.nation].prisoners += taken, v.raided = hour;
        u.nose = int16_t(std::min(1000, u.nose + 150)), u.weary = int16_t(std::clamp(u.weary + (won ? -15 : 30), 0, 900));
        if (won && u.experience < kTeaches) u.experience = int16_t(u.experience + (f.big ? 3 : 1));
        std::string wrecked;
        if (f.big && won) {
            for (auto& e : earth) if (e.cell == v.cell && e.made >= 50) e.made = int16_t(e.made - std::min<int>(e.made, 60 + int(unit(i, 247) * 120))), wrecked = " We blew up some of their posts and wire.";
            v.cohesion = std::min(v.cohesion, int16_t(std::max(300, v.cohesion - 60))), v.weary = int16_t(std::min(900, v.weary + 40)), v.dug = std::min(v.dug, int16_t(std::max(kStill, v.dug - 150)));
        }
        Report& r = mine[size_t(foe)];
        if (r.flags & Report::Lie) unmasked(me, foe, true);
        const float rough = won ? 0.95f + 0.1f * unit(i, 248) : 0.7f + 0.6f * unit(i, 248);
        r = {v.cell, hour, int16_t(std::min(30000.0f, power(v, false) * 10 * rough)), int16_t(std::min(30000.0f, float(v.men) / 100 * rough)), -1, uint8_t(Report::Kind | (won ? Report::Named : r.flags & Report::Named))};
        if (!won) what = "The raid " + where + " was spotted at the wire and beaten off. " + count(lost) + " of " + count(size) + " men lost, no prisoners taken, and the enemy there is now on the alert.";
        else {
            what = who + " brought back " + count(taken) + (taken == 1 ? " prisoner " : " prisoners ") + "from " + (where.starts_with("at ") ? where.substr(3) : where) + ", of the " + plain(v.name) + ": " + men(v.men) + ", " + (v.experience < 430 ? "older reservists with little training" : v.experience < 580 ? "ordinary troops" : "well-trained troops") + (v.weary > 300 ? ", worn out by the line" : "") + ". ";
            // What men in a cage have heard of who lies behind them, not all of it, and some of it wrong.
            int told = 0;
            for (size_t k = 0; k < units.size(); ++k) if (const Unit& o = units[k]; int(k) != foe && o.inField() && enemies(me, o.nation) && ground->apart(o.cell, f.cell) <= 6 && ground->apart(o.cell, f.cell) > 1 && unit(int(k), 249, i) < (f.big ? 0.7f : 0.5f)) {
                ++told;
                if (mine[k].cell < 0 || mine[k].hour < hour - 3 * kDay) mine[k] = {o.cell, hour, int16_t(std::min(30000.0f, power(o, false) * 10 * (0.7f + 0.6f * unit(int(k), 250, i)))), int16_t(std::min(30000.0f, float(o.men) / 100 * (0.7f + 0.6f * unit(int(k), 251, i)))), -1, uint8_t(Report::Kind | (unit(int(k), 252, i) < 0.6f ? Report::Named : 0) | Report::Prisoner << 3)};
            }
            what += told ? "Besides their own they speak of " + divisions(told) + " within 50 km. " : "They know nothing of any troops behind them. ";
            const Signs near = looming(f.cell, me);
            if (near && unit(i, 253) < (f.big ? 0.8f : 0.6f)) {
                // On whom is what they have been told, or have guessed: one in four is wrong.
                int whom = near.whom;
                if (unit(i, 257) < 0.25f) {
                    std::vector<int> all{int(me)};
                    for (auto& d : deployments) if (d.nation == v.nation) for (int n = 1; n < here(); ++n) if (d.against.has(n) && std::find(all.begin(), all.end(), n) == all.end()) all.push_back(n);
                    whom = all[size_t(unit(i, 258) * float(all.size())) % all.size()];
                }
                what += "They expect to attack " + (whom == me || !whom ? std::string("here") : nations[size_t(whom)].name) + " " + roughly(int(std::lround(float(near.days) * (0.7f + 0.6f * unit(i, 254))))) + ". ";
                if (h >= 0) hqs[size_t(h)].warned = hour;
            } else what += "They know of no planned attack. ";
            what += "We lost " + count(lost) + " of " + count(size) + " men, the enemy " + count(hurt) + "." + wrecked;
        }
    }
    if (const uint8_t him = foe >= 0 ? units[size_t(foe)].nation : 0; him == player && player) {        // they came to us
        const Unit& v = units[size_t(foe)];
        Report& r = known[him][size_t(i)];
        r = {u.cell, hour, int16_t(std::min(30000.0f, power(u, false) * 10 * (0.8f + 0.4f * unit(i, 255)))), int16_t(std::min(30000.0f, float(u.men) / 100 * (0.8f + 0.4f * unit(i, 256)))), -1, uint8_t(Report::Kind | Report::Named)};
        auto& e = say(Event::Line, him, u.cell, 2, came[0] ? "An enemy raid by night, " + about(place(v.cell)) + ", took " + count(came[0]) + (came[0] == 1 ? " man" : " men") + " of the " + plain(v.name) + " prisoner. " + (came[1] ? count(came[1]) + " more were killed or wounded. " : std::string()) + "The enemy now knows who is holding there. The dead they left behind belong to the " + who + "." : "A raid on the " + plain(v.name) + ", " + about(place(v.cell)) + ", was beaten off at the wire. " + (came[1] ? "We lost " + count(came[1]) + (came[1] == 1 ? " man" : " men") : std::string("We lost nobody")) + ", the enemy " + count(came[2]) + ". They belong to the " + who + ".", true);
        e.unit = foe, e.hq = ends(v.hq), e.other = me;
    }
    auto& e = say(Event::Line, me, f.cell, 2, what, true);
    e.unit = i, e.hq = h, e.other = foe >= 0 ? units[size_t(foe)].nation : 0;
    if (foe >= 0) if (Unit& v = units[size_t(foe)]; v.men * 100 < v.start * 15) leave(v, State::Destroyed, 50);          // as fight() has it: there is nothing left of it
}
}  // namespace campaign
