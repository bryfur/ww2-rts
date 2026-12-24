// The supreme command of every country, by one set of rules (PLAN-strategy.md, step 2). Before it each of three staffs reckoned for its own question with the one army they all drew on, and the
// government with none of it: so Germany went to war with Norway in the middle of a Russian war, and began that one in August.
// Three parts. It finds the theatres on the map and makes the picture (picture(), believed()); the sum shares the army out between them (src/command); and what comes of it stands in a book in which
// each division has one task. It orders nobody about: general.cpp, assemble.cpp, resolve.cpp, offensive.cpp and allies.cpp move the divisions as they always did, and ask here whom they may take and
// how much is wanted where: spares(), lets(), cost(), told(). The government is answered for each war it thinks of (answers_(), states::Can).
// Once a week in war, each country on its own day, once a month in peace, and at once when something has happened. Nothing here names a country, a date or a place.
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <bit>
#include <cmath>

namespace campaign {
namespace {
using command::Kind;

// All ours.
constexpr int kNear = 30, kFurther = 60;                        // squares, 240 and 480 km: he is there within days, and within weeks
constexpr double kSome = 0.6, kRest = 0.3;                      // of those who are further off, and of the others whom he can bring by rail in thirty days, where he may come at several places
constexpr int kMonthly = 30;                                    // days
constexpr double kBinds = 0.5;                                  // of an army that is at war with him, so many of his divisions stand before it
constexpr int kAsks = 40;                                       // thousandths: whoever may come so likely has his theatre, be his army large or small
constexpr int kReach = 20, kBehind = 14, kCoast = 10;           // squares behind a front, a border at peace, a coast: whoever stands there belongs to it
constexpr int kOld = 6;                                         // squares further off a division may stand and still belong to the theatre it was in
constexpr int kLong = 100;                                      // squares of front: one theatre
constexpr int kShort = 5;                                       // fewer join their neighbour
constexpr int kMost = 7;                                        // theatres by land
constexpr int kThin = 24;                                       // squares by which one is known
constexpr int kDwarf = 15;                                      // whoever is so many times weaker is no danger
constexpr int kStep = 2;                                        // squares: pieces so near one another hang together
constexpr int kOver = 20;                                       // squares, 160 km: across the water
constexpr double kThrough = 0.6;                                // that he comes through a neutral country as flat as Belgium
constexpr int kLeast = 20;                                      // tenths of divisions: less is no theatre
constexpr int kAcross = 80;                                     // tenths of divisions for a coast across from him, and half as many as he has there: allies.cpp had it first
constexpr int kStays = 21 * 24;                                 // hours for which nobody is sent on who has just been sent: general.cpp
constexpr int kWeek = 7, kMonth = 30, kBroken = 3;              // days between two plans: in war, in peace, and while the enemy is in the country
constexpr int kLost = 12;                                       // squares of its land in his hands: general.cpp
constexpr double kNeed = 1.3;                                   // of his army an attack on him takes: States::unready
constexpr double kStrikes = 1.5, kSmall = 2.5;                  // offensive.cpp and resolve.cpp, for the same
constexpr int kLoads = 4;                                       // divisions a day
constexpr int kPlans = 240;                                     // days ahead of an attack that has its day: assemble.cpp
constexpr int kSpare = 7;                                       // days before the autumn mud by which a campaign has to be over, for it comes in some years earlier. Ours
constexpr int kStart = 28;                                      // days that any campaign takes beside the way: to break in, to encircle, to rest
constexpr int kOrder = 6;                                       // of names in one sentence at the most

std::string the(const std::string& n) { return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
std::string upper(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
std::string together(const std::vector<std::string>& l) { std::string s; for (size_t i = 0; i < l.size(); ++i) s += (!i ? "" : i + 1 == l.size() ? " and " : ", ") + l[i]; return s; }
int size(const Type& t) { return t.men >= 9000 ? 10 : t.men >= 7000 ? 7 : 3; }         // tenths of a division
uint64_t mix(uint64_t h, uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); h ^= h >> 30, h *= 0xbf58476d1ce4e5b9ull; return h ^ h >> 27; }
}  // namespace

const command::Doctrine& Campaign::doctrine(uint8_t n) const {
    static const std::vector<command::Doctrine> none;
    return command::of(doctrines ? *doctrines : none, cabinets && cabinets.power[n] >= 0 ? cabinets.data->powers[size_t(cabinets.power[n])].id : "*");
}

// ---- The picture ------------------------------------------------------------------------------------------------------------
// Who stands where is belief.cpp's to say.
// How likely it is that this neutral attacks it one day, thousandths. Its government's alarm says it, less where they have signed something; whoever has put a claim to it is as good as come.
int Campaign::likely(uint8_t n, uint8_t o) const {
    if (!cabinets || cabinets.power[n] < 0 || cabinets.power[o] < 0) return 50;
    const auto& s = cabinets.states;
    const int me = cabinets.power[n], him = cabinets.power[o];
    int v = std::clamp(s.alarm(me, him) * 5 / 4, 20, 800);
    if (s.pledged(him, me, -1) >= 5) v /= 3; else if (s.pact(me, him)) v /= 2;
    for (size_t q : cabinets.data->asked) if (const auto& k = s.crisis(int(q)); k.claimant == him && cabinets.data->questions[q].target == me && k.stage >= states::States::Talks && k.stage < states::States::Settled) v = 900;
    return v;
}

// On whom its government has a claim that is open, or that it may make any day: bits.
Nations Campaign::claimed(uint8_t n) const {
    Nations out;
    for (auto& t : timeline) if (!t.done && t.nation == n && t.what == Turn::Enter && t.against && t.choice >= 0 && t.hour > hour && t.hour < hour + kPlans * 24 && !enemies(n, t.against) && !friends(n, t.against)) out.add(t.against);       // an attack that has its day already
    if (!cabinets || cabinets.power[n] < 0) return out;
    const auto& s = cabinets.states;
    const auto& d = *cabinets.data;
    const int me = cabinets.power[n];
    auto on = [&](int q) { if (const int t = d.questions[size_t(q)].target; t >= 0) if (const uint8_t o = cabinets.nation[size_t(t)]; o && !friends(n, o) && !nations[o].fallen) out.add(o); };
    for (size_t q : d.asked) if (const auto& k = s.crisis(int(q)); k.claimant == me && k.stage >= states::States::Talks && k.stage < states::States::Settled) on(int(q));
    for (auto& a : d.acts) if (a.power == me && a.what == states::Row::Claim && !d.attack(a.about[0]) && s.crisis(a.about[0]).stage < states::States::Talks && s.holds(a.needs)) for (int q : a.about) on(q);
    for (auto& w : s.prepares(me)) for (int q : d.acts[size_t(w.row)].about) if (d.acts[size_t(w.row)].what == states::Row::Claim) on(q);
    return out;
}

int Campaign::theatreAt(const Book& b, int cell) const {
    int best = 0, far = 1 << 20;
    if (cell >= 0) for (auto& t : b.theatres) if (t.kind != Kind::Home && t.kind != Kind::Abroad) {
        int d = 1 << 20;
        for (int32_t c : t.cells) d = std::min(d, ground->apart(c, cell));
        if (d > (t.kind == Kind::Front ? kReach : t.kind == Kind::Shore ? kCoast : kBehind)) continue;
        d += t.kind == Kind::Front ? 0 : t.kind == Kind::Gate ? 2 : 4;
        if (d < far) far = d, best = t.id;
    }
    return best;
}
int Campaign::theatreOf(const Unit& u) const { const Book* b = bookOf(u.nation); return b && u.theatre > 0 && b->at(u.theatre) ? u.theatre : 0; }

Campaign::Picture Campaign::picture(uint8_t n, const Resolve* also) const {
    const Ground& g = *ground;
    const command::Doctrine& doc = doctrine(n);
    const bool fights = war(n) && !quiet_[n];
    const std::vector<Seen> all = believed(n);
    const Book* old = bookOf(n);
    Picture p;
    std::vector<int64_t> strong(kNations);
    for (auto& s : all) strong[s.nation] += s.whole;
    for (auto& u : units) if (!u.gone_() && u.nation != n && friends(n, u.nation) && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) strong[u.nation] += std::lround(10 * potential(u));
    const Nations claims = claimed(n);
    Nations foes;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) foes.add(o);
    // Whose land hangs together with whose, over that of friends who fight beside them: France's divisions do not get to Poland by any railway, so they threaten nobody there.
    std::vector<Nations> joins(kNations);
    for (int o = 1; o < here(); ++o) joins[size_t(o)] = Nations{o};
    if (foes) {
        for (int c : seams().cells) if (const uint8_t a = master(owner[size_t(c)]); foes.has(a)) for (int d = 0; d < 3; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)]) if (const uint8_t b = master(owner[size_t(q)]); b != a && foes.has(b) && friends(a, b)) joins[a].add(b), joins[b].add(a);
        for (int k = 1; k < here(); ++k) if (foes.has(k)) for (int o = 1; o < here(); ++o) if (joins[size_t(o)].has(k)) joins[size_t(o)] = joins[size_t(o)] | joins[size_t(k)];
    }
    // Of each enemy the strongest on his side whose land hangs together with his, and how strong they are together.
    std::vector<uint8_t> chief(kNations), gate(kNations);
    std::vector<int64_t> side(kNations);
    for (int o = 1; o < here(); ++o) if (foes.has(o)) {
        chief[size_t(o)] = uint8_t(o);
        for (int k = 1; k < here(); ++k) if (foes.has(k) && friends(uint8_t(o), uint8_t(k))) { side[size_t(o)] += strong[size_t(k)]; if (joins[size_t(o)].has(k) && strong[size_t(k)] > strong[chief[size_t(o)]]) chief[size_t(o)] = uint8_t(k); }
    }
    std::vector<int64_t> bound(kNations);                       // of each, what his other enemies have
    for (int o = 1; o < here(); ++o) if (strong[size_t(o)] && war(uint8_t(o))) for (int e : at_war_) if (e != n && enemies(uint8_t(o), uint8_t(e)) && !nations[size_t(e)].fallen && seat(uint8_t(o)) >= 0 && seat(uint8_t(e)) >= 0 && g.byLand(seat(uint8_t(o)), seat(uint8_t(e)))) bound[size_t(o)] += strong[size_t(e)];
    // Every square at a border with somebody who is no friend. On a friend's land too, where its own divisions stand.
    std::vector<uint8_t> near(g.size());
    int divisions = 0;
    int64_t sum = 0;
    for (const Unit& u : units) if (u.nation == n && !u.gone_() && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) {
        divisions += size(types[size_t(u.type)]), sum += int64_t(std::lround(10 * potential(u)));
        if (fights && u.inField() && law[size_t(u.cell)] != n) for (int y = std::max(0, g.y(u.cell) - 10); y <= std::min(g.h - 1, g.y(u.cell) + 10); ++y) std::fill_n(near.begin() + long(y * g.w + std::max(0, g.x(u.cell) - 10)), size_t(std::min(g.w - 1, g.x(u.cell) + 10) - std::max(0, g.x(u.cell) - 10) + 1), uint8_t(1));
    }
    p.unit = std::max<int32_t>(1, int32_t(sum * 10 / std::max(1, divisions)));
    std::vector<std::pair<int32_t, uint8_t>> edge;              // ours, and who holds the square beside it
    std::vector<int64_t> land(kNations), steep(kNations);
    std::vector<uint8_t> ally(kNations), neutral(kNations);     // friends of its own; those who are no friend and fight nobody
    for (int o = 1; o < here(); ++o) ally[size_t(o)] = friends(n, uint8_t(o)), neutral[size_t(o)] = !ally[size_t(o)] && !war(uint8_t(o));
    auto beside = [&](int c, uint8_t a, uint8_t b) {            // a holds it, and b the square next to it
        if (foes.has(a) && neutral[b] && (!gate[b] || side[a] > side[gate[b]])) gate[b] = chief[a];
        if (nobodys(c)) return;
        if (!ally[b] && (a == n || (near[size_t(c)] && ally[a] && foes.has(b)))) edge.push_back({c, b});
    };
    auto whose = [&](size_t q) { return bound.empty() ? owner[q] : master(owner[q]); };       // a colony's border is that of its power
    const Seams& m = seams();
    for (size_t o = 0; o < size_t(kHolders); ++o) {
        const size_t a = bound.empty() || !o ? o : master(uint8_t(o));
        steep[a] += m.steep[o];
        for (size_t l = 0; l < size_t(kHolders); ++l) land[a] += m.count[l * kHolders + o];
    }
    for (int c : m.cells) {
        const uint8_t a = whose(size_t(c));
        if (!a) continue;
        if (c + 1 < int(g.size()) && g.x(c) + 1 < g.w) if (const uint8_t b = whose(size_t(c) + 1); b != a && b && g.land[size_t(c) + 1]) beside(c, a, b), beside(c + 1, b, a);
        if (c + g.w < int(g.size())) if (const uint8_t b = whose(size_t(c + g.w)); b != a && b && g.land[size_t(c + g.w)]) beside(c, a, b), beside(c + g.w, b, a);
    }
    auto likes = [&](uint8_t o) { return int(kThrough * 1000 * double(land[o] - steep[o]) / double(std::max<int64_t>(1, land[o]))); };
    std::vector<int> asGate(kNations), asWatch(kNations);       // what the one may bring through it, less what it takes to beat it, and what it may bring itself: strength times likelihood
    for (int o = 1; o < here(); ++o) if (land[size_t(o)] && !foes.has(o) && !friends(n, uint8_t(o))) asGate[size_t(o)] = gate[size_t(o)] ? int(std::max<int64_t>(0, side[gate[size_t(o)]] * likes(uint8_t(o)) / 1000 - strong[size_t(o)])) : 0, asWatch[size_t(o)] = int(strong[size_t(o)] * likely(n, uint8_t(o)) / 1000);
    struct Part { Kind kind; uint8_t foe; Nations by; int danger; std::vector<int32_t> cells; };
    std::vector<uint16_t> key(g.size());                        // kind * 256 + whom
    std::vector<int32_t> marked;
    std::vector<int> most(g.size());
    std::vector<uint8_t> beyond_(g.size());
    for (auto [c, o] : edge) {
        const bool foe = foes.has(o);
        if (!foe && nations[o].fallen) continue;
        const bool claim = claims.has(o);
        if (!foe && !claim && !asGate[o] && strong[o] * kDwarf < sum) continue;
        if (!foe && !claim && asGate[o] * 10 < kLeast * p.unit && (!strong[o] || likely(n, o) < kAsks)) continue;       // measured against that neighbour, not against its own size
        const int v = foe ? 1 << 28 : std::max({asGate[o], asWatch[o], 1}) + (claim ? 1 << 24 : 0);
        if (!key[size_t(c)]) marked.push_back(c);
        if (v <= most[size_t(c)]) continue;
        most[size_t(c)] = v, beyond_[size_t(c)] = o;
        key[size_t(c)] = uint16_t(foe ? int(Kind::Front) * 256 + chief[o] : asGate[o] >= asWatch[o] && asGate[o] > 0 && !claim ? int(Kind::Gate) * 256 + gate[o] : int(Kind::Watch) * 256 + o);
    }
    std::sort(marked.begin(), marked.end());
    std::vector<Part> parts;
    auto along = [&](std::vector<int32_t>& l) {                 // in order, from one end to the other as good as it goes
        auto [a, b] = std::minmax_element(l.begin(), l.end(), [&](int32_t x, int32_t y) { return g.x(x) < g.x(y); });
        auto [c, d] = std::minmax_element(l.begin(), l.end(), [&](int32_t x, int32_t y) { return g.y(x) < g.y(y); });
        const bool across = g.x(*b) - g.x(*a) >= g.y(*d) - g.y(*c);
        std::sort(l.begin(), l.end(), [&](int32_t x, int32_t y) { const int u = across ? g.x(x) : g.y(x), v = across ? g.x(y) : g.y(y); return u != v ? u < v : x < y; });
    };
    {
        std::vector<uint8_t> done(g.size());
        for (int32_t c : marked) if (!done[size_t(c)]) {
            std::vector<int32_t> l{c};
            done[size_t(c)] = 1;
            Nations by;
            for (size_t k = 0; k < l.size(); ++k) {
                by.add(beyond_[size_t(l[k])]);
                for (int y = -kStep; y <= kStep; ++y) for (int x = -kStep; x <= kStep; ++x) if (const int qx = g.x(l[k]) + x, qy = g.y(l[k]) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) if (const auto q = size_t(qy * g.w + qx); key[q] == key[size_t(c)] && !done[q]) done[q] = 1, l.push_back(int32_t(q));
            }
            along(l);
            const auto kind = Kind(key[size_t(c)] / 256);
            const auto foe = uint8_t(key[size_t(c)] % 256);
            const size_t many = kind == Kind::Watch ? 1 : (l.size() + kLong - 1) / kLong;
            for (size_t k = 0; k < many; ++k) parts.push_back({kind, foe, by, kind == Kind::Front ? 1 << 28 : most[size_t(c)], std::vector<int32_t>(l.begin() + long(l.size() * k / many), l.begin() + long(l.size() * (k + 1) / many))});
        }
    }
    // Small ones join their neighbour; and the least of more than there is room for.
    auto apart = [&](const Part& a, const Part& b) { int m = 1 << 20; for (size_t i = 0; i < a.cells.size(); i += 1 + a.cells.size() / 12) for (size_t k = 0; k < b.cells.size(); k += 1 + b.cells.size() / 12) m = std::min(m, g.apart(a.cells[i], b.cells[k])); return m; };
    for (size_t i = 0; i < parts.size(); ++i) for (size_t k = i + 1; k < parts.size();) {               // those it has claims on and that lie side by side are one
        if (parts[i].danger >> 24 != 1 || parts[k].danger >> 24 != 1 || apart(parts[i], parts[k]) > kOver) { ++k; continue; }
        if (parts[k].danger > parts[i].danger) parts[i].danger = parts[k].danger;
        if (strong[parts[k].foe] > strong[parts[i].foe]) parts[i].foe = parts[k].foe;
        parts[i].by |= parts[k].by, parts[i].cells.insert(parts[i].cells.end(), parts[k].cells.begin(), parts[k].cells.end()), along(parts[i].cells), parts.erase(parts.begin() + long(k)), k = i + 1;
    }
    for (;;) {
        size_t least = parts.size();
        for (size_t i = 0; i < parts.size(); ++i) if (parts[i].cells.size() < kShort && (least == parts.size() || parts[i].cells.size() < parts[least].cells.size())) least = i;
        if (least == parts.size() && parts.size() > size_t(kMost)) { least = 0; for (size_t i = 1; i < parts.size(); ++i) if (parts[i].danger < parts[least].danger || (parts[i].danger == parts[least].danger && parts[i].cells.size() < parts[least].cells.size())) least = i; }
        if (least == parts.size()) break;
        size_t to = parts.size();
        int far = 1 << 20;
        for (size_t i = 0; i < parts.size(); ++i) if (i != least) if (const int d = apart(parts[i], parts[least]) + (parts[i].kind != parts[least].kind ? 15 : 0); d < far) far = d, to = i;
        if (to < parts.size() && (far <= 40 || parts[least].cells.size() >= kShort)) {
            Part& t = parts[to];
            if (parts[least].danger > t.danger) t.kind = parts[least].kind, t.foe = parts[least].foe, t.danger = parts[least].danger;
            t.by |= parts[least].by, t.cells.insert(t.cells.end(), parts[least].cells.begin(), parts[least].cells.end()), along(t.cells);
        } else if (parts[least].kind == Kind::Front && parts[least].cells.size() > 1) { if (parts.size() <= size_t(kMost)) { parts[least].cells.resize(kShort, parts[least].cells.back()); continue; } }
        parts.erase(parts.begin() + long(least));
    }
    // Coasts across from an enemy, where no front of ours is near.
    int64_t over = 0;
    if (fights) {
        std::vector<uint8_t> his(g.size());
        std::vector<int32_t> coast;
        bool any = false;
        auto shore = [&](int c) { for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && !g.land[size_t(q)]) return true; return false; };
        for (int c : m.shores) if (foes.has(owner[size_t(c)]) && (g.x(c) + g.y(c)) % 3 == 0) { any = true; for (int y = std::max(0, g.y(c) - kOver); y <= std::min(g.h - 1, g.y(c) + kOver); ++y) std::fill_n(his.begin() + long(y * g.w + std::max(0, g.x(c) - kOver)), size_t(std::min(g.w - 1, g.x(c) + kOver) - std::max(0, g.x(c) - kOver) + 1), uint8_t(1)); }
        if (any) for (int c : m.shores) if (law[size_t(c)] == n && owner[size_t(c)] == n && his[size_t(c)]) {
            bool front = false;
            for (auto& t : parts) for (size_t i = 0; i < t.cells.size() && !front; i += 3) front = g.apart(t.cells[i], c) <= kOver;
            if (!front) coast.push_back(c);
        }
        if (coast.size() >= size_t(kShort)) {
            along(coast);
            std::vector<uint8_t> toUs(g.size());
            for (size_t i = 0; i < coast.size(); i += 2) for (int y = std::max(0, g.y(coast[i]) - kOver); y <= std::min(g.h - 1, g.y(coast[i]) + kOver); ++y) std::fill_n(toUs.begin() + long(y * g.w + std::max(0, g.x(coast[i]) - kOver)), size_t(std::min(g.w - 1, g.x(coast[i]) + kOver) - std::max(0, g.x(coast[i]) - kOver) + 1), uint8_t(1));
            uint8_t who = 0;
            for (int c : g.landCells) if (toUs[size_t(c)] && foes.has(owner[size_t(c)]) && (!who || strong[owner[size_t(c)]] > strong[who])) who = owner[size_t(c)];
            for (auto& s : all) if (foes.has(s.nation) && toUs[size_t(s.cell)]) over += s.strength;
            if (who) parts.push_back({Kind::Shore, who, Nations{who}, 0, std::move(coast)});
        }
        // A landing that is known to be prepared against it, or is on its way, has its coast too, however far he comes from: the shore for some 300 km about it.
        int about = -1;
        if (comesOver(n, &about) > 0 && about >= 0 && owner[size_t(about)] == n && std::none_of(parts.begin(), parts.end(), [](auto& q) { return q.kind == Kind::Shore; })) {
            std::vector<int32_t> l_;
            for (int c : g.landCells) if (owner[size_t(c)] == n && g.apart(c, about) <= 36 && g.byLand(c, about) && shore(c)) l_.push_back(c);
            uint8_t who = 0;
            for (auto& l : landings) if (l.live() && l.foe == n) who = l.nation;
            if (l_.size() >= size_t(kShort) && who) along(l_), parts.push_back({Kind::Shore, who, Nations{who}, 0, std::move(l_)});
        }
    }

    // ---- What each of them is worth, and what is there
    Theatre home_;
    home_.cells.assign(1, std::max(0, seat(n)));
    if (seat(n) < 0) for (auto& u : units) if (u.nation == n && !u.gone_()) { home_.cells[0] = u.cell; break; }
    p.theatres.push_back(home_);
    for (auto& a : parts) {
        Theatre t;
        t.kind = a.kind, t.foe = a.foe, t.by = a.by;
        for (int i = 0, m = std::min<int>(kThin, int(a.cells.size())); i < m; ++i) t.cells.push_back(a.cells[a.cells.size() * size_t(i) / size_t(m)]);
        if (t.cells.back() != a.cells.back()) t.cells.back() = a.cells.back();
        p.theatres.push_back(std::move(t));
    }
    // Allies over the sea: what they need and what they were promised is allies.cpp's to say.
    struct Help { size_t at; Weighed w; };
    std::vector<Help> helps;
    if (fights && sea && overSea) for (int o : at_war_) if (const auto host = uint8_t(o); o != n && friends(n, host) && !nations[host].fallen && !(cabinets ? cabinets.power[n] < 0 || cabinets.power[host] < 0 : nations[n].start < 100000 || nations[host].start < 100000) && seat(host) >= 0 && seat(n) >= 0) {
        const Weighed w = weighAlly(n, host);
        if (w.why == Overseas::Peace || w.why == Overseas::ByLand || (w.want <= 0 && !force(n, host))) continue;
        Theatre t;
        t.kind = Kind::Abroad, t.foe = host, t.by = Nations{host}, t.cells = {seat(host)};
        if (const Overseas* f = force(n, host); f && f->place >= 0) t.cells = {f->place};
        helps.push_back({p.theatres.size(), w}), p.theatres.push_back(std::move(t));
    }
    // The ones that were there before keep their number.
    int16_t ids = old ? old->ids : int16_t(0);
    std::vector<int> taken;
    for (size_t k = 1; k < p.theatres.size(); ++k) {
        Theatre& t = p.theatres[k];
        const Theatre* best = nullptr;
        int far = 60;
        if (old) for (auto& o : old->theatres) if (o.kind == t.kind && o.foe == t.foe && o.id && std::find(taken.begin(), taken.end(), o.id) == taken.end()) if (const int d = o.kind == Kind::Abroad ? 0 : g.apart(o.middle(), t.middle()); d < far) far = d, best = &o;
        t.id = best ? best->id : ++ids;
        taken.push_back(t.id);
    }

    p.line.assign(units.size(), -1);
    p.places.resize(p.theatres.size());
    std::vector<int> told_(units.size(), -1);                   // army by army: where it is to attack, or has been told off to go
    for (auto& d : deployments) if (d.nation == n) for (size_t k = 0; k < d.hqs.size() && k < d.place.size(); ++k) for (int i : under_[size_t(d.hqs[k])]) told_[size_t(i)] = d.place[k];
    auto attacks = [&](const Unit& u) { const int a = u.hq >= 0 ? ends(u.hq) : -1; return a >= 0 && hqs[size_t(a)].stance == Stance::Attack && !hqs[size_t(a)].asks; };
    auto strength = [&](const Unit& u) { return u.state == State::Mobilising ? fights && u.ready > hour + 30 * 24 ? 0 : int32_t(std::lround(5 * potential(u))) : int32_t(std::lround(10 * double(power(u, false)) / (1 - std::min(0.9, double(u.away) / 1000)))); };
    std::vector<int64_t> dugIn(p.theatres.size()), dug(p.theatres.size());
    int raw = 0, forming = 0;                                   // tenths of divisions at home that are not trained; and that have only been called up
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; !u.gone_() && friends(n, u.nation)) {
        const Type& t = types[size_t(u.type)];
        const bool own = u.nation == n;
        const int at_ = own && told_[i] >= 0 ? told_[i] : (u.train != Rail::None || u.mission == Mission::Withdraw) && u.target >= 0 ? u.target : u.cell;
        int best = -1, far = 1 << 20;
        if (own) {
            const int host = guest(u), bound = [&] { for (size_t f = 0; f < overseas.size(); ++f) if (std::find(overseas[f].bound.begin(), overseas[f].bound.end(), int32_t(i)) != overseas[f].bound.end()) return int(f); return -1; }();
            if (const int f = host >= 0 ? host : bound; f >= 0 && overseas[size_t(f)].nation == n) for (auto& h : helps) if (p.theatres[h.at].foe == overseas[size_t(f)].host) best = int(h.at);
        }
        if (best < 0) for (size_t k = 1; k < p.theatres.size(); ++k) if (const Theatre& o = p.theatres[k]; o.kind != Kind::Abroad) {
            int d = 1 << 20;
            for (int32_t c : o.cells) d = std::min(d, g.apart(c, at_));
            const bool was = own && u.theatre == o.id && u.theatre > 0;
            if (d > (o.kind == Kind::Front ? kReach : o.kind == Kind::Shore ? kCoast : kBehind) + (was ? kOld : 0) || !g.byLand(at_, o.middle())) continue;
            d += (o.kind == Kind::Front ? 0 : o.kind == Kind::Gate ? 2 : 4) - (was ? kOld : 0);
            if (d < far) far = d, best = int(k);
        }
        if (!own) { if (best > 0 && u.inField() && !t.local) p.places[size_t(best)].beside += strength(u); continue; }
        // Whoever has been sent somewhere and is not there yet belongs there all the same.
        if (u.sent >= 0 && hour < u.sent + kStays / 2 && u.theatre > 0) for (size_t k = 1; k < p.theatres.size(); ++k) if (p.theatres[k].id == u.theatre) best = int(k);
        const size_t k = size_t(std::max(0, best));
        const int32_t s = strength(u);
        if (t.local || t.kind == Type::Fortress) { if (k && u.inField()) p.places[k].beside += s; continue; }
        p.line[i] = p.theatres[k].id;
        command::Place& q = p.places[k];
        q.here += s;
        if (!k && u.state == State::Mobilising) forming += u.ready < kNever ? size(t) : 0; else if (!k && u.experience < 500) raw += size(t);
        if (k && u.inField() && s > 0) dug[k] += s, dugIn[k] += int64_t(s) * int64_t(std::lround(100 * double(shield(u))));
        if (p.theatres[k].kind == Kind::Abroad || (p.theatres[k].kind == Kind::Front && attacks(u)) || u.held || (u.sent >= 0 && hour < u.sent + kStays) || u.state == State::Mobilising || (told_[i] >= 0 && std::any_of(deployments.begin(), deployments.end(), [&](auto& d) { return d.nation == n && d.hour >= 0 && std::find(d.hqs.begin(), d.hqs.end(), ends(u.hq)) != d.hqs.end(); }))) q.stays += s;
    }
    p.keeps = divisions * doc.home / 100;
    // Whoever has nobody beside him and nobody across the water needs no trained men at home: there the untrained are enough. Else three of them count for one, and five who have only been called up.
    p.open = std::any_of(p.theatres.begin(), p.theatres.end(), [](auto& t) { return t.kind != Kind::Home && t.kind != Kind::Abroad; });
    const int stay = std::max(0, p.keeps - (p.open ? raw / 3 + forming / 5 : raw + forming / 2));
    const int capital = seat(n);
    // How far each foreign division is from each stretch of front, and to which of several before the same enemy it is nearest: a division fights in one place, and at the next it counts half. Counted whole at each of them the Polish army of the first week was four armies, and the front that was won took divisions from the one that was not.
    std::vector<int> apart_(all.size() * p.theatres.size(), 1 << 20), nearest(all.size() * p.theatres.size(), 0);
    auto shares = [&](const Theatre& t) { return t.kind == Kind::Front; };         // a border he could come through is another matter: whether he does, nobody knows
    for (size_t k = 0; k < p.theatres.size(); ++k) if (const Theatre& t = p.theatres[k]; shares(t) || t.kind == Kind::Watch || t.kind == Kind::Gate) for (size_t i = 0; i < all.size(); ++i) for (int32_t c : t.cells) apart_[k * all.size() + i] = std::min(apart_[k * all.size() + i], g.apart(c, all[i].cell));
    for (size_t k = 0; k < p.theatres.size(); ++k) if (shares(p.theatres[k])) for (size_t i = 0; i < all.size(); ++i) for (size_t o = 0; o < p.theatres.size(); ++o)
        if (o != k && shares(p.theatres[o]) && p.theatres[o].foe == p.theatres[k].foe) if (const int x = apart_[o * all.size() + i], y = apart_[k * all.size() + i]; x < y || (x == y && o < k)) nearest[k * all.size() + i] = 1;
    for (size_t k = 0; k < p.theatres.size(); ++k) {
        const Theatre& t = p.theatres[k];
        command::Place& q = p.places[k];
        const int middle = t.middle();
        q.id = t.id, q.kind = t.kind, q.x = int16_t(g.x(middle)), q.y = int16_t(g.y(middle));
        if (t.kind == Kind::Home) { q.aim = 200, q.his = int32_t(int64_t(stay) * p.unit / 10), q.stays = std::max(q.stays, std::min(q.here, q.his)); continue; }
        if (t.kind == Kind::Abroad) {
            const Weighed& w = std::find_if(helps.begin(), helps.end(), [&](auto& h) { return h.at == k; })->w;
            q.sea = true, q.aim = 200, q.duty = int16_t(std::min(20, w.word) * 10), q.beside = int32_t(std::max<int64_t>(1, strong[t.foe] ? strong[t.foe] : int64_t(p.unit) * 10)), q.his = int32_t(int64_t(q.beside) * w.need / 50);
            q.room = int32_t(int64_t(std::max(0, std::min<int>(w.want, w.harbours))) * p.unit / 10), q.likely = 1000, q.stays = q.here;
            continue;
        }
        double field_ = 0;                                      // the ground, for whoever comes there without a trench; those who are there know what theirs is worth
        int own = 0, his_ = 0;
        static const double kLand[] = {1, 1, 1.3, 1.3, 1.3, 1.8};
        for (int32_t c : t.cells) {
            bool river = false;
            for (int d = 0; d < 8; ++d) river |= g.great[size_t(c)] >> d & 1;
            field_ += 1.2 * kLand[g.land[size_t(c)]] * (1 + double(friends(n, law[size_t(c)]) ? fort(c) : 0) / 100 * 2 + (river ? 0.8 : 0));
            own += law[size_t(c)] == n, his_ += friends(n, law[size_t(c)]);
        }
        q.ground = int16_t(std::min(600.0, 100 * field_ / double(t.cells.size()) / 1.2));
        if (dug[k] > 0) q.ground = int16_t(std::max<int64_t>(q.ground, dugIn[k] / dug[k] * 10 / 12));
        q.beside = int32_t(int64_t(q.beside) * q.ground / 100);
        q.room = int32_t(std::min<int64_t>(1 << 28, int64_t(p.unit) * std::max<int64_t>(4, int64_t(5) * int64_t(std::max<size_t>(t.cells.size(), t.kind == Kind::Shore ? 8 : [&] { for (auto& a : parts) if (a.kind == t.kind && a.foe == t.foe && a.cells.front() == t.cells.front()) return a.cells.size(); return t.cells.size(); }())) / 2)));       // two and a half divisions for a square of front
        const bool conquered = own * 2 < int(t.cells.size()) && his_ * 2 < int(t.cells.size()), friendly = !conquered && own * 2 < int(t.cells.size());
        q.aim = int16_t(t.kind == Kind::Watch ? 300 : t.kind == Kind::Shore ? 450 : 400);
        if (conquered) q.aim = int16_t(q.aim - 100); else if (friendly) q.aim = int16_t(q.aim - 80); else if (capital >= 0 && t.kind != Kind::Shore) q.aim = int16_t(q.aim + std::clamp(140 - 2 * g.apart(capital, middle), 0, 100));
        if (t.kind == Kind::Shore) { q.his = int32_t(std::min<int64_t>(int64_t(kAcross) * p.unit / 10, side[t.foe] / 4) + over / 2 + comesOver(n) * 3 / 2); continue; }
        // What he could have there in thirty days: whoever is near, and what the railways bring of the others, less those whom his other enemies bind.
        int several = 0;
        for (auto& o : p.theatres) several += (o.kind == Kind::Front || o.kind == Kind::Gate) && o.foe == t.foe;
        const double part = t.kind == Kind::Watch ? 1 : std::max(kRest, 1.0 / std::max(1, several));
        double his = 0;
        for (int o = 1; o < here(); ++o) if (strong[size_t(o)] && (t.kind == Kind::Watch ? t.by.has(o) && !friends(n, uint8_t(o)) : foes.has(o) && friends(t.foe, uint8_t(o)))) {
            double close_ = 0, some = 0, rest = 0;
            for (size_t i = 0; i < all.size(); ++i) if (const Seen& s = all[i]; s.nation == o && g.byLand(s.cell, middle)) {
                const int d = apart_[k * all.size() + i];
                if (d > kNear && t.kind != Kind::Watch && t.foe) if (const uint8_t at_ = master(owner[size_t(s.cell)]); foes.has(at_) && !joins[t.foe].has(at_)) continue;       // no way from there
                const double weight = t.kind == Kind::Watch ? s.whole : s.strength;
                if (d <= kNear) close_ += nearest[k * all.size() + i] ? weight / 2 : weight; else (d <= kFurther ? some : rest) += weight;
            }
            double binds = kBinds * double(bound[size_t(o)]);
            const double less = std::min(rest, binds);
            rest -= less, binds -= less, some = std::max(0.0, some - binds);
            const double comes = close_ + std::min(some * std::max(kSome, part) + rest * part, double(kMonthly * kLoads) * p.unit);
            his += comes * (t.kind == Kind::Watch ? double(likely(n, uint8_t(o)) / (war(uint8_t(o)) ? 1.5 : 1)) / 1000 : 1);
        }
        if (cabinets && cabinets.power[n] >= 0) his *= double(cabinets.data->powers[size_t(cabinets.power[n])].sees) / 100;
        q.his = int32_t(std::min(1e8, his));
        if (t.kind == Kind::Gate) { int v = 1000; for (int o = 1; o < here(); ++o) if (t.by.has(o) && !foes.has(o)) v = std::min(v, std::max(100, likes(uint8_t(o)))); q.likely = int16_t(v), q.beside += int32_t([&] { int64_t a = 0; for (int o = 1; o < here(); ++o) if (t.by.has(o)) a += strong[size_t(o)]; return a / 2; }()); }
        if (t.kind == Kind::Watch && (t.by & claims)) {         // for a claim so many as an attack would take, if it should come to that
            int64_t need = 0;
            for (int o = 1; o < here(); ++o) if (t.by & claims & Nations{o}) need += strong[size_t(o)];
            q.wish = int32_t(std::min<int64_t>(int64_t(double(enough) * double(need)), q.room)), q.aim = int16_t(std::max<int>(q.aim, 300));
        }
    }
    // Attacks that are resolved.
    auto resolve = [&](const Resolve& r) {
        if (r.nation != n) return;
        size_t at_ = 0;
        int far = 1 << 20;
        Nations whom = r.against;
        for (int o = 1; o < here(); ++o) if (r.against.has(o)) for (int k = 1; k < here(); ++k) if (foes.has(k) && friends(uint8_t(o), uint8_t(k)) && foes.has(o)) whom.add(k);
        for (size_t k = 1; k < p.theatres.size(); ++k) if (const Theatre& t = p.theatres[k]; t.kind != Kind::Abroad && t.kind != Kind::Shore && (t.by & whom)) {
            int d = 0;
            if (r.place >= 0) { d = 1 << 19; for (int32_t c : t.cells) d = std::min(d, g.apart(c, r.place)); }
            if (d < far) far = d, at_ = k;
        }
        if (!at_) return;
        command::Place& q = p.places[at_];
        double need = 0;
        if (r.begun < 0) {
            if (r.row < 0) { for (auto& s : all) if (foes.has(s.nation) && r.place >= 0 && g.apart(s.cell, r.place) <= kReach) need += kStrikes * 1.5 * s.strength; }
            else if (r.foe) need = kStrikes * double(side[r.foe]);
            else for (int o = 1; o < here(); ++o) if (r.against.has(o)) need += kSmall * double(strong[size_t(o)]);
        }
        q.takes = std::max({q.takes, q.stays, int32_t(std::min(need, double(q.room))), 1}), q.begun |= r.begun >= 0;
    };
    for (auto& r : resolves) resolve(r);
    if (also) resolve(*also);
    int64_t mine = 0;
    for (auto& q : p.places) mine += q.here;
    p.share = int32_t(std::max<int64_t>(p.unit, mine / 40));
    p.theatres[0].line.id = ids;                                // the last number given: plan() puts it into the book
    return p;
}

