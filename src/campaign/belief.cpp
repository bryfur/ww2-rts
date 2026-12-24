// What a country believes of the others: docs/intelligence.md. On one side its cards (Campaign::known): one for each foreign division it has ever heard of, with the trust that is left in it. On the other
// an estimate of the whole army (reckon()), with an error of its own. What the cards do not place of that is spread over where it could be (haunt()): behind the fronts, along the borders, in the garrison
// towns, and never where one looks oneself. believed() is both together, and the one way for a sum to learn of somebody else's divisions.
// Move enemy divisions that nobody has seen: none of this changes until a report does (test_blind).
#include "campaign.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace campaign {
namespace {
// All ours.
constexpr double kHalf = 21, kMarched = 4, kFiled = 8;          // days after which half of the trust in a card is gone: seen where it stood; seen on the march; from the files of peace, once there is war
constexpr int kMonth = 30 * 24, kFights = 3 * 24;               // hours for which an estimate holds
constexpr double kErr = 0.10;                                   // an ordinary service and an ordinary country: so far it may be out, and half as far again
constexpr double kBehind = 0.7, kNeighbours = 0.45, kPeace = 0.2;        // of those nobody has found: along the fronts of a country at war; along its borders when it has no front by land; and in peace. The others are in the towns
constexpr double kGate = 0.3, kWatch = 0.08;                    // a border by which its enemy could come through a neutral, and any other: against a front
constexpr double kLine = 0.45, kNear = 0.25, kDeep = 0.3;       // on the line itself, 32 km and 72 km behind it
constexpr int kSamples = 12, kTowns = 16;                       // places of a border; towns
constexpr double kLooked = 21 * 24;                              // hours after which a place that was photographed says nothing any more

int size(const Type& t) { return t.men >= 9000 ? 10 : t.men >= 7000 ? 7 : 3; }         // tenths of a division, as in supreme.cpp
// Chance that does not go with the hour: how far this staff is wrong about that country.
double fixed(uint64_t seed, int a, int b, int k) {
    uint64_t h = seed * 0x9e3779b97f4a7c15ull ^ uint64_t(a * 4096 + b) * 0xbf58476d1ce4e5b9ull ^ uint64_t(k + 1) * 0x94d049bb133111ebull;
    h ^= h >> 30, h *= 0xbf58476d1ce4e5b9ull, h ^= h >> 27, h *= 0x94d049bb133111ebull, h ^= h >> 31;
    return double(h >> 40) / 8388608.0 - 1;
}
}  // namespace

const Bureau& Campaign::bureau(uint8_t n) const {
    static const Bureau none;
    return !services ? none : services->of(cabinets && cabinets.power[n] >= 0 ? cabinets.data->powers[size_t(cabinets.power[n])].id : "*");
}
bool Campaign::pictures(uint8_t n) const { return n && !nations[n].name.empty() && !nations[n].fallen && (n == player || war(n) || (cabinets && cabinets.power[n] >= 0)); }

double Campaign::trust(const Report& r) const {
    if (r.cell < 0) return 0;
    const double days = double(std::max(0, hour - r.hour)) / 24;
    return std::exp2(-days / (r.flags & Report::Peace ? kFiled : r.heading >= 0 ? kMarched : kHalf));
}


const Estimate& Campaign::reckoned(uint8_t by, uint8_t of) const { static const Estimate none; return by < estimates.size() && of < estimates[by].size() ? estimates[by][of] : none; }

