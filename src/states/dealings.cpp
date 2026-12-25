// What one government has with another: how they stand, what one thinks of the other and why, whom it fears, what it wants and whom it would fight for. Nothing here is
// known better than the sums of states.cpp know it: every sentence is a term of them, or a fact both can see. docs/prewar.md, section 5.8.
#include "states.hpp"
#include <algorithm>

namespace states {
namespace {
constexpr int kAlly = 12;                                       // points of a word that is an alliance or a guarantee, as States::vouched has it
constexpr int kLoose = 5;                                       // and of a treaty that is one at all
constexpr int kLetDown = 180;                                   // days, as in states.cpp
constexpr int kWary = 80, kHostile = 300;                       // alarm, tenths: from here on one is on one's guard; and sees an enemy in him. Ours
enum Stand : uint8_t { Nothing, Protests, Covers, CallsUp, Mobilises, Fights };
std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
std::string low(std::string t) { if (t.rfind("The ", 0) == 0 || t.rfind("Bases ", 0) == 0) t[0] = char(t[0] - 'A' + 'a'); return t; }
}  // namespace

const Data::Leader* States::successor(int p, int* since_) const {
    const Data::Leader* now = nullptr;
    int from = -1;
    const bool own = std::any_of(data->leaders.begin(), data->leaders.end(), [&](auto& l) { return l.power == p && !l.needs.empty(); });
    for (size_t i = 0; i < data->leaders.size(); ++i) {
        const auto& l = data->leaders[i];
        if (l.power == p ? l.needs.empty() || !holds(l.needs) : l.power >= 0 || own) continue;
        int given = -1;                                         // the day on which the last of that land was signed away
        auto gave = [&](size_t q) { const Crisis& c = crises_[q]; if (data->questions[q].target == p && c.stage == Settled && !c.fought) given = std::max(given, c.moved); };
        if (l.power < 0) for (size_t q = 0; q < crises_.size(); ++q) gave(q);
        else for (auto& f : l.needs) if ((f.kind == Fact::Held || f.kind == Fact::Settled) && !f.no) gave(size_t(f.a));
        const bool beaten = std::any_of(l.needs.begin(), l.needs.end(), [](auto& f) { return f.kind == Fact::Beaten; });
        if (l.power < 0 && given < 0) continue;
        if (int(roll(p, 940, int(i)) % 100) >= l.chance) continue;
        const int day = given >= 0 ? given + l.least + int(roll(p, 941, int(i)) % uint32_t(l.most - l.least + 1)) : beaten ? 0 : l.from;
        if (last_.day >= day && day >= from) now = &l, from = day;
    }
    if (since_) *since_ = from;
    return now;
}
bool States::mayFall(int p) const {
    return !successor(p) && std::any_of(data->leaders.begin(), data->leaders.end(), [&](auto& l) { return (l.power < 0 || l.power == p) && l.most > 0; });
}
std::string States::succession(int p) const {
    int day = -1;
    const Data::Leader* l = successor(p, &day);
    if (!l || day != last_.day) return "";
    return l->told.empty() ? "The government of " + the(p) + " has fallen over the land that it gave away" : l->told;
}
std::string States::leader(int p) const {
    static const std::string none;
    const Data::Step* last = nullptr;                           // whom a path has brought there
    for (auto& s : data->steps) if (!s.leader.empty() && data->acts[size_t(s.row)].power == p && done_[size_t(s.row)] >= 0 && (!last || done_[size_t(s.row)] >= done_[size_t(last->row)])) last = &s;
    if (last) return last->leader;
    if (int day = -1; const Data::Leader* l = successor(p, &day)) return l->power >= 0 ? l->who : l->who + ", since " + calendar::words(day);
    const Data::Leader* last_one = nullptr;                     // by the calendar; whoever has not been overthrown stays, also after the day on which he was
    for (auto& l : data->leaders) if (l.power == p && l.needs.empty() && last_.day >= l.from) { if (last_.day <= l.until) return l.who; last_one = &l; }
    return last_one ? last_one->who : none;
}

// One beyond the sea whose fleet, money and factories weigh more than those of the power he stands nearest to: he does not turn to it for help.
bool States::greater(int p, int than) const { return data->far(p) && data->powers[size_t(p)].weight >= 300 && !data->far(than); }

std::vector<Pledge> States::pledges(int by) const {
    std::vector<Pledge> out;
    for (int to = 0; to < int(data->powers.size()); ++to) if (to != by && !last_.side[to].beaten && !last_.side[by].foes.has(to)) {
        Pledge most{int8_t(to), -1, 0}, tied = most;
        auto more = [&](int size, int against) {
            if (size > most.size || (size == most.size && against < 0)) most.size = size, most.against = int8_t(against);
            if (size < tied.size) tied.size = size;
        };
        if (word_[by][to] > 0) more(word_[by][to], wordAgainst_[by][to]);
        for (auto& p : data->promises) if (p.by == by && p.to == to && (p.needs < 0 || holds(data->conditions[size_t(p.needs)], last_)) && (p.size < 0 || !released_[by].has(to))) more(p.size, p.against);
        if (most.size > 0) out.push_back(most);
        if (tied.size < 0) out.push_back(tied);
    }
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.size > b.size; });
    return out;
}

// Whom it is on its guard against, and how strong he is beside it.
int States::dreads(int p, int next, bool all) const {
    std::vector<std::pair<int, int>> l;
    for (int o = 0; o < int(data->powers.size()); ++o) if (o != p && !last_.side[o].beaten && last_.side[o].day30 > 0 && alarm_[p][o] >= kWary && (all || counts(p, o))) l.push_back({-(alarm_[p][o] + fear(p, o, {}) / 2), o});
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first < b.first; });
    return size_t(next) < l.size() ? l[size_t(next)].second : -1;
}

// What it has asked for aloud and does not have, and what it is said to want: what whoever would have to give it is on his guard for. A claim that would follow only from
// another on the same country, or from something not agreed yet, is not known to anybody.
std::vector<Wish> States::wishes(int p) const {
    std::vector<Wish> out;
    for (size_t q : data->asked) {
        const Question& k = data->questions[q];
        const Crisis& c = crises_[q];
        if (k.claimant != p || (c.claimant >= 0 && c.claimant != p) || c.stage == Settled || c.stage == Taken || last_.held.has(q) || (k.target >= 0 && last_.side[k.target].beaten)) continue;
        if (c.stage >= Talks) { out.push_back({int(q), true}); continue; }
        bool after = false;
        for (auto& a : data->acts) if (a.what == Row::Claim && std::find(a.about.begin(), a.about.end(), int(q)) != a.about.end()) for (auto& f : a.needs)
            after |= !f.no && (f.kind == Fact::Chosen || (!holds(f, last_) && (f.kind == Fact::Settled || f.kind == Fact::Held || f.kind == Fact::Tried) && data->questions[size_t(f.a)].target == k.target && data->questions[size_t(f.a)].claimant == p));      // what was agreed in secret nobody knows
        if (!after && (k.target < 0 || alarm_[k.target][p] >= kWary)) out.push_back({int(q), false});
    }
    return out;
}

