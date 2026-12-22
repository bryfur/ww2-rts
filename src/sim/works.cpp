// Works: posts of earth and logs, of brick and of concrete, the men in them, and the wire and the mines before them. A company with
// Company::works 0 and without wire is not touched by any of this.
//
// They belong to the place, Battle::bunkers: whoever comes to stand there goes into those that are free, sixteen men each; whoever marches off leaves them; what is broken is broken
// for whoever comes next. What a company has of them, Company::works and posts, is worked out from that, garrison() and house(), and the rules below ask the company.
//
// How strong. A wall is known by the calibre of which it stands one hit, in millimetres. The Polish engineers built by a table (technical instruction
// of 1936 and engineers' instruction of 1939, after J. Miniewicz in Kwartalnik Historii Nauki i Techniki 34/2, 1989, p. 285), wall in front and roof:
//      A  1.00 and 0.80 m   two hits of 100 mm         C  1.50 and 1.20 m   two of 155 mm        E  2.50 to 3.20 and 1.75 to 2.00 m   one of 305 to 350 mm
//      B  1.20 and 1.00 m   one of 155 mm              D  1.75 and 1.50 m   one of 220 mm
// That is eight calibres of concrete, all the way up. By the same rule of thumb the German classes come out at 440 mm for A (3.5 m), 310 for A1 (2.5 m),
// 250 for the new B (2 m), 125 for B1 (1 m), 75 for C (0.6 m) and 37 for D (0.3 m), and the guardhouses of the Westerplatte with their 45 cm at 57: those were meant
// against rifles, splinters and blast. German thicknesses: de.wikipedia, Regelbau. The French works, up to 3.5 m, come under the same rule.
// Brick is taken for half as good as concrete; earth and logs of a field work are said to stand light mortars but no field gun: both are ours.
#include "sim.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace sim {
namespace {
enum { pStrikes = 60, pThrough, pBuried, pLoads, pCharge, pSnipped, pMined, pWhich = 230, pStray };
constexpr float kSide = 8;                                      // metres: a work seen from above
constexpr int kCrew = 12, kRoom = 16;                           // men in one, and the most it takes: guardhouse 5 of the Westerplatte had twelve, guardhouse 1 some fifteen, those at Węgierska Górka about eighteen
// What was built as a fortress, class A and more, has loopholes with plates of steel and shutters; those of logs, brick and thin concrete are open. How much less comes through is ours.
float shutters(const Company& c) { return c.works >= 100 ? 0.3f : 1.0f; }
// Who goes in, and when. All ours. An enemy's work is empty when nobody has been in it for five minutes and none of his is left about it who has not run: a crew that is pinned is still
// in it, and one that fled a moment ago may come back; so two companies cannot trade one by the minute.
constexpr int32_t kNear = 3500, kAt = 1500, kAbout = 2500;     // decimetres: from so far one's own are manned; from so far another's; so near his men still count
constexpr int kCold = 5;                                        // minutes
constexpr float kHands = 900;                                   // metres: engineers can fire a charge from so far
bool foot(const Company& c) { return !armoured(c) && !crewed(c) && types[c.type].branch != Branch::Train; }
}  // namespace

uint64_t placeId(double x, double y) { return uint64_t(uint32_t(int32_t(std::lround(x)))) << 32 | uint32_t(int32_t(std::lround(y))); }

void shelter(Company& c, int stands, int posts) {
    c.works = int16_t(std::max(0, stands)), c.posts = int8_t(!stands ? 0 : std::clamp(posts ? posts : (c.men + kCrew - 1) / kCrew, 1, 100));
    if (stands) c.dug = std::max<int16_t>(c.dug, 900);
}

// What a shell does to a wall goes with its calibre and its speed. The table above is one for field howitzers and heavy guns, which start at some 450 m/s; a
// mortar bomb comes at less than half of that and bursts outside. That it goes with the speed itself is the rule of thumb; the bounds are ours.
float punch(const Weapon& w) {
    const float mm = w.calibre > 0 ? w.calibre : w.shell > 0 ? 100 * std::cbrt(w.shell / 14) : 0;
    return mm < 15 ? 0 : mm * std::clamp((w.speed > 0 ? w.speed : 450) / 450, 0.3f, 1.5f);
}

