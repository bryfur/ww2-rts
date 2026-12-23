// What one government has with another: how they stand, what one thinks of the other and why, whom it fears, what it wants and whom it would fight for. Nothing here is
// known better than the sums of states.cpp know it: every sentence is a term of them, or a fact both can see. docs/prewar.md, section 5.8.
#include "states.hpp"
#include <algorithm>

namespace states {
namespace {
constexpr Bits bit(int p) { return p < 0 ? 0 : Bits(1) << p; }
constexpr int kAlly = 12;                                       // points of a word that is an alliance or a guarantee, as States::vouched has it
constexpr int kLoose = 5;                                       // and of a treaty that is one at all
constexpr int kWary = 80, kHostile = 300;                       // alarm, tenths: from here on one is on one's guard; and sees an enemy in him. Ours
std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
std::string low(std::string t) { if (t.rfind("The ", 0) == 0 || t.rfind("Bases ", 0) == 0 || t.rfind("Soldiers ", 0) == 0) t[0] = char(t[0] - 'A' + 'a'); return t; }
}  // namespace

const std::string& States::leader(int p) const {
    static const std::string none;
    for (auto& l : data->leaders) if (l.power == p && last_.day >= l.from && last_.day <= l.until) return l.who;
    return none;
}

std::vector<Pledge> States::pledges(int by) const {
    std::vector<Pledge> out;
    for (int to = 0; to < int(data->powers.size()); ++to) if (to != by && !last_.side[to].beaten) {
        Pledge most{int8_t(to), -1, 0}, tied = most;
        auto more = [&](int size, int against) {
            if (size > most.size || (size == most.size && against < 0)) most.size = size, most.against = int8_t(against);
            if (size < tied.size) tied.size = size;
        };
        if (word_[by][to] > 0) more(word_[by][to], wordAgainst_[by][to]);
        for (auto& p : data->promises) if (p.by == by && p.to == to && (p.needs < 0 || holds(data->conditions[size_t(p.needs)], last_)) && (p.size < 0 || !(released_[by] & bit(to)))) more(p.size, p.against);
        if (most.size > 0) out.push_back(most);
        if (tied.size < 0) out.push_back(tied);
    }
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.size > b.size; });
    return out;
}

// Whom it is on its guard against, and how strong he is beside it.
int States::dreads(int p, int next) const {
    std::vector<std::pair<int, int>> l;
    for (int o = 0; o < int(data->powers.size()); ++o) if (o != p && !last_.side[o].beaten && last_.side[o].day30 > 0 && alarm_[p][o] >= kWary) l.push_back({-(alarm_[p][o] + fear(p, o, 0) / 2), o});
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first < b.first; });
    return size_t(next) < l.size() ? l[size_t(next)].second : -1;
}

// What it has asked for aloud and does not have, and what it is said to want: what whoever would have to give it is on his guard for. A claim that would follow only from
// another on the same country is not known to anybody yet.
std::vector<Wish> States::wishes(int p) const {
    std::vector<Wish> out;
    for (size_t q = 0; q < data->table; ++q) {
        const Question& k = data->questions[q];
        const Crisis& c = crises_[q];
        if (k.claimant != p || (c.claimant >= 0 && c.claimant != p) || c.stage == Settled || c.stage == Taken || (last_.held >> q & 1) || (k.target >= 0 && last_.side[k.target].beaten)) continue;
        if (c.stage >= Talks) { out.push_back({int(q), true}); continue; }
        bool after = false;
        for (auto& a : data->acts) if (a.what == Row::Claim && a.about[0] == int(q)) for (auto& f : a.needs)
            after |= !f.no && (f.kind == Fact::Settled || f.kind == Fact::Held || f.kind == Fact::Tried) && data->questions[size_t(f.a)].target == k.target && !holds(f, last_);
        if (!after && (k.target < 0 || alarm_[k.target][p] >= kWary)) out.push_back({int(q), false});
    }
    return out;
}

std::vector<std::pair<int, int>> States::fightsFor(int p) const {
    std::vector<std::pair<int, int>> out;
    if (!last_.side[p].beaten) for (int t = 0; t < int(data->powers.size()); ++t) if (t != p && !last_.side[t].beaten && last_.side[t].day30 > 0) {
        // Against whoever is after him already, else whom he fears; an enemy he fights with p at his side is no question any more.
        int by = -1;
        for (size_t q = 0; q < data->table; ++q) if (const Crisis& c = crises_[q]; data->questions[q].target == t && c.stage >= Talks && c.stage < Settled) by = c.claimant;
        if (by < 0) by = dreads(t);
        if (by < 0 || by == p || (last_.side[p].foes & bit(by))) continue;
        const auto l = wouldFight(by, t);
        if (std::find(l.begin(), l.end(), p) != l.end()) out.push_back({t, by});
    }
    return out;
}

