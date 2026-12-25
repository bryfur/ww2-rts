// Long aims, one step after another: data/countries/<ID>/paths.txt, docs/paths.md. A step takes its months, costs something on the day it is begun and brings something on the day it is done, all of it
// in the measures the rest of this library reckons with. Where somebody else has to say yes he is asked like in any other deal, and answers by his own sum. Nobody walks history's path: it is
// the world as it is reckoned, and its steps are done when what they speak of has come about.
#include "states.hpp"
#include "phrase.hpp"
#include <algorithm>

namespace states {
namespace {
constexpr int kAgain = 90;                                      // days before a path that was given up can be taken again. Ours
constexpr int kPatience = 400;                                  // days a government led by the computer waits for the next step to become possible. Ours
constexpr int kWeekly = 450;                                    // thousandths: the chance of a week that it begins a step that is possible. Ours
constexpr int kLooks = 20;                                      // days from the start on which nobody chooses yet: the world has to settle first
std::string low(std::string t) { if (t.rfind("The ", 0) == 0 || t.rfind("A ", 0) == 0 || t.rfind("An ", 0) == 0 || t.rfind("Bases ", 0) == 0) t[0] = char(t[0] - 'A' + 'a'); return t; }
std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
}  // namespace

void States::forgetPaths() {
    walks_.assign(data ? data->paths.size() : 0, {}), strides_.assign(data ? data->steps.size() : 0, {});
    std::fill(std::begin(course_), std::end(course_), int8_t(-1));
    stakes_.clear(), urges_.clear(), favours_.clear();
}
bool States::walked() const {
    return !stakes_.empty() || !urges_.empty() || !favours_.empty() || std::any_of(walks_.begin(), walks_.end(), [](auto& w) { return w.state != Walk::Open; }) || std::any_of(strides_.begin(), strides_.end(), [](auto& s) { return s.state != Stride::Nothing; }) || std::any_of(std::begin(course_), std::end(course_), [](int8_t c) { return c >= 0; });
}
bool States::soundPaths() const {
    const int n = int(data->powers.size());
    bool ok = walks_.size() == data->paths.size() && strides_.size() == data->steps.size();
    for (int8_t c : course_) ok &= c >= -1 && c < int(data->paths.size());
    for (auto& w : stakes_) ok &= w.of >= 0 && w.of < n && w.what >= 0 && size_t(w.what) < data->questions.size();
    for (auto& w : urges_) ok &= w.of >= 0 && w.of < n && w.what >= -1 && (w.what < 0 || size_t(w.what) < data->acts.size());
    for (auto& w : favours_) ok &= w.of >= 0 && w.of < n && w.to >= -1 && w.to < n;
    return ok;
}
int States::ended(int p) const {
    int day = -1;
    for (auto& r : data->rifts) if (r.regime && r.over && r.won && r.of == p) return -1;                   // it has come back, and what it did goes on
    for (auto& s : data->steps) if (s.ends && data->acts[size_t(s.row)].power == p && done_[size_t(s.row)] >= 0) day = std::max(day, int(done_[size_t(s.row)]));
    if (replaced_[p] >= 0) day = day < 0 ? replaced_[p] : std::min(day, int(replaced_[p]));           // or by a treaty, after.cpp: whichever came first, and once
    return day;
}

// ---- Where one stands -----------------------------------------------------------------------------------------------------------------
bool States::stepped(int i) const {
    const Data::Step& s = data->steps[size_t(i)];
    if (done_[size_t(s.row)] >= 0) return true;
    if (!s.when.empty() && holds(s.when, last_)) return true;
    if (s.act < 0) return false;
    const Row& a = data->acts[size_t(s.act)];
    if (a.what != Row::Claim) return done_[size_t(s.act)] >= 0;
    const Crisis& c = crises_[size_t(a.about[0])];
    return c.stage == Settled || c.stage == Taken || last_.held.has(a.about[0]);
}
// The first after the last that is done: what history went past nobody goes back for.
int States::next(int path) const {
    const auto& l = data->paths[size_t(path)].steps;
    int at = -1;
    for (size_t k = l.size(); k-- > 0;) if (here(l[k])) { if (stepped(l[k])) return at; at = l[k]; }
    return at;
}
Deal States::deal(int p, const Data::Ask& a) const {
    Deal none;
    none.kind = Deal::kKinds;
    if (a.to < 0) return none;
    for (const Deal& d : deals(p, a.to)) if (d.kind == a.kind) return d;
    // An alliance or a word can be asked for in the middle of a war as well, if the other has no friend among our enemies: then it is not on the list of an ordinary day.
    if ((a.kind != Deal::Alliance && a.kind != Deal::AskWord) || last_.side[p].beaten || last_.side[a.to].beaten || last_.side[p].foes.has(a.to) || heldBy(p) >= 0 || heldBy(a.to) >= 0) return none;
    for (int o = 0; o < int(data->powers.size()); ++o) if (!last_.side[o].beaten) if ((last_.side[p].foes.has(o) && pledged(a.to, o, p) >= 12) || (last_.side[a.to].foes.has(o) && pledged(p, o, a.to) >= 12)) return none;
    Deal d;
    d.kind = Deal::Kind(a.kind), d.by = int8_t(p), d.to = a.to;
    if (a.kind == Deal::AskWord) { d.about = int8_t(dreads(p) == a.to ? dreads(p, 1) : dreads(p)); if (d.about < 0) return none; }
    return d;
}
bool States::granted(int p, const Data::Ask& a) const {
    const int to = a.to;
    if (to < 0) return !last_.side[p].foes;
    switch (a.kind) {
    case Deal::AskWord: return pledged(to, p, -1) >= 12 || (dreads(p) >= 0 && pledged(to, p, dreads(p)) >= 12);
    case Deal::Alliance: { const int foe = std::max(0, dreads(p)); return pledged(to, p, foe) >= 12 && pledged(p, to, foe) >= 12; }
    case Deal::Pact: return pact(p, to) || bound(p, to) || (pledged(p, to, -1) >= 12 && pledged(to, p, -1) >= 12);
    case Deal::Passage: return std::any_of(treaties_.begin(), treaties_.end(), [&](auto& t) { return t.kind == 1 && t.a == to && t.b == p; });
    case Deal::Join: return bool(last_.side[to].foes & last_.side[p].foes);
    case Deal::Peace: return !last_.side[p].foes.has(to);
    default: return false;
    }
}
std::vector<Data::Ask> States::asked(int i) const {
    std::vector<Data::Ask> l;
    const int p = data->acts[size_t(data->steps[size_t(i)].row)].power;
    for (auto& a : data->steps[size_t(i)].asks) {
        if (a.to >= 0) { l.push_back(a); continue; }
        for (int o = 0; o < int(data->powers.size()); ++o) if (last_.side[p].foes.has(o) && !last_.side[o].beaten) l.push_back({a.kind, int8_t(o)});
    }
    return l;
}
Answered States::answers(int i, const Data::Ask& a) const {
    const int p = data->acts[size_t(data->steps[size_t(i)].row)].power;
    const Deal mine = deal(p, a);
    if (mine.kind == Deal::kKinds) return {};
    if (data->steps[size_t(i)].asks.size() == 1 && a.kind != Deal::Peace) return weigh(mine, true);
    States s = *this;                                           // asking changes nothing here
    for (auto& o : asked(i)) if (!granted(p, o)) if (const Deal d = deal(p, o); d.kind != Deal::kKinds && s.asked(d).empty()) s.put(d);
    return s.weigh(mine, true);
}
int States::odds(int i) const {
    const auto& s = data->steps[size_t(i)];
    int n = s.odds;
    if (n < 100) for (auto& m : s.more) if (holds(m.when, last_)) n += m.size;
    return n >= 100 ? 100 : std::clamp(n, 0, 95);
}
std::string States::barred(int path) const {
    const auto& q = data->paths[size_t(path)];
    const Walk& w = walks_[size_t(path)];
    if (w.state == Walk::Failed) return w.why >= 0 ? q.fails[size_t(w.why)].second : "It has failed.";
    if (w.state == Walk::Done) return "";
    for (auto& [when, text] : q.fails) if (holds(when, last_)) return text;
    for (size_t o = 0; o < data->paths.size(); ++o) if (int(o) != path && data->paths[o].power == q.power && (walks_[o].state == Walk::Taken || walks_[o].state == Walk::Done)) {
        const auto& r = data->paths[o];
        if (std::find(q.against.begin(), q.against.end(), int(o)) != q.against.end() || std::find(r.against.begin(), r.against.end(), path) != r.against.end()) return "We have taken another path: " + low(r.title) + ".";
    }
    if (w.state == Walk::Left && last_.day - w.moved < kAgain) return "We gave this up on " + calendar::words(w.moved) + ". It can be taken up again from " + calendar::words(w.moved + kAgain) + ".";
    return "";
}
std::string States::shut(int i) const {
    const auto& s = data->steps[size_t(i)];
    const auto& q = data->paths[size_t(s.path)];
    const Stride& t = strides_[size_t(i)];
    if (stepped(i)) return "Done.";
    if (const std::string b = barred(s.path); !b.empty()) return b;
    if (next(s.path) != i) {
        const auto& l = q.steps;
        std::string before;
        for (int k : l) { if (k == i) break; if (here(k)) before = data->steps[size_t(k)].title; }
        return before.empty() ? "Its time has passed." : "First: " + low(before) + ".";
    }
    if (t.state == Stride::Going) return "Under way. It is done on " + calendar::words(t.due) + ".";
    if (t.state == Stride::Asking) return "We are waiting for an answer.";
    if (t.state == Stride::Refused && s.asks.empty() && last_.day - t.from < kAgain) return "They said no on " + calendar::words(t.from) + ". We can try again from " + calendar::words(t.from + kAgain) + ".";
    for (auto& [f, words] : s.needs) if (!holds(f, last_)) { size_t k = 0; while (k < f.size() && !f[k].either && holds(f[k], last_) != f[k].no) ++k; return words.empty() ? "Not yet: " + (k < f.size() ? low(said(f[k], q.power, f[k].no)) : std::string("the time is not right")) + "." : "Not yet: " + low(words) + "."; }
    if (s.act >= 0) {
        const auto l = may();
        if (asked_[size_t(s.act)] >= 0) return "It lies on your desk.";
        return std::find(l.begin(), l.end(), s.act) != l.end() ? "" : "Not possible yet.";
    }
    if (!s.when.empty()) return "It comes about by what we do, not by an order.";
    if (!s.asks.empty()) {                                      // enough of them that can say yes
        const int p = q.power;
        const auto l = asked(i);
        const int want = s.enough ? std::min(s.enough, int(l.size())) : int(l.size());
        int can = 0;
        std::string why;
        for (auto& a : l) {
            if (granted(p, a)) { ++can; continue; }
            const Deal d = deal(p, a);
            if (d.kind == Deal::kKinds) { if (why.empty()) why = The(a.to) + " cannot be asked for that today."; continue; }
            if (const std::string no = States::asked(d); !no.empty()) { why = The(a.to) + ": " + no; continue; }
            ++can;
        }
        if (can < want) return why;
    }
    return "";
}

// ---- Walking ------------------------------------------------------------------------------------------------------------------------------
bool States::start(int i) {
    const auto& s = data->steps[size_t(i)];
    const int p = data->paths[size_t(s.path)].power;
    if (!shut(i).empty()) return false;
    Walk& w = walks_[size_t(s.path)];
    if (w.state != Walk::Taken && !(data->paths[size_t(s.path)].history && s.act >= 0)) w = {}, w.state = Walk::Taken, w.since = w.moved = last_.day;          // what history did anybody can do without having bound himself to all of it
    if (s.act >= 0) {
        if (p == player) return undertake(s.act);
        asked_[size_t(s.act)] = last_.day + std::max(1, leadOf(s.act)), signed_for_[size_t(s.act)] = 0;
        return true;
    }
    strides_[size_t(i)] = {}, strides_[size_t(i)].state = Stride::Going, strides_[size_t(i)].from = last_.day, strides_[size_t(i)].due = last_.day + s.days;
    for (auto& e : s.takes) effect(e, p);
    return true;
}
bool States::begin(int i) {
    if (player < 0 || i < 0 || size_t(i) >= data->steps.size() || data->paths[size_t(data->steps[size_t(i)].path)].power != player || last_.side[player].beaten) return false;
    return start(i);
}
bool States::leave(int path) {
    if (path < 0 || size_t(path) >= walks_.size()) return false;
    Walk& w = walks_[size_t(path)];
    const auto& q = data->paths[size_t(path)];
    if (w.state != Walk::Taken) return false;
    w.state = Walk::Left, w.moved = last_.day;
    for (int i : q.steps) strides_[size_t(i)] = {};
    // Whoever we did something for on the way draws his conclusions.
    Bits had;
    for (auto& f : favours_) if (f.of == q.power && f.to >= 0 && !had.has(f.to)) had |= bit(f.to), alarm_[f.to][q.power] = int16_t(std::min(800, alarm_[f.to][q.power] + 30));
    act(What::Step, q.power, -1, -1, -1, does(q.power, " takes another course") + ". It gives up " + low(q.title));
    return true;
}
void States::done(int i) {
    const auto& s = data->steps[size_t(i)];
    strides_[size_t(i)] = {};
    Walk& w = walks_[size_t(s.path)];
    w.moved = last_.day;
    carry(s.row);
    if (next(s.path) < 0) w.state = Walk::Done;
}
void States::lose(int path, int why, const std::string& text) {
    Walk& w = walks_[size_t(path)];
    const auto& q = data->paths[size_t(path)];
    int row = -1;
    if (const int i = next(path); i >= 0) row = data->steps[size_t(i)].row;
    w.state = Walk::Failed, w.moved = last_.day, w.why = int8_t(why);
    for (int i : q.steps) if (strides_[size_t(i)].state != Stride::Lost) strides_[size_t(i)] = {};
    act(What::Step, q.power, -1, -1, row, told(text));
}
void States::paths() {
    const int today = last_.day;
    for (size_t k = 0; k < data->paths.size(); ++k) if (walks_[k].state == Walk::Taken) {
        const auto& q = data->paths[k];
        const int p = q.power;
        if (last_.side[p].beaten) { walks_[k].state = Walk::Left; continue; }
        bool failed = false;
        for (size_t f = 0; f < q.fails.size() && !failed; ++f) if (holds(q.fails[f].first, last_)) lose(int(k), int(f), q.title + ": " + low(q.fails[f].second)), failed = true;
        if (failed) continue;
        for (int i : q.steps) {
            Stride& t = strides_[size_t(i)];
            const auto& s = data->steps[size_t(i)];
            if (t.state == Stride::Going && today >= t.due) {
                const auto lacks = std::find_if(s.needs.begin(), s.needs.end(), [&](auto& n) { return !holds(n.first, last_); });
                if (lacks != s.needs.end()) { t = {}; act(What::Step, p, -1, -1, s.row, "Overtaken by events: " + low(s.title)); continue; }
                if (!s.asks.empty()) {
                    t.state = Stride::Asking, t.from = today;
                    for (auto& a : asked(i)) if (!granted(p, a)) if (const Deal d = deal(p, a); d.kind != Deal::kKinds && asked(d).empty()) put(d);
                }
            }
            if (t.state == Stride::Asking) {
                const auto l = asked(i);
                int yes = 0, open = 0;
                for (auto& a : l) {
                    if (granted(p, a)) { ++yes; continue; }
                    for (auto& x : talks_) open += x.deal.kind == a.kind && x.deal.by == p && x.deal.to == a.to && !x.said;
                }
                if (open) continue;
                if (yes < (s.enough ? std::min(s.enough, int(l.size())) : int(l.size()))) {
                    t = {}, t.state = Stride::Refused, t.from = today;
                    act(What::Step, p, -1, -1, s.row, (p == player ? std::string("We do not get what we asked for: ") : The(p) + " does not get what it asked for: ") + low(s.title));
                    continue;
                }
            }
            if ((t.state == Stride::Going && today >= t.due) || t.state == Stride::Asking) {
                if (const int n = odds(i); n < 100 && int(roll(p, 950, i * 4096 + (today & 4095)) % 100) >= n) {
                    t = {}, t.from = today;
                    if (s.soft) { t.state = Stride::Refused, act(What::Step, p, -1, -1, s.row, told(s.lost)); continue; }
                    t.state = Stride::Lost, lose(int(k), -1, s.lost);
                    break;
                }
                done(i);
            }
        }
    }
    if (!keepsTo) for (int p = 0; p < int(data->powers.size()); ++p) if (p != player && !last_.side[p].beaten && today - begins_ >= kLooks && (today + 3 * p) % 7 == 0) chooses(p);
}
// What a government led by the computer sets its mind on: softly, by the points of its paths today and one throw for the whole of this world. So it stays with what it has chosen as long as the world
// stays the same, and may turn when something has happened that speaks for another.
void States::chooses(int p) {
    if (const int c = course_[p]; c >= 0) { if (walks_[size_t(c)].state == Walk::Failed || walks_[size_t(c)].state == Walk::Left) course_[p] = -1; else strideOn(p, c); return; }
    std::vector<std::pair<int, int>> table;                     // history's first: the throw that chooses it is the same in every world in which nothing speaks against it
    int top = -10000;
    for (int pass = 0; pass < 2; ++pass) for (size_t k = 0; k < data->paths.size(); ++k) {
        const auto& q = data->paths[k];
        if (q.power != p || !q.here || q.history != (pass == 0)) continue;
        if (!q.history && (walks_[k].state != Walk::Open || next(int(k)) < 0 || !barred(int(k)).empty())) continue;
        int n = q.weight;
        for (auto& [f, more] : q.more) if (holds(f, last_)) n += more;
        table.push_back({int(k), n}), top = std::max(top, n);
    }
    if (table.size() < 2) return;
    int64_t all = 0;
    for (auto& [k, n] : table) all += less(top - n);
    int64_t at = int64_t(roll(p, 951)) * all >> 32;
    for (auto& [k, n] : table) if ((at -= less(top - n)) < 0) { if (!data->paths[size_t(k)].history) course_[p] = int8_t(k); return; }
}
void States::strideOn(int p, int path) {
    Walk& w = walks_[size_t(path)];
    for (int i : data->paths[size_t(path)].steps) if (strides_[size_t(i)].state == Stride::Going || strides_[size_t(i)].state == Stride::Asking) return;
    const int i = next(path);
    if (i < 0) return;
    if (shut(i).empty()) { if (int(roll(p, 952, last_.day - begins_) % 1000) < kWeekly) start(i); return; }
    if (w.state == Walk::Taken ? last_.day - w.moved > kPatience : !barred(path).empty()) { if (w.state == Walk::Taken) leave(path); w.state = Walk::Left, course_[p] = -1; }
}

// ---- In words: what has to be so, for whoever looks at a step ------------------------------------------------------------------------------------
std::string States::said(const Fact& f, int p, bool no) const {
    auto on = [&] { return low(data->questions[size_t(f.a)].title); };
    auto who = [&](int q) { return q == p ? std::string("we") : the(q); };
    auto is = [&](int q) { return q == p ? " are " : " is "; };
    std::string t;
    switch (f.kind) {
    case Fact::Done: { const Row& a = data->acts[size_t(f.a)]; return a.step >= 0 ? std::string(no ? "Not done: " : "Done: ") + low(data->steps[size_t(a.step)].title) : (no ? "Not so: " : "") + told(a.text); }
    case Fact::Chosen: return (no ? "Not signed: " : "Signed: ") + low(data->offers[size_t(f.a)].text);
    case Fact::Open: return std::string(no ? "No demand is open over " : "The demand is open over ") + on();
    case Fact::Tried: return std::string(no ? "Nobody has claimed " : "The question has been put: ") + on();
    case Fact::Settled: return (no ? "No agreement has given away " : "Given away by agreement: ") + on();
    case Fact::Held: { const int c = data->questions[size_t(f.a)].claimant; return upper(c >= 0 ? who(c) : "nobody") + (no ? (c == p ? " do not hold " : " does not hold ") : (c == p ? " hold " : " holds ")) + on(); }
    case Fact::Fought: return (no ? "No war over " : "It came to war over ") + on();
    case Fact::Dropped: return (no ? "The claim stands: " : "The claim was dropped: ") + on();
    case Fact::War: return upper(who(f.a)) + (no ? (f.a == p ? " are not at war with " : " is not at war with ") : (f.a == p ? " are at war with " : " is at war with ")) + (f.b == p ? "us" : the(f.b));
    case Fact::AtWar: return upper(who(f.a)) + is(f.a) + (no ? "at peace" : "at war");
    case Fact::Beaten: return upper(who(f.a)) + (no ? (f.a == p ? " have not been beaten" : " has not been beaten") : (f.a == p ? " have been beaten" : " has been beaten"));
    case Fact::Losing: return upper(who(f.a)) + is(f.a) + (no ? "not losing a war" : "losing its war");
    case Fact::Lost: return upper(who(f.a)) + (f.a == p ? " have lost " : " has lost ") + (no ? "less than " : "") + std::to_string(f.b) + " % of " + (f.a == p ? "our" : "its") + " army";
    case Fact::Broken: return upper(who(f.a)) + (no ? (f.a == p ? " have broken no agreement" : " has broken no agreement") : (f.a == p ? " have broken an agreement" : " has broken an agreement"));
    case Fact::Word: return upper(who(f.a)) + (f.a == p ? " have " : " has ") + (no ? "given no word to " : "given a word to ") + (f.b == p ? "us" : the(f.b));
    case Fact::Level: return upper(who(f.a)) + (f.a == p ? " have " : " has ") + (no ? "not " : "") + (f.b >= 3 ? "mobilised" : f.b == 2 ? "called up reservists" : "manned the border");
    case Fact::Short: return upper(who(f.a)) + is(f.a) + (no ? "not " : "") + "short of foreign currency";
    case Fact::Season: return "The season is right";
    case Fact::Inside: return no ? "Not while the country is at war with itself" : "While the country is at war with itself";
    case Fact::Anew: return no ? "Not under another government" : "Under another government than the old one";
    case Fact::Siege: return std::string(no ? "While no enemy stands before " : "With the enemy before ") + (f.a == p ? std::string("our capital") : "the capital of " + the(f.a));
    case Fact::Exile: return upper(who(f.a)) + (f.a == p ? " have " : " has ") + (no ? "no government" : "a government") + " that fights on from abroad";
    case Fact::From: return (no ? "Before " : "From ") + calendar::words(f.a);
    case Fact::Bread: return upper(who(f.a)) + (f.a == p ? " have " : " has ") + (no ? "at least " : "less than ") + std::to_string(f.b) + " % of the bread " + (f.a == p ? "we need" : "it needs");
    case Fact::Trains: return std::string(no ? "The trains move " : "The trains move less than ") + std::to_string(f.b) + " % of what waits";
    case Fact::Petrol: return upper(who(f.a)) + (f.a == p ? " have " : " has ") + (no ? "" : "less than ") + std::to_string(f.b) + " days of petrol";
    case Fact::Army: return upper(who(f.a)) + (f.a == p ? " could have " : " could have ") + (no ? "fewer than " : "") + std::to_string(f.b) + " divisions in the field within a month";
    case Fact::Wary: return upper(who(f.a)) + (no ? (f.a == p ? " do not mistrust " : " does not mistrust ") : (f.a == p ? " mistrust " : " mistrusts ")) + (f.b % kPowers == p ? "us" : the(f.b % kPowers));
    case Fact::Stands: return upper(who(f.a)) + (no ? (f.a == p ? " are not at the border of " : " is not at the border of ") : (f.a == p ? " stand at the border of " : " stands at the border of ")) + (f.b == p ? "ours" : the(f.b));
    case Fact::Since: return std::to_string(f.b) + " months after this" + (no ? " at the most: " : ": ") + told(data->acts[size_t(f.a)].text);
    case Fact::Said: return (no ? "Not answered so: " : "Answered so: ") + low(data->matters[size_t(f.a)].topic);
    }
    return t;
}
}  // namespace states
