// Commanders as people (docs/commanders.md): who leads what, what he has done in this war, appointing, relieving, promoting, and what becomes of him when his army is
// no more. They decide what their staffs decided before: which odds, how soon, which plan. Nothing here touches a fight. Nothing runs unless Campaign::persons is set.
// Whoever has nothing documented about him is average, and so is whoever nobody knows. What a court found is on his sheet and nowhere in this file.
#include "calendar.hpp"
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// All ours: nobody has measured them.
constexpr int kDays[4] = {2, 3, 5, 7};                          // until a new man has the staff of a division, corps, army or army group in hand
constexpr float kOdds = 0.12f, kHours = 0.15f;                  // a step of risk, and of pace
constexpr int kNear = 4;                                        // squares: whose ground it was that has changed hands
constexpr int kTowns = 8;
std::string brief(const std::string& s) { return s.substr(0, std::min(s.find(" ("), s.find(", "))); }
std::string the(const std::string& s) {                        // "the 10th Army", "XIX Corps", "Army Łódź", "the Ukrainian Front"
    const bool number = !s.empty() && s[0] >= '0' && s[0] <= '9';
    for (const char* e : {" Front", " Force", " District", " Command", " Division", " Staff"}) if (s.ends_with(e)) return "the " + s;
    return number ? "the " + s : s;
}
int yearsAt(const Man& m, int day) { return m.born ? (day - m.born) * 100 / 36525 : -1; }
}  // namespace

int People::gradeOf(uint8_t nation, const std::string& rank) const {
    if (!rank.empty()) for (auto it = ladder.lower_bound({nation, 0}); it != ladder.end() && it->first.first == nation; ++it) for (auto& r : it->second.all) if (r == rank) return it->first.second;
    return -1;
}

// ---- Who sits where ------------------------------------------------------------------------------------------------
void Campaign::seat() {
    seats_.assign(hqs.size(), -1), unitSeats_.assign(units.size(), -1), chairs.resize(hqs.size());
    for (size_t i = 0; i < officers.size(); ++i) if (const Officer& o = officers[i]; o.state == Officer::Serves) {
        if (o.hq >= 0 && size_t(o.hq) < seats_.size()) seats_[size_t(o.hq)] = int32_t(i);
        if (o.other >= 0 && size_t(o.other) < seats_.size()) seats_[size_t(o.other)] = int32_t(i);
        if (o.unit >= 0 && size_t(o.unit) < unitSeats_.size()) unitSeats_[size_t(o.unit)] = int32_t(i);
    }
}

void Campaign::setPersons(bool on) {
    if (on == persons || (on && !roll)) return;
    persons = on, officers.clear(), chairs.clear(), seats_.clear(), unitSeats_.clear();
    if (!on) return;
    officers.resize(roll->men.size());
    const int day = hour / 24, k = day < calendar::dayOf(1939, 6, 1) ? 0 : day < calendar::dayOf(1940, 3, 1) ? 1 : 2;
    for (size_t i = 0; i < officers.size(); ++i) officers[i].grade = roll->men[i].grade[k] >= 0 ? roll->men[i].grade[k] : k == 2 ? roll->men[i].grade[1] : int8_t(-1);
    for (size_t i = 0; i < officers.size(); ++i) officers[i].nation = roll->men[i].nation;
    seat();
    // The staffs from above to below: whoever has two posts has the higher one first, and the other beside it.
    for (int level = 3; level > 0; --level) for (size_t h = 0; h < hqs.size(); ++h) {
        Hq& q = hqs[h];
        if (q.level != level || (q.cell < 0 && under_[h].empty())) continue;        // one that is formed later
        std::string who = q.commander;
        if (const auto it = roll->at.find(q.id); who.empty() && it != roll->at.end()) who = it->second;
        const int m = who.empty() ? -1 : roll->named(q.nation, who);
        if (m < 0) continue;
        Officer& o = officers[size_t(m)];
        chairs[h].had = true;
        if (o.state == Officer::Serves) { if (o.other < 0) o.other = int16_t(h); }
        else o.state = Officer::Serves, o.hq = int16_t(h), o.since = hour;
        q.commander = roll->men[size_t(m)].name;
    }
    seat(), newcomers(), seat();
    // What stands in the newspapers of the last peace: who commands an army. Who has a corps, one hears later.
    for (size_t h = 0; h < hqs.size(); ++h) if (friends(player, hqs[h].nation) || hqs[h].level > 1) chairs[h].seen = seats_[h], chairs[h].seenAt = seats_[h] >= 0 ? hour : -1;
}