std::vector<std::pair<int, int>> States::fightsFor(int p) const {
    std::vector<std::pair<int, int>> out;
    if (!last_.side[p].beaten) for (int t = 0; t < int(data->powers.size()); ++t) if (t != p && !last_.side[t].beaten && last_.side[t].day30 > 0) {
        // Against whoever is after him already, else whom he fears; an enemy he fights with p at his side is no question any more.
        int by = -1;
        for (size_t q : data->asked) if (const Crisis& c = crises_[q]; data->questions[q].target == t && c.stage >= Talks && c.stage < Settled) by = c.claimant;
        if (by < 0) by = dreads(t);
        if (by < 0 || by == p || last_.side[p].foes.has(by)) continue;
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
    const bool war = last_.side[by].foes.has(of);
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
            const bool attack = data->attack(q);
            const int on = data->questions[size_t(q)].target;
            const bool over = c.stage >= Settled;
            if (what == "fought" && c.fought && over) text = attack ? we(of) + " attacked " + (on == by && by != player ? std::string("it") : us(on)) : we(of) + " went to war over " + title;
            if (what == "march" && !c.fought && c.stage == Taken) text = we(of) + " marched into " + title;
            if (what == "settled" && !c.fought && c.stage == Settled) text = we(of) + " used threats to get what " + (me ? "we" : "it") + " wanted: " + title;
            if (what == "demand" && c.opened >= 0 && c.stage >= Talks && !over) text = verb("demand") + ": " + title;
        } else if (const int r = colon == std::string::npos ? data->row(s.event) : -1; r >= 0 && done_[size_t(r)] >= 0 && data->acts[size_t(r)].power == of) text = has + " taken this step: " + low(data->acts[size_t(r)].text);
        told.push_back(s.event);
        if (text.empty()) continue;
        deeds.push_back({s.alarm * 10, text}), all += s.alarm * 10;
    }
    const int risen = std::max(0, int(alarm_[by][of]) - calm(by, of));
    for (auto& d : deeds) add(-(all > risen ? d.weight * risen / all : d.weight), d.text);
    if (me && last_.border[by] > 0) add(-std::min(200, 150 * last_.border[by] / std::max(10, last_.side[by].day30)), "we are massing troops on its border");
    // What lies between them from before, as a fact: how much it weighs is what it is on its guard for, or, where that says nothing, the row itself.
    for (auto& g : data->grounds) if (!g.wants && g.power == by && g.about == of && holds(g.needs, last_)) {
        std::string t = g.text;
        for (auto& [token, word] : {std::pair<std::string, std::string>{"{o}", we(of)}, {"{s}", me ? "" : "s"}, {"{its}", its}, {"{it}", by == player ? "us" : "it"}}) for (size_t i; (i = t.find(token)) != std::string::npos;) t.replace(i, token.size(), word);
        add(-(g.size ? g.size * 10 : std::max(30, calm(by, of) - 50)), t);
        break;
    }
    if (alarm_[by][of] >= 100 && seen(by, of) >= 2 * seen(by, by)) add(-60, its + " generals think " + us(of) + " more than twice as strong as " + itself);
    // Between the two.
    for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; !war) {
        const int t = data->questions[q].target;
        const bool open_ = c.stage >= Talks && c.stage < Settled;
        const std::string title = low(data->questions[q].title);
        if (c.claimant == of && t == by && open_) add(-300, verb("demand") + " something of " + us(by) + ": " + title);
        if (c.claimant == of && t == by && (c.stage == Settled || c.stage == Taken)) add(-250, we(of) + " took from " + us(by) + ": " + title);
        if (c.claimant == by && t == of && open_) add(-200, it + " demands something of " + us(of) + ": " + title);
        if (c.claimant == of && t >= 0 && t != by && open_ && pledged(by, t, of) >= kAlly) add(-200, verb("threaten") + " " + us(t) + (t == player ? ", to whom " : ", to which ") + it + " gave " + its + " word");
    }
    if (!war) {
        const int given = pledged(of, by, -1), had = pledged(by, of, -1);
        if (released_[of].has(by)) add(-250, we(of) + " broke " + our(of) + " word to " + us(by));
        else if (given >= kAlly) add(given * 10 - (promised(of, by, -1) < given ? 100 : 0), has + " given " + us(by) + " " + our(of) + " word" + (promised(of, by, -1) < given ? ", but it is worth less since " + we(of) + " let somebody else down" : ""));
        else if (given >= kLoose) add(given * 5, has + " a loose treaty with " + us(by));
        if (had >= kAlly) add(had * 5, it + " has given " + us(of) + " " + its + " word");
        bool bound = false;
        for (auto& p : pledges(by)) if (p.to == of && p.size < 0) add(-p.size * 5, it + (by == player ? " has" : " has") + " a pact that forbids acting against " + us(of)), bound = true;
        if (!bound && pact(by, of)) add(50, "there is a pact between " + us(by) + (me ? " and us" : " and " + the(of)) + " not to attack each other");
        if (auto& leans = data->powers[size_t(by)].leans; std::find(leans.begin(), leans.end(), of) != leans.end()) add(100, greater(by, of) ? "what becomes of " + us(of) + " matters to " + (by == player ? "our government" : "it") : it + " turns to " + us(of) + (leans[0] == of ? " first" : "") + " when it needs help");
        std::vector<std::string> same;
        for (int o = 0; o < n; ++o) if (!last_.side[o].beaten && (last_.side[by].foes & last_.side[of].foes & bit(o))) same.push_back(the(o));
        if (!same.empty()) add(200, it + " is fighting the same enemy, " + same[0]);
        for (int o = 0; o < n; ++o) if (o != by && !last_.side[o].beaten && last_.side[of].foes.has(o) && pledged(by, o, of) >= kAlly) { add(-250, we(of) + (me ? " are" : " is") + " at war with " + us(o) + (o == player ? ", to whom " : ", to which ") + it + " gave " + its + " word"); break; }
        if (const int d = dreads(by); d >= 0 && d != of && same.empty()) {
            bool bound = pledged(of, d, -1) >= kAlly;
            for (auto& p : pledges(of)) bound |= p.to == d && p.size < 0;
            if (bound) add(-100, has + " a pact with " + us(d) + ", which " + it + " fears");
            else if (alarm_[of][d] >= 150 && alarm_[by][d] >= 150 && !pact(by, d)) add(std::min(alarm_[of][d], alarm_[by][d]) / 3, it + " is wary of " + us(d) + ", as " + we(of) + (me ? " are" : " is"));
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
    if (x.foes.has(b)) return {Bond::War, both(" are at war")};
    for (auto [p, o] : {std::pair{a, b}, {b, a}}) if (heldBy(p) == o) return {Bond::Held, upper(we(o)) + (o == player ? " have taken " : " has taken ") + us(p)};
    // A word as it was signed: whose, and against whom.
    Pledge to, from;                                            // the strongest of either
    bool pact = false;
    for (auto& p : pledges(a)) if (p.to == b) { if (p.size < 0) pact = true; else to = p; }
    for (auto& p : pledges(b)) if (p.to == a) { if (p.size < 0) pact = true; else from = p; }
    auto against = [&](const Pledge& p) { return p.against >= 0 ? " against " + the(p.against) : std::string(); };
    if (to.size >= kAlly && from.size >= kAlly) return {Bond::Allied, both(" have given each other their word") + against(to.against >= 0 ? to : from)};
    for (int o = 0; o < int(data->powers.size()); ++o) if ((x.foes & y.foes & bit(o)) && !last_.side[o].beaten && stands(a, b, o)) return {Bond::Allied, both(" fight " + us(o) + " together")};
    auto gives = [&](int who, int whom, const Pledge& p) { return upper(we(who)) + (who == player ? " have given " : " has given ") + us(whom) + " " + our(who) + " word" + against(p); };
    if (to.size >= kAlly) return {Bond::Guaranteed, gives(a, b, to)};
    if (from.size >= kAlly) return {Bond::Guaranteed, gives(b, a, from)};
    for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.stage >= Talks && c.stage < Settled) for (auto [who, whom] : {std::pair{a, b}, {b, a}}) if (c.claimant == who && data->questions[q].target == whom)
        return {Bond::Hostile, upper(we(who)) + (who == player ? " have made a demand on " : " has made a demand on ") + us(whom) + ": " + low(data->questions[q].title)};
    const int who = alarm_[b][a] > alarm_[a][b] ? b : a, whom = who == a ? b : a, alarm = alarm_[who][whom];       // which of the two is more on its guard
    auto why = [&] {
        const std::string t = (who == player ? "Our government" : upper(the(who))) + " is wary of " + us(whom);
        for (auto& c : regards(who, whom)) if (c.weight < 0) return t + ". " + c.text;
        return t;
    };
    // One can be bound to somebody and fear him all the same: then the pact is what the others see, and the page says the rest.
    if (pact) return {Bond::Friendly, both(" are bound by a pact") + (alarm >= 2 * kWary ? (who == player ? ", but our government" : ", but " + the(who)) + " still fears " + us(whom) : "")};
    // Whoever only fears him is a frightened neighbour. An enemy he is who has bound himself to others against him, or stands with those who fight him, or has lost land to him.
    if (alarm >= kHostile) {
        bool against_ = false;
        for (auto& p : pledges(who)) against_ |= p.size >= kAlly && (p.against == whom || last_.side[whom].foes.has(p.to));
        for (int o = 0; o < int(data->powers.size()); ++o) against_ |= o != who && o != whom && !last_.side[o].beaten && last_.side[whom].foes.has(o) && pledged(o, who, whom) >= kAlly;
        for (size_t q : data->asked) against_ |= crises_[q].claimant == whom && data->questions[q].target == who && (crises_[q].stage == Settled || crises_[q].stage == Taken);
        if (against_) return {Bond::Hostile, why()};
    }
    // Whoever is bound to the one whom the other fights, or is about to fight, is no friend of his, whatever an older treaty or habit says: Moscow in Paris after August 1939.
    auto between = [&]() -> std::string {
        auto bound = [&](int o, int q) { const auto l = this->pledges(o); return this->pact(o, q) || std::any_of(l.begin(), l.end(), [&](const Pledge& x) { return x.to == q && x.size; }); };        // a word given, or one not to act against him
        for (auto [p, o] : {std::pair{a, b}, {b, a}}) for (int q = 0; q < int(data->powers.size()); ++q) if (q != p && q != o && !last_.side[q].beaten && bound(o, q)) {
            const bool fights = last_.side[p].foes.has(q);
            bool stands_ = fights;
            for (size_t k = 0; k < crises_.size(); ++k) if (const Crisis& c = crises_[k]; c.claimant == q && c.stage >= Talks && c.stage < Settled) stands_ |= c.stand[p] == Fights || (data->questions[k].target >= 0 && data->questions[k].target != p && pledged(p, data->questions[k].target, q) >= kAlly);        // on the first morning no government has met yet, but its word stands
            if (stands_) return upper(we(o)) + (o == player ? " are" : " is") + " bound to " + us(q) + " by a pact, and " + we(p) + (fights ? (p == player ? " fight it" : " fights it") : (p == player ? " stand against it" : " stands against it"));
        }
        return "";
    };
    if (to.size >= kLoose || from.size >= kLoose) if (const std::string t = between(); !t.empty()) return {Bond::Wary, t};
    if (to.size >= kLoose || from.size >= kLoose) return {Bond::Friendly, both(" have a treaty, but it promises no help in war")};
    if (alarm >= kWary) return {Bond::Wary, (this->pact(a, b) ? both(" have signed not to attack each other. ") : "") + why()};
    if (this->pact(a, b)) return {Bond::Friendly, both(" have signed not to attack each other")};
    for (auto& g : data->grounds) if (!g.wants && g.power != g.about && g.size >= 10 && ((g.power == a && g.about == b) || (g.power == b && g.about == a)) && holds(g.needs, last_)) for (auto& c : regards(g.power, g.about)) if (c.weight == -g.size * 10) return {Bond::Wary, upper(we(g.power)) + " and " + us(g.about) + " are on bad terms. " + c.text};
    for (auto [p, o] : {std::pair{a, b}, {b, a}}) if (auto& l = data->powers[size_t(p)].leans; std::find(l.begin(), l.end(), o) != l.end()) if (const std::string t = between(); !t.empty()) return {Bond::Wary, t}; else return {Bond::Friendly, greater(p, o) ? "What becomes of " + us(o) + " matters to " + us(p) : upper(we(p)) + (p == player ? " turn to " : " turns to ") + us(o) + (p == player ? " when we need help" : " when it needs help")};
    return {Bond::None, "They have no treaties and no quarrels"};
}