// How many of its men, out of one, have a roof over them: a company with a single pillbox has the others in the trenches beside it.
float Battle::roofed(const Company& c) const { return !c.works || without & Works ? 0 : std::min(1.0f, float(c.posts) * kRoom / float(std::max<int>(1, c.men))); }

// Of the fire that would reach men in a deep trench, how much reaches men behind walls. Bullets come through the loopholes only, splinters hardly ever;
// a small gun that sees the loophole can put its shell through it. What hits the walls themselves is pound(). Shares ours.
float Battle::through(const Company& t, const Weapon& w, bool behind) const {
    const float in = roofed(t) * (behind && w.shell <= 0 ? 0.5f : 1.0f);         // the door and the back of it: half as good, ours; the roof is the same from everywhere
    return in > 0 ? 1 - in * (1 - (w.shell <= 0 ? 0.25f * shutters(t) : w.indirect ? 0.1f * shutters(t) : 1.0f)) : 1;
}

// And of its noise. What frightens men in a trench is what passes over their heads; behind a wall it is what strikes the loophole they look out of: of bullets the same quarter;
// of shells laid round a work of eight metres with 130 m of spread, those within some 25 m, one in seven: dust and smoke before the slit. One that hits the wall is heard by all of them: hole().
float Battle::dulled(const Company& t, const Weapon& w, bool behind) const { return t.works ? std::max(through(t, w, behind), 1 - 0.85f * roofed(t)) : 1; }
bool Battle::behind(const Company& t, const Company& from) { return (t.worksX || t.worksY) && int64_t(from.x - t.x) * t.worksX + int64_t(from.y - t.y) * t.worksY < 0; }

// Shells that hit a work itself: this beat's part of a volley. Either the wall stands, and has lost something, or it does not.
void Battle::pound(const Volley& v, float rounds) {
    const Weapon& w = weapons[v.weapon];
    const float e = punch(w);
    if (e <= 0 || rounds <= 0 || without & Works) return;
    const Company& a = companies[size_t(v.shooter)];
    auto on = [&](int j, bool flat, float hits) {
        const Company& t = companies[size_t(j)];
        const int salt = v.weapon << 10 | int(t.id & 1023);
        const int n = std::min(draw(hits, a.id, pStrikes, salt), 16);
        for (int k = 0; k < n; ++k) hole(j, e * (0.85f + 0.3f * unit(a.id, pThrough, salt << 4 | k)), flat, a.id, salt << 4 | k, &a);
    };
    if (v.spread) {                                             // somewhere in the square
        nearby(v.x * 10, v.y * 10, v.spread * 10, v.spread * 10, [&](int j, const Quick& q) {
            const Company& t = companies[size_t(j)];
            if (!(q.flags & fGone) && t.works) on(j, false, rounds * float(t.posts) * kSide * kSide / (4 * float(v.spread) * float(v.spread)));
            return false;
        });
        return;
    }
    if (v.target < 0) return;
    const Company& t = companies[size_t(v.target)];
    if (!t.works || t.gone()) return;
    // Who sees it aims at the wall, which is some four times as large as a tank from the front, and hits the same place again; the others put their shells round it
    // as tear() draws them, 130 m to either side at most and most of them near the middle. Several works of one company lie apart, and one shell can hit only one.
    const float dx = float(t.x - a.x) / 10, dy = float(t.y - a.y) / 10, d = std::sqrt(dx * dx + dy * dy);
    const bool flat = w.hit500 > 0 && d < 1500 && sight(v.shooter, v.target) > 0;
    on(v.target, flat, rounds * (flat ? std::min(0.8f, 4 * w.hit500 * std::exp(-(d - 500) / 480)) : float(t.posts) / float(std::min<int>(4, t.posts)) * kSide * kSide / (130 * 130)));
}