// ---- The plan ---------------------------------------------------------------------------------------------------------------
void Campaign::plan(uint8_t n, bool event, const Resolve* also) {
    Picture p = picture(n, also);
    const command::Plan q = command::make(doctrine(n), p.places, p.share, event);
    Book* b = nullptr;
    for (auto& k : ledger) if (k.nation == n) b = &k;
    if (!b) ledger.push_back({}), b = &ledger.back(), b->nation = n, std::sort(ledger.begin(), ledger.end(), [](auto& x, auto& y) { return x.nation < y.nation; });
    for (auto& k : ledger) if (k.nation == n) b = &k;
    b->ids = p.theatres[0].line.id;
    for (size_t k = 0; k < p.theatres.size(); ++k) {
        Theatre& t = p.theatres[k];
        t.line = q.lines[k], t.now = t.line.here;
        const Theatre* was = b->at(t.id);
        t.since = was && was->line.task == t.line.task ? was->since : hour;
    }
    b->cans = answers_(n, p);
    b->made = hour, b->unit = p.unit, b->keeps = p.keeps, b->open = p.open, b->theatres = std::move(p.theatres);
    for (size_t i = 0; i < units.size(); ++i) if (units[i].nation == n) units[i].theatre = p.line[i];
}

// What the world looks like for this country: when it is another one, the plan is made anew at once.
uint64_t Campaign::worldOf(uint8_t n, const std::vector<int>& lost) const {
    uint64_t h = mix(n, claimed(n).folded());
    for (int o : at_war_) if (!nations[size_t(o)].fallen) h = mix(h, uint64_t(o) * 4 + (enemies(n, uint8_t(o)) ? 2 : 0) + friends(n, uint8_t(o)));
    if (!war(n)) return h;
    for (int c : {kLost, 4 * kLost, 16 * kLost, 64 * kLost}) h = mix(h, lost[n] >= c);
    for (auto& r : resolves) if (r.nation == n) h = mix(h, r.against.folded() + (r.begun >= 0) + 2 * uint64_t(r.foe));
    for (auto& f : overseas) if (f.nation == n) h = mix(h, f.host * 4u + f.leaves * 2u + (lost[f.host] >= 4 * kLost)); 
    return h;
}