// ---- The whole of a foreign army ---------------------------------------------------------------------------------------------
std::vector<int64_t> Campaign::soon(int days) const {           // men there so many days after an order, thirty at the most: fortress troops count half
    std::vector<int64_t> soon(kNations);
    std::vector<int> size(waves.size()), at(waves.size());
    if (days < 30) for (auto& u : units) if (!u.gone_() && u.ready >= kNever && u.wave >= 0) { int w = 0; for (size_t k = 0; k < waves.size(); ++k) if (waves[k].nation == u.nation && w++ == u.wave) ++size[k]; }
    for (auto& u : units) if (!u.gone_()) {
        const int64_t m = u.state == State::Mobilising || u.afoot ? std::max(u.men, u.start * 9 / 10) : u.men;
        // Who has not been called could still be there in thirty days, if his wave can.
        bool can = u.ready <= hour + days * 24;
        if (u.ready >= kNever && u.wave >= 0) {                 // the divisions of a wave come one after the other, from its first day to its last
            int w = 0;
            for (size_t k = 0; k < waves.size(); ++k) if (const Wave& q = waves[k]; q.nation == u.nation && w++ == u.wave) can = q.last <= 60 && (days >= 30 || (q.first + (q.last - q.first) * at[k]++ / std::max(1, size[k] - 1) + 1) / 2 <= days);
        }
        if (can) soon[u.nation] += types[size_t(u.type)].kind == Type::Fortress ? m / 2 : m;
    }
    return soon;
}

void Campaign::reckon() {
    std::vector<uint8_t> by_;
    for (int n = 1; n < here(); ++n) if (pictures(uint8_t(n))) by_.push_back(uint8_t(n));
    if (estimates.size() != kNations) estimates.assign(kNations, {}), openBooks();
    if (known.size() != kNations) known.resize(kNations);
    haunt();
    std::vector<Estimate> all;
    for (uint8_t n : by_) {
        if (known[n].size() != units.size()) known[n].resize(units.size());
        auto& mine = estimates[n];
        if (mine.size() != kNations) mine.assign(kNations, {});
        for (int k = 1; k < here(); ++k) if (const auto o = uint8_t(k); o != n && !nations[o].name.empty()) {
            Estimate& e = mine[o];
            if (e.hour >= 0 && (enemies(n, o) ? hour < e.hour + kFights : hour < e.hour + kMonth / 2 || (hour / 24 + n * 7 + o) % 30)) continue;       // each on its own day of the month
            if (all.empty()) all = counted();
            const Bureau& me = bureau(n), &him = bureau(o);
            const bool alone = std::any_of(envoys.begin(), envoys.end(), [&](auto& q) { return q.by == n && q.of == o && q.gone >= 0; });
            int reads = 0;
            for (auto& q : keys) if (q.by == n && q.of == o) reads = q.reads;
            const double wide = friends(n, o) ? 0 : std::min(0.35, kErr * him.guard / std::max<int>(20, me.craft) * (enemies(n, o) ? 0.8 : alone ? 1.6 : 1) * (1 - 0.5 * reads / 1000));
            const double f = 1 + wide * (1.5 * fixed(seed, n, o, 0) + 0.5 * fixed(seed, n, o, 1 + hour / kMonth));
            const bool first = e.hour < 0;
            const Estimate was = e;
            e = all[o];
            for (int32_t* v : {&e.whole, &e.strength, &e.soon, &e.later, &e.coming, &e.divisions, &e.men30}) *v = int32_t(std::lround(*v * f));
            // Nobody throws his own figure away for a new one: it goes half the way a month, and at once where one fights and counts prisoners.
            if (!first && !enemies(n, o) && !friends(n, o)) { auto half = [](int32_t& now, int32_t then) { now = (now + then) / 2; }; half(e.whole, was.whole), half(e.strength, was.strength), half(e.soon, was.soon), half(e.later, was.later), half(e.coming, was.coming), half(e.divisions, was.divisions), half(e.men30, was.men30); }
            e.hour = hour;
        }
    }
}