// One hit, of a force in millimetres. Two of 100 mm break class A, which stands one of 125, and two of 155 do not quite break C, which stands one of 187: a hit of four fifths of
// what a wall stands costs it a fifth, so 0.4 times the cube. Whoever does not see where he hits rarely hits the same place twice: a quarter, ours.
// `same`: he sees it and stays with the nearest; the others hit one or the other.
void Battle::hole(int j, float force, bool same, uint32_t key, int k, const Company* from) {
    if (!companies[size_t(j)].works) return;
    const std::vector<int> mine = heldBy(j);
    if (mine.empty()) return;
    int b = mine[0];
    if (same && from) b = nearest(mine, *from);
    else if (mine.size() > 1) b = mine[std::min(mine.size() - 1, size_t(unit(key, pWhich, k) * float(mine.size())))];
    Harm& h = harm(j);
    const float r = force / float(bunkers[size_t(b)].stands);
    const int wear = r >= 1 ? 0 : int(std::min(1000.0f, 400 * r * r * r * (same ? 1.0f : 0.25f)) + 0.5f);
    h.breached = int16_t(h.breached + (r >= 1)), h.wear = int16_t(std::min(1000, h.wear + wear));
    dent(b, r >= 1, wear);
    h.noise += int32_t(std::min(3.0f, 0.5f + r) * kPart);
}
void Battle::dent(int b, int breached, int wear) {
    auto& all = work_.dents;
    auto it = std::find_if(all.begin(), all.end(), [&](auto& d) { return d.bunker == b; });
    if (it == all.end()) all.push_back({b, breached, wear}); else it->breached += breached, it->wear = std::min(1000, it->wear + wear);
}
int Battle::nearest(const std::vector<int>& of, const Company& from) const {
    auto off = [&](int q) { const int64_t dx = int64_t(bunkers[size_t(q)].x) * 10 - from.x, dy = int64_t(bunkers[size_t(q)].y) * 10 - from.y; return dx * dx + dy * dy; };
    return *std::min_element(of.begin(), of.end(), [&](int a, int b) { const auto p = off(a), q = off(b); return p != q ? p < q : bunkers[size_t(a)].id < bunkers[size_t(b)].id; });
}

// A shell or a load of bombs that falls where works are in which nobody is: the same walls, by where it fell.
void Battle::stray(const Weapon* w, int32_t x, int32_t y) {
    const float reach = kSide * 0.564f + (!w || w->shell > 100 ? 3.0f : 0.0f), force = (w ? punch(*w) : 220.0f) * (0.85f + 0.3f * unit(uint32_t(x * 7919 + y), pStray, beat));
    if (force <= 0 || without & Works) return;
    for (size_t k = 0; k < bunkers.size(); ++k) if (const Bunker& b = bunkers[k]; b.holder < 0 && !b.gone() && std::abs(b.x - x) < 12 && std::abs(b.y - y) < 12 && std::hypot(float(b.x - x), float(b.y - y)) < reach) {
        const float r = force / float(b.stands);
        dent(int(k), r >= 1, r >= 1 ? 0 : int(100 * r * r * r + 0.5f));
    }
}
void Battle::crumble() {
    for (auto& d : work_.dents) if (Bunker& b = bunkers[size_t(d.bunker)]; b.holder < 0 && !b.gone()) {
        b.stands = int16_t(std::max(20, int(b.stands) * (1000 - std::min(d.wear, 900)) / 1000));
        if (d.breached) fall(size_t(d.bunker), Bunker::Broken, b.side == Side::Germany ? Side::Poland : Side::Germany);
    }
    work_.dents.clear();
}
void Battle::fall(size_t k, Bunker::State s, Side by) {
    Bunker& b = bunkers[k];
    if (b.holder >= 0) b.left = tick;
    b.state = s, b.by = by, b.since = tick, b.holder = -1;
}

// For guns whose every shell has a place: one that fell so many metres from the middle of a company in works, the k-th of whoever is `key`. Very heavy ones break a wall three metres beside it
// as well, like a bomb of 250 kg. Where a company has several works they lie within 130 m of its middle.
void Battle::shellAt(int j, const Weapon& w, float off, uint32_t key, int k) {
    const Company& t = companies[size_t(j)];
    if (!t.works || without & Works) return;
    const float reach = kSide * 0.564f + (w.shell > 100 ? 3.0f : 0.0f);       // a circle of the same size
    if (t.posts == 1 ? off < reach : off < 130 && unit(key, pStrikes, k) < float(t.posts) * reach * reach / (130 * 130)) hole(j, punch(w) * (0.85f + 0.3f * unit(key, pThrough, k)), false, key, k);
}