void Campaign::supreme() {
    if (!commanded) { if (!ledger.empty()) ledger.clear(); return; }
    std::vector<int> lost(kNations), army(kNations);
    if (!at_war_.empty()) { const Seams& m = seams(); for (int l = 1; l < kHolders; ++l) for (int o = 0; o < kHolders; ++o) if (const int32_t k = o == l ? 0 : m.count[size_t(l) * kHolders + size_t(o)]) lost[size_t(l)] += enemies(uint8_t(l), uint8_t(o)) ? k : 0; }
    for (auto& u : units) if (!u.gone_() && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) army[u.nation] += size(types[size_t(u.type)]);
    std::erase_if(ledger, [&](const Book& b) { const bool over = nations[b.nation].fallen || army[b.nation] < 10; if (over) for (auto& u : units) if (u.nation == b.nation) u.theatre = -1; return over; });
    const int today = hour / 24;
    for (int i = 1; i < here(); ++i) if (const auto n = uint8_t(i); army[n] >= 10 && !nations[n].fallen) {
        const bool war_ = war(n) && !quiet_[n];
        const Book* b = bookOf(n);
        const uint64_t mark = worldOf(n, lost);
        const bool due = war_ ? (today + i) % kWeek == 0 || (lost[n] >= 4 * kLost && b && hour >= b->made + kBroken * 24) : cabinets && cabinets.power[n] >= 0 && ((today + i) % kMonth == 0 || (n == player && !b));
        const bool event = war_ ? !b || b->mark != mark : b && b->mark != mark && (!cabinets || cabinets.power[n] >= 0);
        if (!due && !event) continue;
        plan(n, event && b);
        for (auto& k : ledger) if (k.nation == n) k.mark = mark, k.due = (today + kWeek) * 24;
    }
}