// ---- What one can do ----------------------------------------------------------------------------------------------------------------------
bool States::pact(int a, int b) const {
    if (last_.side[a].foes.has(b)) return false;
    int32_t since_ = begins_, over = -1;                        // those of data/states stood on the first day
    bool is = false;
    for (auto& p : data->promises) is |= p.size == 0 && ((p.by == a && p.to == b) || (p.by == b && p.to == a)) && (p.needs < 0 || holds(data->conditions[size_t(p.needs)], last_));
    for (auto& t : treaties_) if ((t.a == a && t.b == b) || (t.a == b && t.b == a)) { if (t.kind == 0) is = true, since_ = t.day; if (t.kind == 2) over = t.day; }
    if (!is || over >= since_) return false;
    for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.opened > since_ && c.stage >= Talks) for (auto [who, whom] : {std::pair{a, b}, {b, a}}) if (c.claimant == who && data->questions[q].target == whom) return false;       // whoever makes a claim on the other has torn it up
    return true;
}
// Whose hand it is in: he has marched in, nobody fought, and he is much too strong for it. Such a government signs nothing of its own.
int States::heldBy(int p) const {
    if (governs_[p] >= 0 && !last_.side[governs_[p]].beaten) return governs_[p];
    for (size_t q : data->asked) if (const Crisis& c = crises_[q]; data->questions[q].target == p && data->questions[q].form == Question::March && c.stage == Taken && !c.fought && !last_.side[c.claimant].beaten && !last_.side[p].foes.has(c.claimant) && last_.side[c.claimant].day30 > 2 * last_.side[p].day30) return c.claimant;
    return -1;
}
bool States::bound(int p, int to) const { for (auto& w : pledges(p)) if (w.to == to && w.size < 0) return true; return false; }
bool States::atPeace(int p, int with) const { return std::any_of(treaties_.begin(), treaties_.end(), [&](auto& t) { return t.kind == 4 && last_.day - t.day < 365 && ((t.a == p && t.b == with) || (t.a == with && t.b == p)); }); }
bool States::warned(int by, int to, int about) const { return std::any_of(warnings_.begin(), warnings_.end(), [&](auto& w) { return w.by == by && w.to == to && w.about == about && !w.over; }); }
bool States::dealt() const { return !talks_.empty() || !treaties_.empty() || !warnings_.empty() || std::any_of(std::begin(hollow_), std::end(hollow_), [](uint8_t h) { return h > 0; }); }
int States::trusts(int by, int of) const {
    const bool lately = backed_[of] >= 0 && last_.day - backed_[of] < kLetDown;
    return -(lately ? 150 : 0) - (released_[of].has(by) ? 200 : 0) - std::min(200, 100 * int(broken_[of])) - std::min(180, 60 * int(hollow_[of]));
}

std::vector<Deal> States::deals(int by, int to) const {
    std::vector<Deal> l;
    const Side &me = last_.side[by], &him = last_.side[to];
    if (by == to || by < 0 || to < 0 || me.beaten || him.beaten || heldBy(by) >= 0 || heldBy(to) >= 0) return l;
    auto put = [&](Deal::Kind k, int about = -1, int q = -1) { l.push_back({k, int8_t(by), int8_t(to), int8_t(about), int16_t(q)}); };
    if (me.foes.has(to)) {
        put(Deal::Peace);
        // To give up is the player's to ask for at any time while an enemy stands on his land; for the others it is ends() that decides.
        if (const int k = by == player && me.land > 0 && last_.one[by] < 0 ? endingOf(by, to) : -1; k >= 0 && data->endings[size_t(k)].kind != Data::Ending::Nothing && last_.day - atWar_[by] >= data->endings[size_t(k)].after && atWar_[by] >= 0) put(Deal::Terms, -1, k);
        return l;
    }
    const int n = int(data->powers.size());
    // Whoever fights somebody who has the other's word cannot have it himself.
    bool across = false;
    for (int o = 0; o < n; ++o) if (!last_.side[o].beaten) across |= (me.foes.has(o) && pledged(to, o, by) >= kAlly) || (him.foes.has(o) && pledged(by, o, to) >= kAlly);
    const Bits mine = me.foes & ~him.foes, his = him.foes & ~me.foes;
    bool ours = false, theirs = false;                          // one of them has a war of his own that is still going on
    for (int o = 0; o < n; ++o) if (!last_.side[o].beaten) ours |= mine.has(o), theirs |= his.has(o);
    const int d = dreads(to) == by ? dreads(to, 1) : dreads(to), m = dreads(by) == to ? dreads(by, 1) : dreads(by);
    const bool give = pledged(by, to, d) < kAlly, get = pledged(to, by, m) < kAlly;
    if (!across && !theirs && give) put(Deal::Vouch, d);
    if (!across && !ours && get && m >= 0) put(Deal::AskWord, m);
    if (!across && !ours && !theirs && (pledged(by, to, -1) < kAlly || pledged(to, by, -1) < kAlly)) put(Deal::Alliance);
    if (!pact(by, to) && !bound(by, to) && !bound(to, by) && (pledged(by, to, -1) < kAlly || pledged(to, by, -1) < kAlly)) put(Deal::Pact);
    if (!across) for (int o = 0; o < n; ++o) if (o != to && mine.has(o) && !last_.side[o].beaten) { put(Deal::Join, o); break; }
    const bool passes = std::any_of(treaties_.begin(), treaties_.end(), [&](auto& t) { return t.kind == 1 && t.a == to && t.b == by; });
    if (!passes && !(me.foes & him.foes) && last_.near[by].has(to)) put(Deal::Passage, ours ? [&] { for (int o = 0; o < n; ++o) if (mine.has(o) && !last_.side[o].beaten) return o; return -1; }() : m);
    for (size_t q : data->asked) {
        const Crisis& c = crises_[q];
        const int t = data->questions[q].target;
        if (c.claimant != to || t < 0 || t == by || c.stage < Talks || c.stage >= Fighting || last_.side[t].beaten) continue;
        if (!warned(by, to, t)) put(Deal::Warn, t, int(q));
        if (by == player && (stake(by, int(q)) > 0 || vouched(by, int(q), to)) && c.limit != 2) put(Deal::Leave, t, int(q));
    }
    if (pledged(by, to, -1) >= kLoose || pact(by, to) || warned(by, to, -1)) put(Deal::Renounce);
    return l;
}