// Bombs from the air, each dive bomber with one of 250 and four of 50 kg, spread as bomb() has it. What they break: one of 50 kg took a corner off guardhouse 5 with its 45 cm
// (Dziewanowski and others, 2024); 120 and 220 mm are ours. The large one need not hit: within three metres of the wall it does the same.
void Battle::bombs(int j, float near, uint32_t key) {
    const Company& t = companies[size_t(j)];
    if (!t.works || without & Works) return;
    constexpr float area = 3.1416f * 180 * 180;
    for (int kind = 0; kind < 2; ++kind) {
        const float side = kind ? kSide : kSide + 6, hits = near * (kind ? 4.0f : 1.0f) * side * side / area * float(t.posts);
        for (int k = 0, n = std::min(16, draw(hits, t.id, pLoads, int(key % 1000) * 2 + kind)); k < n; ++k) hole(j, kind ? 120.0f : 220.0f, false, key, kind * 16 + k);
    }
}

// Men lost in works that gave way in this beat; what is left of the works. Of the twelve in guardhouse 5 seven or more were killed and the others were buried or stunned.
int Battle::bury(int i, const Harm&) {
    Company& c = companies[size_t(i)];
    int lost = 0, k = 0;
    for (const int q : heldBy(i)) {
        auto d = std::find_if(work_.dents.begin(), work_.dents.end(), [&](auto& e) { return e.bunker == q; });
        if (d == work_.dents.end()) continue;
        Bunker& b = bunkers[size_t(q)];
        b.stands = int16_t(std::max(20, int(b.stands) * (1000 - std::min(d->wear, 900)) / 1000));
        if (!d->breached || c.posts <= 0) continue;
        lost += int(std::min(float(c.men - lost) / float(c.posts), float(kRoom)) * (0.4f + 0.5f * unit(c.id, pBuried, k++)) + 0.5f), --c.posts;
        fall(size_t(q), Bunker::Broken, c.side == Side::Germany ? Side::Poland : Side::Germany);
    }
    house(i);
    if (c.posts <= 0) c.dug = std::min<int16_t>(c.dug, 500);    // in the ruins
    return lost;
}

// ---- Who is in them ----------------------------------------------------------------------------------------------
std::vector<int> Battle::heldBy(int i) const {
    std::vector<int> all;
    for (size_t k = 0; k < bunkers.size(); ++k) if (bunkers[k].holder == i) all.push_back(int(k));
    return all;
}
// What a company has of its works. They look where most of them look.
void Battle::house(int i) {
    Company& c = companies[size_t(i)];
    int n = 0, stands = 0, x = 0, y = 0;
    for (const int q : heldBy(i)) { const Bunker& b = bunkers[size_t(q)]; ++n, stands += b.stands, x += b.faceX, y += b.faceY; }
    c.posts = int8_t(std::min(n, 100)), c.works = int16_t(n ? stands / n : 0);
    const float l = std::hypot(float(x), float(y));
    c.worksX = int16_t(l > 0 ? float(x) / l * 1000 : 0), c.worksY = int16_t(l > 0 ? float(y) / l * 1000 : 0);
}
void Battle::leaveWorks(Company& c) { c.works = c.wire = c.mines = c.worksX = c.worksY = 0, c.posts = 0; }

// Works a company was put into by hand, shelter(): they are built round it, look to all sides, and are its own from the first minute.
void Battle::found(int i) {
    const Company& c = companies[size_t(i)];
    std::vector<Bunker> all;
    for (int k = 0; k < c.posts; ++k) {
        Bunker b;
        const float a = float(k) * 2.399963f, r = c.posts > 1 ? 130 * std::sqrt((float(k) + 0.5f) / float(c.posts)) : 0;
        b.x = c.x / 10 + int32_t(r * std::cos(a)), b.y = c.y / 10 + int32_t(r * std::sin(a));
        b.id = 0x7full << 56 | uint64_t(c.id & 0xffffff) << 32 | uint64_t(uint32_t(tick) & 0xffffff) << 8 | uint64_t(k);        // byHand()
        b.stands = b.built = c.works, b.wire = c.wire, b.mines = c.mines, b.side = c.side, b.holder = i;
        all.push_back(b);
    }
    add(all);
}

