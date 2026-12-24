// Who else tells a country something, and who lies to it: listening posts, ciphers that are read, agents, aircraft that photograph, attachés, allies; deceptions; and what it does when it believes that somebody
// gathers at its border. docs/intelligence.md. Once a day at five, for every country by the same rules; what it brings goes onto the cards (Campaign::known), and nobody is told anything in any other way.
// The player's service does the same for him; what he orders himself comes first. Sizes of countries are data/intelligence, the others stand here and are ours.
#include "campaign.hpp"
#include "states/phrase.hpp"
#include <algorithm>
#include <bit>
#include <cmath>

namespace campaign {
namespace {
constexpr int kDay = 24, kWeek = 7;
constexpr float kBearing = 0.02f, kReads = 0.12f;               // a day: that listening posts find out where a division's wireless stands; that a message about it is read, if everything were
constexpr int kLiesOld = 60;                                    // hours: as look() has it, after that no army marches by a card
constexpr float kArrest = 0.007f;                               // a week, in an ordinary country at peace
constexpr int kSilent = 45 * kDay;                              // hours without a letter after which a service knows what has happened
constexpr int kSees = 4;                                        // squares about a place that is photographed
constexpr int kFlies = 650000;                                  // metres from an airfield
constexpr int kTravels = 21 * kDay, kBarred = 365 * kDay;       // hours an attaché travels; and for which there is none after one has been expelled
constexpr int kWide = 12;                                       // squares from its land, 96 km: who stands there stands at the border
constexpr int kNews = 30, kAnswer = 60, kShare = 5, kLooks = 7 * kDay, kCalm = 21 * kDay;          // station.cpp, for the same questions: what a neighbour sees of the player's divisions
constexpr int kHurries = 2 * kDay;                              // but who expects the worst does not wait a week: Prague called up on the day after the first reports, 20 May 1938
constexpr int kMost = 8;                                        // divisions that can be made up at one place
constexpr int kFears = 110, kExpects = 160;                     // tenths of points of States::alarm (0 calm, 80 on one's guard, 300 an enemy; Prague of Berlin in the summer of 1938 has 180, Paris a year later 410): one wants to know; one believes anything
constexpr int kBluff = 45;                                      // days a camp of tents stands

std::string the(const std::string& n) { return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
std::string upper(std::string s) { return phrase::big(std::move(s)); }
std::string spelt(int k) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return k >= 0 && k <= 12 ? w[k] : std::to_string(k); }
std::string divisions(int k) { return spelt(k) + (k == 1 ? " division" : " divisions"); }
std::string land(const std::string& place) { return !place.empty() && place[0] >= 'a' && place[0] <= 'z' ? "the land " + place : place; }        // "Trier"; "the land north of Trier"
std::string about(const std::string& place) { return place.find(' ') == std::string::npos ? "near " + place : place; }        // "north of Radom" is a place already
int16_t near_(double v, double low, double high, float chance) { return int16_t(std::min(30000.0, v * (low + (high - low) * double(chance)))); }
}  // namespace

const std::string& Campaign::cover(int name) const { static const std::string none = "the agent"; return services && !services->names.empty() ? services->names[size_t(name) % services->names.size()].name : none; }
int Campaign::readsOf(uint8_t by, uint8_t of) const { for (auto& k : keys) if (k.by == by && k.of == of) return k.reads; return 0; }
Event& Campaign::whispers(uint8_t n, int cell, int weight, std::string text, uint8_t other) { auto& e = say(Event::Secret, n, cell, weight, std::move(text), true); e.other = other; return e; }

// ---- Cards ------------------------------------------------------------------------------------------------------------------------
// Something is told to a country about a division. The newest counts; nobody believes that somebody is there whom he has just seen elsewhere.
bool Campaign::card(uint8_t by, int i, Report r) {
    if (known[by].size() != units.size()) known[by].resize(units.size());
    Report& k = known[by][size_t(i)];
    const bool lie = r.flags & Report::Lie, was = k.cell >= 0 && (k.flags & Report::Lie);
    if (k.cell >= 0 && !was && !lie && k.hour >= r.hour) return false;
    if (lie && k.cell >= 0 && !was && !(k.flags & Report::Peace) && hour - k.hour < 5 * kDay) return false;
    if (was && !lie) { if (r.hour <= k.hour) return false; if (ground->apart(k.cell, r.cell) > 3) unmasked(by, i, false); }
    r.flags |= uint8_t(k.flags & Report::Named);
    if (hour - r.hour > kLiesOld) r.flags |= Report::Old;
    k = r;
    return true;
}

// Somebody was there, or met that division elsewhere: it is not where we were to believe it. One that has been seen through takes the others with it.
void Campaign::unmasked(uint8_t by, int i, bool seen) {
    known[by][size_t(i)] = {};
    for (auto& r : ruses) if (r.seen < 0 && (r.on == by || friends(r.on, by)) && std::find(r.units.begin(), r.units.end(), int32_t(i)) != r.units.end()) {
        if (!seen && unit(i, 330, by) < 0.5f) continue;         // one of eight met elsewhere can be a mistake
        r.seen = hour;
        for (int n = 1; n < here(); ++n) if ((n == r.on || friends(r.on, uint8_t(n))) && known[size_t(n)].size() == units.size()) for (int32_t u : r.units) if (Report& k = known[size_t(n)][size_t(u)]; k.flags & Report::Lie) k = {};
    }
}

// What comes of a flight over a place by day: everything there, nearly exact, and nobody where there is nobody. Tents that are empty look so from above, most of them.
int Campaign::photograph(uint8_t by, int cell, int reach) {
    if (!reports || known.size() != kNations || !by) return 0;
    if (known[by].size() != units.size()) known[by].resize(units.size());
    int found = 0;
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (friends(by, u.nation)) continue;
        Report& k = known[by][i];
        const bool there = u.inField() && ground->apart(u.cell, cell) <= reach && (ground->land[size_t(u.cell)] != uint8_t(Land::Wood) || unit(int(i), 331, by) < 0.6f);
        if (there) {
            if (k.flags & Report::Lie) unmasked(by, int(i), true);
            k = Report{u.cell, hour, near_(double(power(u, false)) * 10, 0.9, 1.1, unit(int(i), 332, by)), near_(double(u.men) / 100, 0.9, 1.1, unit(int(i), 333, by)), int8_t(u.next >= 0 ? ground->direction(u.cell, u.next) : -1), uint8_t((k.flags & Report::Named) | Report::Kind)}.from(Report::Aircraft);
            found += big(u);
        } else if (k.cell >= 0 && ground->apart(k.cell, cell) <= reach) {
            if (!(k.flags & Report::Lie)) { if (!u.inField() || u.cell != k.cell) k = {}; }
            else if (unit(cell, 334, by) < 0.65f) unmasked(by, int(i), true);
            else k.hour = hour, k.from(Report::Aircraft), ++found;           // good tents
        }
    }
    return found;
}

// ---- Listening posts, and ciphers that are read -----------------------------------------------------------------------------------
float Campaign::overhears(uint8_t by, uint8_t of) const { return float(readsOf(by, of)) / 1000; }