// Divisions and staffs that have come since: the man history gave them, if he is free and nobody has led there yet.
void Campaign::newcomers() {
    auto free = [&](uint8_t n, const std::string& id) {
        const auto it = roll->at.find(id);
        const int m = it == roll->at.end() ? -1 : roll->named(n, it->second);
        return m >= 0 && officers[size_t(m)].state == Officer::Free ? m : -1;
    };
    for (size_t h = 0; h < hqs.size(); ++h) if (!chairs[h].had && seats_[h] < 0 && !under_[h].empty()) if (const int m = free(hqs[h].nation, hqs[h].id); m >= 0) takesOver(m, int(h), -1), seats_[h] = m;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; unitSeats_[i] < 0 && !u.gone_() && u.state != State::Mobilising) if (const int m = free(u.nation, u.id); m >= 0) if (const Officer& o = officers[size_t(m)]; o.past.empty()) takesOver(m, -1, int(i)), unitSeats_[i] = m;
}

void Campaign::takesOver(int m, int hq, int unit) {
    Officer& o = officers[size_t(m)];
    o.state = Officer::Serves, o.hq = int16_t(hq), o.other = -1, o.unit = unit, o.since = hour, o.here = {};
    if (hq >= 0) hqs[size_t(hq)].commander = roll->men[size_t(m)].name, chairs[size_t(hq)].had = true, chairs[size_t(hq)].empty = -1;
}
// He gives up what he has. Whoever led there after him has it already, or nobody has.
void Campaign::leaves(int m, How how) {
    Officer& o = officers[size_t(m)];
    if (o.state != Officer::Serves) return;
    for (int h : {int(o.hq), int(o.other)}) if (h >= 0) o.past.push_back({brief(hqs[size_t(h)].name), o.since, hour, uint8_t(how)}), hqs[size_t(h)].commander.clear(), chairs[size_t(h)].empty = hour;
    if (o.unit >= 0) o.past.push_back({brief(units[size_t(o.unit)].name), o.since, hour, uint8_t(how)});
    o.state = Officer::Free, o.hq = o.other = -1, o.unit = -1, o.since = hour;
}

// ---- What is known of him --------------------------------------------------------------------------------------------
int Campaign::ageOf(int m) const { return m < 0 ? -1 : yearsAt(roll->men[size_t(m)], hour / 24); }
std::string Campaign::rankOf(int m) const {
    if (m < 0 || officers[size_t(m)].grade < 0) return "";
    const Man& k = roll->men[size_t(m)];
    const int g = officers[size_t(m)].grade;
    for (int i = 0; i < 4; ++i) if (k.grade[i] == g) return k.rank[i];       // of his own arm
    const auto it = roll->ladder.find({k.nation, g});
    return it == roll->ladder.end() ? "" : it->second.rank;
}
// Whose rank no source gives is a general all the same, if he leads a division or more: "Georges Blanchard, commander of the 1st Army" stood beside "général d'armée Charles Huntziger". Not the Red Army's, which had none before May 1940.
std::string Campaign::titled(int m) const {
    if (m < 0) return "";
    const Officer& o = officers[size_t(m)];
    std::string r = rankOf(m);
    if (r.empty() && (o.hq >= 0 || (o.unit >= 0 && types[size_t(units[size_t(o.unit)].type)].men >= 9000))) if (const std::string& n = nations[roll->men[size_t(m)].nation].name; n != "Soviet Union") r = n == "France" ? "général" : "General";
    return (r.empty() ? "" : r + " ") + roll->men[size_t(m)].name;
}
std::string Campaign::postOf(int m) const {
    if (m < 0) return "";
    const Officer& o = officers[size_t(m)];
    if (o.state == Officer::Fallen) return "killed in this war";
    if (o.state == Officer::Taken) return "a prisoner of war";
    if (o.state == Officer::Purged) return "arrested, and shot by his own state";
    if (o.hq >= 0) return "commands " + the(brief(hqs[size_t(o.hq)].name)) + (o.other >= 0 ? " and " + the(brief(hqs[size_t(o.other)].name)) : "");
    if (o.unit >= 0) return "commands " + the(brief(units[size_t(o.unit)].name));
    return "without a field command";
}
std::string Campaign::surname(int m) const {
    if (m < 0) return "";
    const std::string& s = roll->men[size_t(m)].name;
    if (const size_t i = s.rfind(" von "); i != s.npos) return s.substr(i + 5);
    for (const char* w : {" de ", " di ", " van ", " Van "}) if (const size_t i = s.find(w); i != s.npos) return s.substr(i + 1);
    const size_t i = s.rfind(' ');
    return i == s.npos ? s : s.substr(i + 1);
}
std::string Campaign::voice(int h) const { const std::string army = hqs[size_t(h)].name; return persons && leader(h) >= 0 ? surname(leader(h)) + ", " + brief(army) : army; }
int Campaign::believedLeader(int h) const {
    if (!persons || h < 0) return -1;
    return friends(player, hqs[size_t(h)].nation) ? leader(h) : chairs[size_t(h)].seen;
}

