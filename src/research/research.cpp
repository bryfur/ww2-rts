// The rules of src/research: docs/research.md.
#include "research.hpp"

namespace research {
namespace {
constexpr int64_t kAlone = 4;                   // so many times as long takes what others had as a gift. Ours
constexpr int64_t kDay = 1000;                  // of one team
constexpr int kAgain = 250;                     // thousandths of the work that failed trials cost
constexpr int kReads = 21;                      // days a team needs that joins work already going on
constexpr int kAnswers = 30;                    // days in which he can say what is to become of one that failed
constexpr int kGrace = 60;                      // days by which a war may come sooner or later than in history before it changes a plan
}  // namespace

// ---- Chance ----------------------------------------------------------------------------------------------------
uint32_t Research::roll(int c, int p, int what) const {
    uint32_t h = uint32_t(seed_) ^ uint32_t(seed_ >> 32) * 0x9e3779b1u;
    for (uint32_t v : {uint32_t(c) + 1, uint32_t(p) + 1, uint32_t(what) + 1}) h = (h ^ v) * 0x85ebca77u, h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12;
    return (h ^ h >> 16) % 1000;
}
// So long as history took, or as long as programmes.tsv says; longer before its time. With luck the middle of what can happen is that same day.
int64_t Research::need(int c, int p, int day, bool plan) const {
    const Programme& P = data->programmes[size_t(p)];
    const Row* r = data->of(c, p);
    int64_t days = r ? r->ready - r->begun : P.days;
    if (!plan) days += early(c, p, day) * 6 / 10;               // the engine, the gun and those who know how have to be found first
    int64_t n = days * kDay;
    if (luck) n = std::max<int64_t>(20 * kDay, (n - again(n) * P.risk / 1000) * (940 + int64_t(roll(c, p, 1)) * 121 / 1000) / 1000);
    return n;
}
// What trials that fail cost: a quarter of all that was done, and never more than five months.
int64_t Research::again(int64_t need) { return std::min(need * kAgain / 1000, 150 * kDay); }

int Research::early(int c, int p, int day) const { const Row* r = data->of(c, p); return std::max(0, (r ? r->begun : data->programmes[size_t(p)].ripe) - day); }

// ---- The beginning ---------------------------------------------------------------------------------------------
void Research::begin(std::shared_ptr<const Data> d, int day, uint64_t seed) {
    data = std::move(d), day_ = day, seed_ = seed, touched_ = 0, told = 0, events.clear(), heard_.clear(), built.clear(), world_ = {};
    desks_.assign(data->countries.size(), {});
    for (size_t i = 0; i < data->rows.size(); ++i) {
        const Row& r = data->rows[i];
        Desk& k = at(r.country);
        if (r.ready <= day) { k.have.push_back({r.programme, r.ready, r.faults}), ++k.next; continue; }
        if (r.begun > day) continue;
        ++k.next;
        Run n;
        n.programme = r.programme, n.begun = r.begun, n.plan = 1, n.faults = r.faults;
        const int64_t gone = int64_t(day - r.begun) * kDay, whole = int64_t(r.ready - r.begun) * kDay;
        n.work = gone, n.need = gone + (whole - gone) * need(r.country, r.programme, day, true) / whole;       // what is done went as it did
        n.passed = n.work * 1000 >= n.need * kStage[2];
        k.runs.push_back(n);
    }
    for (int c = 0; c < int(desks_.size()); ++c) habits(c, {});
    weigh();
}
int Research::people(int c, int day) const {
    int n = 0;
    for (auto& r : data->rows) n += r.country == c && r.begun <= day && day < r.ready;
    return std::max(4, n);
}
int Research::teams(int c) const {
    int n = 0;
    for (auto& t : data->countries[size_t(c)].teams) if (t.first <= day_) n = t.second;
    return n;
}
// His teams are the same people: what he adds, the ministries' own programmes lack.
int Research::slower(int c, int more) const {
    const int his = busy(c) + more;
    return his <= 0 ? 1000 : std::clamp(1000 * people(c, day_) / std::max(1, plans(c) + his), 300, 1000);
}

void Research::spur(int c, int p, int saved) {
    if (p < 0 || c < 0 || c >= int(desks_.size()) || has(c, p) || dropped(c, p)) return;
    for (auto& r : at(c).runs) if (r.programme == p) { r.need -= std::max<int64_t>(0, r.need - r.work) * std::clamp(saved, -900, 900) / 1000; return; }
    if (saved <= 0 || lacking(c, p) >= 0) return;
    Run n;
    n.programme = p, n.begun = day_, n.need = need(c, p, day_, false) * (1000 - std::min(saved, 900)) / 1000, n.plan = 1, n.still = 1;
    at(c).runs.push_back(n);
}
void Research::lend(int c, int p) {
    if (p < 0 || c < 0 || c >= int(desks_.size()) || has(c, p)) return;
    const Row* row = data->of(c, p);
    if (!row || !row->gift) return;
    for (auto& r : at(c).runs) if (r.programme == p) {
        if (r.need > need(c, p, day_, true)) r.need = r.work + (r.need - r.work) / kAlone;
        return;
    }
    Run n;
    n.programme = p, n.begun = day_, n.need = need(c, p, day_, true), n.plan = 1, n.faults = row->faults, n.still = 1;
    at(c).runs.push_back(n);
}

// ---- A day -----------------------------------------------------------------------------------------------------
void Research::step(const World& w) {
    if (w.day <= day_ && !world_.of.empty()) return;            // that day has been
    const bool first = w.day <= day_;                           // the morning on which it begins: the world is only shown
    world_ = w;
    if (first) { for (int c = 0; c < int(desks_.size()); ++c) habits(c, size_t(c) < w.of.size() ? w.of[size_t(c)] : World::Side{}); return listen(w), weigh(); }
    day_ = w.day;
    static const World::Side none;
    for (int c = 0; c < int(desks_.size()); ++c) {
        Desk& k = at(c);
        const Country& C = data->countries[size_t(c)];
        const World::Side& s = size_t(c) < w.of.size() ? w.of[size_t(c)] : none;
        if (s.gone) { k.runs.clear(); continue; }
        // A war that comes before its time pushes everything on; peace that lasts lets it lie. The war of history itself changes nothing.
        const bool early = s.war && day_ < C.war - kGrace, late = !s.war && !C.away && day_ > C.war + kGrace && day_ < C.until;
        k.ahead = std::clamp(k.ahead + (early ? 1 : late ? -1 : 0), -540, 1620);
        const int now = day_ + k.ahead / 3;
        while (size_t(k.next) < data->rows.size()) {
            const size_t i = size_t(std::lower_bound(data->rows.begin(), data->rows.end(), c, [](const Row& x, int y) { return x.country < y; }) - data->rows.begin()) + size_t(k.next);        // the next of its own rows
            if (i >= data->rows.size() || data->rows[i].country != c || data->rows[i].begun > now) break;
            const Row& r = data->rows[i];
            ++k.next;
            if (has(c, r.programme) || dropped(c, r.programme)) continue;
            if (Run* q = const_cast<Run*>(run(c, r.programme))) { q->plan = 1; continue; }
            Run n;
            n.programme = r.programme, n.begun = day_, n.need = need(c, r.programme, day_, true), n.plan = 1, n.faults = r.faults, n.still = 1;      // from tomorrow on
            if (r.gift) n.need *= kAlone;                       // until somebody gives it: lend()
            k.runs.push_back(n);
        }
        // Where history has nothing more to say they choose what most of the others have or are about to have.
        if (day_ > C.until && day_ % 90 == c % 90 && k.runs.size() < 4) {
            int best = -1, most = 0;
            for (int p = 0; p < int(data->programmes.size()); ++p) {
                if (data->programmes[size_t(p)].own >= 0 || has(c, p) || run(c, p) || dropped(c, p) || lacking(c, p) >= 0 || data->programmes[size_t(p)].ripe > day_) continue;
                int v = int(roll(c, p, 9)) / 10;
                for (int o = 0; o < int(data->countries.size()); ++o) if (const Row* r = data->of(o, p)) v += r->ready < day_ + 360 ? 100 : 0;
                if (v > most) most = v, best = p;
            }
            if (best >= 0 && most > 150) { Run n; n.programme = best, n.begun = day_, n.need = need(c, best, day_, false), n.plan = 1, n.still = 1, k.runs.push_back(n); }
        }
        const int plan = (early ? 1250 : late ? 900 : 1000) * (c == led ? slower(c) : 1000) / 1000;
        for (size_t i = 0; i < k.runs.size(); ++i) {
            Run& r = k.runs[i];
            if (r.asks && day_ - r.since > kAnswers) r.asks = 0;
            const int working = std::max(0, int(r.teams) - (r.still > 0 && r.teams > 0 && r.work > 0 ? 1 : 0));
            const bool first = r.still > 0 && r.work == 0;     // it begins tomorrow
            if (r.still > 0) --r.still;
            if (!first) {
                // The ministries' people work at their own speed, and each of his teams joins them.
                const int all = working + r.plan;
                r.work += !all ? 0 : r.plan && !working ? int64_t(plan) * pace(r.pace) / 1000 : int64_t(speed(all)) * pace(r.pace) / 1000;
            }
            if (r.help <= 0 && r.teams > 0 && c == led) {       // somebody has shown them how, or it lies in a field
                int by = -1;
                if (const int saved = helped(c, r.programme, by); saved > 0) {
                    r.help = saved;
                    r.need -= std::max<int64_t>(0, r.need - r.work) * saved / 1000;
                    tell({Event::Lent, day_, by, r.programme, saved, 1});
                }
            }
            if (!r.passed && r.work * 1000 >= r.need * kStage[2]) goes(c, r);
            if (r.passed && r.work >= r.need) { ready(c, r), k.runs.erase(k.runs.begin() + long(i--)); }
        }
        habits(c, s);
    }
    listen(w), weigh();
}
// The trials.
void Research::goes(int c, Run& r) {
    const bool fails = luck && int(roll(c, r.programme, 20 + r.tried)) < risk(c, r.programme, r.pace);
    if (!fails) { r.passed = 1; if (r.pace == Pace::Careful) r.faults = 0; return; }
    if (r.pace == Pace::Hurried) { r.passed = 1, r.faults = std::max(r.faults, 300 + int(roll(c, r.programme, 40)) * 3 / 10); return; }        // nobody stops it
    ++r.tried, r.need += again(r.need);
    if (c == led) { if (r.teams) r.asks = 1, r.since = day_; tell({Event::Failed, day_, c, r.programme, r.tried, r.teams}); }
}
void Research::ready(int c, Run& r) {
    at(c).have.push_back({r.programme, day_, r.faults});
    if (c == led) tell({r.faults >= 300 ? Event::Sent : Event::Ready, day_, c, r.programme, r.faults, r.teams, r.tried});
}

// ---- What he can do --------------------------------------------------------------------------------------------
int Research::lacking(int c, int p) const { for (int n : data->programmes[size_t(p)].needs) if (!has(c, n)) return n; return -1; }
Can Research::can(int c, int p) const {
    if (const int whose = data->programmes[size_t(p)].own; whose >= 0 && whose != c) return Can::Needs;
    if (has(c, p)) return Can::Has;
    if (const Run* r = run(c, p)) return r->asks ? Can::Asks : Can::Runs;
    if (lacking(c, p) >= 0) return Can::Needs;
    return busy(c) < teams(c) ? Can::Begin : Can::Teams;
}
bool Research::start(int p) {
    if (led < 0 || p < 0 || size_t(p) >= data->programmes.size() || can(led, p) != Can::Begin) return false;
    Desk& k = at(led);
    std::erase(k.dropped, p);
    Run r;
    r.programme = p, r.begun = day_, r.need = need(led, p, day_, false), r.teams = 1;
    k.runs.push_back(r), touched_ = 1;
    return true;
}
bool Research::team(int p, int by) {
    if (led < 0) return false;
    Run* r = const_cast<Run*>(run(led, p));
    if (!r || (by > 0 && (busy(led) >= teams(led) || r->teams >= 2)) || (by < 0 && !r->teams)) return false;
    if (by > 0) ++r->teams, r->still = kReads;
    else {
        --r->teams, r->work -= r->work / 10;                    // what only they knew goes with them
        if (!r->teams && !r->plan) std::erase_if(at(led).runs, [&](auto& q) { return q.programme == p; });
    }
    touched_ = 1;
    return true;
}
void Research::pace(int p, Pace x) { if (led >= 0) if (Run* r = const_cast<Run*>(run(led, p))) r->pace = x, touched_ = 1; }
void Research::drop(int p) {
    if (led < 0) return;
    std::erase_if(at(led).runs, [&](auto& r) { return r.programme == p; });
    if (!dropped(led, p)) at(led).dropped.push_back(p);
    touched_ = 1;
}
void Research::answer(int p, int what) {
    Run* r = led < 0 ? nullptr : const_cast<Run*>(run(led, p));
    if (!r || !r->asks) return;
    r->asks = 0, touched_ = 1;
    if (what == 1) r->need = std::max(r->work, r->need - r->need / 5), r->passed = 1, r->faults = 300 + int(roll(led, p, 41)) * 3 / 10;
    if (what == 2) drop(p);
}
void Research::take(int way) {
    if (led < 0 || way < 0 || size_t(way) >= data->ways.size()) return;
    Learning& l = at(led).arms[data->ways[size_t(way)].arm];
    if (l.way == way) return;
    if (l.old == way) std::swap(l.way, l.old), l.learnt = 1000000 - l.learnt;       // back to what it has not quite forgotten
    else { if (l.learnt >= 500000 || l.old < 0) l.old = l.way; l.way = int8_t(way), l.learnt = 0; }
    l.own = 1, touched_ = 1;
}
void Research::drill(Arm a, int how) { if (led >= 0) at(led).arms[a].drill = uint8_t(std::clamp(how, 0, 2)), at(led).arms[a].own = 1, touched_ = 1; }
void Research::handBack() {
    if (led < 0) return;
    for (Run& r : at(led).runs) if (r.teams) r.plan = 1, r.teams = 0;
    at(led).dropped.clear(), touched_ = 0;
}

// ---- When it will be ready -------------------------------------------------------------------------------------
int Research::planned(int c, int p) const { const Row* r = data->of(c, p); return r && !has(c, p) && !run(c, p) && !dropped(c, p) && r->begun >= day_ ? r->begun - at(c).ahead / 3 : -1; }
int Research::risk(int c, int p, Pace x) const {
    const Run* r = run(c, p);
    const int base = data->programmes[size_t(p)].risk * (x == Pace::Careful ? 500 : x == Pace::Hurried ? 2000 : 1000) / 1000;
    return r && r->tried ? (r->tried > 1 ? 0 : base / 2) : std::min(900, base);          // the second time they know more, and a third is not needed
}
Span Research::span(int c, int p, int more) const {
    const Run* r = run(c, p);
    const Programme& P = data->programmes[size_t(p)];
    int64_t left = 0;
    int people = 1, how = 1000, still = 0;
    if (r) {
        left = std::max<int64_t>(0, r->need - r->work), people = r->teams + more + r->plan, how = pace(r->pace), still = r->still;
        if (r->plan && !r->teams && !more) how = how * (c == led ? slower(c) : 1000) / 1000;
        if (more > 0) still = kReads;
    } else {
        int by = -1;
        left = need(c, p, day_, false) * (1000 - helped(c, p, by)) / 1000;
    }
    const int64_t each = std::max<int64_t>(1, int64_t(speed(std::max(1, people))) * how / 1000), days = left / each + (still ? still / 2 : 0);
    // The staff knows neither its luck nor the outcome of the trials: the span has both ends of them.
    const bool open = !(r && r->passed);
    const int64_t whole = r ? r->need : need(c, p, day_, false);
    return {day_ + int(days * 94 / 100), day_ + int(days * (open ? 106 : 102) / 100) + (open && P.risk >= 80 && (!r || r->pace != Pace::Hurried) ? int(again(whole) / each) : 0) + 14};
}
Span Research::planSpan(int c, int p) const {
    const Row* r = data->of(c, p);
    if (!r) return {};
    const int from = std::max(day_, planned(c, p)), days = r->ready - r->begun;
    return {from + days * 9 / 10, from + days * 115 / 100};
}
int Research::stage(const Run& r) const {
    const int64_t at = r.need > 0 ? r.work * 1000 / r.need : 0;
    for (int i = 0; i < kStages; ++i) if (at < kStage[i]) return i == 3 && !r.passed ? 2 : i;
    return kStages - 1;
}

// ---- The others -----------------------------------------------------------------------------------------------
bool Research::friends(int a, int b) const {
    if (foes(a, b)) return false;
    if (size_t(a) < world_.of.size() && (world_.of[size_t(a)].friends >> b & 1)) return true;
    for (auto& [x, y] : {std::pair{a, b}, std::pair{b, a}}) for (auto& f : data->countries[size_t(x)].friends) if (f.first == y && f.second <= day_) return true;
    return false;
}
int Research::helped(int c, int p, int& by) const {
    int best = 0;
    for (int o = 0; o < int(desks_.size()); ++o) if (o != c) if (const Have* h = has(o, p)) {
        const int age = day_ - h->day;
        const bool meets = size_t(c) < world_.of.size() && (world_.of[size_t(c)].meets >> o & 1);
        const int v = friends(c, o) ? 500 : secret(p) ? 0 : foes(c, o) ? (meets && age >= 60 ? 200 : 0) : age >= 900 ? 300 : 0;       // a friend shares it; the enemy's lies in a field; what is years old can be bought, or read of. Ours
        if (v > best) best = v, by = o;
    }
    return best;
}
void Research::listen(const World&) {
    if (led < 0) return;
    const bool first = heard_.empty();
    const int began = first ? day_ : heard_.front().day;        // the first morning of this war's laboratories
    for (int o = 0; o < int(desks_.size()); ++o) if (o != led) for (auto& h : at(o).have) {
        if (knows(o, h.programme) || (secret(h.programme) && !friends(led, o))) continue;
        const bool meets = size_t(led) < world_.of.size() && (world_.of[size_t(led)].meets >> o & 1);
        const int wait = friends(led, o) ? 10 : meets ? 45 + int(roll(o, h.programme, 3)) * 45 / 1000 : 240 + int(roll(o, h.programme, 4)) * 240 / 1000;
        if (day_ - h.day < wait) continue;
        // News is what has been made since he governs, on the day word of it comes. What was there before has stood in the papers for years; and what a war lets one see all at once, on its first night, his staff knows and need not cry out.
        const bool news = !first && !friends(led, o) && h.day >= began && day_ - h.day - wait <= 14;
        heard_.push_back({o, h.programme, day_});
        if (news) tell({Event::Told, day_, o, h.programme});
    }
}
const Facts& Research::facts(int c, int p) const {
    static const Facts none;
    if (data->programmes[size_t(p)].own >= 0) return data->programmes[size_t(p)].facts;
    if (const Row* r = data->of(c, p)) return r->facts;
    const Row* first = nullptr;
    for (auto& r : data->rows) if (r.programme == p && (!first || r.ready < first->ready)) first = &r;
    return first ? first->facts : none;
}
int Research::best(int c, Key k, int field, bool rumours) const {
    int most = 0, p = -1;
    auto look = [&](int q) { if (field >= 0 && data->programmes[size_t(q)].field != field) return; if (const int v = does(facts(c, q), k); v > most) most = v, p = q; };
    for (auto& h : at(c).have) if (c == led || led < 0 || !rumours || knows(c, h.programme)) look(h.programme);
    if (rumours) for (auto& r : at(c).runs) if (r.passed && rumour(c, r.programme)) look(r.programme);        // its numbers are known when it is shown to somebody: after its trials
    return p;
}
int Research::metres(const int (&q)[3], int front) {
    if (front <= 0) return 2000;
    if (q[0] < front) return 0;
    if (q[1] < front) return 100 + 400 * (q[0] - front) / std::max(1, q[0] - q[1]);
    if (q[2] < front) return 500 + 500 * (q[1] - front) / std::max(1, q[1] - q[2]);
    return std::min(2000, 1000 + 500 * (q[2] - front) / std::max(1, q[1] - q[2]));
}
std::string Research::title(int c, int p) const { const Row* r = data->of(c, p); return r ? r->title : data->programmes[size_t(p)].name; }

// What his staff would begin, and why: his weapons beside those of whoever is no friend, as far as he has heard of them.
std::vector<Proposal> Research::proposals() const {
    std::vector<Proposal> out;
    if (led < 0) return out;
    const int c = led;
    auto open = [&](int p) { const Can k = can(c, p); const Run* r = run(c, p); return k == Can::Begin || k == Can::Teams || (r && !r->teams && span(c, p).last > day_ + 200); };       // also one the ministries are at: a team brings it sooner
    auto taken = [&](int p) { return std::any_of(out.begin(), out.end(), [&](auto& q) { return q.programme == p; }); };
    // The one that does it soonest.
    auto pick = [&](Key k, int least, std::initializer_list<int> fields) {
        int best = -1, soon = 1 << 30;
        for (int p = 0; p < int(data->programmes.size()); ++p) if (open(p) && !taken(p) && std::find(fields.begin(), fields.end(), int(data->programmes[size_t(p)].field)) != fields.end() && does(facts(c, p), k) >= least && (k != Speed || std::any_of(data->programmes[size_t(p)].gives.begin(), data->programmes[size_t(p)].gives.end(), [](auto& g) { return g.what == Fighter; })))
            if (const Span s = span(c, p, run(c, p) ? 1 : 0); s.last < soon) soon = s.last, best = p;
        return best;
    };
    auto among = [&](std::initializer_list<const char*> ids) { for (const char* id : ids) if (const int p = data->programme(id); p >= 0 && open(p) && !taken(p)) return p; return -1; };
    // The strongest of the others in one thing.
    auto theirs = [&](Key k, int field, int& whose, int& by) {
        int most = 0;
        for (int o = 0; o < int(desks_.size()); ++o) if (o != c && !friends(c, o) && !data->countries[size_t(o)].away && !(size_t(o) < world_.of.size() && world_.of[size_t(o)].gone))
            if (const int p = best(o, k, field, true); p >= 0) if (const int v = does(facts(o, p), k); v > most) most = v, whose = o, by = p;
        return most;
    };
    auto mine = [&](Key k, int field) { const int p = best(c, k, field); return p < 0 ? 0 : does(facts(c, p), k); };
    // Somebody of his is at it already.
    auto answered = [&](Key k, int least) { return std::any_of(at(c).runs.begin(), at(c).runs.end(), [&](auto& r) { return r.teams && does(facts(c, r.programme), k) >= least; }); };
    // A country at peace whose people go hungry has other cares than the armour of somebody else's tanks: what brings the bread, what hunger brings, and what everything runs on.
    if (const World::Side s = size_t(c) < world_.of.size() ? world_.of[size_t(c)] : World::Side{}; !s.foes) {
        if (s.bread < 90) if (const int p = among({"lorry"}); p >= 0) out.push_back({p, Proposal::Bread, s.bread, 0, -1, -1});
        if (s.petrol < 150) if (const int p = among({"coalpetrol"}); p >= 0) out.push_back({p, Proposal::Petrol, s.petrol, 0, -1, -1});
        if (s.bread < 90) if (const int p = among({"louse"}); p >= 0) out.push_back({p, Proposal::Lice, s.bread, 0, -1, -1});
        if (out.size() >= 3) return out;
    }
    int whose = -1, by = -1;
    if (const int front = theirs(Front, Tanks, whose, by), ours = std::max(mine(Pierces, Guns), mine(Pierces, Tanks)); front > ours && !answered(Pierces, ours + 5))
        if (int p = pick(Pierces, front, {Guns, Tanks}); p >= 0 || ((p = pick(Pierces, ours + 5, {Guns, Tanks})) >= 0 && facts(c, p).pierce[0] >= front)) out.push_back({p, Proposal::Pierce, front, ours, whose, by});
    if (const int v = theirs(Pierces, -1, whose, by), ours = mine(Front, Tanks); v > ours && !answered(Front, ours + 5))
        if (int p = pick(Front, v, {Tanks}); p >= 0 || (p = pick(Front, ours + 5, {Tanks})) >= 0) out.push_back({p, Proposal::Armour, v, ours, whose, by});
    if (const int v = theirs(Speed, Aircraft, whose, by), ours = mine(Speed, Aircraft); v > ours && !answered(Speed, v + 1))
        if (int p = pick(Speed, v + 1, {Aircraft}); p >= 0 || (p = pick(Speed, ours + 10, {Aircraft})) >= 0) out.push_back({p, Proposal::Speed, v, ours, whose, by});
    const int boat = data->programme("oceanboat");
    const std::string& id = data->countries[size_t(c)].id;
    if (id == "GB" || id == "FR" || id == "US") for (int o = 0; o < int(desks_.size()); ++o) if (o != c && !friends(c, o) && has(o, boat)) if (const int p = among({"corvette", "direction", "hedgehog", "escortcarrier", "asdic"}); p >= 0) { out.push_back({p, Proposal::Boats, 0, 0, o, boat}); break; }
    if (const int p = among({"chain"}); p >= 0) for (int o = 0; o < int(desks_.size()); ++o) if (o != c && !friends(c, o)) if (const int q = best(o, Bombs, Aircraft, true); q >= 0) { out.push_back({p, Proposal::Blind, facts(o, q).bombs, 0, o, q}); break; }
    if (const int p = among({"armyradio", "fieldradio"}); p >= 0) out.push_back({p, Proposal::Orders, 0, 0, -1, -1});
    if (const int p = among({"blood", "surgeons", "penicillin"}); p >= 0) out.push_back({p, Proposal::Wounded, 0, 0, -1, -1});
    if (out.size() < 3) {                                       // what the ministries mean to begin next, sooner
        int next = -1;
        for (auto& r : data->rows) if (r.country == c && planned(c, r.programme) >= 0 && open(r.programme) && !taken(r.programme)) { next = r.programme; break; }
        if (next >= 0) out.push_back({next, Proposal::Usual, planned(c, next), 0, -1, -1});
    }
    if (out.size() > 3) out.resize(3);
    return out;
}

// ---- How it fights ---------------------------------------------------------------------------------------------
void Research::habits(int c, const World::Side& s) {
    Desk& k = at(c);
    const int now = day_ + k.ahead / 3;
    for (int a = 0; a < kArms; ++a) {
        Learning& l = k.arms[a];
        if (!l.own) {
            const Habit *last = nullptr, *before = nullptr;
            for (auto& h : data->habits) if (h.country == c && data->ways[size_t(h.way)].arm == a && h.from <= now) before = last, last = &h;
            const uint8_t drill = l.drill;
            l = {}, l.drill = drill;
            if (!last) continue;
            l.way = int8_t(last->way), l.old = int8_t(before ? before->way : -1);
            l.learnt = int32_t(std::clamp<int64_t>(int64_t(now - last->from) * 1000000 / (last->learnt - last->from), 0, 1000000));
        } else if (l.way >= 0 && l.learnt < 1000000) {
            const int64_t a_day = 1000000 / data->ways[size_t(l.way)].days, how = l.drill == 0 ? 500 : l.drill == 1 ? 1000 : 1600;
            l.learnt = int32_t(std::min<int64_t>(1000000, l.learnt + a_day * how / 1000 * (s.war ? 1500 : 1000) / 1000 * (1000 + std::min(1000, s.losses * 20)) / 1000));
            if (l.learnt >= 1000000 && c == led) tell({Event::Learnt, day_, c, l.way});
        }
    }
}
int Research::learnDays(int c, Arm a) const {
    const Learning& l = at(c).arms[a];
    if (l.way < 0 || l.learnt >= 1000000) return 0;
    const World::Side s = size_t(c) < world_.of.size() ? world_.of[size_t(c)] : World::Side{};
    const int64_t a_day = 1000000 / data->ways[size_t(l.way)].days * (l.drill == 0 ? 500 : l.drill == 1 ? 1000 : 1600) / 1000 * (s.war ? 1500 : 1000) / 1000;
    if (!l.own) for (auto& h : data->habits) if (h.country == c && h.way == l.way && h.learnt > day_ && h.from <= day_ + at(c).ahead / 3) return h.learnt - day_;
    return int((1000000 - l.learnt) / std::max<int64_t>(1, a_day)) + 1;
}

// ---- What it changes ------------------------------------------------------------------------------------------
int Research::gain(const Desk&, const Have& h, int c, const Gain& g) const {
    int64_t there = std::clamp((day_ - h.day) * 1000 / kReach, 0, 1000);
    const Row* r = data->of(c, h.programme);
    if ((!r || h.day < r->ready) && size_t(c) < built.size() && size_t(h.programme) < built[size_t(c)].size())       // where somebody counts, only as far as it has been made
        if (const int made = built[size_t(c)][size_t(h.programme)]; made >= 0) there = std::min<int64_t>(there, std::min(1000, made * 2));
    const int faults = h.faults * std::max(0, kMends - (day_ - h.day)) / kMends;
    return int(g.by * there / 1000 * (1000 - 2 * faults) / 1000);
}
int Research::waySum(const Data& d, int way, Measure m, int learnt, bool half) {
    if (way < 0) return 0;
    int n = 0;
    for (auto& g : d.ways[size_t(way)].gives) if (g.what == m) n += (half && g.by > 0 ? g.by / 2 : g.by) * learnt / 1000;
    return n;
}
// Between two ways an army is good at neither: at the middle a third of what it gains is lost.
static int muddle(int gain, int learnt) { return gain <= 0 ? gain : gain * (1000 - 4 * 333 * (learnt * (1000 - learnt) / 1000) / 1000) / 1000; }
int Research::value(int c, Measure m) const {
    const Desk& k = at(c);
    int v = 1000;
    for (auto& h : k.have) for (auto& g : data->programmes[size_t(h.programme)].gives) if (g.what == m) v += gain(k, h, c, g);
    if (m >= Together) for (const Learning& l : k.arms) if (l.way >= 0) {
        const int part = int(l.learnt / 1000);
        auto half = [&](int way) { const int n = way < 0 ? -1 : data->ways[size_t(way)].needs; return n >= 0 && !has(c, n); };
        v += muddle(waySum(*data, l.way, m, part, half(l.way)) + waySum(*data, l.old, m, 1000 - part, half(l.old)), l.old < 0 ? 1000 : part);
    }
    return v;
}
int Research::then(int c, Measure m) const {
    int v = 1000;
    for (auto& r : data->rows) if (r.country == c && r.ready <= day_) for (auto& g : data->programmes[size_t(r.programme)].gives) if (g.what == m) {
        const int faults = r.faults * std::max(0, kMends - (day_ - r.ready)) / kMends;
        v += int(int64_t(g.by) * std::clamp((day_ - r.ready) * 1000 / kReach, 0, 1000) / 1000 * (1000 - 2 * faults) / 1000);
    }
    if (m >= Together) for (int a = 0; a < kArms; ++a) {
        const Habit *last = nullptr, *before = nullptr;
        for (auto& h : data->habits) if (h.country == c && data->ways[size_t(h.way)].arm == a && h.from <= day_) before = last, last = &h;
        if (!last) continue;
        const int part = int(std::clamp<int64_t>(int64_t(day_ - last->from) * 1000000 / (last->learnt - last->from), 0, 1000000) / 1000);
        auto half = [&](int way) { const int n = way < 0 ? -1 : data->ways[size_t(way)].needs; const Row* r = n < 0 ? nullptr : data->of(c, n); return n >= 0 && !(r && r->ready <= day_); };
        const int old = before ? before->way : -1;
        v += muddle(waySum(*data, last->way, m, part, half(last->way)) + waySum(*data, old, m, 1000 - part, half(old)), old < 0 ? 1000 : part);
    }
    return v;
}
void Research::weigh() {
    edge_.resize(desks_.size() * kMeasures);
    for (int c = 0; c < int(desks_.size()); ++c) for (int m = 0; m < kMeasures; ++m) edge_[size_t(c * kMeasures + m)] = std::clamp(value(c, Measure(m)) * 1000 / std::max(1, then(c, Measure(m))), 500, 2000);
}
int Research::takes(int c, std::string_view shop) const {
    int n = 0;
    for (auto& r : at(c).runs) if (const Programme& p = data->programmes[size_t(r.programme)]; p.shop == shop && stage(r) >= 1) n += p.takes * (r.teams + r.plan);
    for (auto& r : data->rows) if (r.country == c && data->programmes[size_t(r.programme)].shop == shop && day_ >= r.begun + (r.ready - r.begun) * kStage[0] / 1000 && day_ < r.ready) n -= data->programmes[size_t(r.programme)].takes;
    return n;
}
int Research::later(int c, int p, int more) const {
    const Run* r = run(c, p);
    if (!r || r->teams || !r->plan) return 0;
    const int64_t left = std::max<int64_t>(0, r->need - r->work);
    return int(left / std::max(1, slower(c, more)) - left / std::max(1, slower(c)));
}
int Research::due(int c, int p) const {
    if (const Have* h = has(c, p)) return h->day;
    if (const Run* r = run(c, p)) {
        const int64_t each = r->plan && !r->teams ? (c == led ? slower(c) : 1000) * pace(r->pace) / 1000 : int64_t(speed(r->teams + r->plan)) * pace(r->pace) / 1000;
        return each > 0 ? day_ + int((std::max<int64_t>(0, r->need - r->work) + each - 1) / each) : 1 << 20;
    }
    const Row* r = data->of(c, p);
    return r && !dropped(c, p) && r->begun >= day_ ? r->ready - at(c).ahead / 3 : 1 << 20;
}

bool Research::sound() const {
    if (!data || desks_.size() != data->countries.size() || led < -1 || led >= int(desks_.size())) return false;
    const int n = int(data->programmes.size()) + beyond, w = int(data->ways.size());
    if (edge_.size() != desks_.size() * kMeasures || std::any_of(edge_.begin(), edge_.end(), [](int e) { return e < 500 || e > 2000; })) return false;
    for (auto& k : desks_) {
        for (auto& r : k.runs) if (r.programme < 0 || r.programme >= n || r.pace > Pace::Hurried || r.teams > 6 || r.need <= 0 || r.work < 0) return false;
        for (auto& h : k.have) if (h.programme < 0 || h.programme >= n) return false;
        for (int p : k.dropped) if (p < 0 || p >= n) return false;
        for (auto& l : k.arms) if (l.way < -1 || l.way >= w || l.old < -1 || l.old >= w || l.learnt < 0 || l.learnt > 1000000) return false;
        if (k.next < 0 || size_t(k.next) > data->rows.size()) return false;
    }
    for (auto& h : heard_) if (h.country < 0 || h.country >= int(desks_.size()) || h.programme < 0 || h.programme >= n) return false;
    return true;
}
void Data::own(const std::vector<Programme>& all) {
    if (!tables) tables = int(programmes.size());
    programmes.resize(size_t(tables));
    for (auto& p : programmes) std::erase_if(p.after, [&](int a) { return a >= tables; });
    for (auto& p : all) { for (int n : p.needs) programmes[size_t(n)].after.push_back(int(programmes.size())); programmes.push_back(p); }
    row.assign(countries.size() * programmes.size(), -1);
    for (size_t i = 0; i < rows.size(); ++i) row[size_t(rows[i].country) * programmes.size() + size_t(rows[i].programme)] = int(i);
}
void Research::renumber(int from, int by) {
    if (!by) return;
    for (auto& k : desks_) {
        for (auto& r : k.runs) if (r.programme >= from) r.programme += by;
        for (auto& h : k.have) if (h.programme >= from) h.programme += by;
        for (auto& p : k.dropped) if (p >= from) p += by;
    }
    for (auto& h : heard_) if (h.programme >= from) h.programme += by;
}
namespace {
struct Sum {
    uint64_t h = 1469598103934665603ull;
    bool ok = true;
    static constexpr bool reading = false;
    template <class T> void number(T& v) { auto* p = reinterpret_cast<const uint8_t*>(&v); for (size_t i = 0; i < sizeof v; ++i) h = (h ^ p[i]) * 1099511628211ull; }
};
}  // namespace
uint64_t Research::hash() const {
    Sum a;
    const_cast<Research*>(this)->visit(a);
    return a.h;
}
}  // namespace research