// ---- What those who carry it out ask ------------------------------------------------------------------------------------------
int32_t Campaign::spares(const Book& b, int id) const { const Theatre* t = b.at(id); return t ? t->now - t->line.wants : 0; }

void Campaign::told(const std::vector<int>& divisions, int cell, uint8_t host) {
    for (int i : divisions) {
        Unit& u = units[size_t(i)];
        Book* b = nullptr;
        for (auto& k : ledger) if (k.nation == u.nation) b = &k;
        if (!b) return;
        int to = host ? 0 : theatreAt(*b, cell);
        if (host) for (auto& t : b->theatres) if (t.kind == Kind::Abroad && t.foe == host) to = t.id;
        if (to == u.theatre || types[size_t(u.type)].local || types[size_t(u.type)].kind == Type::Fortress) continue;
        const auto s = int32_t(std::lround(10 * double(power(u, false))));
        if (Theatre* t = b->at(std::max<int>(0, u.theatre))) t->now -= s;
        if (Theatre* t = b->at(to)) t->now += s;
        u.theatre = int16_t(to);
    }
}

// An army that is asked for against somebody goes if those it leaves have enough without it.
bool Campaign::lets(uint8_t n, int h, Nations against, std::map<int, int32_t>& gone) const {
    const Book* b = bookOf(n);
    if (!b) return true;
    std::map<int, int32_t> own;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) own[std::max<int>(0, u.theatre)] += int32_t(std::lround(10 * double(power(u, false))));
    auto faces_ = [&](const Theatre* t) { return t && (t->kind == Kind::Front || t->kind == Kind::Gate || t->kind == Kind::Watch) && (t->by & against); };
    int64_t there = 0, all = 0;                                 // an army that stands before them already is not asked for what a division of its behind the front was meant for
    for (auto& [id, s] : own) all += s, there += faces_(b->at(id)) ? s : 0;
    if (there * 2 < all) for (auto& [id, s] : own) if (const Theatre* t = b->at(id); t && s > 0 && !faces_(t))
        if (t->now - gone[id] - s < std::min(t->line.wants, t->line.needs) - std::max(b->unit, s / 3)) return false;
    for (auto& [id, s] : own) gone[id] += s;
    return true;
}