// How the other side weighs it. Points in tenths, sizes ours; every term is something of this world, and is told to whoever asks.
Answered States::weigh(const Deal& d, bool quiet) const {
    Answered a;
    const int me = d.to, him = d.by, n = int(data->powers.size());
    const Side& s = last_.side[me];
    const std::string it = me == player ? "our government" : "it", its = me == player ? "our" : "its";
    auto add = [&](int weight, std::string text) { if (weight) a.terms.push_back({weight, upper(std::move(text))}); };
    auto usual = [&](int weight, std::string text) { a.terms.push_back({weight, upper(std::move(text)), true}); };
    const Power& self = data->powers[size_t(me)];
    // How it stands to whoever asks.
    int liking = 0;
    std::string best, worst;
    for (auto& c : regards(me, him)) { liking += c.weight; if (c.weight > 0 && best.empty()) best = c.text; if (c.weight < 0 && worst.empty()) worst = c.text; }
    liking = std::clamp(liking, -600, 450);
    auto like = [&](int share) { add(liking * share / 100, liking > 0 ? best : worst); };
    const std::string doubt = last_.day - backed_[him] < kLetDown && backed_[him] >= 0 ? we(him) + " let somebody down recently" : released_[him].has(me) ? we(him) + " broke " + our(him) + " word to it" : broken_[him] ? we(him) + " broke an agreement that " + (him == player ? "we" : "it") + " had signed" : we(him) + " gave a warning and did nothing";
    // The same question twice within a year wears thin.
    int often = 0;
    for (auto& t : talks_) often += t.said == 2 && t.deal.by == him && t.deal.to == me && t.deal.kind == d.kind;
    add(-40 * often, "it has said no before");
    auto worry = [&](int share) {                               // whatever ties its hands at home, and a war of its own
        int size = 0;
        std::string text;
        for (auto& w : data->troubles) if (w.power == me && last_.day >= w.from && last_.day < w.until && holds(w.needs, last_)) { size += w.size * 10; if (text.empty()) text = w.text; }
        if (size) add(-size * share / 100, it + " is held back by " + text);
        for (int o = 0; o < n; ++o) if (o != d.about && s.foes.has(o) && !last_.side[o].beaten && !last_.side[him].foes.has(o)) { add(-200, it + " has its own war, with " + us(o)); break; }
    };
    auto apart = [&] {                                          // on principle, as long as nobody lays a hand on it
        for (size_t q = 0; q < crises_.size(); ++q) if (data->questions[q].target == me && crises_[q].stage >= Talks && crises_[q].stage < Settled) return;
        if (!s.foes) for (auto& g : data->grounds) if (g.power == me && g.about == me && holds(g.needs, last_)) add(-10 * g.size, g.text);
    };
    auto tied = [&](int o, int size) {                          // it is bound to that one
        if (o >= 0 && (bound(me, o) || pledged(me, o, him) >= kAlly)) add(-size, it + " has signed treaties with " + us(o));
    };
    switch (d.kind) {
    case Deal::AskWord: case Deal::Alliance: {
        const bool both = d.kind == Deal::Alliance;
        const int foe = d.about >= 0 ? d.about : dreads(me) == him ? dreads(me, 1) : dreads(me) >= 0 ? dreads(me) : dreads(him) == me ? dreads(him, 1) : dreads(him);
        const int reach = stake(me, data->on(him));
        add(reach, reach >= 250 ? (him == player ? "our land" : "the land of " + the(him)) + " protects its own border" : "the fate of " + us(him) + " matters to it");
        add(self.abroad > 20 ? 0 : self.abroad * 10, it + " is readier than most to fight for others");
        add(-15 * std::max(0, 10 - self.abroad), it + " keeps out of other people's quarrels"), apart();
        like(33);
        if (foe >= 0) {
            add(std::min(both ? 300 : 420, alarm_[me][foe] * (both ? 80 : 120) / 100), it + (alarm_[me][foe] >= 250 ? " no longer trusts " + us(foe) : " is wary of " + us(foe)));
            const int strong = fear(me, foe, bit(him));
            add(-std::max(0, strong), its + " generals think " + us(foe) + " too strong, even with " + us(him) + " at its side");
            if (both) {
                add(std::min(300, int(alarm_[me][foe])) * int(std::min<int64_t>(100, int64_t(100) * seen(me, him) / std::max(1, seen(me, foe)))) / 125, (him == player ? "our" : the(him) + "'s") + std::string(" army would be a real help against ") + us(foe));
                if (alarm_[him][foe] < 120 && pledged(him, me, foe) < kAlly && !last_.side[him].foes.has(foe)) add(-150, it + " does not believe that " + we(him) + " would fight " + us(foe));
            }
            tied(foe, 400);
            for (auto& c : crises_) if (c.claimant == foe && c.stage >= Talks && c.stage < Settled && data->questions[size_t(&c - crises_.data())].target == him) { add(100, us(foe) + (foe == player ? " are threatening " : " is threatening ") + us(him) + " now"); break; }
        } else add(-150, it + " has nobody to fear");
        // One army for all who have its word; and it has to get there.
        int words_ = 0;
        for (auto& p : pledges(me)) words_ += p.to != him && p.size >= kAlly;
        add(-50 * words_, it + " has given its word to " + (words_ == 1 ? "one country" : std::to_string(words_) + " countries") + " already, and has only one army");
        if (reach < 100 && !last_.near[me].has(him) && !(foe >= 0 && last_.near[foe].has(me))) add(-200, its + " army could not get there");
        if (foe >= 0 && s.foes.has(foe) && !last_.side[him].foes.has(foe)) add(-200, its + " army is needed in the war it already has");
        for (int o = 0; o < n; ++o) if (o != foe && o != me && alarm_[him][o] >= 250 && alarm_[me][o] < 100 && !last_.side[o].beaten) { add(-100, it + " would be drawn into a quarrel with " + us(o)); break; }
        if (dread_[me] > 0) add(-dread_[me] / 4, it + " dreads a general war");
        worry(100);
        add(trusts(me, him), doubt);
        usual(both ? -400 : -420, both ? "an alliance would drag it into other people's quarrels" : "a guarantee commits its army");
        break;
    }
    case Deal::Pact: {
        if (last_.near[me].has(him) || (dreads(me) >= 0 && last_.near[dreads(me)].has(him))) usual(100, "such a pact costs it little");
        else add(-60, "the two countries are far apart, and it sees no use in such a pact");
        if (alarm_[me][him] >= kWary) add(std::min<int>(300, alarm_[me][him]) * (trusts(me, him) <= -100 ? 30 : 80) / 100, it + " would feel safer");
        if (const int o = dreads(me); o >= 0 && o != him && alarm_[me][o] >= 150) add(100, it + (last_.side[me].foes.has(o) ? " has its hands full with " : " fears nobody more than ") + us(o));      // Moscow had its hands full with Germany in February 1940, and was at peace with it
        // Whoever has just torn up a treaty that bears its signature, has taken land from it, or has moved his troops up to its border by way of a neighbour, is not the one whose signature it asks for: for two years; and for half a
        // year if it is weak and has nobody's word, as Belgium turned to neutrality, and not to Paris, in the autumn of 1936. Ours.
        for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.claimant == him && c.stage >= Marched && c.stage != Dropped && c.moved >= 0) {
            const Question& k = data->questions[q];
            const bool signed_ = k.word[me] > 0 && (k.target < 0 || k.signs), robbed = k.target == me, nearer = k.target >= 0 && k.target != me && last_.near[me].has(k.target) && c.deed >= 1;
            if (!signed_ && !robbed && !nearer) continue;
            bool word = false;
            for (int o = 0; o < n; ++o) word |= o != me && o != him && !last_.side[o].beaten && pledged(me, o, him) >= kAlly;
            if (last_.day - c.moved >= (last_.side[me].day30 * 3 < last_.side[him].day30 && !word ? 180 : 720)) continue;
            add(-500, robbed ? it + " has not forgotten what " + we(him) + " took from it" : signed_ ? we(him) + " tore up a treaty that bears its signature" : "the troops of " + us(him) + " have only just moved up to its border");
            break;
        }
        like(25);
        for (size_t q = 0; q < crises_.size(); ++q) if (const auto& k = data->questions[q]; !data->attack(int(q)) && k.claimant == me && k.target == him && crises_[q].stage != Settled && crises_[q].stage != Taken) { add(-500, it + " wants something from " + us(him) + " and will not tie its own hands"); break; }
        for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.claimant == him && c.stage >= Talks && c.stage < Settled) {
            const int t = data->questions[q].target;
            if (t == me) { add(-400, "nobody signs while " + we(him) + (him == player ? " are" : " is") + " making demands on it"); break; }
            if (t >= 0 && pledged(me, t, him) >= kAlly) { add(-300, it + " would be abandoning " + us(t)); break; }
        }
        for (int o = 0; o < n; ++o) if (last_.side[him].foes.has(o) && !last_.side[o].beaten && pledged(me, o, him) >= kAlly) { add(-300, it + " would be abandoning " + us(o)); break; }
        add(trusts(me, him) / 2, doubt);
        break;
    }
    case Deal::Passage: {
        const bool war = d.about >= 0 && last_.side[him].foes.has(d.about);
        usual(-400, "no country likes foreign soldiers on its soil");
        like(33);
        if (pledged(me, him, -1) >= kAlly && pledged(him, me, -1) >= kAlly) add(250, "the two are allies");
        if (d.about >= 0) add(alarm_[me][d.about] * 6 / 10, it + " no longer trusts " + us(d.about)), tied(d.about, 300);
        if (alarm_[me][him] >= 60) add(-2 * alarm_[me][him], it + " fears that " + we(him) + " would never leave");
        if (war) add(-200 - std::max(0, fear(me, d.about, bit(him))), "it would be at war with " + us(d.about) + " within the week");
        add(trusts(me, him), doubt);
        break;
    }
    case Deal::Join: {
        const int foe = d.about;
        // Its word, if the one who asks was attacked: the sum is the one by which it would have gone to war by itself, and being asked to its face counts.
        Crisis c;
        c.claimant = int8_t(foe), c.opened = 0;
        int over = -1;                                          // what they fight about
        for (size_t q = 0; q < crises_.size(); ++q) if (crises_[q].claimant == foe && data->questions[q].target == him && crises_[q].stage >= Talks && crises_[q].stage < Settled) { over = int(q); break; }
        if (over < 0) over = data->on(him);
        const uint8_t none[kPowers] = {};
        // Attacked is whoever was gone for, or has the enemy on his land; not he who took up arms himself for a third.
        bool attacked = last_.side[him].land > 0;
        for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& k = crises_[q]; k.stage == Fighting) attacked = k.claimant == him && data->questions[q].target == foe ? false : attacked || (k.claimant == foe && data->questions[q].target == him);
        const int word = pledged(me, him, foe);
        if (attacked && (word >= kAlly || stake(me, over) > 0)) {
            const Sum f = sum(me, over, c, 2, none, true);
            add(f.stake, "the fate of " + us(him) + " matters to it");
            add(f.word, it + " has given " + us(him) + " its word");
            add(f.alarm, it + " no longer trusts " + the(foe)), add(f.will, "it is determined to fight");
            add(f.company + f.deed - (kWar - 60), "war is a grave step, and its people know it");
            add(-f.fear, its + " generals think " + the(foe) + " too strong"), add(-f.trouble, it + " is held back at home or by another war");
        } else {                                                // nobody's land is defended: what is there in it for it?
            bool wants = false;
            for (auto& g : data->grounds) wants |= g.wants && g.power == me && g.about == foe && holds(g.needs, last_);
            for (size_t q : data->asked) wants |= data->questions[q].claimant == me && data->questions[q].target == foe && crises_[q].stage != Settled && crises_[q].stage != Taken;
            if (wants) add(200, it + " wants something from " + the(foe));
            add(alarm_[me][foe] * 6 / 10, it + " no longer trusts " + the(foe)), like(50);
            add(std::min(300, last_.side[foe].lost * 4 / 10 + (last_.side[foe].capital ? 0 : 100)), the(foe) + " is losing already");
            add(-std::max(0, fear(me, foe, bit(him))), its + " generals think " + the(foe) + " too strong"), tied(foe, 400);
            if (dread_[me] > 0) add(-dread_[me] / 3, it + " dreads a general war");
            add(-10 * std::max(0, 20 - self.abroad), it + " keeps out of other people's quarrels"), apart();
            add(trusts(me, him) / 2, doubt), worry(100), usual(wants ? -500 : -700, wants ? "nobody has attacked it" : "nobody has attacked it, and it wants nothing from " + the(foe));
        }
        break;
    }
    case Deal::Peace: {                                         // both go back behind their borders
        const bool defends = s.land > 0;
        if (defends) add(-std::max(0, endures(me, him).firm() - kFight) / 2, it + " is determined to go on fighting for its land"), add(std::min(400, 100 + int(s.land)), it + " would get its land back");
        else add(-will_[me] / 4, "there is no enemy on its soil");
        add(worn(me) * (defends ? 8 : 4) / 10, plight(me, him).substr(0, plight(me, him).find(';')));
        add(-worn(him) * 3 / 2, it + " is winning and sees no reason to stop");
        if (atWar_[me] >= 0 && last_.day - atWar_[me] < 90) add(-3 * (90 - (last_.day - atWar_[me])), "the war has only just begun");
        if (last_.side[him].land > 0) add(-std::min<int>(400, last_.side[him].land), it + " holds land of " + (him == player ? "ours" : "the other side") + " and would have to give it back");
        for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.claimant == me && c.stage == Fighting && data->questions[q].target == him && !data->attack(int(q))) { add(-data->questions[q].want * 10, it + " has not got what it went to war for"); break; }
        add(-alarm_[me][him] / 3 + trusts(me, him) / 2, it + " does not trust " + (him == player ? "our" : the(him) + "'s") + " signature");
        // An ally who has been asked in the same days is not left alone.
        auto too = [&](int o) { return std::any_of(talks_.begin(), talks_.end(), [&](auto& t) { return t.deal.kind == Deal::Peace && t.deal.by == him && t.deal.to == o && t.said != 2 && last_.day - t.day <= kAnswer; }); };
        for (int o = 0; o < n; ++o) if (o != him && !last_.side[o].beaten && last_.side[him].foes.has(o) && pledged(me, o, him) >= kAlly && !too(o)) { add(-250, "it would leave " + us(o) + " to fight alone"); break; }
        for (int o = 0; o < n; ++o) if (o != him && !last_.side[o].beaten && s.foes.has(o) && last_.side[o].day30 * 2 > s.day30) { add(120, it + " is fighting " + us(o) + " as well"); break; }
        if (atWar_[me] >= 0) add(std::min(200, (last_.day - atWar_[me]) / 30 * 25), "the war has lasted long enough to make peace welcome");
        usual(-50, "nobody likes to be the first to ask for peace");
        break;
    }
    default: break;
    }
    for (auto& f : favours_) if (f.of == him && (f.to == me || f.to < 0)) add(f.size * 10, we(him) + (him == player ? " have " : " has ") + f.text);          // what whoever asks has done for it before: paths.cpp
    for (auto& t : a.terms) a.sum += t.weight;
    if (!quiet) a.sum += spread(me, 60 + d.kind, him * 64 + d.about + 1, 40);
    a.sure = std::abs(a.sum) >= 120 ? Report::Certain : std::abs(a.sum) >= 60 ? Report::Likely : Report::Guess;
    std::stable_sort(a.terms.begin(), a.terms.end(), [](auto& x, auto& y) { return x.common != y.common ? y.common : std::abs(x.weight) > std::abs(y.weight); });
    return a;
}