void Battle::garrison(bool now) {
    if (without & Works) return;
    const bool hand = std::any_of(companies.begin(), companies.end(), [](const Company& c) { return c.works && !c.gone(); });
    if (bunkers.empty() && !hand) return;
    auto enter = [&](Company& c, const Bunker& b) { c.wire = std::max(c.wire, b.wire), c.mines = std::max(c.mines, b.mines), c.dug = std::max<int16_t>(c.dug, 900); };
    if (now) for (const Bunker& b : bunkers) if (b.holder >= 0 && !companies[size_t(b.holder)].works) enter(companies[size_t(b.holder)], b), house(b.holder);        // put into them with their place
    std::vector<int> has(companies.size(), 0);
    for (const Bunker& b : bunkers) if (b.holder >= 0) ++has[size_t(b.holder)];
    if (hand) for (size_t i = 0; i < companies.size(); ++i) if (const Company& c = companies[i]; c.works && c.posts > 0 && !has[i] && !c.gone()) found(int(i)), has[i] = c.posts;
    // Out of them: whoever has marched, or is no more.
    std::vector<int> empty;
    for (size_t k = 0; k < bunkers.size(); ++k) {
        Bunker& b = bunkers[k];
        if (b.holder >= 0) if (Company& c = companies[size_t(b.holder)]; c.gone() || c.moving || !c.works) {
            if (c.moving) leaveWorks(c);                        // far from the enemy a march is settled only when it is over
            --has[size_t(b.holder)], b.holder = -1, b.left = tick;
        }
        if (b.holder < 0 && !b.gone()) empty.push_back(int(k));
    }
    if (empty.empty()) return;
    // Into them: the nearest first, whatever the order of the lists.
    struct Want { int64_t far; uint32_t id; uint64_t work; int company, bunker; };
    std::vector<Want> all;
    auto about = [&](const Bunker& b, int32_t reach, auto f) {
        const int32_t x = b.x * 10, y = b.y * 10;
        if (!now) return nearby(x, y, reach, reach, [&](int j, const Quick&) { return f(j, companies[size_t(j)]); });
        for (size_t j = 0; j < companies.size(); ++j) if (const Company& c = companies[j]; std::abs(c.x - x) <= reach && std::abs(c.y - y) <= reach && f(int(j), c)) return true;
        return false;
    };
    for (const int k : empty) {
        const Bunker& b = bunkers[size_t(k)];
        if (!now && b.left == tick) continue;
        int cold = -1;                                          // for the other side: asked when somebody wants to know
        about(b, kNear, [&](int j, const Company& c) {
            if (c.gone() || c.moving || !c.path.empty() || c.men <= 0 || !foot(c) || c.order == Order::FallBack || (c.state != State::Ready && c.state != State::Stalled) || (has[size_t(j)] && !c.works)) return false;
            const int64_t dx = c.x - int64_t(b.x) * 10, dy = c.y - int64_t(b.y) * 10, d = dx * dx + dy * dy;
            if (has[size_t(j)] * kRoom >= c.men || d > int64_t(kNear) * kNear) return false;
            if (c.side != b.side) {
                if (d > int64_t(kAt) * kAt || c.suppression >= 500) return false;
                if (cold < 0) cold = (b.left < 0 || tick - b.left >= kCold) && !about(b, kAbout, [&](int, const Company& o) { return o.side == b.side && !o.gone() && o.state != State::Routed; });
                if (!cold) return false;
            }
            all.push_back({d, c.id, b.id, j, k});
            return false;
        });
    }
    std::sort(all.begin(), all.end(), [](const Want& a, const Want& b) { return a.far != b.far ? a.far < b.far : a.id != b.id ? a.id < b.id : a.work < b.work; });
    std::vector<int> in;
    for (const Want& w : all) {
        Bunker& b = bunkers[size_t(w.bunker)];
        Company& c = companies[size_t(w.company)];
        int& n = has[size_t(w.company)];
        if (b.holder >= 0 || n * kRoom >= c.men || n >= 100) continue;
        if (b.side != c.side) {
            if (b.state == Bunker::Prepared) b.state = Bunker::Whole, b.laid = 0;        // the charges are found
            b.side = c.side;
            events.push_back({tick, c.name + " takes a work of the enemy", c.battalion, w.company, int(c.side), b.x, b.y});
        }
        b.holder = w.company, ++n;
        enter(c, b);
        if (std::find(in.begin(), in.end(), w.company) == in.end()) in.push_back(w.company);
    }
    for (const int i : in) house(i);
}