void Campaign::listens() {
    for (int m : at_war_) if (const auto n = uint8_t(m); pictures(n) && !quiet_[n]) {
        const float posts = float(bureau(n).listens) / 100;
        std::vector<float> reads(kNations);
        std::vector<int8_t> use(kNations, 1);
        for (auto& k : keys) if (k.by == n) reads[k.of] = float(k.reads) / 1000, use[k.of] = k.use;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; enemies(n, u.nation) && u.inField() && u.state != State::Mobilising && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) {
            const Report& k = known[n][i];
            if (k.cell >= 0 && !(k.flags & (Report::Lie | Report::Peace)) && hour - k.hour < 2 * kDay) continue;
            const float r = reads[u.nation];
            const bool read = r > 0 && unit(int(i), 335, n) < kReads * r * (use[u.nation] == 2 ? 1.5f : 1.0f);
            if (!read && unit(int(i), 336, n) >= kBearing * posts * 100 / float(std::max<int>(50, bureau(u.nation).guard)) * (u.next >= 0 ? 0.5f : 1.0f)) continue;          // a division on the march is silent
            int c = u.cell;
            if (!read) { const int x = std::clamp(ground->x(c) + int(unit(int(i), 337, n) * 5) - 2, 0, ground->w - 1), y = std::clamp(ground->y(c) + int(unit(int(i), 338, n) * 5) - 2, 0, ground->h - 1); if (const int q = y * ground->w + x; ground->land[size_t(q)] && friends(u.nation, owner[size_t(q)])) c = q; }
            const double low = read ? 0.9 : 0.6;
            Report q{c, hour, near_(double(power(u, false)) * 10, low, 2 - low, unit(int(i), 339, n)), near_(double(u.men) / 100, low, 2 - low, unit(int(i), 340, n)), -1, uint8_t(Report::Kind | (unit(int(i), 341, n) < (read ? 0.9f : 0.25f) ? Report::Named : 0))};
            q.from(read ? Report::Cipher : Report::Wireless);
            if (!read || !use[u.nation]) q.flags |= Report::Old;                    // a bearing is nothing an army marches by; and what may not be known to be known goes to no army
            card(n, int(i), q);
        }
    }
    // And now and then an order for an attack is read: who gathers for it, where, and on about which day.
    for (auto& k : keys) if (enemies(k.by, k.of) && k.reads >= 50 && pictures(k.by) && (hour / kDay + k.of) % 3 == 0) for (auto& d : deployments) if (d.nation == k.of && d.hour > hour && d.hour < hour + 18 * kDay && !d.place.empty() && unit(k.of, 403, k.by) < 0.4f * float(k.reads) / 1000) {
        for (int32_t h : d.hqs) if (size_t(h) < under_.size()) for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && unit(i, 404, k.by) < 0.7f) card(k.by, i, Report{u.cell, hour, near_(double(power(u, false)) * 10, 0.9, 1.1, unit(i, 405, k.by)), near_(double(u.men) / 100, 0.9, 1.1, unit(i, 406, k.by)), -1, uint8_t(Report::Kind | Report::Named | (k.use ? 0 : int(Report::Old)))}.from(Report::Cipher));
        if (k.by != player || std::any_of(events.rbegin(), events.rend(), [&](auto& e) { return e.what == Event::Secret && e.other == k.of && e.hour > hour - 9 * kDay && e.text.starts_with("From a message"); })) continue;
        std::vector<std::string> whom;
        for (int o = 1; o < here(); ++o) if (d.against.has(o)) whom.push_back(o == player ? "us" : the(nations[size_t(o)].name));
        whispers(player, d.place[0], 3, "From a message our codebreakers have read: " + spelt(int(d.hqs.size())) + " " + adjective(k.of) + (d.hqs.size() == 1 ? " army gathers " : " armies gather ") + about(place(d.place[0])) + " for an attack on " + phrase::listed(whom) + ", about " + dateOf(d.hour / kDay + int(5 * unit(k.of, 407)) - 2), k.of);
    }
    // Allies who fight the same enemy tell one another everything, a day later.
    for (int a : at_war_) for (int b : at_war_) if (a != b && friends(uint8_t(a), uint8_t(b)) && pictures(uint8_t(a)) && known[size_t(a)].size() == units.size() && known[size_t(b)].size() == units.size()) for (size_t i = 0; i < units.size(); ++i) {
        const Report& r = known[size_t(b)][i];
        if (r.cell < 0 || r.flags & Report::Peace || hour - r.hour < kDay || !enemies(uint8_t(a), units[i].nation) || !enemies(uint8_t(b), units[i].nation)) continue;
        if (const Report& k = known[size_t(a)][i]; k.cell >= 0 && k.hour + kDay >= r.hour) continue;
        Report q = r;
        q.flags |= Report::Old, card(uint8_t(a), int(i), q);
    }
}