// The same scales from the other end: what speaks for it in the eyes of the one who asks.
std::vector<Cause> States::reasons(const Deal& d) const {
    Deal other = d;
    std::swap(other.by, other.to);
    if (d.kind == Deal::AskWord || d.kind == Deal::Vouch) other.kind = Deal::Alliance, other.about = d.about;
    std::vector<Cause> l;
    if (d.kind == Deal::Join) { l.push_back({100, The(d.by) + " is at war with " + the(d.about)}); return l; }
    if (d.kind == Deal::Passage) { l.push_back({100, d.about >= 0 ? "It wants to send troops against " + the(d.about) : "Its troops want to cross our country"}); return l; }
    for (auto& t : weigh(other, true).terms) if (t.weight > 0) l.push_back(t);
    return l;
}

std::string States::asked(const Deal& d) const {
    for (auto& t : talks_) if (t.deal == d) {
        if (!t.said) return "Our proposal is with them. We expect an answer by " + calendar::words(t.due) + ".";
        if (t.said == 2 && last_.day - t.day < kOnce && weigh(d, true).sum < t.sum + 80) return "It said no on " + calendar::words(t.due) + ", and nothing has happened since to change its mind.";
    }
    return "";
}

// Asked, or done. What is done takes hold at once; what follows from it on the map comes with the next morning.
bool States::propose(const Deal& d) {
    const auto l = deals(d.by, d.to);
    if (std::find(l.begin(), l.end(), d) == l.end() || !asked(d).empty()) return false;
    if (d.kind == Deal::Vouch || d.kind >= Deal::Leave) { sign(d); return true; }
    put(d);
    return true;
}
void States::put(const Deal& d) {
    std::erase_if(talks_, [&](auto& t) { return t.deal == d && t.said; });
    talks_.push_back({d, ++talked_, last_.day, last_.day + (d.to == player ? kLies : kAnswer), 0, 0});
    talks_.back().sum = weigh(d, true).sum;
    if (d.to != player) act(What::Word, d.by, d.to, -1, -1, does(d.by, " " + asks(d)));
}
bool States::reply(int id, bool yes) {
    for (auto& t : talks_) if (t.id == id && !t.said && t.deal.to == player) return close(t, yes), true;
    return false;
}
void States::close(Talk& t, bool yes) {
    const Deal d = t.deal;                                      // a copy: what follows may lengthen the list
    const Answered a = weigh(d, true);
    t.said = yes ? 1 : 2, t.due = last_.day;
    std::string why;
    for (auto& c : a.terms) if ((c.weight > 0) == yes && std::abs(c.weight) >= 20) { why = ". " + c.text; break; }
    if (d.to == player) why.clear();
    act(What::Word, d.to, d.by, -1, -1, does(d.to, yes ? " agrees to " : " says no to ") + titleOf(d) + why);
    if (yes) { sign(d); return; }
    // What was promised in earnest and is not kept when it is called upon is broken.
    if (d.kind == Deal::Join && pledged(d.to, d.by, d.about) >= kAlly) backed_[d.to] = last_.day, released_[d.to] |= bit(d.by), word_[d.to][d.by] = 0;
    // Would it do with less?
    if (d.kind == Deal::Alliance) for (Deal less : deals(d.to, d.by)) if (less.kind == Deal::Pact && asked(less).empty() && weigh({Deal::Pact, d.by, d.to}, true).sum >= 60) { propose(less); break; }
}
void States::sign(const Deal& d) {
    const int by = d.by, to = d.to, n = int(data->powers.size());
    auto alarm = [&](int who, int of, int size) { if (who >= 0 && who != of) alarm_[who][of] = int16_t(std::clamp(alarm_[who][of] + size, 0, 800)); };
    auto word = [&](int who, int whom, int against) { if (who < 0 || whom < 0) return; word_[who][whom] = std::max<int16_t>(word_[who][whom], 20), wordAgainst_[who][whom] = int8_t(against), released_[who] &= ~bit(whom); };
    auto against = [&](int o) { return o >= 0 ? " against " + us(o) : std::string(); };
    auto both = [&](const char* rest) { const int a = to == player ? to : by; return upper(we(a)) + " and " + the(a == by ? to : by) + rest; };      // "We and Poland"
    switch (d.kind) {
    case Deal::Vouch:
        word(by, to, d.about), alarm(d.about, by, 20), alarm(to, by, -20);
        act(What::Vouch, by, to, -1, -1, does(by, " guarantees ") + us(to) + against(d.about));
        break;
    case Deal::AskWord: word(to, by, d.about), alarm(d.about, to, 20), alarm(d.about, by, 20), alarm(by, to, -20); act(What::Vouch, to, by, -1, -1, does(to, " guarantees ") + us(by) + against(d.about)); break;
    case Deal::Alliance:
        word(by, to, -1), word(to, by, -1), alarm(by, to, -40), alarm(to, by, -40), treaties_.push_back({3, d.by, d.to, last_.day});
        for (int o = 0; o < n; ++o) if (o != by && o != to && (alarm_[by][o] >= 150 || alarm_[to][o] >= 150)) alarm(o, by, 30), alarm(o, to, 30);        // whom it is meant against understands it
        act(What::Side, by, to, -1, -1, both(" sign an alliance"));
        break;
    case Deal::Pact: treaties_.push_back({0, d.by, d.to, last_.day}), alarm(by, to, -30), alarm(to, by, -30); act(What::Word, by, to, -1, -1, both(" sign a pact of non-aggression")); break;
    case Deal::Passage:
        treaties_.push_back({1, d.to, d.by, last_.day}), act(What::Pass, to, by, -1, -1, does(to, " lets ") + (by == player ? "our troops" : "the troops of " + the(by)) + " pass");
        if (d.about >= 0) { alarm(d.about, to, 100); if (last_.side[by].foes.has(d.about)) war(d.about, to, -1, The(d.about) + " declares war on " + us(to) + " for letting " + (by == player ? "our troops" : "the troops of " + the(by)) + " pass"); }
        break;
    case Deal::Join: war(to, d.about, -1, The(to) + " declares war on " + us(d.about) + (by == player ? ", at our side" : ", at the side of " + the(by))); break;
    case Deal::Peace: {
        for (int p : {by, to}) for (int o = 0; o < n; ++o) if (const int enemy = p == by ? to : by; o != p && o != enemy && !last_.side[o].beaten && last_.side[o].foes.has(enemy) && pledged(p, o, enemy) >= kAlly) {      // it leaves an ally to fight alone
            backed_[p] = last_.day, released_[p] |= bit(o), word_[p][o] = 0, alarm(o, p, 80);
            act(What::Refuse, p, o, -1, -1, does(p, " makes peace on its own") + ", and " + (o == player ? "we fight on" : the(o) + " fights on"));
        }
        last_.side[by].foes &= ~bit(to), last_.side[to].foes &= ~bit(by), treaties_.push_back({4, d.by, d.to, last_.day});
        act(What::Peace, by, to, -1, -1, both(" make peace. Both armies go back behind the old border"));
        for (size_t q = 0; q < crises_.size(); ++q) if (Crisis& c = crises_[q]; c.stage == Fighting && ((c.claimant == by && data->questions[q].target == to) || (c.claimant == to && data->questions[q].target == by))) c.stage = Dropped, c.moved = last_.day, c.from = last_.day + 365;
        break;
    }
    case Deal::Leave: {
        Crisis& c = crises_[size_t(d.question)];
        c.limit = 2, c.floor = 0, c.rise = 0, c.table = c.table == 1 ? 2 : c.table, c.brief = 2, c.stand[by] = std::min<uint8_t>(c.stand[by], Protests), c.news = 0;
        if (d.about >= 0) {
            auto& leans = data->powers[size_t(d.about)].leans;
            if (std::find(leans.begin(), leans.end(), by) != leans.end() || vouched(by, d.question, to)) c.pressed = 1;
            alarm(d.about, by, 60);
            if (vouched(by, d.question, to)) letDown(by, d.question);
        }
        act(What::Word, by, to, d.question, -1, (by == player ? "We declare that we will not intervene over " : The(by) + " declares that it will not intervene over ") + low(data->questions[size_t(d.question)].title));
        break;
    }
    case Deal::Warn: warnings_.push_back({d.by, d.to, d.about, 0, last_.day, -1}), alarm(to, by, 10), alarm(d.about, by, -20); if (d.question >= 0) crises_[size_t(d.question)].news = 0, crises_[size_t(d.question)].limit = 0;
        act(What::Word, by, to, d.question, -1, does(by, " warns ") + us(to) + ": an attack on " + us(d.about) + " means war with " + (by == player ? "us" : "it") + " as well"); break;
    case Deal::Renounce: renounce(by, to); break;
    case Deal::Terms: std::erase_if(pleas_, [&](auto& x) { return x.by == by; }), pleas_.push_back({last_.day, int8_t(by), int8_t(to), uint8_t(d.question), 2}); break;        // carried out with the next morning, as if his government had asked: ends()
    default: break;
    }
}
// Openly, and everybody who was promised something draws his conclusion.
void States::renounce(int by, int to) {
    const bool word = pledged(by, to, -1) >= kLoose;
    for (auto& p : pledges(by)) if (p.to != to && p.size >= kLoose) alarm_[p.to][by] = int16_t(std::min(800, alarm_[p.to][by] + 50));
    alarm_[to][by] = int16_t(std::min(800, alarm_[to][by] + (word ? 100 : 60)));
    word_[by][to] = 0, released_[by] |= bit(to);
    if (word) backed_[by] = last_.day;
    if (word_[to][by] > 0) word_[to][by] = 0, released_[to] |= bit(by);           // nobody stays bound to somebody who has gone
    bool passage = false;
    std::erase_if(treaties_, [&](auto& t) { const bool ours = (t.a == by && t.b == to) || (t.a == to && t.b == by); passage |= ours && t.kind == 1; return ours; });
    treaties_.push_back({2, int8_t(by), int8_t(to), last_.day});
    if (passage) act(What::Shut, by, to, -1, -1, (to == player ? "We and " + the(by) : upper(we(by)) + " and " + the(to)) + " close " + (by == player || to == player ? "our" : "their") + " borders to each other's troops");
    act(What::Refuse, by, to, -1, -1, does(by, word ? " withdraws its guarantee from " : " tears up its pact with ") + us(to));
}
void States::hush(int a, int b) {
    if (std::none_of(treaties_.begin(), treaties_.end(), [&](auto& t) { return t.kind != 2 && ((t.a == a && t.b == b) || (t.a == b && t.b == a)); })) return;
    bool passage = false;
    std::erase_if(treaties_, [&](auto& t) { const bool ours = (t.a == a && t.b == b) || (t.a == b && t.b == a); passage |= ours && t.kind == 1; return ours; });
    treaties_.push_back({2, int8_t(a), int8_t(b), last_.day}), word_[a][b] = word_[b][a] = 0, released_[a] |= bit(b), released_[b] |= bit(a);
    if (passage) act(What::Shut, a, b, -1, -1, (b == player ? "We and " + the(a) : upper(we(a)) + " and " + the(b)) + " close " + (a == player || b == player ? "our" : "their") + " borders to each other's troops");
}

