// Works: posts of earth and logs, of brick and of concrete, the men in them, and the wire and the mines before them. A company with
// Company::works 0 and without wire is not touched by any of this.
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
#include <cmath>

namespace sim {
namespace {
enum { pStrikes = 60, pThrough, pBuried, pLoads, pCharge, pSnipped, pMined };
constexpr float kSide = 8;                                      // metres: a work seen from above
constexpr int kCrew = 12, kRoom = 16;                           // men in one, and the most it takes: guardhouse 5 of the Westerplatte had twelve, guardhouse 1 some fifteen, those at Węgierska Górka about eighteen
// What was built as a fortress, class A and more, has loopholes with plates of steel and shutters; those of logs, brick and thin concrete are open. How much less comes through is ours.
float shutters(const Company& c) { return c.works >= 100 ? 0.3f : 1.0f; }
}  // namespace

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
float Battle::through(const Company& t, const Weapon& w) const {
    const float in = roofed(t);
    return in > 0 ? 1 - in * (1 - (w.shell <= 0 ? 0.25f * shutters(t) : w.indirect ? 0.1f * shutters(t) : 1.0f)) : 1;
}

// And of its noise. What frightens men in a trench is what passes over their heads; behind a wall it is what strikes the loophole they look out of: of bullets the same quarter;
// of shells laid round a work of eight metres with 130 m of spread, those within some 25 m, one in seven: dust and smoke before the slit. One that hits the wall is heard by all of them: hole().
float Battle::dulled(const Company& t, const Weapon& w) const { return t.works ? std::max(through(t, w), 1 - 0.85f * roofed(t)) : 1; }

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
        for (int k = 0; k < n; ++k) hole(j, e * (0.85f + 0.3f * unit(a.id, pThrough, salt << 4 | k)), flat);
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
void Battle::hole(int j, float force, bool same) {
    const Company& t = companies[size_t(j)];
    if (!t.works) return;
    Harm& h = harm(j);
    const float r = force / float(t.works);
    if (r >= 1) ++h.breached;
    else h.wear = int16_t(std::min(1000.0f, float(h.wear) + 400 * r * r * r * (same ? 1.0f : 0.25f) + 0.5f));
    h.noise += int32_t(std::min(3.0f, 0.5f + r) * kPart);
}

// For guns whose every shell has a place: one that fell so many metres from the middle of a company in works, the k-th of whoever is `key`. Very heavy ones break a wall three metres beside it
// as well, like a bomb of 250 kg. Where a company has several works they lie within 130 m of its middle.
void Battle::shellAt(int j, const Weapon& w, float off, uint32_t key, int k) {
    const Company& t = companies[size_t(j)];
    if (!t.works || without & Works) return;
    const float reach = kSide * 0.564f + (w.shell > 100 ? 3.0f : 0.0f);       // a circle of the same size
    if (t.posts == 1 ? off < reach : off < 130 && unit(key, pStrikes, k) < float(t.posts) * reach * reach / (130 * 130)) hole(j, punch(w) * (0.85f + 0.3f * unit(key, pThrough, k)), false);
}

// Bombs from the air, each dive bomber with one of 250 and four of 50 kg, spread as bomb() has it. What they break: one of 50 kg took a corner off guardhouse 5 with its 45 cm
// (Dziewanowski and others, 2024); 120 and 220 mm are ours. The large one need not hit: within three metres of the wall it does the same.
void Battle::bombs(int j, float near, uint32_t key) {
    const Company& t = companies[size_t(j)];
    if (!t.works || without & Works) return;
    constexpr float area = 3.1416f * 180 * 180;
    for (int kind = 0; kind < 2; ++kind) {
        const float side = kind ? kSide : kSide + 6, hits = near * (kind ? 4.0f : 1.0f) * side * side / area * float(t.posts);
        for (int k = 0, n = std::min(16, draw(hits, t.id, pLoads, int(key % 1000) * 2 + kind)); k < n; ++k) hole(j, kind ? 120.0f : 220.0f, false);
    }
}

// Men lost in works that gave way in this beat; what is left of the works. Of the twelve in guardhouse 5 seven or more were killed and the others were buried or stunned.
int Battle::bury(int i, const Harm& h) {
    Company& c = companies[size_t(i)];
    c.works = int16_t(std::max(20, int(c.works) * (1000 - std::min<int>(h.wear, 900) / std::max<int>(1, c.posts)) / 1000));
    int lost = 0;
    for (int k = 0; k < h.breached && c.posts > 0; ++k, --c.posts) lost += int(std::min(float(c.men - lost) / float(c.posts), float(kRoom)) * (0.4f + 0.5f * unit(c.id, pBuried, k)) + 0.5f);
    if (c.posts <= 0) c.works = 0, c.posts = 0, c.dug = std::min<int16_t>(c.dug, 500);      // in the ruins
    return lost;
}

// Known fault: works belong to the place, not to the company. Whoever makes a sortie, or is moved by 200 m, comes back to open ground although his bunker stands, and the enemy cannot use it either.
void Battle::leaveWorks(Company& c) { c.works = c.wire = c.mines = 0, c.posts = 0; }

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
        if (q.side != uint8_t(c.side) && !(q.flags & fGone) && t.wire > most && float(q.x - c.x) * dx + float(q.y - c.y) * dy > 0) most = t.wire;
        return false;
    });
    return 1 - 0.9f * float(most) / 1000;
}

void Battle::cut(int i, int j) {                                // riflemen, engineers or tanks before the wire and among the mines of another, for a beat
    const Company &a = companies[size_t(i)], &t = companies[size_t(j)];
    if ((!t.wire && !t.mines) || without & Wire) return;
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
    const float open = without & Wire ? 1 : 1 - float(t.wire) / 1000;
    if (!t.works || without & Works) return open;
    const bool sappers = types[a.type].branch == Branch::Engineer;
    if (sappers && open > 0.5f && heads < 0.5f && unit(a.id, pCharge, int(t.id & 0xfffff)) < (t.works >= 100 ? 0.004f : 0.02f) * float(a.men) / 40 / float(beats)) ++harm(j).breached;
    return open * (1 - roofed(t) * (1 - (sappers ? 0.6f : 0.2f) * shutters(t)));
}
}  // namespace sim