std::pair<int, std::string> Campaign::cost(uint8_t n, int cell, double takes) const {
    const Book* b = bookOf(n);
    if (!b) return {0, ""};
    Picture p = picture(n);
    size_t to = 0;
    int far = 1 << 20;
    for (size_t k = 1; k < p.theatres.size(); ++k) if (p.theatres[k].kind == Kind::Front) for (int32_t c : p.theatres[k].cells) if (const int d = ground->apart(c, cell); d < far) far = d, to = k;
    if (!to) return {0, ""};
    // Whom we attack here cannot come there: half of what it takes binds as many of his. And the rest of the same front is no other front: stretches() counts for it what can be missed there.
    for (size_t k = 1; k < p.theatres.size(); ++k) if (k != to && p.theatres[k].foe == p.theatres[to].foe && (p.theatres[k].kind == Kind::Front || p.theatres[k].kind == Kind::Gate)) p.places[k].his = p.theatres[k].kind == Kind::Front ? 0 : int32_t(std::max(0.0, double(p.places[k].his) - kBinds * 10 * takes));
    const command::Draw d = command::draw(doctrine(n), p.places, p.share, to, int32_t(std::min(1e8, 10 * takes)));
    std::string where;
    if (d.bare > 0) for (auto& t : p.theatres) if (t.id == d.from) where = t.kind == Kind::Home ? "home" : t.kind == Kind::Shore ? "its own coast" : t.kind == Kind::Front ? "the front with " + the(nations[t.foe].name) : "the border with " + the(nations[size_t(std::max(1, t.by.next(0) % kNations))].name);
    return {d.bare / 2, where};
}