// What there is. Nobody is shown this: it goes through the error of each service, and on its day only.
std::vector<Estimate> Campaign::counted() const {
    std::vector<Estimate> all(kNations);
    std::vector<double> whole(kNations), strength(kNations), soon(kNations), later_(kNations), coming(kNations);
    for (const Unit& u : units) if (const Type& t = types[size_t(u.type)]; !u.gone_() && !t.local && t.kind != Type::Fortress) {
        const double w = potential(u);
        const bool field = u.inField() && u.state != State::Mobilising;
        whole[u.nation] += w, all[u.nation].divisions += size(t);
        strength[u.nation] += u.state == State::OnShip ? 0 : u.state == State::Mobilising ? war(u.nation) && u.ready > hour + 30 * 24 ? 0 : w / 2 : double(power(u, false)) / (1 - std::min(0.9, double(u.away) / 1000));
        if (field || u.ready <= hour + 30 * 24) soon[u.nation] += w;
        if (field || u.ready <= hour + 150 * 24) later_[u.nation] += w;
    }
    for (size_t i = 0; i < later.size(); ++i) if (const Unit& u = later[i]; (i >= joined.size() || !joined[i]) && u.ready <= hour + 150 * 24 && types[size_t(u.type)].kind != Type::Fortress) coming[u.nation] += potential(u);
    const auto men = this->soon(30);
    for (size_t o = 1; o < size_t(here()); ++o) {
        Estimate& e = all[o];
        e.whole = int32_t(std::lround(10 * whole[o])), e.strength = int32_t(std::lround(10 * strength[o])), e.soon = int32_t(std::lround(10 * soon[o])), e.later = int32_t(std::lround(10 * later_[o])), e.coming = int32_t(std::lround(10 * coming[o]));
        e.men30 = nations[o].name.empty() ? 0 : int32_t((men[o] + listed(uint8_t(o), 30)) * 10 / 15000);        // states.cpp, view()
    }
    return all;
}
Estimate Campaign::force_(uint8_t n, uint8_t o) const { const Estimate& e = reckoned(n, o); return reports && e.hour >= 0 && !friends(n, o) ? e : counted()[o]; }

// Where the divisions of a country can be that nobody has found, as anybody with a map and a newspaper would say: ten thousandths of them. Not a word of where they are.
void Campaign::haunt() {
    const Ground& g = *ground;
    if (haunts.size() != kNations) haunts.assign(kNations, {});
    std::vector<std::vector<int32_t>> edge(size_t(kHolders) * kHolders);                 // [a * kHolders + b]: squares of a beside b
    std::vector<uint8_t> has(kNations);
    for (int c : g.landCells) if (const uint8_t a = owner[size_t(c)]) {
        has[a] = 1;
        if (g.x(c) + 1 < g.w) if (const uint8_t b = owner[size_t(c) + 1]; b != a && b && g.land[size_t(c) + 1]) edge[size_t(a) * kHolders + b].push_back(c), edge[size_t(b) * kHolders + a].push_back(c + 1);
        if (c + g.w < int(g.size())) if (const uint8_t b = owner[size_t(c + g.w)]; b != a && b && g.land[size_t(c + g.w)]) edge[size_t(a) * kHolders + b].push_back(c), edge[size_t(b) * kHolders + a].push_back(c + g.w);
    }
    // How strong everybody takes a country to be: the men it had when the war began, or has.
    auto weight = [&](int b) { return double(std::max(nations[size_t(b)].start, 20000)); };
    for (int a = 1; a < kHolders; ++a) {                            // of those who hold land
        haunts[size_t(a)].clear();
        if (nations[size_t(a)].name.empty() || nations[size_t(a)].fallen) continue;
        std::vector<std::pair<double, int>> sides;              // how much, and beside whom
        double sum = 0;
        bool front = false;
        for (int b = 1; b < kHolders; ++b) if (b != a && !friends(uint8_t(a), uint8_t(b)) && !edge[size_t(a) * kHolders + size_t(b)].empty()) {
            double w = 0;
            if (enemies(uint8_t(a), uint8_t(b))) w = nations[size_t(b)].fallen ? 0.02 * weight(b) : (front = true, weight(b));
            else {
                w = kWatch * weight(b);
                for (int e : at_war_) if (e < kHolders && enemies(uint8_t(a), uint8_t(e)) && !nations[size_t(e)].fallen && !edge[size_t(b) * kHolders + size_t(e)].empty()) w = std::max(w, kGate * weight(e));
            }
            sides.push_back({w, b}), sum += w;
        }
        std::vector<std::pair<double, int32_t>> out;
        const double part = sides.empty() ? 0 : front ? kBehind : war(uint8_t(a)) ? kNeighbours : kPeace;
        for (auto [w, b] : sides) {
            auto& l = edge[size_t(a) * kHolders + size_t(b)];
            const int many = std::min<int>(kSamples, int(l.size()));
            for (int i = 0; i < many; ++i) {
                const int32_t c = l[l.size() * size_t(2 * i + 1) / size_t(2 * many)];
                const double v = part * w / sum / many;
                int dx = 0, dy = 0;                             // away from him
                for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && owner[size_t(q)] == b) dx -= kDx[d], dy -= kDy[d];
                dx = std::clamp(dx, -1, 1), dy = std::clamp(dy, -1, 1);
                auto behind = [&](int far) { for (; far > 0; --far) if (const int x = g.x(c) + dx * far, y = g.y(c) + dy * far; x >= 0 && y >= 0 && x < g.w && y < g.h) if (const int q = y * g.w + x; g.land[size_t(q)] && friends(uint8_t(a), owner[size_t(q)])) return int32_t(q); return c; };
                out.push_back({v * kLine, c}), out.push_back({v * kNear, behind(4)}), out.push_back({v * kDeep, behind(9)});
            }
        }
        std::vector<std::pair<int, int32_t>> towns;
        for (auto& t : g.cities) if (t.people >= 15 && law[size_t(t.cell)] == a && friends(uint8_t(a), owner[size_t(t.cell)])) towns.push_back({-t.people, t.cell});
        std::sort(towns.begin(), towns.end());
        if (towns.size() > size_t(kTowns)) towns.resize(size_t(kTowns));
        double people = 0;
        for (auto& [p, c] : towns) people += std::sqrt(double(-p));
        for (auto& [p, c] : towns) out.push_back({(1 - (sides.empty() ? 0 : part)) * std::sqrt(double(-p)) / people, c});
        std::sort(out.begin(), out.end(), [](auto& x, auto& y) { return x.second != y.second ? x.second < y.second : x.first < y.first; });
        double all = 0;
        for (auto& [v, c] : out) all += v;
        for (auto& [v, c] : out) {
            const auto w = int32_t(std::lround(10000 * v / std::max(1e-9, all)));
            if (w <= 0) continue;
            if (!haunts[size_t(a)].empty() && haunts[size_t(a)].back().cell == c) haunts[size_t(a)].back().weight += w; else haunts[size_t(a)].push_back({c, w});
        }
    }
}