void Battle::add(const std::vector<Bunker>& more) {
    for (const Bunker& b : more) {
        const auto it = std::lower_bound(bunkers.begin(), bunkers.end(), b.id, [](const Bunker& a, uint64_t id) { return a.id < id; });
        if (it == bunkers.end() || it->id != b.id) { bunkers.insert(it, b); continue; }
        const Bunker was = *it;
        if (b.gone() != it->gone() ? b.gone() : it->holder < 0 && (b.holder >= 0 || std::max(b.since, b.left) > std::max(it->since, it->left) || (b.left == it->left && b.stands < it->stands))) *it = b;
        it->spared = was.spared | b.spared;                     // what each side wants of it holds in both, and nobody forgets what he has seen
        if (was.gone() && b.gone()) it->known = was.known | b.known;
        if (it->state == Bunker::Whole && was.state == b.state) it->laid = std::max(was.laid, b.laid);       // work begun on charges
    }
}

// ---- Blowing them up ---------------------------------------------------------------------------------------------
int Battle::chargeWork(size_t k, Side by, int company) {
    if (k >= bunkers.size() || !seemsWhole(bunkers[k], by)) return -1;                   // what he cannot know the engineers find there
    const Bunker& b = bunkers[k];
    const int who = sappers(b.x, b.y, by, company);
    if (who < 0) return -1;
    tell(who, Order::Move, b.x, b.y, 5);
    companies[size_t(who)].work = b.id, companies[size_t(who)].bridge = 0;
    return who;
}
bool Battle::fireWork(size_t k, Side by) {
    if (k >= bunkers.size() || bunkers[k].state != Bunker::Prepared || bunkers[k].by != by || !hands(bunkers[k], by)) return false;
    bunkers[k].laid = 2000, bunkers[k].spared = uint8_t(bunkers[k].spared & ~(1 << int(by)));      // it goes in the next minute, or as soon as nobody of ours is in it
    return true;
}
bool Battle::spareWork(size_t k, Side by, bool yes) {
    if (k >= bunkers.size() || !(seemsWhole(bunkers[k], by) || bunkers[k].state == Bunker::Prepared)) return false;
    Bunker& b = bunkers[k];
    const uint8_t bit = uint8_t(1 << int(by));                  // his alone, as with a bridge: the enemy does with it what he likes
    b.spared = yes ? b.spared | bit : uint8_t(b.spared & ~bit);
    if (b.state == Bunker::Prepared && b.by == by) b.laid = std::min(b.laid, 1000);
    return true;
}
Battle::Charging Battle::wouldChargeWork(size_t k, Side by, int company) const {
    Charging r;
    if (k >= bunkers.size() || !seemsWhole(bunkers[k], by)) return r;
    const Bunker& b = bunkers[k];
    if ((r.company = sappers(b.x, b.y, by, company)) < 0) return r;
    const Company& c = companies[size_t(r.company)];
    std::tie(r.metres, r.minutes) = walk(c, float(b.x), float(b.y));
    r.minutes += 5 + int(30 * 170 / float(std::max<int>(20, c.men)) + 0.5f), r.underFire = c.suppression >= 250;
    return r;
}
bool Battle::hands(const Bunker& b, Side by) const {
    return std::any_of(companies.begin(), companies.end(), [&](const Company& c) { return c.side == by && effective(c) && c.suppression < 700 && types[c.type].branch == Branch::Engineer && std::hypot(float(c.x) / 10 - float(b.x), float(c.y) / 10 - float(b.y)) < kHands; });
}