// What a government led by the computer would ask of another, or do of itself: once a week, the one thing it wants most and that has a chance. It weighs its own side on the same scales as
// the other's, and asks nobody who would only say no. What it wants, what it would give and what it expects to hear are the three numbers a supreme command would ask for.
States::Mind States::mind(const Deal& d) const {
    Mind m;
    Deal other = d;
    std::swap(other.by, other.to);
    const int p = d.by, o = d.to;
    switch (d.kind) {
    case Deal::Alliance: case Deal::Pact: case Deal::Peace: m.wants = weigh(other, false).sum; break;
    case Deal::AskWord: m.wants = d.about < 0 || bound(p, d.about) ? -1000 : alarm_[p][d.about] * int(std::min<int64_t>(100, int64_t(100) * seen(p, o) / std::max(1, seen(p, d.about)))) / 100 - 80; break;
    case Deal::Vouch: other.kind = Deal::AskWord, m.wants = d.about < 0 || stake(p, data->on(o)) < 150 ? -1000 : weigh(other, false).sum - 60; break;       // it says so unasked only if it is sure of itself
    case Deal::Join: m.wants = last_.side[p].day30 * 2 >= last_.side[d.about].day30 || pledged(o, p, d.about) >= kAlly ? 200 : -1000; break;
    case Deal::Warn: {                                          // it means it: it would go to war over it, as things stand
        Crisis c = crises_[size_t(d.question)];
        const uint8_t none[kPowers] = {};
        m.wants = (vouched(p, d.question, o) || stake(p, d.question) >= 150) && (last_.side[o].level >= Level::Partial || c.called) ? sum(p, d.question, c, 2, none, false).firm() - kWar - 50 : -1000;
        break;
    }
    default: m.wants = -1000;
    }
    m.hopes = d.kind == Deal::Vouch || d.kind >= Deal::Leave ? 400 : weigh(d, true).sum;
    return m;
}
void States::minds() {
    const int n = int(data->powers.size());
    for (int p = 0; p < n; ++p) if (p != player && !data->far(p) && (last_.day + p) % 7 == 0 && !last_.side[p].beaten && last_.side[p].day30 > 0) {         // what those beyond the chart come to is in data/world/states/acts.tsv
        if (std::any_of(talks_.begin(), talks_.end(), [&](auto& t) { return t.deal.by == p && (!t.said || last_.day - t.day < 28); })) continue;      // one thing a month
        const int d = dreads(p);
        const bool worried = d >= 0 && alarm_[p][d] >= 150, war = atWar_[p] >= 0;
        Deal best;
        int top = 0;
        for (int o = 0; o < n; ++o) if (o != p && !last_.side[o].beaten && last_.side[o].day30 > 0 && !data->far(o)) {
            const bool foe = last_.side[p].foes.has(o);
            // Only with whom it has to do: its neighbours, whoever it matters to, and whom it fights. A country in peace that fears nobody asks nobody.
            if (!foe && !worried && !war && alarm_[p][o] < kWary) continue;
            if (!foe && !last_.near[p].has(o) && stake(p, data->on(o)) <= 0 && stake(o, data->on(p)) <= 0 && (d < 0 || !last_.near[d].has(o))) continue;
            for (const Deal& x : deals(p, o)) {
                if (x.kind == Deal::Renounce || x.kind == Deal::Leave || x.kind == Deal::Passage || (x.kind == Deal::Pact && (alarm_[p][o] < 150 || (!data->powers[size_t(p)].leans.empty() && data->powers[size_t(p)].leans[0] == o))) || (!worried && (x.kind == Deal::Alliance || x.kind == Deal::AskWord))) continue;
                // Whom this war concerns anyway decides about it in its first days by himself, and the player has the paper of his own government before him.
                if (x.kind == Deal::Join && std::any_of(crises_.begin(), crises_.end(), [&](const Crisis& c) { const int q = int(&c - crises_.data()); return c.stage == Fighting && last_.day - c.moved < 10 && c.claimant == x.about && (stake(o, q) > 0 || vouched(o, q, x.about)); })) continue;
                const Mind m = mind(x);
                if (std::any_of(talks_.begin(), talks_.end(), [&](auto& t) { return t.deal == x && t.said >= 2 && last_.day - t.day < 365 && m.hopes < t.sum + 150; })) continue;        // it has heard no, or nothing: not again this year, unless the world has changed
                if (m.wants < 60 || m.hopes < (o == player ? -150 : -40) || !asked(x).empty()) continue;
                if (const int s = std::min(m.wants, m.hopes + 100); s > top) top = s, best = x;
            }
        }
        if (top > 0) propose(best);
    }
}