// Reading a cipher is slow work. It grows where there are codebreakers, falls with every change of key, and is given away by those who are afraid to those who have promised to help.
void Campaign::ciphers() {
    const int day = hour / kDay;
    if (cabinets && day % kWeek == 2) for (int m = 1; m < here(); ++m) if (const auto n = uint8_t(m); pictures(n) && cabinets.power[n] >= 0) {
        const int me = cabinets.power[n];
        // Whom it is worth listening to: whoever it fights, and the three it is most afraid of.
        std::vector<std::pair<int, uint8_t>> worth;
        for (int o = 1; o < here(); ++o) if (o != m && !friends(n, uint8_t(o)) && cabinets.power[o] >= 0 && !nations[size_t(o)].fallen) if (const int v = enemies(n, uint8_t(o)) ? 2000 + cabinets.states.alarm(me, cabinets.power[o]) : cabinets.states.alarm(me, cabinets.power[o]); v >= kFears) worth.push_back({-v, uint8_t(o)});
        std::sort(worth.begin(), worth.end());
        if (worth.size() > 3) worth.resize(3);
        for (auto [v, o] : worth) if (std::none_of(keys.begin(), keys.end(), [&, o = o](auto& k) { return k.by == n && k.of == o; })) { Key k; k.by = n, k.of = o, keys.push_back(k); }
    }
    for (size_t at_ = 0; at_ < keys.size(); ++at_) if (Key& k = keys[at_]; (day + k.by + k.of) % kWeek == 0) {
        const int who = k.by * kFar + k.of;
        const bool his = k.by == player && reckoned(k.by, k.of).divisions >= 100;          // of a dwarf's cipher he need not hear
        if (!pictures(k.by) || nations[k.of].fallen) continue;
        const float able = (skilled_(k.by, "codes") ? 1.0f : 0.1f) * (skilled_(k.by, "codes2") ? 2.0f : 1.0f) * (skilled_(k.of, "cipher") ? 0.5f : 1.0f) * float(bureau(k.by).listens) / 100;
        const bool wants = enemies(k.by, k.of) || (cabinets && cabinets.power[k.by] >= 0 && cabinets.power[k.of] >= 0 && cabinets.states.alarm(cabinets.power[k.by], cabinets.power[k.of]) >= kFears);
        const int was = k.reads;
        if (wants) k.reads = int16_t(std::min(850, k.reads + draw(9 * able * (1 - float(k.reads) / 900), who, 342)));
        // Whoever acts on all he reads is suspected.
        k.suspect = int16_t(std::clamp(k.suspect + int(float(k.reads) / 1000 * (!enemies(k.by, k.of) ? 0.0f : k.use == 2 ? 45.0f : k.use == 1 ? 9.0f : 0.0f)) - 3, 0, 1000));
        const float changes = 0.007f + float(k.suspect) / 1000 * 0.25f;
        if (k.reads >= 30 && unit(who, 343) < changes) {
            k.reads = int16_t(k.reads / 6), k.dark = hour, k.suspect = 0;
            if (his) whispers(k.by, seat(k.of), 2, "The " + adjective(k.of) + " wireless has a new key. " + (changes > 0.05f ? "We have used what we read too openly, and they have drawn their conclusions. " : "") + "Our codebreakers have to begin almost anew", k.of);
        } else if (enemies(k.by, k.of)) {                       // books in the hands of prisoners
            for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == k.of && u.endHour > hour - kWeek * kDay && u.state == State::Destroyed && u.endCell >= 0 && unit(int(i), 344, k.by) < 0.03f && std::any_of(at_war_.begin(), at_war_.end(), [&](int f) { return friends(k.by, uint8_t(f)) && owner[size_t(u.endCell)] == f; })) {
                k.reads = int16_t(std::min(850, k.reads + 200));
                if (his) whispers(k.by, u.endCell, 2, "The staff of the " + u.name + " was taken with its code books. Our codebreakers read more of the " + adjective(k.of) + " wireless than ever", k.of);
                break;
            }
        }
        if (k.reads >= 50 && was < 50) { k.since = hour; if (his) whispers(k.by, seat(k.of), 2, "Our codebreakers " + (k.dark >= 0 ? "read " + adjective(k.of) + " messages again" : "have read their first " + adjective(k.of) + " messages") + ". Nobody outside " + city(k.by) + " may hear of it", k.of); }
        if (k.reads < 30) k.since = -1;
        // He is afraid of the one he reads, and somebody has given him his word against that one. Such a secret goes to those who have codebreakers of their own and can use it: Berlin told Bratislava.
        if (!cabinets || k.reads < 60 || cabinets.power[k.by] < 0 || cabinets.power[k.of] < 0 || (cabinets.states.alarm(cabinets.power[k.by], cabinets.power[k.of]) < kExpects && !enemies(k.by, k.of))) continue;
        std::vector<uint8_t> to;
        const Key mine = k;                                     // the list grows below
        for (int m = 1; m < here(); ++m) if (m != mine.by && m != mine.of && pictures(uint8_t(m)) && cabinets.power[m] >= 0 && bureau(uint8_t(m)).listens >= 90 && !friends(uint8_t(m), mine.of) && (friends(mine.by, uint8_t(m)) || cabinets.states.pledged(cabinets.power[m], cabinets.power[mine.by], cabinets.power[mine.of]) >= 10) && readsOf(uint8_t(m), mine.of) * 2 < mine.reads && unit(m, 345, who) < 0.12f) {
            auto it = std::find_if(keys.begin(), keys.end(), [&](auto& q) { return q.by == m && q.of == mine.of; });
            if (it == keys.end()) { Key q; q.by = uint8_t(m), q.of = mine.of, keys.push_back(q), it = keys.end() - 1; }
            it->reads = int16_t(mine.reads * 6 / 10), it->since = hour, to.push_back(uint8_t(m));
            lent(uint8_t(m));
            if (m == player && reckoned(player, mine.of).divisions >= 100) whispers(uint8_t(m), seat(mine.by), 3, city(mine.by) + " has given us what its codebreakers know of the " + adjective(mine.of) + " cipher", mine.by);
        }
        if (!to.empty() && his) { std::vector<std::string> l; for (uint8_t m : to) l.push_back(city(m)); whispers(mine.by, seat(mine.by), 2, "Our codebreakers have given " + phrase::listed(l) + " what they know of the " + adjective(mine.of) + " cipher", mine.of); }
    }
}

// ---- Agents ----------------------------------------------------------------------------------------------------------------------
int Campaign::agentsOf(uint8_t by) const { int n = 0; for (auto& a : agents) n += a.by == by && !a.known && a.state != Agent::Home; return n; }
bool Campaign::mayPlant(uint8_t by, uint8_t of, std::string* why) const {
    auto no = [&](const std::string& t) { if (why) *why = t; return false; };
    if (!services || !reports) return no("There is no service.");
    if (!of || of == by || of >= kNations || nations[of].fallen || seat(of) < 0) return no("There is nobody to spy on.");
    if (friends(by, of)) return no("It tells us what it knows.");
    if (agentsOf(by) >= bureau(by).agents) return no("Every agent we can lead is out.");
    return true;
}
bool Campaign::plant(uint8_t by, uint8_t of, int cell, std::string* why) {
    if (!mayPlant(by, of, why)) return false;
    Agent a;
    a.by = by, a.of = of, a.cell = cell >= 0 ? cell : seat(of), a.since = hour;
    for (auto& q : agents) a.id = std::max(a.id, q.id + 1);
    // A name of his own people's, and each once as long as there are any.
    const std::string whose = cabinets && cabinets.power[by] >= 0 ? cabinets.data->powers[size_t(cabinets.power[by])].id : "*";
    const auto& all = services->names;
    std::vector<int16_t> mine;
    for (const std::string& of_ : {whose, std::string("*")}) if (mine.empty()) for (size_t k = 0; k < all.size(); ++k) if (all[k].of == of_) mine.push_back(int16_t(k));
    if (!mine.empty()) for (size_t k = 0, first = (seed * 31 + size_t(by) * 7 + size_t(a.id) * 13) % mine.size(); k < mine.size(); ++k) if (a.name = mine[(first + k) % mine.size()]; std::none_of(agents.begin(), agents.end(), [&](auto& q) { return q.by == by && q.name == a.name; })) break;
    a.ready = hour + int((60 + 60 * double(unit(a.id, 350, by))) * (war(by) || war(of) ? 1.6 : 1) * std::clamp(double(bureau(of).guard), 80.0, 200.0) / 100) * kDay;
    agents.push_back(a);
    return true;
}
bool Campaign::recall(int id) { for (auto& a : agents) if (a.id == id && !a.known && a.state != Agent::Home) { if (a.state == Agent::Coming || a.state == Agent::Writes) a.state = Agent::Home, a.ended = hour; else a.known = true; return true; } return false; }

