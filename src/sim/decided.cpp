// One true sentence after a battle. Every fact that could have mattered is looked for in what the battle has written down (Battle::events), in its companies and in its tally; the one that weighs
// most and goes with how it ended is told. The weights only choose between true sentences; they are ours.
#include "decided.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace sim {
namespace {
bool ends(const std::string& t, const char* e) { const size_t n = std::strlen(e); return t.size() >= n && !t.compare(t.size() - n, n, e); }
std::string clock(int tick) { char s[16]; std::snprintf(s, sizeof s, "%02d:%02d", tick / 60 % 24, tick % 60); return s; }
std::string number(int n) { static const char* const w[] = {"No", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Eleven", "Twelve"}; return n >= 0 && n <= 12 ? w[n] : std::to_string(n); }
std::string low(std::string s) { if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') s[0] = char(s[0] + 32); return s; }
bool line(const Company& c) { const Branch k = types[c.type].branch; return k == Branch::Rifle || k == Branch::MotorRifle || k == Branch::Cavalry || k == Branch::MachineGun || k == Branch::Tank; }
std::string bare(const Battle& b, int battalion) {
    const Battalion& n = b.battalions[size_t(battalion)];
    std::string s = n.name;
    if (n.hq >= 0 && size_t(n.hq) < b.headquarters.size()) if (const std::string& of = b.headquarters[size_t(n.hq)].name; s.size() > of.size() + 1 && ends(s, of.c_str())) s.resize(s.size() - of.size() - 1);
    return s;
}
}  // namespace

Decided decided(const Battle& b, Side his, bool won) {
    Decided d;
    const int us = int(his), them = 1 - us;
    float best = 0;
    auto fact = [&](float weight, std::string say) { if (weight > best) best = weight, d.say = std::move(say); };
    int tanks[2] = {}, had[2] = {}, companies[2] = {}, strength[2] = {}, rounds = 0;
    std::vector<int> ran(b.companies.size(), -1);               // the minute each broke for the last time
    std::vector<int> breaks[2];
    for (const Event& e : b.events) if (e.company >= 0 && size_t(e.company) < ran.size() && (ends(e.text, " breaks and runs") || ends(e.text, " is finished as a unit"))) {
        const Company& c = b.companies[size_t(e.company)];
        if (ran[size_t(e.company)] < 0 && line(c)) breaks[int(c.side)].push_back(e.tick);
        ran[size_t(e.company)] = e.tick;
    }
    std::vector<int> silent[2];
    int batteries[2] = {};
    for (size_t i = 0; i < b.companies.size(); ++i) {
        const Company& c = b.companies[i];
        const int s = int(c.side);
        const CompanyType& t = types[c.type];
        (s == us ? d.ours : d.theirs) += c.start - c.men;
        for (int k = 0; k < kKinds; ++k) tanks[s] += c.broken[k] + c.wrecked[k];
        if (t.branch == Branch::Tank) for (int k = 0; k < kKinds; ++k) had[s] += c.running[k] + c.broken[k] + c.wrecked[k];
        if (line(c)) ++companies[s], strength[s] += c.start;
        if (t.branch == Branch::Artillery) {
            ++batteries[s];
            if (c.arms[0] <= 0 || c.state == State::Gone || c.state == State::Routed || (ran[i] >= 0 && c.men * 2 < c.start)) silent[s].push_back(ran[i] >= 0 ? ran[i] : b.tick);
        }
        rounds += c.start - c.men;
    }
    d.tanks = tanks[us], d.theirTanks = tanks[them];
    if (rounds < 20) { d.say = "Hardly a shot was fired."; return d; }

    // The guns: two of three batteries out of it.
    for (int s : {us, them}) if (batteries[s] >= 2 && int(silent[s].size()) * 3 >= batteries[s] * 2 && won == (s == them)) {
        std::sort(silent[s].begin(), silent[s].end());
        const int at = silent[s][size_t((batteries[s] * 2 + 2) / 3 - 1)];
        if (at < b.tick - 30) fact(80, std::string(s == them ? "Their" : "Our") + " guns were silenced by " + clock(at) + ".");
    }
    // The hour in which most of one side broke.
    {
        const int s = won ? them : us;
        auto& r = breaks[s];
        std::sort(r.begin(), r.end());
        size_t most = 0, from = 0;
        for (size_t i = 0, k = 0; i < r.size(); ++i) { while (r[i] - r[k] > 60) ++k; if (i + 1 - k > most) most = i + 1 - k, from = k; }
        if (most >= 3 && int(most) * 5 >= companies[s]) fact(60 + 40 * float(most) / float(companies[s]), number(int(most)) + " of " + (won ? "their" : "our") + " companies broke and ran within an hour, from " + clock(r[from]) + " on.");
    }
    // Attacks: who went in, when, and what came of it.
    struct Way { int first = -1, taken = -1, stopped = -1; };
    std::vector<Way> way(b.battalions.size());
    std::vector<char> hand(b.battalions.size(), 0);             // the player led some of it himself: what it did then is written down nowhere, so nothing is said of who went in and when
    bool led = false;
    for (size_t n = 0; n < hand.size(); ++n) {
        hand[n] = b.battalions[n].held;
        for (int i : b.battalions[n].companies) hand[n] |= b.companies[size_t(i)].held;
    }
    for (const Event& e : b.events) if (e.battalion >= 0 && size_t(e.battalion) < hand.size() && e.text == Battle::kByHand) hand[size_t(e.battalion)] = 1;
    for (size_t n = 0; n < hand.size(); ++n) led |= hand[n] && b.battalions[n].side == his;
    int last[2] = {-1, -1}, thrown[2] = {-1, -1};               // when each side last took something, and when one of its attacks was last stopped
    for (const Event& e : b.events) if (e.battalion >= 0 && size_t(e.battalion) < way.size() && e.company < 0) {
        Way& w = way[size_t(e.battalion)];
        const int s = int(b.battalions[size_t(e.battalion)].side);
        if (ends(e.text, " attacks") && w.first < 0) w.first = e.tick;
        if (ends(e.text, " takes its objective")) w.taken = last[s] = e.tick;
        if (ends(e.text, " pulls back") || ends(e.text, " breaks off")) w.stopped = thrown[s] = e.tick;
    }
    bool attacker = false;
    for (const Headquarters& h : b.headquarters) if (h.side == his && h.mission == Mission::Attack) {
        attacker = true;
        std::vector<float> off;                                 // how far the foremost are from it: the third of them, for one alone is a patrol
        for (int n : h.battalions) for (int i : b.battalions[size_t(n)].companies) if (const Company& c = b.companies[size_t(i)]; line(c) && c.men * 3 > c.start && c.state != State::Gone && c.state != State::Routed) off.push_back(std::hypot(float(c.x) / 10 - float(h.goalX), float(c.y) / 10 - float(h.goalY)));
        std::sort(off.begin(), off.end());
        if (off.size() > 2 && (d.metres < 0 || off[2] < float(d.metres))) d.metres = int(off[2]);
    }
    int foot = 0, idle = 0, late = 0, who = -1, in = 0;
    for (size_t n = 0; n < b.battalions.size(); ++n) {
        const Battalion& m = b.battalions[n];
        if (m.side != his || m.companies.empty() || !line(b.companies[size_t(m.companies[0])])) continue;
        ++foot, idle += way[n].first < 0, in += way[n].first >= 0;
        if (way[n].first < 0 || hand[n]) continue;
        int planned = -1;                                       // the hour that attack had been given
        for (const Task& t : m.plan) if (t.mission == Mission::Attack && t.start <= way[n].first && t.start > planned) planned = t.start;
        if (planned >= 0 && way[n].first - planned > late) late = way[n].first - planned, who = int(n);
    }
    if (attacker && !won) {
        if (led) {}
        else if (!in) fact(90, "None of our battalions attacked.");
        else if (idle >= 3 && idle * 2 >= foot) fact(58, number(idle) + " of our " + low(number(foot)) + " battalions never attacked.");
        if (late >= 45 && in > 1) fact(64, bare(b, who) + " attacked " + (late < 76 ? "an hour" : late < 106 ? "an hour and a half" : std::to_string((late + 30) / 60) + " hours") + " late.");
        if (last[them] >= 0 && last[us] >= 0 && last[them] > last[us]) fact(75, "Their counter-attack got through at " + clock(last[them]) + ".");
    }
    if (attacker && !won && in && !led) {
        if (thrown[us] >= 0 && thrown[us] > last[us]) fact(42, "Our last attack was stopped at " + clock(thrown[us]) + ".");
        else if (last[us] >= 0) fact(20, "We last gained ground at " + clock(last[us]) + ", and it was not enough.");
    }
    if (won) {
        if (thrown[them] >= 0) fact(50, std::string(attacker ? "A counter-attack" : "An attack") + " of theirs was thrown back at " + clock(thrown[them]) + ".");
        if (attacker && last[us] >= 0) for (size_t n = 0; n < way.size(); ++n) if (way[n].taken == last[us] && b.battalions[n].side == his) { fact(40, bare(b, int(n)) + " took its objective at " + clock(last[us]) + "."); break; }
        for (const Event& e : b.events) if (e.side == them && e.battalion < 0 && (ends(e.text, ": fall back to the next line") || ends(e.text, " breaks away"))) { fact(45, "They pulled back at " + clock(e.tick) + "."); break; }
    } else if (!attacker && last[them] >= 0) fact(40, "Their attack broke in at " + clock(last[them]) + ".");
    // Tanks, and what stopped them.
    if (const int s = won ? them : us; tanks[s] >= 10 && tanks[s] * 10 >= had[s]) {
        int most = 0;
        const char* by = nullptr;
        for (size_t w = 0; w < b.tally.size() && w < size_t(weaponCount()); ++w) if (b.tally[w].machines[s] > most) most = b.tally[w].machines[s], by = weapons[w].name;
        if (by && most * 2 >= tanks[s]) fact(62, std::to_string(tanks[s]) + " of " + (won ? "their" : "our") + " tanks were knocked out, most by the " + (std::strcmp(by, "train guns") ? by : "guns of the train") + ".");
        else fact(54, std::to_string(tanks[s]) + " of " + (won ? "their" : "our") + " tanks were knocked out.");
    }
    // How many they were.
    if (const int a = strength[won ? us : them], z = strength[won ? them : us]; z > 0 && a >= 2 * z) fact(won ? 35.0f : 52.0f, std::string(won ? "We were " : "They were ") + (a >= 4 * z ? "four" : a >= 3 * z ? "three" : "two") + " to " + (won ? "their" : "our") + " one.");
    // What cost most.
    {
        const int s = won ? them : us;
        double guns = 0, mg = 0, all = 0;
        for (size_t w = 0; w < b.tally.size() && w < size_t(weaponCount()); ++w) { const double m = b.tally[w].men[s]; all += m; const std::string n = weapons[w].name; if (n.find("machine gun") != std::string::npos) mg += m; else if (n.find("howitzer") != std::string::npos || n.find("field gun") != std::string::npos || n.find("mortar") != std::string::npos) guns += m; }
        for (auto& o : b.besides) all += o.men[s];
        if (all > 20 && guns * 2 > all) fact(30, std::string(won ? "Our" : "Their") + " shells did most of it.");
        else if (all > 20 && mg * 2 > all) fact(30, std::string(won ? "Our" : "Their") + " machine guns did most of it.");
    }
    return d;
}

bool holds(const Battle& b, Side side, int32_t x, int32_t y) {
    int at[2] = {}, near[2] = {};
    for (const Company& c : b.companies) if (line(c) && c.men * 3 > c.start && (c.state == State::Ready || c.state == State::Stalled)) {
        const float d = std::hypot(float(c.x) / 10 - float(x), float(c.y) / 10 - float(y));
        at[c.side != side] += d < 900, near[c.side != side] += d < 2000;
    }
    return at[0] >= 1 && at[1] <= 1 && near[0] >= 5 && near[1] * 4 <= near[0];
}

bool won(const Battle& b, const Headquarters& h) {
    if (h.mission != Mission::Attack || !holds(b, h.side, h.goalX, h.goalY)) return false;
    int64_t left[2] = {};
    for (const Company& c : b.companies) if (!c.gone()) left[c.side != h.side] += int64_t(c.state == State::Routed ? std::min<int>(150, c.cohesion) : c.cohesion) * c.men;
    return left[0] >= 2 * left[1];
}
bool stands(const Battle& b, Side side) {
    return std::any_of(b.headquarters.begin(), b.headquarters.end(), [&](const Headquarters& h) { return h.side == side && h.mission == Mission::Attack && holds(b, side, h.goalX, h.goalY); });
}

Decided standing(const Battle& b, Side his, int since, int hq) {
    const Headquarters* h = hq >= 0 && size_t(hq) < b.headquarters.size() && b.headquarters[size_t(hq)].side == his ? &b.headquarters[size_t(hq)] : nullptr;
    const bool asked = h;
    if (!h) for (const Headquarters& q : b.headquarters) if (q.side == his && (!h || (q.mission == Mission::Attack && h->mission != Mission::Attack))) h = &q;
    if (!h) return {};
    const bool attacks = h->mission == Mission::Attack;
    bool taken = false, on = false;                             // by whoever attacks: we, or any of them
    if (attacks) taken = won(b, *h), on = holds(b, his, h->goalX, h->goalY);
    else for (const Headquarters& q : b.headquarters) if (q.side != his && q.mission == Mission::Attack) taken |= won(b, q), on |= holds(b, q.side, q.goalX, q.goalY);
    int turns = taken ? Decided::Place : on ? Decided::Stand : 0, at_ = -1, foes = 0;
    bool theirs = false;
    for (const Headquarters& q : b.headquarters) foes += q.side != his;
    // A line given up: any of theirs, and of ours the division it is about.
    for (const Event& e : b.events) if (e.tick > since && e.battalion < 0 && e.side >= 0 && (ends(e.text, ": fall back to the next line") || ends(e.text, " breaks away")) && (e.side != int(his) || !asked || e.text.starts_with(h->name))) { turns |= Decided::Line, at_ = e.tick, theirs = e.side != int(his); break; }
    if (b.tick % 1440 >= b.weather.dusk && b.tick - since > 60) turns |= Decided::Dusk;
    Decided d = decided(b, his, attacks ? on || theirs : !on && !(at_ >= 0 && !theirs));        // who made them give up their line is winning, with the place still before him
    d.turns = turns, d.lineAt = at_, d.lineTheirs = theirs, d.placeOurs = attacks ? taken : !taken, d.stands = on && !taken, d.foes = foes;
    if (attacks) {
        std::vector<float> off;                                 // of this division alone
        int near = 0, own = 0;
        for (size_t i = 0; i < b.companies.size(); ++i) if (const Company& c = b.companies[i]; c.side == his && line(c) && c.men * 3 > c.start && c.state != State::Gone && c.state != State::Routed) {
            const float m = std::hypot(float(c.x) / 10 - float(h->goalX), float(c.y) / 10 - float(h->goalY));
            const bool mine = std::any_of(h->battalions.begin(), h->battalions.end(), [&](int n) { return n == c.battalion; });
            if (mine) off.push_back(m);
            near += m < 2000, own += mine && m < 2000;
        }
        std::sort(off.begin(), off.end());
        d.metres = off.size() > 2 ? int(off[2]) : -1, d.his = own * 2 > near;
    }
    if (theirs && d.say.starts_with("They pulled back")) d.say.clear();             // that is said already
    return d;
}
}  // namespace sim