// ---- How he leads -----------------------------------------------------------------------------------------------------
int Campaign::dial(int h, Dial d) const {
    if (!persons || h < 0) return 0;
    const int m = leader(h);
    if (m >= 0) return roll->men[size_t(m)].dial[int(d)].value;
    if (!vacant(h)) return 0;
    return d == Dial::Risk ? -1 : d == Dial::Obedience ? 1 : 0;       // a chief of staff in his place. Ours
}
float Campaign::leaning(int h, Hq::Plan p, bool fast) const {
    if (!persons) return 0;
    const auto craft = Craft(dial(h, Dial::Craft));
    const int cell = hqs[size_t(h)].cell;
    const bool high = cell >= 0 && Land(ground->land[size_t(cell)]) == Land::Mountain;
    const bool his = craft == Craft::Armour ? fast && (p == Hq::Trap || p == Hq::Drive) : craft == Craft::Plan ? p == Hq::Broad : craft == Craft::Defence ? p == Hq::Strike || p == Hq::FallBack : craft == Craft::Mountains && high && (p == Hq::Drive || p == Hq::Broad || p == Hq::Strike);
    return his ? 12.0f : 0.0f;
}
int Campaign::dialFor(const Unit& u, Dial d) const {
    if (!persons) return 0;
    for (int h = u.hq, k = 0; h >= 0 && k < 8 && hqs[size_t(h)].level < 3; h = hqs[size_t(h)].parent, ++k) if (const int v = dial(h, d)) return v;
    return 0;
}
int Campaign::paced(const Hq& q, int hours) const {
    if (!persons || hours <= 0) return hours;
    const float f = 1 - kHours * float(dial(int(&q - hqs.data()), Dial::Pace));
    return std::max(1, int(std::lround(float(hours) * f)));
}
float Campaign::venture(int h) const { return persons ? 1 - kOdds * float(dial(h, Dial::Risk)) : 1.0f; }

std::vector<int> Campaign::chain(const Unit& u) const {
    std::vector<int> out;
    auto add = [&](int m) { if (m >= 0 && std::find(out.begin(), out.end(), m) == out.end()) out.push_back(m); };
    add(leaderOf(int(&u - units.data())));
    for (int h = u.hq, k = 0; h >= 0 && k < 8; h = hqs[size_t(h)].parent, ++k) add(leader(h));
    return out;
}