void Campaign::agency() {
    const int day = hour / kDay;
    // Whoever has a free place sends somebody: to whom he fights or fears most, and not everybody to the same.
    if (cabinets && services) for (int m = 1; m < here(); ++m) if (const auto n = uint8_t(m); (day + m) % kWeek == 0 && pictures(n) && cabinets.power[n] >= 0 && agentsOf(n) < bureau(n).agents && unit(m, 351) < 0.12f) {
        const int me = cabinets.power[n];
        int best = 0, most = kFears;
        const Nations claims = claimed(n);
        for (int o = 1; o < here(); ++o) if (o != m && cabinets.power[o] >= 0 && mayPlant(n, uint8_t(o))) {
            int v = cabinets.states.alarm(me, cabinets.power[o]) + (enemies(n, uint8_t(o)) ? 500 : 0) + (claims.has(o) ? 100 : 0);
            for (auto& a : agents) if (a.by == n && a.of == o && !a.known && a.state != Agent::Home) v -= 120;
            if (v > most) most = v, best = o;
        }
        if (!best) continue;
        int cell = seat(uint8_t(best));                         // the first to the capital, the next to the towns of its border
        if (std::any_of(agents.begin(), agents.end(), [&](auto& a) { return a.by == n && a.of == best && !a.known && a.state != Agent::Home; })) {
            double near = 1e18;
            for (auto& t : ground->cities) if (t.people >= 60 && law[size_t(t.cell)] == best && t.cell != seat(uint8_t(best)) && std::none_of(agents.begin(), agents.end(), [&](auto& a) { return a.by == n && a.cell == t.cell && !a.known; })) if (const double d = ground->metres(t.cell, seat(n)) * (0.7 + 0.6 * double(unit(t.cell, 352, m))); d < near) near = d, cell = t.cell;
        }
        plant(n, uint8_t(best), cell);
    }
    for (size_t k = 0; k < agents.size(); ++k) if (agents[k].state != Agent::Home) {
        Agent& a = agents[k];
        const bool his = a.by == player;
        const Bureau& them = bureau(a.of);
        const std::string name = cover(a.name), town = place(a.cell);
        if (a.state >= Agent::Turned && !a.known) {             // his service notices by and by
            if (a.state == Agent::Shot ? hour > a.ended + kSilent : unit(a.id, 353) < 0.004f * float(bureau(a.by).craft) / 100) {
                a.known = true;
                if (his) whispers(a.by, a.cell, 2, a.state == Agent::Shot ? name + ", our agent in " + town + ", was arrested on " + dateOf(a.ended / kDay) + " by " + them.police + " and is dead. " + them.truth
                    : name + ", our agent in " + town + ", has written what the enemy dictated since " + dateOf(a.ended / kDay) + ". What came from there was meant to deceive us", a.of);
            }
            if (a.state == Agent::Shot) continue;
        }
        if (nations[a.of].fallen || nations[a.by].fallen || a.known) continue;
        if (a.state == Agent::Coming) {
            if (hour < a.ready) continue;
            a.state = Agent::Writes, a.heard = hour;
            if (his) whispers(a.by, a.cell, 1, name + " has settled in " + town + " and can write", a.of);
        }
        if ((day + a.id) % kWeek) continue;
        const bool foe = enemies(a.by, a.of);
        if (a.state == Agent::Writes && unit(a.id, 354) < kArrest * float(them.guard) / 100 * (war(a.of) ? 2.0f : 1.0f) * (foe ? 1.5f : 1.0f)) {
            a.state = foe && unit(a.id, 355) < 0.35f ? Agent::Turned : Agent::Shot, a.ended = hour;
            if (a.of == player) {                               // whom his own police has found; what is done to them is said once
                const bool first = std::none_of(events.begin(), events.end(), [&](auto& e) { return e.what == Event::Secret && e.nation == player && e.text.find("who wrote to") != std::string::npos; });
                whispers(player, a.cell, 1, upper(them.police) + " has arrested somebody in " + town + " who wrote to " + city(a.by) + (a.state == Agent::Turned ? ". He goes on writing, and we tell him what" : first ? ". " + them.truth.substr(0, them.truth.size() - 1) : ""), a.by);
            }
            if (a.state == Agent::Shot) continue;
        }
        ++a.letters, a.heard = hour;
        const int due = hour + int((foe ? 3 : 1) + (foe ? 7 : 4) * unit(a.id, 356)) * kDay;
        int wrote = 0;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == a.of && u.inField() && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) {
            Report r{u.cell, hour, near_(double(power(u, false)) * 10, 0.7, 1.3, unit(int(i), 357, a.id)), near_(double(u.men) / 100, 0.7, 1.3, unit(int(i), 358, a.id)), -1, uint8_t(Report::Kind | (unit(int(i), 359, a.id) < 0.5f ? Report::Named : 0))};
            if (a.state == Agent::Writes) {
                if (ground->apart(u.cell, a.cell) > 9 || unit(int(i), 360, a.id) >= 0.6f) continue;
            } else {                                            // he speaks of divisions that are elsewhere
                if (wrote >= 4 || ground->apart(u.cell, a.cell) <= 14 || unit(int(i), 360, a.id) >= 0.05f) continue;
                const int x = std::clamp(ground->x(a.cell) + int(unit(int(i), 361, a.id) * 13) - 6, 0, ground->w - 1), y = std::clamp(ground->y(a.cell) + int(unit(int(i), 362, a.id) * 13) - 6, 0, ground->h - 1);
                if (r.cell = y * ground->w + x; !ground->land[size_t(r.cell)] || owner[size_t(r.cell)] != a.of) continue;
                r.flags |= Report::Lie;
            }
            letters.push_back({due, a.by, int32_t(i), r.from(Report::Letter)}), ++wrote;
        }
        // In a capital one hears what a government prepares.
        if (a.cell == seat(a.of) && unit(a.id, 363) < 0.2f) hears_(a, name);
    }
}

// What its government or its staff gets ready, as people in offices tell it: the place and the day, not quite.
void Campaign::hears_(const Agent& a, const std::string& name) {
    int32_t when = -1, against = 0;
    for (auto& d : deployments) if (d.nation == a.of && d.hour > hour + 2 * kDay && (when < 0 || d.hour < when)) for (int o = 1; o < here(); ++o) if (d.against.has(o)) { when = d.hour, against = o; break; }
    if (when < 0 && a.state == Agent::Writes) return;
    if (a.state == Agent::Turned) {                             // somebody else, and later
        std::vector<int> all;
        for (int o = 1; o < here(); ++o) if (o != a.of && o != against && !nations[size_t(o)].fallen && !friends(a.of, uint8_t(o)) && cabinets && cabinets.power[o] >= 0 && force_(a.by, uint8_t(o)).whole > 0) all.push_back(o);
        if (all.empty() || unit(a.id, 364) < 0.6f) return;
        against = all[size_t(unit(a.id, 365) * float(all.size())) % all.size()], when = hour + (30 + int(60 * unit(a.id, 366))) * kDay;
    }
    const int days = std::max(3, int(std::lround(double(when - hour) / kDay * (0.7 + 0.6 * double(unit(a.id, 367))))));
    if (cabinets && against != a.by && cabinets.power[a.of] >= 0 && cabinets.power[against] >= 0 && friends(a.by, uint8_t(against))) cabinets.states.sees(cabinets.power[against], cabinets.power[a.of], kAnswer);       // it is passed on
    if (against == a.by && cabinets && cabinets.power[a.by] >= 0 && cabinets.power[a.of] >= 0) cabinets.states.sees(cabinets.power[a.by], cabinets.power[a.of], kAnswer);
    if (a.by == player) whispers(a.by, a.cell, 2, name + " writes from " + place(a.cell) + ": " + city(a.of) + " prepares to attack " + (against == a.by ? "us" : the(nations[size_t(against)].name)) + ", it is said in about " + (days < 14 ? std::to_string(days) + " days" : std::to_string((days + 3) / 7) + " weeks"), a.of);
}