Errand Campaign::errand(int i) const {
    const Unit& u = units[size_t(i)];
    Errand e;
    e.theatre = int16_t(theatreOf(u));
    const Book* b = bookOf(u.nation);
    const Theatre* t = b ? b->at(e.theatre) : nullptr;
    if (u.sent >= 0 && hour < u.sent + kStays) e.until = u.sent + kStays;
    if (guest(u) >= 0 || std::any_of(overseas.begin(), overseas.end(), [&](auto& f) { return std::find(f.bound.begin(), f.bound.end(), int32_t(i)) != f.bound.end(); })) { e.task = command::Task::Help; return e; }
    const int a = u.hq >= 0 ? ends(u.hq) : -1;
    if (a >= 0) for (auto& d : deployments) if (d.nation == u.nation && d.hour >= 0 && std::find(d.hqs.begin(), d.hqs.end(), a) != d.hqs.end()) { e.task = command::Task::Prepare, e.until = d.hour; return e; }
    if (a >= 0 && war(u.nation) && hqs[size_t(a)].stance == Stance::Attack) { e.task = command::Task::Attack; return e; }
    e.task = !t || t->kind == Kind::Home ? command::Task::Keep : t->kind == Kind::Abroad ? command::Task::Help : command::Task::Hold;
    return e;
}