// ---- What he has done ---------------------------------------------------------------------------------------------------
// A square has changed hands: the nearest division on either side did it, and those above it.
void Campaign::credit(int cell, uint8_t from, uint8_t to) {
    if (!from || !to || !enemies(from, to)) return;
    int best[2] = {-1, -1};
    double far[2] = {kNear * 8000.0, kNear * 8000.0};
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.inField()) {
        const int k = friends(to, u.nation) ? 0 : friends(from, u.nation) ? 1 : -1;
        if (k >= 0) if (const double d = ground->metres(u.cell, cell); d < far[k]) far[k] = d, best[k] = int(i);
    }
    const int c = ground->city[size_t(cell)];
    const bool town = c >= 0 && !ground->cities[size_t(c)].suburb && ground->cities[size_t(c)].people >= 60;
    if (best[0] >= 0) for (int m : chain(units[size_t(best[0])])) {
        Officer& o = officers[size_t(m)];
        ++o.all.taken, ++o.here.taken;
        if (town) { std::erase_if(o.towns, [&](auto& t) { return t.cell == cell; }), o.towns.push_back({cell, hour}); if (o.towns.size() > kTowns) o.towns.erase(o.towns.begin()); }
    }
    if (best[1] >= 0) for (int m : chain(units[size_t(best[1])])) ++officers[size_t(m)].all.given, ++officers[size_t(m)].here.given;
}
void Campaign::fought(const std::vector<int>& won, const std::vector<int>& lost) {
    if (!persons) return;
    for (int k = 0; k < 2; ++k) {
        std::vector<int> men;                                   // each of them once, however many divisions of his were there
        for (int i : k ? lost : won) for (int m : chain(units[size_t(i)])) if (std::find(men.begin(), men.end(), m) == men.end()) men.push_back(m);
        for (int m : men) if (Officer& o = officers[size_t(m)]; k) ++o.all.beaten, ++o.here.beaten; else ++o.all.won, ++o.here.won;
    }
}

// ---- Hourly ----------------------------------------------------------------------------------------------------------------
void Campaign::careers() {
    if (chairs.size() != hqs.size() || unitSeats_.size() != units.size()) seat();
    for (Officer& o : officers) if (o.state == Officer::Serves) if (const uint8_t n = o.hq >= 0 ? hqs[size_t(o.hq)].nation : o.unit >= 0 ? units[size_t(o.unit)].nation : o.nation; n) o.nation = n;       // his troops have gone over, and he with them
    bool gone = false;
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (u.lost <= 0 && u.endHour != hour) continue;
        const bool over = u.gone_() && u.endHour == hour;
        if (u.gone_() && !over) continue;
        for (int m : chain(u)) { Officer& o = officers[size_t(m)]; o.all.lost += u.lost, o.here.lost += u.lost; if (over) ++o.all.gone, ++o.here.gone; }
        gone |= over;
    }
    if (gone) {
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.gone_() && u.endHour == hour) if (const int m = leaderOf(int(i)); m >= 0) {
            Officer& o = officers[size_t(m)];
            leaves(m, u.state == State::Disbanded ? Dissolved : Overrun);
            if (u.state == State::Interned) o.state = Officer::Taken;
            else if (u.state != State::Disbanded) { const float f = unit(int(i), 81); o.state = f < 0.12f ? Officer::Fallen : f < (u.state == State::Captured ? 0.95f : 0.62f) ? Officer::Taken : Officer::Free; }
        }
        // The last of an army are gone, and its staff with them.
        for (size_t h = 0; h < hqs.size(); ++h) if (seats_[h] >= 0 && hqs[h].level < 3) {
            bool left = false, last = false, interned = false;
            for (size_t i = 0; i < units.size() && !left; ++i) {
                const Unit& u = units[i];
                bool below = false;
                for (int k = u.hq, n = 0; k >= 0 && n < 8 && !below; k = hqs[size_t(k)].parent, ++n) below = k == int(h);
                if (below) left = !u.gone_(), last |= u.gone_() && u.endHour == hour && u.state != State::Disbanded, interned |= u.endHour == hour && u.state == State::Interned;
            }
            if (!left && last) lose(int(h), interned);
        }
        seat();
    }
    if (hour % 24 == 12) {                                      // a staff that the enemy has reached, and nobody of its own stands there
        for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; seats_[h] >= 0 && q.level < 3 && q.cell >= 0 && war(q.nation)) {
            bool foe = false, own = false;
            for (int i : at(q.cell)) foe |= enemies(q.nation, units[size_t(i)].nation), own |= friends(q.nation, units[size_t(i)].nation);
            if (!foe || own) continue;
            // Only where its own troops near by are beaten: behind an army that advances somebody of theirs is always left standing.
            int near = 0, beaten = 0;
            for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && ground->apart(u.cell, q.cell) <= 4) ++near, beaten += u.cut >= 12 || u.cohesion < 450 || u.state == State::Withdrawing || u.state == State::Routed;
            if (near && beaten * 2 >= near && unit(int(h), 82) < 0.5f) lose(int(h), false);          // half of them get away in time
        }
        seat();
    }
    if (hour % 24 == 9) {
        // Those whom their own state killed are gone on that day, whoever plays: nobody orders it, and nobody gains by it.
        for (size_t i = 0; i < officers.size(); ++i) if (const Man& k = roll->men[i]; k.taken <= hour / 24 && officers[i].state < Officer::Fallen && !nations[officers[i].nation].fallen) {
            Officer& o = officers[i];
            const int h = o.hq, u = o.unit;
            const std::string who = titled(int(i)), post = h >= 0 ? ", commander of " + the(brief(hqs[size_t(h)].name)) + "," : u >= 0 ? ", commander of " + the(brief(units[size_t(u)].name)) + "," : "";
            leaves(int(i), Arrested), o.state = Officer::Purged;
            if (h >= 0 || u >= 0) say(Event::Person, k.nation, h >= 0 ? hqs[size_t(h)].cell : units[size_t(u)].cell, 2, who + post + " " + k.fate).hq = h;
        }
        seat(), newcomers(), seat(), hearsOfThem();
    }
    if (hour % 24 == 10) for (size_t n = 1; n < nations.size(); ++n) if (n != player && !nations[n].fallen && (hour / 24 + int(n)) % 7 == 0) postings(uint8_t(n));
}