// ---- Photographs, attachés -------------------------------------------------------------------------------------------------------
int Campaign::flier(uint8_t by, int cell) const {
    int best = -1;
    double near = 1e18;
    for (size_t i = 0; i < wings.size(); ++i) if (const Wing& w = wings[i]; w.nation == by && w.ready >= 3 && w.cell >= 0 && (w.role == Role::Recon || w.role == Role::Bomber)) if (const double d = ground->metres(w.cell, cell) * (w.role == Role::Recon ? 1 : 1.5); d < kFlies && d < near) near = d, best = int(i);
    return best;
}
// The place to look at next: where most must stand that nobody has seen, and that is not far. -1: there is none.
int Campaign::unseen(uint8_t by, uint8_t of) const {
    std::vector<Seen> all = believed(by);
    std::erase_if(all, [&](auto& s) { return s.unit >= 0 || (of ? s.nation != of : !enemies(by, s.nation)); });
    int best = -1;
    double most = 0;
    for (auto& s : all) {
        const int w = flier(by, s.cell);
        if (w < 0 || friends(by, owner[size_t(s.cell)])) continue;
        double v = 0;
        for (auto& o : all) if (ground->apart(o.cell, s.cell) <= kSees) v += o.strength;
        if (v *= (0.6 + 0.4 * double(unit(s.cell, 372, by))) / (1 + ground->metres(wings[size_t(w)].cell, s.cell) / 250e3); v > most) most = v, best = s.cell;
    }
    return best;
}
bool Campaign::mayPhotograph(uint8_t by, int cell, std::string* why) const {
    auto no = [&](const std::string& t) { if (why) *why = t; return false; };
    if (cell < 0 || !ground->land[size_t(cell)]) return no("There is only water.");
    if (friends(by, owner[size_t(cell)]) && std::none_of(units.begin(), units.end(), [&](auto& u) { return u.inField() && enemies(by, u.nation) && ground->apart(u.cell, cell) <= kSees; })) return no("That is our own side.");
    if (flier(by, cell) < 0) return no("No aircraft of ours gets there and back.");
    if (std::count_if(flights.begin(), flights.end(), [&](auto& f) { return f.by == by && f.done < 0; }) >= 3) return no("Three flights are ordered already.");
    return true;
}
bool Campaign::orderPhotograph(uint8_t by, int cell, std::string* why, bool ordered) {
    if (!mayPhotograph(by, cell, why)) return false;
    std::erase_if(flights, [&](auto& f) { return f.by == by && f.done < 0 && ground->apart(f.cell, cell) <= 2; });
    flights.push_back({by, ordered, int32_t(cell), (hour / kDay + (hour % kDay < 9 ? 0 : 1)) * kDay + 12, hour});
    return true;
}
void Campaign::flies() {
    // The staffs look before they strike: at the place where they mean to attack, and else where they reckon with most and have seen nobody.
    if (hour % kDay == 5) for (int m : at_war_) if (const auto n = uint8_t(m); pictures(n) && !quiet_[n] && unit(m, 370) < (n == player ? 0.25f : 0.5f) && std::none_of(flights.begin(), flights.end(), [&](auto& f) { return f.by == n && f.done < 0; })) {
        int32_t cell = -1;
        for (auto& r : resolves) if (r.nation == n && r.begun < 0 && r.place >= 0 && unit(m, 371) < 0.6f) cell = r.place;
        if (cell < 0) cell = unseen(n);
        if (cell >= 0 && !friends(n, owner[size_t(cell)])) orderPhotograph(n, cell, nullptr, false);
    }
    if (hour % kDay != 13) return;
    std::erase_if(flights, [&](auto& f) { return f.done >= 0 && hour > f.done + 21 * kDay; });
    for (size_t k = 0; k < flights.size();) {
        const Flight f = flights[k];
        if (f.done >= 0) { ++k; continue; }
        const int month = calendar::dateOf(hour / kDay).month, w = flier(f.by, f.cell);
        const bool his = f.by == player, foe = enemies(f.by, owner[size_t(f.cell)]);
        if (hour < f.due) { ++k; continue; }
        if (w < 0 || hour > f.asked + 10 * kDay) {              // it never cleared, or there is nobody left who could
            if (his && f.ordered) whispers(f.by, f.cell, 1, w < 0 ? "No aircraft can photograph " + land(place(f.cell)) + " any more" : "Ten days of cloud over " + land(place(f.cell)) + ": no photographs");
            flights.erase(flights.begin() + long(k));
            continue;
        }
        if (unit(f.cell, 373, f.by) > (month >= 11 || month <= 2 ? 0.35f : 0.65f)) { ++k; continue; }
        const uint8_t whose = owner[size_t(f.cell)];
        if (unit(f.cell, 374, f.by) < (foe ? 0.12f : 0.04f)) {
            Wing& q = wings[size_t(w)];
            q.planes = int16_t(std::max(0, q.planes - 1)), q.ready = int16_t(std::max(0, q.ready - 1)), ++nations[f.by].planesLost;
            if (his) whispers(f.by, f.cell, f.ordered ? 2 : 1, "The aircraft that was to photograph " + land(place(f.cell)) + " has not come back", whose);
            if (!foe && cabinets && whose && cabinets.power[whose] >= 0 && cabinets.power[f.by] >= 0) cabinets.states.sees(cabinets.power[whose], cabinets.power[f.by], kAnswer);
            flights.erase(flights.begin() + long(k));
            continue;
        }
        flights[k++].done = hour;
        int lied = 0;
        for (auto& r : ruses) lied += r.seen < 0 && (r.on == f.by || friends(r.on, f.by));
        const int found = photograph(f.by, f.cell, kSees);
        for (auto& r : ruses) lied -= r.seen < 0 && (r.on == f.by || friends(r.on, f.by));
        if (!foe && whose && whose != f.by && unit(f.cell, 375, f.by) < 0.25f) {
            if (cabinets && cabinets.power[whose] >= 0 && cabinets.power[f.by] >= 0) cabinets.states.sees(cabinets.power[whose], cabinets.power[f.by], kAnswer);
            if (his) whispers(f.by, f.cell, 2, city(whose) + " protests: an aircraft of ours was seen over " + land(place(f.cell)), whose);
        }
        if (his) whispers(f.by, f.cell, f.ordered || lied > 0 ? 2 : 1, "Photographs of " + land(place(f.cell)) + (lied > 0 ? " show empty tents and wooden guns. The divisions we had heard of there do not exist" : found ? " and 30 km around it show " + divisions(found) : " and 30 km around it show no division at all"), whose);
    }
}