// Once a day.
void States::dealing() {
    if (!mute) minds();
    if (!dealt()) return;
    const int today = last_.day, n = int(data->powers.size());
    // War, or the end of one of them, ends what was signed; who attacks a pact is known for it.
    for (auto& t : std::vector<Treaty>(treaties_)) if (t.kind != 2 && !(t.kind == 4 && today - t.day <= 3)) {        // a peace takes a day to be carried out
        const bool war = last_.side[t.a].foes.has(t.b), gone = last_.side[t.a].beaten || last_.side[t.b].beaten;
        if (!war && !gone) continue;
        if (war && (t.kind == 0 || t.kind == 3)) for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.stage == Fighting && c.moved >= today - 2) for (auto [who, whom] : {std::pair{t.a, t.b}, {t.b, t.a}}) if (c.claimant == who && data->questions[q].target == whom) {
            ++broken_[who];
            for (int p = 0; p < n; ++p) if (p != who) alarm_[p][who] = int16_t(std::min(800, alarm_[p][who] + 60));
            act(What::Word, who, whom, -1, -1, does(who, " has attacked ") + us(whom) + (t.kind == 3 ? who == player ? ", our own ally" : ", its own ally" : who == player ? " in breach of the pact we had signed" : " in breach of the pact it had signed"));
        }
        hush(t.a, t.b);
    }
    // Whose ally attacks another ally of his cannot stand with both: he stays with the one who was attacked.
    for (auto& t : std::vector<Treaty>(treaties_)) if (t.kind == 3) for (auto [p, o] : {std::pair{t.a, t.b}, {t.b, t.a}}) for (int x = 0; x < n; ++x) if (x != p && last_.side[o].foes.has(x) && !last_.side[x].beaten && pledged(p, x, o) >= kAlly) {
        bool attacks = false;
        for (size_t q = 0; q < crises_.size(); ++q) attacks |= crises_[q].claimant == o && data->questions[q].target == x && crises_[q].stage == Fighting;
        if (attacks || !last_.side[p].foes.has(x)) { act(What::Word, p, o, -1, -1, does(p, " is no longer ") + (o == player ? "our ally" : "an ally of " + the(o)) + (p == player ? ": we are" : ": it is") + " at war with " + us(x)), hush(p, o); break; }
    }
    // Whoever has our word is attacked: his is the decision, and he hears how long he has.
    if (player >= 0) for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.stage == Fighting && c.moved == today - 1) if (const int t = data->questions[q].target, by = c.claimant; t >= 0 && t != player && by != player && word_[player][t] >= kAlly && pledged(player, t, by) >= kAlly && !last_.side[player].foes.has(by))
        act(What::Word, by, player, -1, -1, The(t) + " has been attacked, and we have promised to defend it. If we are not at war with " + the(by) + " within ten days, our word is broken");
    // Warnings are followed, or not.
    for (Warning& w : warnings_) if (!w.over) {
        if (last_.side[w.by].beaten || last_.side[w.to].beaten || last_.side[w.about].beaten) { w.over = 3; continue; }
        if (last_.side[w.by].foes.has(w.to)) { w.over = 1; continue; }
        const bool war = last_.side[w.to].foes.has(w.about);
        if (war && w.due < 0) w.due = today + kLies;
        if (!war) { w.due = -1; if (today - w.day > 365) w.over = 3; continue; }
        if (today < w.due) continue;
        w.over = 2, ++hollow_[w.by];
        for (int p = 0; p < n; ++p) if (p != w.by && pledged(w.by, p, -1) >= kLoose) alarm_[p][w.by] = int16_t(std::min(800, alarm_[p][w.by] + 20));
        act(What::Refuse, w.by, w.about, -1, -1, does(w.by, " had warned ") + us(w.to) + (w.by == player ? " and do nothing" : " and does nothing"));
    }
    std::erase_if(warnings_, [&](auto& w) { return w.over && today - w.day > 400; });
    // Answers.
    for (size_t i = 0; i < talks_.size(); ++i) if (!talks_[i].said) {
        const Deal d = talks_[i].deal;
        const auto l = deals(d.by, d.to);
        if (std::find(l.begin(), l.end(), d) == l.end()) {      // what it was about is over
            talks_[i].said = 3, talks_[i].due = today;
            if (d.by == player || d.to == player) act(What::Word, d.to, d.by, -1, -1, "Overtaken by events: " + titleOf(d));
            continue;
        }
        if (today < talks_[i].due) continue;
        if (d.to == player) { talks_[i].said = 2, talks_[i].due = today, act(What::Word, d.to, d.by, -1, -1, "We have not answered " + the(d.by) + " about " + titleOf(d)); continue; }
        close(talks_[i], weigh(d, false).yes());
    }
    std::erase_if(talks_, [&](auto& t) { return t.said && today - t.day > 365; });
}