std::vector<Cause> States::regards(int by, int of) const {
    std::vector<Cause> l;
    const int n = int(data->powers.size());
    const bool me = of == player;
    const std::string it = by == player ? "our government" : "it", its = by == player ? "our" : "its", itself = by == player ? "ourselves" : "itself";
    auto add = [&](int weight, std::string text) { if (weight) l.push_back({weight, upper(std::move(text))}); };
    auto verb = [&](const char* one) { return we(of) + " " + one + (me ? "" : "s"); };       // "we demand", "Germany demands"
    const std::string has = me ? "we have" : the(of) + " has";
    const bool war = last_.side[by].foes & bit(of);
    if (war) add(-1000, it + " is at war with " + us(of));
    // What he has done, as far as it is still felt: by the same rows that raised its alarm, and no more in all than the alarm has risen.
    std::vector<Cause> deeds;
    std::vector<std::string> told;
    int all = 0;
    for (int pass = 0; pass < 2; ++pass) for (auto& s : data->shifts) if (s.alarm > 0 && s.power == (pass ? -1 : by) && (s.about < 0 || s.about == of) && std::find(told.begin(), told.end(), s.event) == told.end()) {
        const size_t colon = s.event.find(':');
        const std::string what = s.event.substr(0, colon), about = colon == std::string::npos ? "" : s.event.substr(colon + 1);
        std::string text;
        if (what == "broken") { if (data->power(about) == of && broken_[of]) text = we(of) + " broke an agreement that " + (me ? "we" : "it") + " had signed"; }
        else if (const int q = colon == std::string::npos ? -1 : data->question(about); q >= 0) {
            const Crisis& c = crises_[size_t(q)];
            if (c.claimant != of) continue;
            const std::string title = low(data->questions[size_t(q)].title);
            const bool attack = size_t(q) >= data->table;
            const int on = data->questions[size_t(q)].target;
            const bool over = c.stage >= Settled;
            if (what == "fought" && c.fought && over) text = attack ? we(of) + " attacked " + (on == by ? by == player ? "us" : "it" : the(on)) : we(of) + " went to war over " + title;
            if (what == "march" && !c.fought && c.stage == Taken) text = we(of) + " marched: " + title;
            if (what == "settled" && !c.fought && c.stage == Settled) text = we(of) + " got by a threat: " + title;
            if (what == "demand" && c.opened >= 0 && c.stage >= Talks && !over) text = verb("demand") + ": " + title;
        } else if (const int r = colon == std::string::npos ? data->row(s.event) : -1; r >= 0 && done_[size_t(r)] >= 0 && data->acts[size_t(r)].power == of) text = has + " resolved: " + low(data->acts[size_t(r)].text);
        told.push_back(s.event);
        if (text.empty()) continue;
        deeds.push_back({s.alarm * 10, text}), all += s.alarm * 10;
    }
    const int risen = std::max(0, int(alarm_[by][of]) - calm(by, of));
    for (auto& d : deeds) add(-(all > risen ? d.weight * risen / all : d.weight), d.text);
    if (me && last_.border[by] > 0) add(-std::min(200, 150 * last_.border[by] / std::max(10, last_.side[by].day30)), "we show troops on its border");
    if (calm(by, of) >= kWary) add(50 - calm(by, of), it + " has distrusted " + us(of) + " for years");
    if (alarm_[by][of] >= 100 && seen(by, of) >= 2 * seen(by, by)) add(-60, its + " staff counts " + us(of) + " as more than twice as strong as " + itself);
    // Between the two.
    for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; !war) {
        const int t = data->questions[q].target;
        const bool open_ = c.stage >= Talks && c.stage < Settled;
        const std::string title = low(data->questions[q].title);
        if (c.claimant == of && t == by && open_) add(-300, verb("want") + " of " + us(by) + ": " + title);
        if (c.claimant == of && t == by && (c.stage == Settled || c.stage == Taken)) add(-250, we(of) + " took from " + us(by) + ": " + title);
        if (c.claimant == by && t == of && open_) add(-200, it + " wants of " + us(of) + ": " + title);
        if (c.claimant == of && t >= 0 && t != by && open_ && pledged(by, t, of) >= kAlly) add(-200, verb("threaten") + " " + the(t) + ", which has " + its + " word");
    }
    if (!war) {
        const int given = pledged(of, by, -1), had = pledged(by, of, -1);
        if (released_[of] & bit(by)) add(-250, we(of) + " did not stand by " + our(of) + " word to " + us(by));
        else if (given >= kAlly) add(given * 10 - (promised(of, by, -1) < given ? 100 : 0), has + " given " + us(by) + " " + our(of) + " word" + (promised(of, by, -1) < given ? ", though it is worth less since " + we(of) + " let another down" : ""));
        else if (given >= kLoose) add(given * 5, "a loose treaty binds " + us(of) + " to " + us(by));
        if (had >= kAlly) add(had * 5, it + " has given " + us(of) + " " + its + " word");
        for (auto& p : pledges(by)) if (p.to == of && p.size < 0) add(-p.size * 5, "a pact binds " + us(by) + " not to act against " + us(of));
        if (auto& leans = data->powers[size_t(by)].leans; std::find(leans.begin(), leans.end(), of) != leans.end()) add(100, it + " looks to " + us(of) + (leans[0] == of ? " first" : "") + " when in need");
        std::vector<std::string> same;
        for (int o = 0; o < n; ++o) if (!last_.side[o].beaten && (last_.side[by].foes & last_.side[of].foes & bit(o))) same.push_back(the(o));
        if (!same.empty()) add(200, it + " fights the same enemy: " + same[0]);
        for (int o = 0; o < n; ++o) if (o != by && !last_.side[o].beaten && (last_.side[of].foes & bit(o)) && pledged(by, o, of) >= kAlly) { add(-250, we(of) + (me ? " are" : " is") + " at war with " + the(o) + ", which has " + its + " word"); break; }
        if (const int d = dreads(by); d >= 0 && d != of && same.empty()) {
            bool bound = pledged(of, d, -1) >= kAlly;
            for (auto& p : pledges(of)) bound |= p.to == d && p.size < 0;
            if (bound) add(-100, has + " a pact with " + the(d) + ", which " + it + " fears");
            else if (alarm_[of][d] >= 150 && alarm_[by][d] >= 150) add(std::min(alarm_[of][d], alarm_[by][d]) / 3, it + " is on its guard against " + the(d) + ", as " + we(of) + (me ? " are" : " is"));
        }
    }
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return std::abs(a.weight) > std::abs(b.weight); });
    return l;
}
int States::regard(int by, int of) const { int s = 0; for (auto& c : regards(by, of)) s += c.weight; return s; }