bool Campaign::maySendEnvoy(uint8_t by, uint8_t of, std::string* why) const {
    auto no = [&](const std::string& t) { if (why) *why = t; return false; };
    if (!of || of == by || nations[of].fallen || seat(of) < 0) return no("There is nobody to visit.");
    if (enemies(by, of)) return no("We are at war: our attaché has gone home.");
    if (friends(by, of)) return no("It tells us what it knows.");
    for (auto& q : envoys) if (q.by == by && q.of == of) return no(q.gone >= 0 ? "It has expelled our attaché. Until " + dateOf((q.gone + kBarred) / kDay) + " it takes no new one." : "He is travelling already.");
    return true;
}
bool Campaign::sendEnvoy(uint8_t by, uint8_t of, std::string* why) { if (!maySendEnvoy(by, of, why)) return false; Envoy q; q.by = by, q.of = of, q.travels = hour + kTravels, envoys.push_back(q); return true; }
void Campaign::attaches() {
    const int day = hour / kDay;
    if (cabinets) for (int m = 1; m < here(); ++m) if (const auto n = uint8_t(m); (day + m) % 30 == 0 && pictures(n) && n != player && cabinets.power[n] >= 0 && unit(m, 380) < 0.5f) {
        int best = 0, most = kFears;
        for (int o = 1; o < here(); ++o) if (cabinets.power[o] >= 0 && maySendEnvoy(n, uint8_t(o))) if (const int v = cabinets.states.alarm(cabinets.power[n], cabinets.power[o]); v > most) most = v, best = o;
        if (best) sendEnvoy(n, uint8_t(best));
    }
    std::erase_if(envoys, [&](const Envoy& q) { return enemies(q.by, q.of) || nations[q.of].fallen || (q.gone >= 0 && hour > q.gone + kBarred); });
    for (size_t k = 0; k < envoys.size();) {
        Envoy& q = envoys[k];
        if (q.gone >= 0 || hour < q.travels) { ++k; continue; }
        const bool his = q.by == player;
        const int who = q.by * kFar + q.of;
        int seen = 0;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == q.of && u.inField() && !types[size_t(u.type)].local && unit(int(i), 381, q.by) < 0.7f * std::min(1.2f, 100.0f / float(bureau(q.of).guard))) {
            Report r{u.cell, hour, near_(double(power(u, false)) * 10, 0.8, 1.2, unit(int(i), 382, q.by)), near_(double(std::max(u.men, u.peace)) / 100, 0.8, 1.2, unit(int(i), 383, q.by)), -1, uint8_t(Report::Peace | Report::Kind | Report::Named)};
            seen += card(q.by, int(i), r.from(Report::Attache)) && big(u);
        }
        if (q.by < estimates.size() && q.of < estimates[q.by].size()) { Estimate& e = estimates[q.by][q.of]; const Estimate now = counted()[q.of]; auto near = [](int32_t& v, int32_t is) { v = (v + 2 * is) / 3; }; near(e.whole, now.whole), near(e.strength, now.strength), near(e.soon, now.soon), near(e.later, now.later), near(e.coming, now.coming), near(e.divisions, now.divisions), near(e.men30, now.men30); }
        const bool out = unit(who, 384) < 0.12f * float(bureau(q.of).guard) / 100;
        if (his) whispers(q.by, seat(q.of), 2, "Our attaché in " + city(q.of) + " has travelled the garrisons and seen " + divisions(seen) + " in their barracks" + (out ? ". " + city(q.of) + " has expelled him for it" : ""), q.of);
        if (out) q.gone = hour, q.travels = -1, ++k; else envoys.erase(envoys.begin() + long(k));
    }
}

// ---- Deceptions ------------------------------------------------------------------------------------------------------------------
// Tents, wireless and lorries for divisions that stand elsewhere, or word of them in a capital. on: whoever is to believe it. Whom he has seen in the last days nobody can put elsewhere.
bool Campaign::mayDeceive(uint8_t by, uint8_t on, int cell, std::string* why) const {
    auto no = [&](const std::string& t) { if (why) *why = t; return false; };
    if (!reports || !on || on == by || friends(by, on) || nations[on].fallen) return no("There is nobody there to deceive.");
    if (cell < 0 || !ground->land[size_t(cell)] || !friends(by, owner[size_t(cell)])) return no("That has to be on our own side.");
    if (std::count_if(ruses.begin(), ruses.end(), [&](auto& r) { return r.by == by && r.seen < 0 && hour < r.until && r.way != Ruse::Hearsay; }) >= 2) return no("Two deceptions at a time are as many as can be kept up.");
    if (known[on].size() != units.size()) return no("Nobody there would hear of it.");
    return true;
}
bool Campaign::deceive(uint8_t by, uint8_t on, int cell, Ruse::Way way, int many, int hides, std::string* why) {
    wides();
    if (way != Ruse::Hearsay && !mayDeceive(by, on, cell, why)) return false;
    Ruse r;
    r.by = by, r.on = on, r.way = way, r.cell = cell, r.hides = hides, r.since = hour, r.until = hour + (way == Ruse::Camp ? kBluff : 14) * kDay;
    // Its best known divisions, that are not wanted where the other can see them: far from here, and not seen of late.
    std::vector<std::pair<double, int32_t>> pool;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == by && !u.gone_() && big(u) && types[size_t(u.type)].kind != Type::Fortress && !types[size_t(u.type)].local && ground->apart(u.cell, cell) > 8) {
        const Report& k = known[on][i];
        if (k.cell >= 0 && !(k.flags & (Report::Lie | Report::Peace)) && hour - k.hour < 5 * kDay) continue;
        pool.push_back({ground->metres(u.cell, cell) * (0.5 + double(unit(int(i), 390, on))) + (hides >= 0 && ground->apart(u.cell, hides) <= 15 ? -300e3 : 0) + (wide_[size_t(k.cell >= 0 ? k.cell : u.cell)].has(on) ? 400e3 : 0), int32_t(i)});         // best of all those who are to be missed at the true place; those he believes at his border anyway would be no news
    }
    std::sort(pool.begin(), pool.end());
    many = std::min({many, kMost, int(pool.size())});
    if (many < 2) { if (why) *why = "The enemy has seen too many of our divisions to believe in others."; return false; }
    // Side by side about the place, out of sight of whoever stands at the border.
    std::vector<int32_t> squares;
    for (int d = 0; d <= 7 && int(squares.size()) < many; ++d) for (int y = -d; y <= d; ++y) for (int x = -d; x <= d; ++x) if (std::max(std::abs(x), std::abs(y)) == d) {
        const int qx = ground->x(cell) + x, qy = ground->y(cell) + y;
        if (qx < 0 || qy < 0 || qx >= ground->w || qy >= ground->h || (qx + qy) % 2) continue;
        const int q = qy * ground->w + qx;
        if (!ground->land[size_t(q)] || owner[size_t(q)] != owner[size_t(cell)] || (rim_of(q).has(on)) || (size_t(on) < threat_.size() && !threat_[by].empty() && threat_[by][size_t(q)])) continue;
        squares.push_back(q);
    }
    if (int(squares.size()) < many) { if (why) *why = "There is not enough room out of the enemy's sight."; return false; }
    for (int k = 0; k < many; ++k) r.units.push_back(pool[size_t(k)].second), r.places.push_back(squares[size_t(k)]);
    ruses.push_back(std::move(r));
    return true;
}
bool Campaign::endRuse(int at_) { if (at_ < 0 || size_t(at_) >= ruses.size() || ruses[size_t(at_)].seen >= 0) return false; ruses[size_t(at_)].until = hour; return true; }