// The staff is overrun.
void Campaign::lose(int h, bool interned) {
    const int m = leader(h);
    if (m < 0) return;
    const Hq& q = hqs[size_t(h)];
    const std::string who = titled(m), army = the(brief(q.name));
    const float f = unit(h, 83);
    const uint8_t to = interned || f >= 0.15f ? f < 0.75f || interned ? Officer::Taken : Officer::Free : Officer::Fallen;
    leaves(m, Overrun);
    officers[size_t(m)].state = Officer::State(to);
    say(Event::Person, q.nation, q.cell, q.level > 1 ? 2 : 1, who + ", commander of " + army + (interned ? ", is interned" : to == Officer::Fallen ? ", has been killed at his headquarters" : to == Officer::Taken ? ", has been taken prisoner" : ", has escaped from his headquarters as it was overrun")).hq = h;
}

// The player hears who commands elsewhere when one of that army's divisions has been identified since; in peace the attachés write it, within ten days from an open country and a month from a closed one.
void Campaign::hearsOfThem() {
    if (!player) return;
    for (size_t h = 0; h < hqs.size(); ++h) if (Chair& k = chairs[h]; !friends(player, hqs[h].nation) && k.seen != seats_[h]) {
        bool heard = !war(hqs[h].nation) && (hour / 24 + int(h)) % std::max(5, services ? bureau(hqs[h].nation).guard / 10 : 10) == 0;
        if (!heard && !known[player].empty()) for (int i : under_[h]) if (const Report& r = known[player][size_t(i)]; (r.flags & Report::Named) && r.fresh() && hour - r.hour < 48) { heard = true; break; }
        if (!heard) continue;
        const bool first = k.seen < 0 && k.seenAt < 0;
        k.seen = seats_[h], k.seenAt = hour;
        // Whose army it is, for "General Headquarters" has everybody; and of one that has laid down its arms this morning nobody asks who leads it.
        const std::string whose = adjective(hqs[h].nation) + " ", what = brief(hqs[h].name);
        if (!first && k.seen >= 0 && war(player) && hqs[h].level > 1 && enemies(player, hqs[h].nation) && !nations[hqs[h].nation].fallen) say(Event::Person, hqs[h].nation, hqs[h].cell, 1, titled(k.seen) + " now commands the " + (what.starts_with(whose) ? "" : whose) + what).hq = int(h);
    }
}