// Once a minute. Half an hour for a full company of engineers, ours: not under fire, on the spot, with no enemy within half a kilometre and nobody but our own in the work. What is ready goes
// when he says so, or when the enemy is about to have it, unless it is to stand.
void Battle::collapse() {
    for (size_t i = 0; i < companies.size(); ++i) if (Company& c = companies[i]; c.held && c.work && effective(c) && types[c.type].branch == Branch::Engineer && c.path.empty() && c.told.at < 0 && !c.moving && c.suppression < 250)
        for (Bunker& b : bunkers) if (b.id == c.work) {
            const int32_t x = b.x * 10, y = b.y * 10;
            if (std::abs(c.x - x) > 800 || std::abs(c.y - y) > 800) break;
            if (b.gone()) {                                     // somebody was there before them, or a shell
                if (!(b.known >> int(c.side) & 1)) b.known = uint8_t(b.known | 1 << int(c.side)), events.push_back({tick, c.name + " finds the work in ruins", c.battalion, int(i), int(c.side), b.x, b.y});
                c.work = 0;
                break;
            }
            if (b.state == Bunker::Prepared && b.by != c.side && b.holder < 0) b.state = Bunker::Whole, b.laid = 0, events.push_back({tick, c.name + " takes the enemy's charges out of a work", c.battalion, int(i), int(c.side), b.x, b.y});
            if (b.state != Bunker::Whole || (b.holder >= 0 && companies[size_t(b.holder)].side != c.side)) break;
            if (nearby(x, y, 5000, 5000, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && q.flags & fEffective; })) break;
            if ((b.laid += 1000 * c.men / (170 * 30)) < 1000) break;
            b.laid = 1000, b.state = Bunker::Prepared, b.by = c.side, b.since = tick;
            events.push_back({tick, "Charges are laid in a work", c.battalion, int(i), int(c.side), b.x, b.y});
            break;
        }
    for (size_t k = 0; k < bunkers.size(); ++k) if (const Bunker& b = bunkers[k]; b.state == Bunker::Prepared && !(b.spared >> int(b.by) & 1)) {
        const int32_t x = b.x * 10, y = b.y * 10;
        if (b.laid <= 1000 && !(b.holder < 0 && hands(b, b.by) && nearby(x, y, 1500, 1500, [&](int, const Quick& q) { return q.side != uint8_t(b.by) && q.flags & fEffective && q.seen >= 300; }))) continue;
        if (b.holder >= 0 || nearby(x, y, 600, 600, [&](int, const Quick& q) { return q.side == uint8_t(b.by) && !(q.flags & (fGone | fRouted)); })) continue;
        const Side by = b.by;
        fall(k, Bunker::Blown, by), bunkers[k].known = uint8_t(1 << int(by));
        events.push_back({tick, "A work is blown up", -1, -1, int(by), b.x, b.y});
    }
    if (tick % 10) return;                                      // who sees from a kilometre that one is gone
    for (Bunker& b : bunkers) if (b.gone() && b.known != 3)
        nearby(b.x * 10, b.y * 10, 10000, 10000, [&](int, const Quick& q) { if (!(q.flags & fGone)) b.known = uint8_t(b.known | 1 << q.side); return b.known == 3; });
}

std::vector<Bunker> Battle::bunkersAs(Side side) const {
    std::vector<Bunker> out = bunkers;
    for (Bunker& b : out) {
        if (seemsWhole(b, side) && b.state != Bunker::Whole) b.state = Bunker::Whole, b.since = -1, b.laid = 0;
        b.spared = uint8_t(b.spared & 1 << int(side));
        if (b.side != side) b.stands = b.built;
        if (b.holder >= 0 && companies[size_t(b.holder)].side != side) b.holder = -1;
    }
    return out;
}

// A post in works that stand. Where would they run? Out of the door, across open ground, under the fire they are sheltered from. So nobody leaves without an order, however
// little heart he has left; but when he has none, or no round, and storming riflemen are at the door, they give up, all together. True if that settles how it stands with them.
bool Battle::holds(int i) {
    Company& c = companies[size_t(i)];
    if (roofed(c) < 0.5f || c.men < c.start / 8 || c.moving || c.order == Order::FallBack) return false;
    bool dry = c.reserve <= 0;
    for (int g = 0; g < kGroups; ++g) dry &= c.arms[g] <= 0 || c.ammo[g] <= 0;
    const int heart = 190 + (500 - c.experience) / 10;           // where others run: waver()
    c.state = State::Ready;
    if ((c.cohesion >= heart && !dry) || c.wire > 500) return true;
    if (!nearby(c.x, c.y, 1500, 1500, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && q.heed & 2 && !(q.flags & (fHard | fGuns)); })) return true;
    c.captured = int16_t(c.captured + c.men), c.lost += c.men, c.men = 0, c.state = State::Gone;
    forget(i), say(c.name + (dry ? " has fired its last round and gives up" : " gives up"), c.battalion, i);
    return true;
}