void Campaign::deceives() {
    for (size_t at_ = 0; at_ < ruses.size(); ++at_) {
        Ruse& r = ruses[at_];
        const bool stands = r.seen < 0 && hour < r.until && !nations[r.by].fallen && !nations[r.on].fallen && !friends(r.by, r.on);
        if (stands) {
            int believes = 0;
            for (size_t k = 0; k < r.units.size(); ++k) {
                const int32_t i = r.units[k];
                const Unit& u = units[size_t(i)];
                if (u.gone_()) continue;
                if (unit(i, 391, r.on) < (r.way == Ruse::Camp ? 0.25f : 0.35f)) {
                    const float how = unit(i, 392, r.on);
                    Report q{r.places[k], hour, near_(10 * potential(u) * 0.8, 0.7, 1.3, unit(i, 393, r.on)), near_(double(std::max(u.men, u.start)) / 100, 0.7, 1.3, unit(i, 394, r.on)), -1, uint8_t(Report::Lie | Report::Kind | (unit(i, 395, r.on) < 0.5f ? Report::Named : 0))};
                    q.from(r.way != Ruse::Camp ? Report::Rumour : how < 0.5f ? Report::Wireless : how < 0.8f && war(r.on) ? Report::Aircraft : Report::Letter);
                    if (q.by() == Report::Wireless || r.way != Ruse::Camp) q.flags |= Report::Old;
                    card(r.on, i, q);
                }
                believes += (known[r.on][size_t(i)].flags & Report::Lie) != 0;
            }
            r.most = std::max(r.most, believes);
            // Others look too: agents who live there, messages that are read, a staff that asks itself why there is so much wireless and so little else.
            float doubts = 0.006f * float(bureau(r.on).craft) / 100 * (r.way == Ruse::Camp ? 1 : 3) + 0.04f * float(readsOf(r.on, r.by)) / 1000;
            for (auto& a : agents) if (a.state == Agent::Writes && a.of == r.by && (a.by == r.on || friends(a.by, r.on)) && ground->apart(a.cell, r.cell) <= 9) doubts += 0.05f;
            if (believes && unit(int(at_), 396, r.on) < doubts) for (int32_t i : r.units) if (known[r.on][size_t(i)].flags & Report::Lie) { const auto on = r.on; unmasked(on, i, true); break; }
        }
        // What was only talk is over when those who were sent to look have come back.
        if (r.way == Ruse::Hearsay && r.seen < 0 && hour >= r.until) for (r.seen = hour; int32_t i : r.units) if (Report& k = known[r.on][size_t(i)]; k.flags & Report::Lie) k = {};
        // The one who was deceived hears of it when it has come out, or long after.
        if (!r.told && r.most > 0 && (r.seen >= 0 || hour > r.until + 20 * kDay)) {
            r.told = true;
            const std::string where = about(place(r.cell)), whose = adjective(r.by);
            if (r.on == player) whispers(player, r.cell, 2, r.way == Ruse::Hearsay ? "The " + spelt(r.most) + " " + whose + (r.most == 1 ? " division" : " divisions") + " that were said to stand " + where + " were never there. Nobody knows who first spoke of them"
                : "The " + spelt(r.most) + " " + whose + (r.most == 1 ? " division" : " divisions") + " that we had reported " + where + " since " + dateOf(r.since / kDay) + " were never there" + (r.way == Ruse::Camp ? ": tents, empty lorries and a few wireless sets" : ": somebody had been paid to talk") + (r.hides >= 0 ? ". We were to look away from " + place(r.hides) : ""), r.by);
            if (r.by == player && r.seen >= 0) whispers(player, r.cell, 2, city(r.on) + " no longer believes in our divisions " + where, r.on);
        }
    }
    std::erase_if(ruses, [&](const Ruse& r) { return r.told ? hour > r.until + 400 * kDay : hour > r.until + 30 * kDay && !r.most; });
}
// Before an attack that has time to be prepared: somewhere else on the same border, or on that with a neighbour of his.
void Campaign::hides(uint8_t n, uint8_t foe, int cell) {
    if (!reports || cell < 0 || !services || n == player || unit(n, 397, foe) >= float(bureau(n).ruses) / 100) return;
    std::vector<int16_t> deep;
    const std::vector<int> line = borderWith(n, Nations{foe}, deep);
    int best = -1;
    double far = 0;
    for (size_t k = 0; k < line.size(); k += 3) if (const double d = ground->apart(line[k], cell) * (0.6 + 0.8 * double(unit(line[k], 398))); ground->apart(line[k], cell) >= 18 && d > far) far = d, best = line[k];
    if (best >= 0) deceive(n, foe, best, Ruse::Camp, 5 + int(4 * unit(n, 399, foe)), cell);
}

// ---- What gathers at a border ------------------------------------------------------------------------------------------------------
// Whose land is within 96 km of a square: made anew when it is asked for and rims() has seen land change hands, so that a war read from a file has the same.
void Campaign::wides() {
    const Ground& g = *ground;
    rims();
    if (wideAt_ >= 0 && wide_.size() == g.size()) return;
    wide_.assign(g.size(), {}), wideAt_ = version;
    for (int c : g.landCells) if ((g.x(c) + g.y(c)) % 3 == 0) if (const uint8_t a = owner[size_t(c)]; a && (rim_[size_t(c)] & ~Holders{a})) for (int y = std::max(0, g.y(c) - kWide); y <= std::min(g.h - 1, g.y(c) + kWide); ++y) for (int x = std::max(0, g.x(c) - kWide); x <= std::min(g.w - 1, g.x(c) + kWide); ++x) wide_[size_t(y * g.w + x)].add(a);
}
// Of anybody, by anybody: what the cards say, against what is usual there. (The player's own army is looked at in station.cpp, which knows what he has moved himself.)
void Campaign::gatherings() {
    if (!cabinets || rim_.empty()) return;
    const int day = hour / kDay;
    wides();
    std::erase_if(massings, [&](auto& q) { return enemies(q.by, q.of) || friends(q.by, q.of) || nations[q.of].fallen || nations[q.by].fallen; });
    for (int m = 1; m < here(); ++m) if (const auto n = uint8_t(m); pictures(n) && cabinets.power[n] >= 0 && known[n].size() == units.size()) {
        const int me = cabinets.power[n];
        std::vector<int> size_(kNations);
        for (size_t i = 0; i < units.size(); ++i) if (const Report& r = known[n][i]; r.cell >= 0 && wide_[size_t(r.cell)].has(n)) {
            const Unit& u = units[i];
            const Type& t = types[size_t(u.type)];
            if (friends(n, u.nation) || enemies(n, u.nation) || t.local || t.kind == Type::Fortress || (hour - r.hour > 12 * kDay && !(r.flags & Report::Peace))) continue;
            size_[u.nation] += r.men > 0 && r.men < 60 ? 3 : 10;
        }
        for (int o = 1; o < here(); ++o) if (o != m && cabinets.power[o] >= 0 && !nations[size_t(o)].fallen && !friends(n, uint8_t(o)) && (!enemies(n, uint8_t(o)))) {
            auto it = std::find_if(massings.begin(), massings.end(), [&](auto& q) { return q.by == n && q.of == o; });
            if (it == massings.end()) { if (!size_[size_t(o)]) continue; Massing q; q.by = n, q.of = uint8_t(o), q.usual = hour < start + 40 * kDay ? size_[size_t(o)] * 10 : 0, massings.push_back(q), it = massings.end() - 1; }
            Massing& q = *it;
            q.now = size_[size_t(o)];
            const int extra = q.now - q.usual / 10;
            if (extra < kNews) q.usual += (q.now * 10 - q.usual) / 25;           // what stays becomes usual, by and by; a gathering does not while it is one
            else q.usual += (q.now * 10 - q.usual) / 120;
            const int him = cabinets.power[o], mine = cabinets.states.view().side[me].day30;
            const bool much = extra >= kAnswer && mine >= 20 && extra * kShare >= mine;
            if (extra >= kNews && o != player && (q.told < 0 || (day - q.told / kDay) % kWeek == 0)) {
                cabinets.states.sees(me, him, extra);
                if (q.told < 0 || hour > q.told + 60 * kDay) {
                    const bool ours = n == player;
                    if (ours) whispers(n, seat(n), 2, "Some " + spelt((extra + 5) / 10) + " " + adjective(uint8_t(o)) + " divisions more than usual stand within 100 km of our border", uint8_t(o));
                    q.told = hour;
                }
            }
            if (extra < kNews / 2 && q.told >= 0 && hour > q.told + kCalm) q.told = -1;
            if (much) q.gone = -1, q.since = q.since < 0 ? hour : q.since; else if (q.gone < 0) q.gone = hour;
            const Ruse* talk = nullptr;                         // what somebody has heard, and nobody ordered
            for (auto& r : ruses) if (r.way == Ruse::Hearsay && r.on == n && r.by == o && hour < r.since + 60 * kDay) talk = &r;
            if ((o == player && !talk && !q.called) || n == player || war(n)) continue;
            // It covers its border: only against somebody it fears already.
            if (!q.called && q.since >= 0 && q.gone < 0 && hour >= q.since + kHurries && called(n) < 0 && cabinets.states.alarm(me, him) >= kExpects) {
                callUp(n, 0), q.called = true;
                say(Event::Note, n, -1, 2, upper(the(nations[n].name)) + " calls up its border troops: it has reports of " + adjective(uint8_t(o)) + " divisions gathering at its border" + (talk && o == player ? ". There are none" : "")).other = uint8_t(o);
            } else if (q.called && q.gone >= 0 && hour > q.gone + (talk && talk->seen >= 0 ? kLooks : kCalm)) {
                q.called = false, q.since = -1;
                if (called(n) == 0 && !engaged(n)) {
                    standDown(n);
                    const bool never = talk && talk->seen >= 0;
                    say(Event::Note, n, -1, never ? 2 : 1, upper(the(nations[n].name)) + " sends its border troops home" + (never ? ": the " + adjective(uint8_t(o)) + " divisions it had been told of were not there" : "")).other = uint8_t(o);
                }
            }
            // Where everybody expects it, somebody hears lorries at night.
            if (!war(uint8_t(o)) && (day + m * 5 + o) % kWeek == 0 && cabinets.states.alarm(me, him) >= kExpects && (claimed(uint8_t(o)).has(m)) && std::none_of(ruses.begin(), ruses.end(), [&](auto& r) { return r.on == n && r.by == o && hour < r.since + 200 * kDay; }) && unit(m * kFar + o, 400) < 0.04f * float(cabinets.states.alarm(me, him)) / float(kExpects)) {
                std::vector<int16_t> deep;
                if (const std::vector<int> line = borderWith(uint8_t(o), Nations{m}, deep); !line.empty()) deceive(uint8_t(o), n, line[size_t(unit(m, 401, o) * float(line.size())) % line.size()], Ruse::Hearsay, kMost, -1);
            }
        }
    }
}