// ---- The picture ----------------------------------------------------------------------------------------------------------------
std::vector<Campaign::Seen> Campaign::believed(uint8_t n, bool works) const {
    std::vector<Seen> out;
    out.reserve(units.size());
    if (!reports || n >= estimates.size() || estimates[n].empty() || known[n].size() > units.size()) {              // the truth: for comparison, and until the first morning
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; !u.gone_() && u.state != State::OnShip && !friends(n, u.nation)) {
            const Type& t = types[size_t(u.type)];
            if (t.local || (t.kind == Type::Fortress && !works)) continue;
            Seen s;
            s.cell = u.cell, s.nation = u.nation, s.whole = int32_t(std::lround(10 * potential(u))), s.men = int16_t(u.men / 100), s.size = int16_t(size(t)), s.fast = t.motorised, s.works = t.kind == Type::Fortress, s.unit = int32_t(i);
            s.strength = u.state == State::Mobilising ? war(u.nation) && u.ready > hour + 30 * 24 ? 0 : s.whole / 2 : int32_t(std::lround(10 * double(power(u, false)) / (1 - std::min(0.9, double(u.away) / 1000))));
            out.push_back(s);
        }
        return out;
    }
    const auto& mine = known[n];
    const auto& whole = estimates[n];
    std::vector<double> placed(kNations);
    for (size_t i = 0; i < mine.size(); ++i) if (const Report& r = mine[i]; r.cell >= 0) {
        const Unit& u = units[i];                               // read only for what never changes: its country and its kind
        if (friends(n, u.nation) || nations[u.nation].fallen) continue;
        const Type& t = types[size_t(u.type)];
        if (t.local || (t.kind == Type::Fortress && !works)) continue;
        const Estimate& e = whole[u.nation];
        Seen s;
        s.cell = r.cell, s.nation = u.nation, s.fast = t.motorised, s.works = t.kind == Type::Fortress, s.unit = int32_t(i), s.age = std::max(0, hour - r.hour);
        const double full = 10 * (double(t.men) / 1000 + t.guns * 0.11 + t.tanks * 0.045) * (1 + double(nations[u.nation].skill) / 100);      // potential() of one of middling experience
        const double sure = s.works || (r.flags & Report::Peace && !war(u.nation)) ? 1 : trust(r);
        if (sure < 0.05) continue;
        s.whole = int32_t(std::lround(full * sure)), s.strength = int32_t(std::lround(double(r.power) * sure)), s.men = int16_t(std::lround(double(r.men) * sure)), s.size = int16_t(std::lround(size(t) * sure));
        if (r.power <= 0) s.strength = e.whole > 0 ? int32_t(int64_t(s.whole) * e.strength / e.whole) : s.whole;
        if (!s.works) placed[u.nation] += s.whole;
        out.push_back(s);
    }
    // And what must be somewhere: not where our own look and find nobody.
    for (int o = 1; o < here(); ++o) if (const Estimate& e = whole[size_t(o)]; e.whole > 0 && !friends(n, uint8_t(o)) && !nations[size_t(o)].fallen) {
        const double rest = double(e.whole) - placed[size_t(o)];
        if (rest < 0.02 * e.whole || rest < 5) continue;
        std::vector<std::pair<int32_t, double>> places;
        double sum = 0;
        const bool foe = enemies(n, uint8_t(o));
        for (auto& h : size_t(o) < haunts.size() ? haunts[size_t(o)] : std::vector<Haunt>{}) {
            double v = h.weight;
            if (foe) { double looks = 0; for (int y = -2; y <= 2; ++y) for (int x = -2; x <= 2; ++x) if (const int qx = ground->x(h.cell) + x, qy = ground->y(h.cell) + y; qx >= 0 && qy >= 0 && qx < ground->w && qy < ground->h) for (int j : at(qy * ground->w + qx)) if (const Unit& u = units[size_t(j)]; friends(n, u.nation) && u.state != State::Mobilising) looks = std::max(looks, calms && still(u) ? double(knows(u, h.cell)) / 1000 : 1.0); v *= 1 - looks; }
            else if (!rim_.empty() && rim_[size_t(h.cell)].has(n)) v *= 0.3;
            for (auto& f : flights) if (f.done >= 0 && (f.by == n || friends(n, f.by)) && ground->apart(f.cell, h.cell) <= 5) v *= std::min(1.0, double(hour - f.done) / kLooked);
            if (v > 0) places.push_back({h.cell, v}), sum += v;
        }
        if (places.empty()) { if (seat(uint8_t(o)) < 0) continue; places.push_back({seat(uint8_t(o)), 1}), sum = 1; }
        const double each = double(std::max(1, e.divisions)) / std::max(1, e.whole);
        for (auto [c, v] : places) {
            Seen s;
            s.cell = c, s.nation = uint8_t(o), s.whole = int32_t(std::lround(rest * v / sum)), s.age = 1 << 20;
            s.strength = int32_t(int64_t(s.whole) * e.strength / e.whole), s.size = int16_t(std::lround(s.whole * each)), s.men = int16_t(s.size * 14);
            if (s.whole > 0) out.push_back(s);
        }
    }
    return out;
}