// ---- "Can we?" ---------------------------------------------------------------------------------------------------------------
// For everybody it could go for: whoever lies beside it, and whom an act of its state is about. What nobody else needs, against what he has; who fights already; when they would stand there, how long
// it would take, and how much of the summer would be left.
std::vector<states::Can> Campaign::answers_(uint8_t n, const Picture& p) const {
    std::vector<states::Can> out;
    if (!cabinets || cabinets.power[n] < 0) return out;
    const auto& d = *cabinets.data;
    const Ground& g = *ground;
    const int me = cabinets.power[n];
    Nations whom;
    for (auto& t : p.theatres) if (t.kind != Kind::Home && t.kind != Kind::Abroad) whom |= t.by;
    for (auto& a : d.acts) if (a.power == me) {
        if (a.what == states::Row::Claim) { for (int q : a.about) if (const int t = d.questions[size_t(q)].target; t >= 0) whom.add(cabinets.nation[size_t(t)]); }
        else if (a.what == states::Row::Join) for (int x : a.about) whom.add(cabinets.nation[size_t(x)]);
    }
    whom &= ~Nations{0, n};
    std::vector<int64_t> strong(kNations);
    int64_t fit = 0, full = 0, all = 0;
    for (auto& u : units) if (const Type& t = types[size_t(u.type)]; !u.gone_() && !t.local && t.kind != Type::Fortress) {
        const auto w = int64_t(std::lround(10 * potential(u)));
        if (u.nation == n && (u.state != State::Mobilising || !war(n))) full += w, fit += war(n) ? int64_t(std::lround(10 * double(power(u, false)) / (1 - std::min(0.9, double(u.away) / 1000)))) : w;
    }
    for (int o = 1; o < here(); ++o) if (!friends(n, uint8_t(o))) strong[size_t(o)] = force_(n, uint8_t(o)).whole;
    // Fronts on which somebody attacks.
    std::vector<uint8_t> burns(p.theatres.size());
    for (size_t k = 1; k < p.theatres.size(); ++k) if (const Theatre& t = p.theatres[k]; t.kind == Kind::Front) for (auto& q : hqs) if (q.level == 2 && q.stance == Stance::Attack && q.cell >= 0 && !burns[k] && (q.nation == n || (enemies(n, q.nation) && !nations[q.nation].fallen))) for (int32_t c : t.cells) if (g.apart(c, q.cell) <= kReach) { burns[k] = 1; break; }
    for (auto& q : p.places) all += q.here;
    const int day = hour / 24, now = calendar::dayOfYear(day);
    // Where it could cross into each of them, over its own land or that of whoever lets it through.
    std::vector<std::vector<int32_t>> edges(kNations);
    std::vector<uint8_t> through(kNations);
    for (int o = 1; o < here(); ++o) through[size_t(o)] = passes(n, uint8_t(o));
    auto cross = [&](int c, uint8_t a, uint8_t b) { if (through[a] && whom.has(b)) edges[b].push_back(c); };
    for (int c : seams().cells) if (const uint8_t a = owner[size_t(c)]) {
        if (g.x(c) + 1 < g.w) if (const uint8_t b = owner[size_t(c) + 1]; b != a && b && g.land[size_t(c) + 1]) cross(c, a, b), cross(c + 1, b, a);
        if (c + g.w < int(g.size())) if (const uint8_t b = owner[size_t(c + g.w)]; b != a && b && g.land[size_t(c + g.w)]) cross(c, a, b), cross(c + g.w, b, a);
    }
    // Could it get at that one by land? Over its friends' land, its enemies', and that of whoever is attacked by the same act.
    auto byLand = [&](int o) {
        Nations allowed{o};
        for (auto& a : d.acts) if (a.power == me && a.what == states::Row::Claim) { Nations all_; for (int q : a.about) if (const int t = d.questions[size_t(q)].target; t >= 0) all_.add(cabinets.nation[size_t(t)]); if (all_.has(o)) allowed |= all_; }
        std::vector<uint8_t> seen(g.size());
        std::vector<int32_t> way;
        for (int c : g.landCells) if (owner[size_t(c)] == n) seen[size_t(c)] = 1, way.push_back(c);
        for (size_t k = 0; k < way.size(); ++k) for (int e = 0; e < 8; ++e) if (const int q = g.step(way[k], e); q >= 0 && g.land[size_t(q)] && !seen[size_t(q)]) if (const uint8_t a = owner[size_t(q)]; a && (through[a] || enemies(n, a) || allowed.has(a))) { if (a == o) return true; seen[size_t(q)] = 1, way.push_back(q); }
        return false;
    };
    for (int o = 1; o < here(); ++o) if (whom.has(o) && strong[size_t(o)] > 0 && !friends(n, uint8_t(o)) && !nations[size_t(o)].fallen && cabinets.power[o] >= 0) {
        states::Can c;
        c.foe = cabinets.power[o];
        int64_t free = 0, there = 0, bound = 0;
        for (size_t k = 0; k < p.theatres.size(); ++k) {
            const Theatre& t = p.theatres[k];
            const command::Place& q = p.places[k];
            const bool his = t.kind != Kind::Home && t.kind != Kind::Abroad && (t.by.has(o) || (enemies(n, uint8_t(o)) && t.foe != 0 && friends(t.foe, uint8_t(o))));
            if (his) free += q.here, there += q.here; else free += std::max(0, q.here - std::max(q.stays, command::needs(doctrine(n), q)));
            if (burns[k] && !his) bound += q.here;
        }
        const double ready = full ? std::min(1.0, double(fit) / double(full)) : 1.0;
        const double need = kNeed * double(strong[size_t(o)]);
        c.ready = int16_t(std::lround(1000 * ready)), c.bound = int16_t(all ? 1000 * bound / all : 0);
        c.odds = int16_t(std::clamp(command::log2of(int64_t(double(free) / std::max(0.2, ready)), int64_t(need)), -900, 900));
        c.gather = int16_t(std::clamp<int64_t>((std::min<int64_t>(free, int64_t(need)) - there) / std::max(1, p.unit) / kLoads, 0, 200) + 5);
        // By land, over its own border or a friend's; and how far it is to the places where half of his townspeople live. There a campaign ends, if it ends.
        const std::vector<int32_t>& edge = edges[size_t(o)];
        if (!edge.empty()) {
            struct Town { int far, people, cell; };
            std::vector<Town> towns;
            int64_t people = 0, sum = 0;
            for (auto& t : g.cities) if (owner[size_t(t.cell)] == o && t.people > 0) { int m = 1 << 20; for (size_t k = 0; k < edge.size(); k += 1 + edge.size() / 16) m = std::min(m, g.apart(edge[k], t.cell)); towns.push_back({m, t.people, t.cell}), people += t.people; }
            std::sort(towns.begin(), towns.end(), [](const Town& x, const Town& y) { return x.far != y.far ? x.far < y.far : x.people != y.people ? x.people < y.people : x.cell < y.cell; });
            int far = 0, to = -1;
            for (auto& t : towns) { far = t.far, to = t.cell, sum += t.people; if (sum * 2 >= people) break; }
            const int mud = marchDays(edge[edge.size() / 2], to).mud - kSpare;           // by then the autumn mud usually begins, there or on the way: whoever has reckoned well is through a week before
            c.days = int16_t(kStart + far / 2), c.left = int16_t(now < mud ? mud - now : 365 + mud - now);
        }
        if (edge.empty() && !byLand(o)) c.odds = int16_t(overWater(n, uint8_t(o))), c.gather = 21;           // only ships go there: the sum for a shore, purposes.cpp
        out.push_back(c);
    }
    return out;
}