bool Campaign::engaged(uint8_t n) const {
    if (const int p = cabinets ? cabinets.power[n] : -1; p >= 0) for (size_t q = 0; q < cabinets.data->questions.size(); ++q) if (const auto& c = cabinets.states.crisis(int(q)); c.stage > states::States::Quiet && c.stage < states::States::Settled) if (c.did[p] >= 2 || (c.claimant == p && c.called)) return true;
    return false;
}
bool Campaign::skilled_(uint8_t n, const char* programme) const { if (!lab || !science[n]) return false; const int p = lab.data->programme(programme); return p >= 0 && lab.has(science[n] - 1, p); }
void Campaign::lent(uint8_t n) { if (lab && science[n]) lab.lend(science[n] - 1, lab.data->programme("codes")); }

// Whose wireless is read already on the day a war of ours begins, or a saved one from before there was any of this is opened: codes.tsv.
void Campaign::openBooks() {
    if (!services || !cabinets) return;
    auto id = [&](const std::string& w) -> uint8_t { const int p = cabinets.data->power(w); return p >= 0 ? cabinets.nation[size_t(p)] : uint8_t(0); };
    for (auto& r : services->codes) if (hour / kDay >= r.from && hour / kDay < r.until) if (const uint8_t by = id(r.by), of = id(r.of); by && of && !nations[by].fallen && !nations[of].fallen && readsOf(by, of) < r.reads) {
        std::erase_if(keys, [&](auto& k) { return k.by == by && k.of == of; });
        Key k;
        k.by = by, k.of = of, k.reads = r.reads, k.since = r.from * kDay, keys.push_back(k);
    }
    // Every service has some of its people out already, with whom it fears most.
    if (agents.empty()) for (int m = 1; m < here(); ++m) if (const auto n = uint8_t(m); pictures(n) && cabinets.power[n] >= 0) for (int k = 0; k < bureau(n).agents / 2; ++k) {
        int best = 0, most = 100;
        for (int o = 1; o < here(); ++o) if (o != m && cabinets.power[o] >= 0 && mayPlant(n, uint8_t(o))) if (const int v = cabinets.states.alarm(cabinets.power[n], cabinets.power[o]) - (std::any_of(agents.begin(), agents.end(), [&](auto& a) { return a.by == n && a.of == o; }) ? 120 : 0); v > most) most = v, best = o;
        if (best && plant(n, uint8_t(best), -1)) agents.back().state = Agent::Writes, agents.back().since = agents.back().ready = hour - 200 * kDay, agents.back().heard = hour - int(6 * unit(agents.back().id, 402)) * kDay;
    }
}

// ---- The day ---------------------------------------------------------------------------------------------------------------------
void Campaign::service() {
    if (!reports || estimates.empty()) return;
    flies();
    if (hour % kDay != 5) return;
    for (size_t k = 0; k < letters.size();) if (letters[k].due <= hour) { const Letter l = letters[k]; letters.erase(letters.begin() + long(k)); if (!units[size_t(l.unit)].gone_() || (l.r.flags & Report::Lie)) card(l.by, l.unit, l.r); } else ++k;
    listens(), ciphers(), agency(), attaches(), deceives(), gatherings(), outfit();
    if (const int today = calendar::dateOf(hour / kDay).day; player && (today == 1 || today == 15)) compare();
}

// For the review of his war: what he believed on the first and in the middle of a month, and what was.
void Campaign::compare() {
    const auto all = counted();
    for (int o = 1; o < here(); ++o) if (enemies(player, uint8_t(o)) || (!war(player) && cabinets && cabinets.power[o] >= 0 && cabinets.power[player] >= 0 && cabinets.states.alarm(cabinets.power[player], cabinets.power[o]) >= kExpects)) if (!nations[size_t(o)].fallen && all[size_t(o)].divisions > 0) {
        Truth t;
        t.hour = hour, t.of = uint8_t(o), t.thought = int16_t(reckoned(player, uint8_t(o)).divisions / 10), t.were = int16_t(all[size_t(o)].divisions / 10);
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == o && big(u)) if (const Report& r = known[player][i]; r.cell >= 0 && hour - r.hour < 30 * kDay) ++t.placed, t.lies += (r.flags & Report::Lie) != 0, t.right += u.inField() && ground->apart(u.cell, r.cell) <= 3;
        truths.push_back(t);
    }
}
}  // namespace campaign