Tie States::tie(int a, int b) const {
    if (b == player) std::swap(a, b);                           // "we and Poland"
    const Side &x = last_.side[a], &y = last_.side[b];
    auto both = [&](const std::string& rest) { return upper(we(a)) + " and " + the(b) + rest; };
    if (x.foes & bit(b)) return {Bond::War, both(" are at war")};
    // A word as it was signed: whose, and against whom.
    Pledge to, from;                                            // the strongest of either
    bool pact = false;
    for (auto& p : pledges(a)) if (p.to == b) { if (p.size < 0) pact = true; else to = p; }
    for (auto& p : pledges(b)) if (p.to == a) { if (p.size < 0) pact = true; else from = p; }
    auto against = [&](const Pledge& p) { return p.against >= 0 ? " against " + the(p.against) : std::string(); };
    if (to.size >= kAlly && from.size >= kAlly) return {Bond::Allied, both(" have given each other their word") + against(to.against >= 0 ? to : from)};
    for (int o = 0; o < int(data->powers.size()); ++o) if ((x.foes & y.foes & bit(o)) && !last_.side[o].beaten && stands(a, b, o)) return {Bond::Allied, both(" fight " + the(o) + " together")};
    auto gives = [&](int who, int whom, const Pledge& p) { return upper(we(who)) + (who == player ? " have given " : " has given ") + us(whom) + " " + our(who) + " word" + against(p); };
    if (to.size >= kAlly) return {Bond::Guaranteed, gives(a, b, to)};
    if (from.size >= kAlly) return {Bond::Guaranteed, gives(b, a, from)};
    for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.stage >= Talks && c.stage < Settled) for (auto [who, whom] : {std::pair{a, b}, {b, a}}) if (c.claimant == who && data->questions[q].target == whom)
        return {Bond::Hostile, upper(we(who)) + (who == player ? " demand of " : " demands of ") + us(whom) + ": " + low(data->questions[q].title)};
    const int who = alarm_[b][a] > alarm_[a][b] ? b : a, whom = who == a ? b : a, alarm = alarm_[who][whom];       // which of the two is more on its guard
    auto why = [&] {
        const std::string t = (who == player ? "Our government" : upper(the(who))) + " is on its guard against " + us(whom);
        for (auto& c : regards(who, whom)) if (c.weight < 0) return t + ". " + c.text;
        return t;
    };
    if (alarm >= kHostile) return {Bond::Hostile, why()};
    if (pact) return {Bond::Friendly, both(" are bound by a pact")};
    if (to.size >= kLoose || from.size >= kLoose) return {Bond::Friendly, both(" have a treaty, but not one of help in war")};
    if (alarm >= kWary) return {Bond::Wary, why()};
    for (auto [p, o] : {std::pair{a, b}, {b, a}}) if (auto& l = data->powers[size_t(p)].leans; std::find(l.begin(), l.end(), o) != l.end()) return {Bond::Friendly, upper(we(p)) + (p == player ? " look to " : " looks to ") + us(o) + " when in need"};
    return {Bond::None, "Nothing binds them and nothing parts them"};
}
}  // namespace states
