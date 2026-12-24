// The sum. A share of the army goes to the place where it is worth most, less what the place it leaves loses by it, less the way, less what any change of plan costs. It begins with things as they
// stand and not with an empty sheet: so nobody is sent to and fro for a difference that is none, and what is held gives freely.
//
//   worth of one more share there = aim + duty + threat          (threat: 10 points for each time he could be twice as strong as what holds; a place that is held wants nobody)
//   gain of a move                = worth where it goes - worth where it leaves (bare) - price of the way - change
#include "command.hpp"
#include <algorithm>

namespace command {
namespace {
// All ours.
constexpr int kMoves = 80;                                      // shares that can change their place in one plan
constexpr int kThreat = 300;                                    // tenths: beyond eight times as strong it makes no difference
constexpr int kHomeThreat = 50;                                 // the reserve is drawn from places that are held, and strips no front
constexpr int kResolved = 600;                                  // what was resolved comes before everything but a front that breaks
constexpr int kIdle = 150;                                      // whoever is needed nowhere is of more use where the war is decided than at home
constexpr int kFull = 300;                                      // per cent of what would do: more than that is crowding
constexpr int kSea = 60;                                        // what a voyage costs whoever is used to it

int32_t opposite(const Place& p) { return int32_t(int64_t(p.his) * p.likely / 1000); }
int32_t ours(const Doctrine& d, const Place& p, int32_t there) { return int32_t(int64_t(there) * (p.kind == Kind::Home || p.kind == Kind::Abroad ? 100 : 100 + (p.ground - 100) * d.works / 100) / 100) + p.beside; }
int safe(const Doctrine& d, const Place& p) { return p.kind == Kind::Home || p.kind == Kind::Shore ? 100 : d.safe; }
bool held(const Doctrine& d, const Place& p, int32_t there) { return int64_t(ours(d, p, there)) * 100 >= int64_t(opposite(p)) * safe(d, p); }

// Where the war is decided: the front, or the neutral border, with most behind it; whoever has neither fights where his ally does.
int decides(const std::vector<Place>& places) {
    int best = -1;
    for (const bool abroad : {false, true}) for (size_t i = 0; i < places.size() && (best < 0 || !abroad); ++i) if (const Place& p = places[i]; abroad ? p.kind == Kind::Abroad && p.duty > 0 : p.kind == Kind::Front || p.kind == Kind::Gate)
        if (best < 0 || (abroad ? p.aim + p.duty > places[size_t(best)].aim + places[size_t(best)].duty : opposite(p) > opposite(places[size_t(best)]))) best = int(i);
    return best;
}
struct Sum {
    const Doctrine& d;
    const std::vector<Place>& p;
    int32_t share;
    int main;
    int good(size_t i, int32_t there) const {                   // of one more share when so much is there
        const Place& q = p[i];
        if (there + share / 2 >= q.room) return 0;
        if (there < q.takes) return kResolved;
        if (there + share / 2 < q.wish) return std::max(int(q.aim), worth(d, q, there));
        if (needs(d, q) - there < share / 3 && int(i) != main) return 0;           // for so few nobody sets out
        if (const int w = worth(d, q, there); w > 0) return w;
        return int(i) == main && there < std::max<int64_t>(q.takes, int64_t(needs(d, q)) * kFull / 100) ? kIdle : 0;
    }
    int price(size_t a, size_t b) const {
        const int far = std::max(std::abs(p[a].x - p[b].x), std::abs(p[a].y - p[b].y));
        return std::min(120, far * 2 / 5) + (p[a].sea != p[b].sea ? kSea * d.ships / 100 : 0);
    }
    bool gives(size_t a, const std::vector<int32_t>& x) const { return x[a] - share >= p[a].stays && x[a] >= share; }
    int gain(size_t a, size_t b, const std::vector<int32_t>& x, int change) const { return good(b, x[b]) - good(a, x[a] - share) - price(a, b) - change; }
    // The best move there is, -1: none is worth it.
    int best(const std::vector<int32_t>& x, int change, size_t& from, size_t& to) const {
        int most = 0;
        bool any = false;
        for (size_t b = 0; b < p.size(); ++b) if (good(b, x[b]) > change) for (size_t a = 0; a < p.size(); ++a) if (a != b && gives(a, x)) if (const int g = gain(a, b, x, change); g > most) most = g, from = a, to = b, any = true;
        return any ? most : -1;
    }
};
}  // namespace

int log2of(int64_t a, int64_t b) {
    a = std::max<int64_t>(1, a), b = std::max<int64_t>(1, b);
    int whole = 0;
    while (a >= 2 * b) b *= 2, ++whole;
    while (a < b) a *= 2, --whole;
    int64_t x = (a << 20) / b, part = 0;                        // 1 to 2, twenty bits behind the point
    for (int i = 0; i < 10; ++i) { x = x * x >> 20; part *= 2; if (x >= int64_t(2) << 20) x >>= 1, ++part; }
    return whole * 100 + int(part * 100 / 1024);
}

int32_t needs(const Doctrine& d, const Place& p) {
    const int64_t enough = int64_t(opposite(p)) * safe(d, p) / 100 - p.beside;
    const int ground = p.kind == Kind::Home || p.kind == Kind::Abroad ? 100 : 100 + (p.ground - 100) * d.works / 100;
    return int32_t(std::clamp<int64_t>((enough * 100 + ground - 1) / std::max(10, ground), 0, p.room));
}
int worth(const Doctrine& d, const Place& p, int32_t there) {
    if (held(d, p, there) || there >= p.room) return 0;
    return std::max(0, p.aim + p.duty + std::clamp(log2of(opposite(p), ours(d, p, there)), -kThreat, p.kind == Kind::Home ? kHomeThreat : kThreat));
}

Plan make(const Doctrine& d, const std::vector<Place>& places, int32_t share, bool event) {
    Plan plan;
    plan.share = share = std::max(1, share);
    const Sum sum{d, places, share, decides(places)};
    const int change = event ? kChangeAtOnce : kChange;
    const size_t n = places.size();
    std::vector<int32_t> x(n);
    for (size_t i = 0; i < n; ++i) x[i] = places[i].here;
    std::vector<int32_t> flow(n * n);
    std::vector<int16_t> next(n, -1);
    for (int k = 0; k < kMoves; ++k) {
        size_t a = 0, b = 0;
        if (sum.best(x, change, a, b) < 0) break;
        // Who else would have had it?
        int second = 0;
        for (size_t o = 0; o < n; ++o) if (o != b && o != a && !(flow[b * n + o] > 0)) if (const int g = sum.gain(a, o, x, change); g > second) second = g, next[b] = int16_t(o);
        x[a] -= share, x[b] += share, plan.moved += share;
        const int32_t back = std::min(share, flow[b * n + a]);           // what came from there a moment ago stays there
        flow[b * n + a] -= back, flow[a * n + b] += share - back;
    }
    for (size_t i = 0; i < n; ++i) {
        const Place& p = places[i];
        Line l;
        l.id = p.id, l.kind = p.kind, l.here = p.here, l.wants = x[i], l.needs = needs(d, p), l.aim = p.aim, l.duty = p.duty;
        l.task = p.kind == Kind::Home ? Task::Keep : p.takes > 0 ? p.begun ? Task::Attack : Task::Prepare : p.wish > 0 ? Task::Prepare : p.kind == Kind::Abroad ? Task::Help : Task::Hold;
        const int32_t now = ours(d, p, p.here);
        l.threat = int16_t(std::clamp(log2of(opposite(p), now), -900, 900)), l.worth = int16_t(sum.good(i, x[i]));
        l.ratio = int16_t(std::min<int64_t>(999, int64_t(opposite(p)) * 100 / std::max(1, now)));
        int32_t most = 0;
        for (size_t o = 0; o < n; ++o) for (const int32_t f : {flow[o * n + i], flow[i * n + o]}) if (f > most) most = f, l.with = places[o].id, l.flow = f;
        if (next[i] >= 0) l.next = places[size_t(next[i])].id;
        // How much stronger would he have to be there before more went?
        if (p.kind != Kind::Home && p.his > 0) for (const int f : {110, 125, 150, 200, 300, 400}) {
            std::vector<Place> other = places;
            other[i].his = int32_t(std::min<int64_t>(1 << 28, int64_t(p.his) * f / 100));
            const Sum then{d, other, share, decides(other)};
            bool goes = false;
            for (size_t o = 0; o < n && !goes; ++o) goes = o != i && then.gives(o, x) && then.gain(o, i, x, kChange) > 0;
            if (goes) { l.turns = int16_t(f); break; }
        }
        plan.lines.push_back(l);
    }
    return plan;
}

Draw draw(const Doctrine& d, const std::vector<Place>& places, int32_t share, size_t to, int32_t takes) {
    share = std::max(1, share);
    const Sum sum{d, places, share, decides(places)};
    Draw out;
    std::vector<int32_t> x(places.size());
    for (size_t i = 0; i < places.size(); ++i) x[i] = places[i].here;
    for (int k = 0; k < 2 * kMoves && x[to] < takes; ++k) {
        int least = 1 << 20;
        size_t from = places.size();
        for (size_t a = 0; a < places.size(); ++a) if (a != to && sum.gives(a, x)) if (const int g = (int(a) == sum.main ? worth(d, places[a], x[a] - share) : sum.good(a, x[a] - share)) + sum.price(a, to) / 4; g < least) least = g, from = a;
        if (from == places.size()) break;
        x[from] -= share, x[to] += share;
        if (const int w = worth(d, places[from], x[from]); w > out.bare) out.bare = int16_t(w), out.from = places[from].id;
    }
    out.has = x[to], out.can = x[to] >= takes;
    return out;
}

const Doctrine& of(const std::vector<Doctrine>& all, const std::string& id) {
    static const Doctrine none;
    for (auto& d : all) if (d.id == id) return d;
    for (auto& d : all) if (d.id == "*") return d;
    return none;
}
}  // namespace command