// ---- Wire and mines ----------------------------------------------------------------------------------------------
// Before a company that lies in its trench for days there is wire: src/units draws it from Company::dug 950 on, some forty metres before the foremost trench. Whoever goes in has
// to get through it, and lies before it while a few men cut. How long that takes is ours: ten minutes for a company of riflemen with their cutters, three for a platoon of
// engineers with charges; tanks roll it down. Men whose heads are kept down cut nothing.
constexpr int32_t kWire = 1500;                                 // decimetres, the distance from which riflemen storm: grapple()

float Battle::tangled(const Company& c) const {
    if (without & Wire || armoured(c) || c.order == Order::FallBack || c.path.size() < 2) return 1;
    const float dx = float(c.path[c.path.size() - 2] * 10 - c.x), dy = float(c.path[c.path.size() - 1] * 10 - c.y);
    int most = 0;
    nearby(c.x, c.y, kWire, kWire, [&](int j, const Quick& q) {
        const Company& t = companies[size_t(j)];
        if (q.side != uint8_t(c.side) && !(q.flags & fGone) && t.wire > most && !behind(t, c) && float(q.x - c.x) * dx + float(q.y - c.y) * dy > 0) most = t.wire;
        return false;
    });
    return 1 - 0.9f * float(most) / 1000;
}

void Battle::cut(int i, int j) {                                // riflemen, engineers or tanks before the wire and among the mines of another, for a beat
    const Company &a = companies[size_t(i)], &t = companies[size_t(j)];
    if ((!t.wire && !t.mines) || without & Wire || behind(t, a)) return;         // both lie on the side its works look to
    const bool tanks = armoured(a), sappers = types[a.type].branch == Branch::Engineer;
    const float bit = 1 / float(beats), many = tanks ? float(a.vehiclesRunning()) / 20 : float(a.men) / 130, able = 1 - float(a.suppression) / 1000;
    Harm& h = harm(j);
    if (t.wire) h.cut = int16_t(std::min(1000.0f, float(h.cut) + (tanks || sappers ? 1000.0f : 100.0f) * many * able * bit + 0.5f));
    if (!t.mines) return;
    h.swept = int16_t(std::min(1000.0f, float(h.swept) + (sappers ? 1000.0f : 30.0f) * many * able * bit + 0.5f));
    // Two men of a company that goes across, or a tank in twenty; engineers know what they are looking for. Ours.
    const float full = float(t.mines) / 1000 * many * bit * (sappers ? 0.3f : 1.0f);
    if (tanks) { for (int k = 0, n = draw(0.35f * full, a.id, pMined, int(t.id & 1023)); k < n; ++k) harm(i).broken[int(unit(a.id, pSnipped, k) * kKinds)]++; }
    else if (a.moving) harm(i).men += int32_t(1.5f * full * kPart), harm(i).noise += int32_t(1.5f * full * kPart);
}

// Storming a work: of what riflemen do to men in holes only so much; and engineers with charges on poles, who break it whatever it stands: a platoon in the better part of an hour
// once it is through the wire and the crew cannot see it come, a fortress in four. The first time is ours; the second has been set by Węgierska Górka, where assault groups with engineers went
// on from the evening until late at night without taking one of the four (pl.wikipedia). Shares ours.
float Battle::storm(int i, int j, float heads) {
    const Company &a = companies[size_t(i)], &t = companies[size_t(j)];
    const bool back = behind(t, a);                             // no wire there, and the door
    const float open = without & Wire || back ? 1 : 1 - float(t.wire) / 1000;
    if (!t.works || without & Works) return open;
    const bool sappers = types[a.type].branch == Branch::Engineer;
    if (sappers && open > 0.5f && heads < 0.5f && unit(a.id, pCharge, int(t.id & 0xfffff)) < (t.works >= 100 ? 0.004f : 0.02f) * float(a.men) / 40 / float(beats))
        if (const auto mine = heldBy(j); !mine.empty()) ++harm(j).breached, dent(nearest(mine, a), 1, 0);
    return open * (1 - roofed(t) * (back ? 0.5f : 1.0f) * (1 - (sappers ? 0.6f : 0.2f) * shutters(t)));
}
}  // namespace sim