// ---- The borders of peace -------------------------------------------------------------------------------------------------------
// Whose land is within 16 km of a square. At the end of every hour, and for a war read from a file: only what has changed hands is looked at again.
void Campaign::rims() {
    const Ground& g = *ground;
    auto look_ = [&](int q) { Holders all; for (int y = std::max(0, g.y(q) - 2); y <= std::min(g.h - 1, g.y(q) + 2); ++y) for (int x = std::max(0, g.x(q) - 2); x <= std::min(g.w - 1, g.x(q) + 2); ++x) if (const size_t k = size_t(y * g.w + x); g.land[k] && owner[k]) all.add(owner[k]); rim_[size_t(q)] = all; };
    if (rim_.size() != g.size() || rimOf_.size() != g.size()) {
        rim_.assign(g.size(), {}), rimOf_ = owner, wideAt_ = -1;
        for (int c : g.landCells) look_(c);
        return;
    }
    for (int row = 0; row < g.h; ++row) if (const size_t from = size_t(row) * size_t(g.w); std::memcmp(&owner[from], &rimOf_[from], size_t(g.w))) for (int x = 0; x < g.w; ++x) if (const size_t c = from + size_t(x); owner[c] != rimOf_[c]) {
        rimOf_[c] = owner[c], wideAt_ = -1;
        for (int qy = std::max(0, row - 2); qy <= std::min(g.h - 1, row + 2); ++qy) for (int qx = std::max(0, x - 2); qx <= std::min(g.w - 1, x + 2); ++qx) if (const int q = qy * g.w + qx; g.land[size_t(q)]) look_(q);
    }
}
// Everybody sees what stands within 16 km of his land, whoever it is for; attachés see when a garrison has left its barracks, and that somebody new has moved in.
void Campaign::watchBorders() {
    const Ground& g = *ground;
    if (hour % 24 != 5) return;
    Nations who;
    for (int n = 1; n < here(); ++n) if (pictures(uint8_t(n)) && known[size_t(n)].size() == units.size()) who.add(n);
    auto about = [](double v, float chance) { return int16_t(std::min(30000.0, v * (0.75 + 0.5 * double(chance)))); };
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        const bool field = u.inField();
        const Holders here = field ? rim_[size_t(u.cell)] : Holders{};
        for (int o : who) {
            const auto n = uint8_t(o);
            if (friends(n, u.nation) || enemies(n, u.nation)) continue;          // whom it fights it watches otherwise: look()
            Report& r = known[n][i];
            const bool lie = r.flags & Report::Lie;
            if (here.has(n)) {
                if (unit(int(i), 320, n) >= 0.5f * float(bureau(n).craft) / 100) continue;
                if (lie) unmasked(n, int(i), true);
                const bool settled = r.cell == u.cell && (r.flags & Report::Peace);
                r = {u.cell, hour, about(double(power(u, false)) * 10, unit(int(i), 321, n)), about(double(u.men) / 100, unit(int(i), 322, n)), int8_t(u.next >= 0 ? g.direction(u.cell, u.next) : -1),
                     uint8_t((r.flags & Report::Named) | Report::Kind | (settled ? Report::Peace : 0) | (unit(int(i), 323, n) < 0.2f ? Report::Named : 0))};
            } else if (r.cell >= 0 && rim_[size_t(r.cell)].has(n) && (!field || u.cell != r.cell)) {         // looked, and it was not there
                if (unit(int(i), 324, n) < 0.4f) { if (lie) unmasked(n, int(i), true); r = {}; }
            } else if (!war(u.nation) && std::none_of(envoys.begin(), envoys.end(), [&](auto& q) { return q.by == n && q.of == u.nation && q.gone >= 0; })) {
                const float open = float(bureau(n).craft) / float(std::max<int>(20, bureau(u.nation).guard));
                if (r.cell >= 0 && !lie && (!field || g.apart(u.cell, r.cell) > 5)) { if (unit(int(i), 325, n) < 0.05f * open) r = {}; }
                else if (r.cell < 0 && field && u.train == Rail::None && u.next < 0 && unit(int(i), 326, n) < 0.01f * open)
                    r = Report{u.cell, hour, about(double(power(u, false)) * 10, unit(int(i), 321, n)), about(double(std::max(u.men, u.start)) / 100, unit(int(i), 322, n)), -1, uint8_t(Report::Peace | Report::Kind | Report::Named)}.from(Report::Attache);
            }
        }
    }
}
}  // namespace campaign