// ---- Appoint, relieve, promote ------------------------------------------------------------------------------------------
Campaign::Posting Campaign::considerPosting(int h, int m) const {
    Posting r;
    if (!persons || h < 0 || size_t(h) >= hqs.size() || m < 0 || size_t(m) >= officers.size()) return r.why = "There is no such post.", r;
    const Hq& q = hqs[size_t(h)];
    const Officer& o = officers[size_t(m)];
    r.out = leader(h);
    if (o.nation != q.nation) return r.why = "He serves another country.", r;
    if (r.out == m) return r.why = "He commands there already.", r;
    if (o.state == Officer::Fallen) return r.why = "He has been killed.", r;
    if (o.state == Officer::Taken) return r.why = "He is a prisoner of war.", r;
    if (o.state == Officer::Purged) return r.why = "His own state has killed him.", r;
    const int due = roll->dueFor(q.nation, q.level);
    int grade = o.grade;
    if (grade < 0) grade = o.hq >= 0 ? roll->dueFor(q.nation, hqs[size_t(o.hq)].level) : o.unit >= 0 ? roll->dueFor(q.nation, 0) : due > 0 ? due - 1 : due;        // his rank is not known: what his post asks for
    r.lacks = std::max(0, due - grade);
    if (r.lacks > 1) return r.why = "His rank is too low: he would be junior to the generals under him.", r;
    r.hole = o.hq, r.holeUnit = o.unit;
    int from = o.hq >= 0 ? hqs[size_t(o.hq)].parent : o.unit >= 0 ? units[size_t(o.unit)].hq : -1;
    for (int n = 0; from >= 0 && n < 8; from = hqs[size_t(from)].parent, ++n) r.knows |= from == h;
    r.days = std::max(1, r.knows ? (kDays[q.level] + 1) / 2 : kDays[q.level]) + 2 * r.lacks;
    if (!war(q.nation) && !(q.nation < eve_.size() && eve_[q.nation])) r.days = std::max(1, r.days / 2);       // in peace nothing presses
    return r;
}

// How sensible it is to give him that post: his grade, what he has led, what he has done in this war, and whether he is known for the kind of war that is to be made there.
double Campaign::fitness(int h, int m) const {
    const Hq& q = hqs[size_t(h)];
    const Officer& o = officers[size_t(m)];
    const Man& k = roll->men[size_t(m)];
    const Posting p = considerPosting(h, m);
    const int due = roll->dueFor(q.nation, q.level);
    double v = 10 - 6 * p.lacks - (o.grade > due + 1 ? 4 * (o.grade - due - 1) : 0) + (p.knows ? 2 : 0);
    if (o.hq >= 0) v += hqs[size_t(o.hq)].level == q.level - 1 ? 5 : 0;
    if (o.hq < 0 && o.unit < 0) v += 3 + (o.past.empty() ? 0 : 1);                         // he is free: nobody is missed
    for (auto& past : o.past) if (past.how == Relieved) v -= 5;
    v += std::clamp(double(o.all.won - o.all.beaten), -5.0, 5.0) + std::clamp(double(o.all.taken - o.all.given) / 40, -4.0, 4.0) - std::min(6, 2 * o.all.gone);
    float fast = 0, all = 0;
    if (size_t(h) < under_.size()) for (int i : under_[size_t(h)]) all += 1, fast += types[size_t(units[size_t(i)].type)].motorised;
    const auto craft = Craft(k.dial[int(Dial::Craft)].value);
    if (craft == Craft::Armour) v += all > 0 && fast * 2 > all ? 6 : 0;
    if (craft == Craft::Defence) v += q.stance == Stance::Hold || q.stance == Stance::Delay ? 3 : 0;
    if (craft == Craft::Mountains) v += q.cell >= 0 && Land(ground->land[size_t(q.cell)]) == Land::Mountain ? 5 : 0;
    if (const int age = ageOf(m); age > 66) v -= age - 66;
    if (!k.known) v -= 4;                                       // no more than a name
    return v;
}