// ---- What the player has of it --------------------------------------------------------------------------------------------------
std::vector<Campaign::Fronts> Campaign::fronts(uint8_t n) const {
    std::vector<Fronts> out;
    const Book* b = bookOf(n);
    if (!b) return out;
    const bool own = n == player;
    const Ground& g = *ground;
    std::vector<int> there(size_t(b->ids) + 1), coming(size_t(b->ids) + 1), small(size_t(b->ids) + 1);
    for (auto& u : units) if (u.nation == n && !u.gone_() && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) if (const auto t = size_t(theatreOf(u)); t < there.size()) {
        const bool way = u.train != Rail::None || u.state == State::OnShip || (u.mission == Mission::Withdraw && u.target >= 0 && g.apart(u.cell, u.target) > 6);
        ++(!big(u) ? small : way ? coming : there)[t];
    }
    // By a town that people know, not by a suburb.
    auto by_ = [&](int cell) { const City* t = landmark(cell); return t ? "near " + english(t->name) : place(cell); };
    auto number = [](int k) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return k >= 0 && k <= 12 ? std::string(w[k]) : std::to_string(k); };
    auto divisions = [&](int k) { return number(k) + (k == 1 ? " division" : " divisions"); };
    auto lands = [&](Nations by, bool all) { std::vector<std::string> l; for (int o = 1; o < here(); ++o) if (by.has(o) && int(l.size()) < kOrder && (all || !enemies(n, uint8_t(o)))) l.push_back(the(nations[size_t(o)].name)); return together(l); };
    auto same = [&](const Theatre& t) { return std::count_if(b->theatres.begin(), b->theatres.end(), [&](auto& o) { return o.kind == t.kind && o.foe == t.foe; }) > 1; };
    auto called_ = [&](const Theatre& t) -> std::string {       // inside a sentence, after "from" and "to"
        switch (t.kind) {
        case Kind::Home: return "home";
        case Kind::Abroad: return the(nations[t.foe].name);
        case Kind::Shore: return "the coast";
        case Kind::Front: return "the front with " + the(nations[t.foe].name) + (same(t) ? " " + by_(t.middle()) : "");
        default: return "the border with " + lands(t.by, false) + (same(t) ? " " + by_(t.middle()) : "");
        }
    };
    std::vector<std::pair<int, size_t>> order;
    for (size_t k = 0; k < b->theatres.size(); ++k) { const auto& t = b->theatres[k]; order.push_back({t.kind == Kind::Home ? 1 << 30 : -int(t.line.ratio) - (t.kind == Kind::Front ? 10000 : t.kind == Kind::Abroad ? 5000 : t.kind == Kind::Shore ? 4000 : 0), k}); }
    std::stable_sort(order.begin(), order.end());
    for (auto [v, k] : order) {
        const Theatre& t = b->theatres[k];
        const auto& l = t.line;
        const int here = there[size_t(t.id)], way = coming[size_t(t.id)];
        Fronts f;
        switch (t.kind) {
        case Kind::Home: f.head = "At home"; break;
        case Kind::Abroad: f.head = "In " + the(nations[t.foe].name); break;
        case Kind::Shore: f.head = "The coast, " + by_(t.middle()); break;
        case Kind::Front: f.head = "The front with " + the(nations[t.foe].name) + (same(t) ? ", " + by_(t.middle()) : ""); break;
        default: f.head = "The border with " + lands(t.by, false) + (same(t) ? ", " + by_(t.middle()) : "");
        }
        command::Names m;
        m.own = own;
        if (t.kind != Kind::Home && t.kind != Kind::Abroad) m.foe = the(nations[t.foe].name);
        if (t.kind == Kind::Abroad) { m.ally = the(nations[t.foe].name); int best = 0; for (int o : at_war_) if (enemies(n, uint8_t(o)) && enemies(t.foe, uint8_t(o)) && !nations[size_t(o)].fallen && nations[size_t(o)].start > nations[size_t(best)].start) best = o; m.foe = best ? the(nations[size_t(best)].name) : ""; }
        if (t.kind == Kind::Gate) m.through = lands(t.by, false);
        int mine = 0;
        for (int32_t c : t.cells) mine += friends(n, law[size_t(c)]);
        m.conquered = mine * 2 < int(t.cells.size()), m.capital = seat(n) >= 0 && t.kind != Kind::Home && g.apart(seat(n), t.middle()) <= 30;
        m.claim = t.kind == Kind::Watch && l.task == command::Task::Prepare && std::none_of(resolves.begin(), resolves.end(), [&](auto& r) { return r.nation == n && (r.against & t.by); }), m.safe = !b->open;
        // So many there, so many on the way, so many known opposite.
        const int brigades = small[size_t(t.id)];
        std::string s = upper(divisions(here)) + (brigades ? " and " + number(brigades) + (brigades == 1 ? " brigade" : " brigades") : "") + (way ? ", " + divisions(way) + " more on the way" : "");
        if (t.kind != Kind::Home && t.kind != Kind::Abroad && player) {
            int known_ = 0;
            for (auto& k_ : sightings(player)) if (!k_.brigade && (k_.peacetime || hour - k_.hour <= 21 * 24) && (enemies(n, k_.nation) || t.by.has(k_.nation)) && (t.kind == Kind::Watch ? k_.nation == t.foe : friends(t.foe, k_.nation))) { int d_ = 1 << 20; for (int32_t c : t.cells) d_ = std::min(d_, g.apart(c, k_.cell)); known_ += d_ <= (t.kind == Kind::Front ? kReach : kNear); }
            s += "; " + (known_ ? divisions(known_) + " of theirs known opposite" : std::string("nobody known opposite"));
        }
        if (!here && !way && !brigades && l.needs < b->unit && !t.gets()) continue;               // nobody there, and nobody needed
        // One decision is one sentence: whom it gets, from where and why; at the other end only that they go.
        const int more = int(std::lround(double(t.gets() ? std::max(0, t.lacks()) : std::min(0, l.wants - t.now)) / std::max(1, b->unit)));
        const Theatre* other = l.with >= 0 ? b->at(l.with) : nullptr;
        const bool most = other && l.flow * 10 >= std::abs(l.wants - l.here) * 6;
        const std::string go = own && waits ? " should go " : " go ", goes = own && waits ? " should go " : " goes ";
        s += ". ";
        if (more > 0) s += upper(divisions(more)) + " more" + (more == 1 ? goes : go) + "there" + (most ? " from " + called_(*other) : "") + ": " + command::because(l, m) + ".";
        else if (l.task == command::Task::Attack || l.task == command::Task::Prepare) s += (l.task == command::Task::Attack ? "They attack: " : "They stand ready: ") + command::because(l, m) + ".";
        else {
            s += upper(command::because(l, m)) + ". " + command::turn(l, m);
            if (more < 0) { while (s.back() == ' ') s.pop_back(); s += " " + upper(divisions(-more)) + (more == -1 ? goes : go) + (most ? other->kind == Kind::Home ? "home" : "to " + called_(*other) : "elsewhere") + "."; }
        }
        // Over the sea it is not the plan that is short.
        if (t.kind == Kind::Abroad) if (const Overseas* o = force(n, t.foe); o && l.needs > t.now + b->unit / 2) s += " " + std::string("The front there could use ") + number(int(std::lround(double(l.needs - t.now) / b->unit))) + " more: " + words(o->why) + ".";
        while (!s.empty() && s.back() == ' ') s.pop_back();
        f.text = s, f.tone = l.worth > 0 || more > 0 ? -1 : 1;           // red: too few there
        out.push_back(std::move(f));
    }
    return out;
}
}  // namespace campaign