// Read out of a file: every number names something that is there.
bool States::soundDealings() const {
    const int n = data ? int(data->powers.size()) : 0;
    auto power = [&](int p) { return p >= 0 && p < n; };
    for (auto& t : talks_) if (!power(t.deal.by) || !power(t.deal.to) || t.deal.by == t.deal.to || t.deal.about < -1 || t.deal.about >= n || t.deal.question < -1 || t.deal.question >= int(std::max(crises_.size(), data->endings.size())) || t.deal.kind >= Deal::kKinds || t.said > 3 || ((t.deal.kind == Deal::Join || t.deal.kind == Deal::Warn) && t.deal.about < 0) || (t.deal.kind == Deal::Leave && t.deal.question < 0)) return false;
    for (auto& t : treaties_) if (!power(t.a) || !power(t.b) || t.a == t.b || t.kind > 4) return false;
    for (auto& w : warnings_) if (!power(w.by) || !power(w.to) || !power(w.about) || w.over > 3) return false;
    return true;
}

// ---- In words ----------------------------------------------------------------------------------------------------------------------------------
std::string States::asks(const Deal& d) const {
    const std::string whom = us(d.to), o = d.about >= 0 ? us(d.about) : "anybody";
    switch (d.kind) {
    case Deal::AskWord: return o == "anybody" ? "asks " + whom + " for a guarantee" : "asks " + whom + " for a guarantee against " + o;
    case Deal::Alliance: return "offers " + whom + " an alliance";
    case Deal::Pact: return "offers " + whom + " a pact of non-aggression";
    case Deal::Passage: return "asks " + whom + " to let its troops pass";
    case Deal::Join: return "asks " + whom + " to go to war with " + o;
    case Deal::Peace: return "offers " + whom + " peace with the old borders";
    default: return "";
    }
}
std::string States::titleOf(const Deal& d) const {
    const std::string q = d.question >= 0 ? low(data->questions[size_t(d.question)].title) : "", o = d.about >= 0 ? us(d.about) : "anybody";
    switch (d.kind) {
    case Deal::Vouch: return d.about >= 0 ? "a guarantee against " + o : std::string("a guarantee");
    case Deal::AskWord: return "a guarantee for " + us(d.by) + (d.about >= 0 ? " against " + o : std::string());
    case Deal::Alliance: return "an alliance";
    case Deal::Pact: return "a pact of non-aggression";
    case Deal::Passage: return "passage for " + (d.by == player ? std::string("our troops") : "the troops of " + the(d.by));
    case Deal::Join: return "war with " + o;
    case Deal::Peace: return "peace with the old borders";
    case Deal::Leave: return "staying out over " + q;
    case Deal::Warn: return "a warning over " + o;
    case Deal::Renounce: return "the end of our treaties";
    case Deal::Terms: return "terms";
    default: return "";
    }
}
std::string States::costOf(const Deal& d) const {
    const bool mine = d.by == player;
    const std::string him = the(mine ? d.to : d.by), Him = The(mine ? d.to : d.by), o = d.about >= 0 ? the(d.about) : "";
    std::vector<std::string> others;
    for (auto& p : pledges(player)) if (p.size >= kLoose && p.to != (mine ? d.to : d.by)) others.push_back(the(p.to));
    std::string all;
    for (size_t i = 0; i < others.size() && i < 4; ++i) all += (!i ? "" : i + 1 == std::min<size_t>(4, others.size()) ? " and " : ", ") + (i == 3 && others.size() > 4 ? "others" : others[i]);
    switch (d.kind) {
    case Deal::Vouch: return "If " + (o.empty() ? "anybody" : o) + " attacks " + him + ", we go to war or our word is broken." + (o.empty() ? "" : " " + The(d.about) + " will trust us less.");
    case Deal::AskWord: return mine ? Him + " would be bound, and we would not." + (o.empty() ? "" : " " + The(d.about) + " will trust both of us less.") : "If " + o + " attacks " + him + ", we go to war or our word is broken.";
    case Deal::Alliance: return "An attack on one of us is an attack on both. Everyone who fears us or " + him + " will arm faster.";
    case Deal::Pact: return "Whoever breaks it is trusted by nobody. We could still help others against " + him + ", but it would trust us less for that.";
    case Deal::Passage: return mine ? (d.about >= 0 && last_.side[player].foes.has(d.about) ? The(d.about) + " would declare war on " + him + " for it." : "Our troops could cross its land and stand there.") : "Its troops could cross our land and stand there." + std::string(d.about >= 0 && last_.side[d.by].foes.has(d.about) ? " " + The(d.about) + " would declare war on us for it." : "");
    case Deal::Join: return mine ? "It costs us nothing. If it has promised to help us and says no, it breaks its word." : "We would be at war with " + o + " from the next day.";
    case Deal::Peace: {
        std::string left;
        for (int x = 0; x < int(data->powers.size()); ++x) if (x != player && !last_.side[x].beaten && last_.side[x].foes.has(mine ? d.to : d.by) && pledged(player, x, mine ? d.to : d.by) >= kAlly) left += (left.empty() ? "" : ", ") + the(x);
        return "The fighting stops, and both sides give back the land they hold." + (left.empty() ? "" : " We would leave " + left + " to fight alone. Our word would be broken, and nobody would rely on it for half a year.");
    }
    case Deal::Leave: return (vouched(player, d.question, d.to) ? "We would break our word to " + o + ", and nobody would rely on it for half a year. " : "") + upper(o) + " would know that it cannot count on us, and might give way.";
    case Deal::Warn: return (last_.side[player].level >= Level::Partial ? std::string("Our reservists are under arms, so it will take us seriously. ") : "Until we call up reservists, it will hear only words. ") + "If " + him + " still attacks " + o + ", we have ten days to declare war. If we do not, our next warning will count for less" + (hollow_[player] ? ", as this one already does" : "") + ".";
    case Deal::Terms: {
        using E = Data::Ending;
        const E e = ending(d.by, d.to);
        if (tables && e.kind != E::Arms) return "We sit down with " + him + (e.kind == E::Title ? ". It is about " + low(data->questions[size_t(std::max(0, e.question))].title) + "." : ", and an armistice is what can be had while others fight on.") + " Until something is signed the war goes on.";
        return "The war is over for us. " + (e.kind == E::Title ? "There is peace, and " + him + " gets what it demanded: " + low(data->questions[size_t(e.question)].title) + "." : e.kind == E::Truce ? "The armies stay where they are, and ours goes home." : "Our army lays down its arms and goes into captivity, and the country is occupied.");
    }
    case Deal::Renounce: return Him + " will trust us less" + (all.empty() ? "" : ", and so will others we have made promises to: " + all) + "." + (pledged(player, d.to, -1) >= kLoose ? " Nobody will rely on our word for half a year." : "");
    default: return "";
    }
}
}  // namespace states