std::vector<int> Campaign::candidates(int h, size_t most) const {
    std::vector<std::pair<double, int>> list;
    if (!persons || h < 0) return {};
    const Hq& q = hqs[size_t(h)];
    const int day = hour / 24, due = roll->dueFor(q.nation, q.level);
    for (size_t i = 0; i < officers.size(); ++i) {
        const Man& k = roll->men[i];
        const Officer& o = officers[i];
        if (o.nation != q.nation || (o.state != Officer::Free && o.state != Officer::Serves) || int(i) == leader(h)) continue;
        if (o.hq >= 0 && hqs[size_t(o.hq)].level >= q.level) continue;                     // from below, or free
        if (o.unit >= 0 && q.level > 2) continue;
        if (o.state == Officer::Free && o.past.empty()) {       // somebody of whom we know that he was fit for a command: not years before history gave him one
            if (!k.known || (k.died && k.died <= start / 24) || std::none_of(k.posts.begin(), k.posts.end(), [&](int d) { return d >= start / 24 - 31 && d <= day + 400; }) || (o.grade < 0 && std::max(k.grade[1], k.grade[2]) < due - 1)) continue;
            if (const int age = yearsAt(k, day); age > 68 || (age >= 0 && age < 38)) continue;
        }
        if (!considerPosting(h, int(i))) continue;
        list.push_back({-fitness(h, int(i)), int(i)});
    }
    std::sort(list.begin(), list.end());
    std::vector<int> out;
    for (auto& [v, i] : list) if (out.size() < most) out.push_back(i);
    return out;
}

bool Campaign::appoint(int h, int m) {
    const Posting p = considerPosting(h, m);
    if (!p) return false;
    Hq& q = hqs[size_t(h)];
    const std::string was = leader(h) >= 0 ? roll->men[size_t(leader(h))].name : "";
    if (p.out >= 0) leaves(p.out, Relieved);
    leaves(m, Moved);
    takesOver(m, h, -1), seat();
    q.settled = std::max(q.settled, hour + p.days * 24);
    say(Event::Person, q.nation, q.cell, q.level > 1 && q.nation != player ? 2 : 1, titled(m) + " takes command of " + the(brief(q.name)) + (was.empty() ? "" : " from " + was), true).hq = h;
    if (friends(player, q.nation)) chairs[size_t(h)].seen = m, chairs[size_t(h)].seenAt = hour;
    return true;
}
bool Campaign::relieve(int h, How how) {
    const int m = leader(h);
    if (!persons || m < 0) return false;
    Hq& q = hqs[size_t(h)];
    const std::string who = titled(m);
    leaves(m, how), seat();
    q.settled = std::max(q.settled, hour + 48);
    say(Event::Person, q.nation, q.cell, q.level > 1 && q.nation != player ? 2 : 1, who + " has been relieved of the command of " + the(brief(q.name)) + "; his chief of staff leads", true).hq = h;
    return true;
}
bool Campaign::installs(const std::string& man, int h, int unit_) {
    const auto it = persons ? roll->byId.find(man) : decltype(roll->byId.end()){};
    if (!persons || it == roll->byId.end() || (h < 0) == (unit_ < 0) || h >= int(hqs.size()) || unit_ >= int(units.size())) return false;
    const int m = it->second;
    if (officers[size_t(m)].state > Officer::Serves) return false;
    seat();
    if (const int was = h >= 0 ? leader(h) : leaderOf(unit_); was == m) return true; else if (was >= 0) leaves(was, Moved);
    leaves(m, Moved), takesOver(m, h, unit_), officers[size_t(m)].nation = h >= 0 ? hqs[size_t(h)].nation : units[size_t(unit_)].nation;
    seat();
    if (h >= 0 && friends(player, hqs[size_t(h)].nation)) chairs[size_t(h)].seen = m, chairs[size_t(h)].seenAt = hour;
    return true;
}
bool Campaign::sides(const std::string& man, uint8_t nation) {
    if (!persons || !nation || nation >= kNations) return false;
    const auto it = roll->byId.find(man);
    if (it == roll->byId.end() || officers[size_t(it->second)].state != Officer::Free) return false;
    officers[size_t(it->second)].nation = nation;
    return true;
}
bool Campaign::mayPromote(int m, std::string* why) const {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (!persons || m < 0) return no("There is no such man.");
    const Officer& o = officers[size_t(m)];
    const Man& k = roll->men[size_t(m)];
    if (o.state != Officer::Serves) return no("He has no command.");
    if (o.grade < 0) return no("His rank is not known to us.");
    const auto next = std::find_if(roll->ladder.begin(), roll->ladder.end(), [&](auto& g) { return g.first.first == k.nation && g.first.second > o.grade; });
    if (next == roll->ladder.end()) return no("There is no higher rank.");
    const int due = roll->dueFor(k.nation, o.hq >= 0 ? hqs[size_t(o.hq)].level : 0);
    if (o.grade > due) return no("He has more than the rank of his post already.");
    if (o.raised >= 0 && hour < o.raised + 183 * 24) return no("He has been promoted in the last six months.");
    if (o.grade == due && !(o.here.won > o.here.beaten && o.here.won > 2)) return no("He has the rank of his post. For more he would have to win battles in it.");
    return true;
}
bool Campaign::promote(int m) {
    if (!mayPromote(m)) return false;
    Officer& o = officers[size_t(m)];
    const Man& k = roll->men[size_t(m)];
    for (auto& [key, g] : roll->ladder) if (key.first == k.nation && key.second > o.grade) { o.grade = int8_t(key.second); break; }
    o.raised = hour;
    const int due = o.hq >= 0 ? roll->dueFor(k.nation, hqs[size_t(o.hq)].level) : 0;
    if (o.hq >= 0) if (Hq& q = hqs[size_t(o.hq)]; o.grade >= due && q.settled > hour + 24) q.settled -= 24;           // the generals under him argue less
    say(Event::Person, k.nation, o.hq >= 0 ? hqs[size_t(o.hq)].cell : units[size_t(o.unit)].cell, 1, k.name + " has been promoted to " + rankOf(m), true).hq = o.hq;
    return true;
}

// ---- The others: once a week ----------------------------------------------------------------------------------------------
// Whether a government would hold it against him: his army has lost much and has given up more than it has taken, in two weeks at least. how: how badly.
bool Campaign::failing(int h, double* how) const {
    const int m = leader(h);
    if (m < 0) return false;
    const Officer& o = officers[size_t(m)];
    if (hour < std::max(o.since, nations[hqs[size_t(h)].nation].warSince) + 14 * 24) return false;
    const double men = double(std::max<int64_t>(1, menOf(h))), part = double(o.here.lost) / (men + double(o.here.lost));
    const int ground_ = o.here.given - o.here.taken, fights = o.here.beaten - o.here.won;
    const double v = part * 4 + std::clamp(double(ground_) / 60, -1.5, 1.5) + std::clamp(double(fights) / 6, -1.0, 1.0) + 0.25 * o.here.gone;
    if (how) *how = v;
    return ground_ > 12 && v > 1.6;
}
void Campaign::postings(uint8_t n) {
    if (known.empty()) return;
    int worst = -1;
    double most = 0;
    bool lately = false;
    for (size_t h = 0; h < hqs.size(); ++h) {
        const Hq& q = hqs[h];
        if (q.nation != n || under_[h].empty()) continue;
        if (leader(int(h)) < 0 && chairs[h].had && chairs[h].empty >= 0 && hour >= chairs[h].empty + 24) { if (const auto l = candidates(int(h), 1); !l.empty()) appoint(int(h), l[0]); continue; }
        if (leader(int(h)) >= 0 && hour < officers[size_t(leader(int(h)))].since + 21 * 24 && officers[size_t(leader(int(h)))].since > start) lately = true;
        double v = 0;
        if (war(n) && q.level > 1 && under_[h].size() >= 4 && failing(int(h), &v) && v > most) most = v, worst = int(h);
    }
    if (worst < 0 || lately) return;                            // one at a time: a new man is given three weeks
    const auto l = candidates(worst, 1);
    if (l.empty() || fitness(worst, l[0]) < 6) return;          // nobody better
    appoint(worst, l[0]);
}
}  // namespace campaign
