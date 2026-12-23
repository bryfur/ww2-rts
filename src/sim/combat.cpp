// Seeing, shooting, suffering and moving, in beats of ten seconds. Every beat companies move, fire lands, and men and
// units give way. Once a minute, at beat id mod 6, a company takes stock of the minute behind it, looks and aims; its fire
// then lands bit by bit over the next six beats. A staff's map game plays whole minutes: the same code with one beat a minute.
//
// Every phase reads the state as the phase before left it, and gathers its results in whole numbers before applying them,
// so neither the order of the companies nor, later, the number of threads matters. Only companies near an enemy go
// through all of it.
#include "sim.hpp"
#include <cmath>
#include <tuple>

namespace sim {
namespace {
uint64_t mix(uint64_t v) { v ^= v >> 30, v *= 0xbf58476d1ce4e5b9ull, v ^= v >> 27, v *= 0x94d049bb133111ebull; return v ^ v >> 31; }
enum Purpose { pMen = 1, pHits, pPierce, pResult, pKind, pOverrun, pAssault, pCrew, pYield, pStorm, pWhen, pPatrol, pRounds, pFallX, pFallY, pLight };
// How far a weapon's hits on tanks fall off with distance.
int32_t part(float v) { return int32_t(v * 4096 + 0.5f); }        // Battle::kPart
float reach(float d) { return std::exp(-(d - 500) / 480); }
constexpr int kLoud = 15;                                       // minutes a battery fires from one place until their guns know where it stands: by sound and flash. Ours
constexpr int kLay = 15, kAnswer = 6;                           // minutes: until a battery that has halted fires at what others see; from a man found to the first shells on him. Both ours
int machinesOf(const CompanyType& t) { return t.vehicles[0].count + t.vehicles[1].count + t.vehicles[2].count; }
}  // namespace

Mover moverOf(const Company& c) {
    if (!armoured(c)) return Mover::Men;
    float most = 0;
    for (int k = 0; k < kKinds; ++k) if (const int v = types[c.type].vehicles[k].vehicle; v >= 0 && c.running[k] > 0) most = std::max(most, vehicles[v].tonnes);
    return most > 10 ? Mover::Heavy : Mover::Light;
}
bool armoured(const Company& c) {
    Branch b = types[c.type].branch;
    return b == Branch::Tank || b == Branch::ArmouredCar || b == Branch::Tankette || b == Branch::Train;
}
bool crewed(const Company& c) { Branch b = types[c.type].branch; return b == Branch::Artillery || b == Branch::AntiTank || b == Branch::AntiAir; }

uint32_t Battle::rule(const std::string& n) {
    static const std::pair<const char*, uint32_t> names[] = {{"gaps", Gaps}, {"patrols", Patrols}, {"works", Works}, {"wire", Wire}, {"digging", Digging}, {"woods", Woods}, {"stealth", Stealth}, {"fear", Fear}, {"ammunition", Ammunition}, {"weariness", Weariness}, {"recovery", Recovery}, {"shells", Shells}, {"racks", Racks}, {"gunnery", Gunnery}};
    for (auto& [name, bit] : names) if (n == name) return bit;
    return 0;
}

float Battle::unit(uint32_t id, int purpose, int k) const {
    return float(mix(mix(seed * 0x9e3779b97f4a7c15ull + uint64_t(since()) + (uint64_t(beat) << 40)) ^ (uint64_t(id) << 32 | uint64_t(purpose) << 24 | uint64_t(k))) >> 40) / 16777216.0f;
}
float Battle::chance(uint32_t id, int purpose, int k) const {
    return float(mix(mix(seed * 0x9e3779b97f4a7c15ull + 77) ^ (uint64_t(id) << 32 | uint64_t(purpose) << 24 | uint64_t(k))) >> 40) / 16777216.0f;
}
int Battle::draw(float e, uint32_t id, int purpose, int k) const {      // Poisson
    if (e <= 0) return 0;
    if (e > 30) return int(e + 0.5f);
    float limit = std::exp(-e), p = 1;
    int n = -1;
    do p *= std::max(1e-7f, unit(id, purpose, k * 64 + ++n)); while (p > limit && n < 60);
    return n;
}
float Battle::sight(int a, int b) {
    const Quick &p = work_.quick[size_t(a)], &q = work_.quick[size_t(b)];
    const float share = ground.view(p.x / 10, p.y / 10, q.x / 10, q.y / 10);
    return smokes.empty() ? share : share * clear(p.x / 10, p.y / 10, q.x / 10, q.y / 10);
}

// ---- Who has to be looked after ------------------------------------------------------------------------------
void Battle::sync(size_t i) {
    const Company& c = companies[i];
    Quick& q = work_.quick[i];
    q.x = c.x, q.y = c.y, q.seen = c.seen, q.suppression = c.suppression, q.side = uint8_t(c.side);
    q.flags = uint8_t((c.gone() ? fGone : 0) | (effective(c) ? fEffective : 0) | (armoured(c) ? fHard : 0) | (crewed(c) ? fGuns : 0) | (c.fired ? fFired : 0) |
                      (c.path.empty() ? 0 : fMoving) | (c.state == State::Routed ? fRouted : 0));
    q.reach = types[c.type].branch == Branch::Artillery || types[c.type].branch == Branch::Train ? 2 : 1;
    q.heed = uint8_t((c.held || c.told.at >= 0 || c.call.at >= 0 || c.word != Word::None ? 1 : 0) | (c.order == Order::Assault && effective(c) ? 2 : 0));
}

void Battle::sort() {
    Work& w = work_;
    const size_t n = companies.size();
    if (w.quick.size() != n || !w.sw) {
        w.quick.resize(n);
        for (size_t i = 0; i < n; ++i) sync(i);
        w.sw = std::max(1, ground.w * ground.cell * 10 / kSquare + 1), w.sh = std::max(1, ground.h * ground.cell * 10 / kSquare + 1);
        w.zw = std::max(1, ground.w * ground.cell * 10 / kSector + 1), w.zh = std::max(1, ground.h * ground.cell * 10 / kSector + 1);
        w.slot.assign(n, -1), w.active.clear(), w.known.clear();
        for (size_t i = 0; i < n; ++i) if (companies[i].knownTick >= 0) w.known.push_back(int(i));
        for (size_t i = 0; i < n; ++i) if (companies[i].fired || companies[i].target >= 0 || companies[i].lost) w.active.push_back(int(i));      // see below
    }
    // Companies by square, those of one square in the order of the list.
    w.start.assign(size_t(w.sw) * size_t(w.sh) + 1, 0), w.list.resize(n);
    w.sides.assign(size_t(w.zw) * size_t(w.zh), 0);
    auto square = [&](const Quick& q) { return size_t(std::clamp(q.y / kSquare, 0, w.sh - 1) * w.sw + std::clamp(q.x / kSquare, 0, w.sw - 1)); };
    auto sector = [&](const Quick& q) { return size_t(std::clamp(q.y / kSector, 0, w.zh - 1) * w.zw + std::clamp(q.x / kSector, 0, w.zw - 1)); };
    for (const Quick& q : w.quick) {
        ++w.start[square(q)];
        if (!(q.flags & fGone)) w.sides[sector(q)] |= uint8_t(1 << q.side);
    }
    int sum = 0;
    for (int& s : w.start) sum += s, s = sum;
    for (size_t i = n; i-- > 0;) w.list[size_t(--w.start[square(w.quick[i])])] = int(i);

    // Whose enemies are in this sector or one beside it (6 km at least), and two away (12 km), for the guns.
    w.near.assign(w.sides.size(), 0);
    for (int y = 0; y < w.zh; ++y) for (int x = 0; x < w.zw; ++x) {
        const uint8_t s = w.sides[size_t(y * w.zw + x)];
        if (!s) continue;
        const uint8_t close = uint8_t((s & 1 ? 2 : 0) | (s & 2 ? 1 : 0));
        for (int j = std::max(0, y - 2); j <= std::min(w.zh - 1, y + 2); ++j) for (int i = std::max(0, x - 2); i <= std::min(w.zw - 1, x + 2); ++i)
            w.near[size_t(j * w.zw + i)] |= uint8_t(close << 4 | (std::abs(i - x) < 2 && std::abs(j - y) < 2 ? close : 0));
    }

    std::vector<int> before = std::move(w.active);
    for (int i : before) w.slot[size_t(i)] = -1;
    w.active.clear(), w.march.clear();
    for (size_t i = 0; i < n; ++i) {
        const Quick& q = w.quick[i];
        if (q.flags & fGone) continue;
        const uint8_t s = w.near[sector(q)];
        if ((q.reach == 2 ? s >> 4 : s) & 1 << q.side) w.slot[i] = int(w.active.size()), w.active.push_back(int(i));
        else if (q.flags & fMoving) w.march.push_back(int(i));
    }
    for (int i : before) if (w.slot[size_t(i)] < 0) {           // the fight has moved on
        Company& c = companies[size_t(i)];
        c.fired = false, c.target = -1, c.lost = 0, c.aimed = c.aimSmoke = false, sync(size_t(i));
    }
    for (int i : w.active) {
        Company& c = companies[size_t(i)];
        if (c.updated < tick - 1) rest(c, tick - 1 - c.updated), sync(size_t(i));      // the last minute it settles at its own beat
    }
}

// ---- Seeing --------------------------------------------------------------------------------------------------
void Battle::look() {
    Work& w = work_;
    const float day = 0.12f + 0.88f * light(), far = float(visibility());
    w.spotted.assign(w.turn.size(), 0);
    for (size_t k = 0; k < w.turn.size(); ++k) {
        const int i = w.turn[k];
        const Company& t = companies[size_t(i)];
        if (t.gone()) continue;
        Cover c = ground.coverAt(t.x / 10, t.y / 10);
        float hide = t.moving ? 1.0f : 0.45f;                   // standing still, a company is hard to see
        if (c == Wood) hide *= 0.45f;
        if (c == Buildings) hide *= 0.55f;
        if (!t.moving) hide *= 1.0f - 0.45f * float(t.dug) / 1000;
        if (t.under(Word::Down, tick)) hide *= 0.7f;
        if (roofed(t) >= 0.5f) hide *= 0.5f + 0.5f * std::min(1.0f, float(t.men) / 120);      // a company's trenches show, the loophole of a dozen men does not; ours
        if (without & Stealth) hide = 1;
        const float reach = std::min(far, (armoured(t) ? 2600.0f : 1700.0f) * hide * (t.fired ? 1.9f : 1.0f) * day);
        float best = 0;
        nearby(t.x, t.y, int32_t(reach * 10), int32_t(reach * 10), [&](int j, const Quick& o) {
            if (o.side == uint8_t(t.side) || o.flags & (fGone | fRouted)) return false;
            float dx = float(o.x - t.x) / 10, dy = float(o.y - t.y) / 10, d = std::sqrt(dx * dx + dy * dy);
            float most = 120 + 480 * (1 - d / reach);
            if (d > reach || most <= best) return false;
            best = std::max(best, sight(j, i) * most);
            return false;
        });
        w.spotted[k] = int16_t(best);
    }
    for (size_t k = 0; k < w.turn.size(); ++k) {
        Company& t = companies[size_t(w.turn[k])];
        if (t.gone()) continue;
        int seen = int(t.seen) - 45 + int(w.spotted[k]);
        // Those it shoots at can tell roughly where from, whatever they see.
        if (t.fired && t.target >= 0 && seen < 450) {
            const Quick& q = w.quick[size_t(t.target)];
            if (std::abs(q.x - t.x) < 15000 && std::abs(q.y - t.y) < 15000) seen = std::min(450, int(t.seen) + 100), w.spotted[k] = std::max<int16_t>(w.spotted[k], 1);
        }
        // Whoever fires long from one place is found, if they have guns that reach him to listen and to answer: both sides, in the battles a player has asked for.
        if (keen && types[t.type].branch == Branch::Artillery) {
            t.loud = t.moving ? int8_t(0) : int8_t(std::clamp(int(t.loud) + (t.fired ? 1 : -1), 0, 2 * kLoud));
            if (t.loud >= kLoud && std::any_of(companies.begin(), companies.end(), [&](const Company& e) {
                    return e.side != t.side && effective(e) && !e.moving && e.arms[0] > 0 && types[e.type].branch == Branch::Artillery && std::hypot(float(e.x - t.x), float(e.y - t.y)) < 10 * float(weapons[types[e.type].group[0].weapon].range); }))
                seen = std::max(seen, 640), w.spotted[k] = std::max<int16_t>(w.spotted[k], 1);
        }
        if (t.seen < 600 && seen >= 600) t.found = tick;
        t.seen = int16_t(std::clamp(seen, 0, 1000));
        w.quick[size_t(w.turn[k])].seen = t.seen;
        if (t.seen < 300 || !w.spotted[k]) continue;            // what the enemy remembers of it
        if (t.knownTick < 0) w.known.push_back(w.turn[k]);
        t.knownTick = tick;
        if (t.seen >= 600) {
            const CompanyType& ty = types[t.type];
            int machines = 0;
            for (auto& v : ty.vehicles) machines += v.vehicle >= 0 ? v.count : 0;
            t.knownSize = int8_t(std::clamp(int(10.0f * (machines ? float(t.vehiclesRunning()) / float(machines) : float(t.men) / float(std::max(1, ty.men))) + 0.5f), 1, 10));
            t.knownWorks = t.works, t.knownX = t.x, t.knownY = t.y, t.knownAs = t.type;
            continue;
        }
        const uint64_t h = mix(uint64_t(t.id) << 32 | uint64_t(since() / 30));     // suspected: within a few hundred metres
        t.knownX = t.x + int32_t(h % 5000) - 2500, t.knownY = t.y + int32_t((h >> 32) % 5000) - 2500;
    }
    // Patrols: who lies within two or three kilometres of the enemy for hours, by night as well, sends some men to find out where
    // he is. They bring back a place within a few hundred metres, not what stands there, and nobody can aim at it. How often they
    // get through is ours: one half-hour in two at a kilometre, one in seven at 2.5.
    if (!(without & Patrols)) for (int i : w.turn) {
        Company& t = companies[size_t(i)];
        if (t.gone() || t.state == State::Routed || (uint32_t(tick) + t.id) % 30 || (t.knownTick >= 0 && tick - t.knownTick < 30)) continue;
        float near = 1e9f;
        nearby(t.x, t.y, 25000, 25000, [&](int, const Quick& q) {
            if (q.side != uint8_t(t.side) && q.flags & fEffective && !(q.flags & (fHard | fGuns)) && q.suppression < 300) near = std::min(near, std::hypot(float(q.x - t.x), float(q.y - t.y)) / 10);
            return false;
        });
        if (near > 2500 || unit(t.id, pPatrol, 0) > std::clamp(0.5f - 0.35f * (near - 1000) / 1500, 0.15f, 0.5f)) continue;
        if (t.knownTick < 0) w.known.push_back(i);
        const uint64_t h = mix(uint64_t(t.id) << 32 | uint64_t(since() / 30));
        t.knownTick = tick, t.knownX = t.x + int32_t(h % 5000) - 2500, t.knownY = t.y + int32_t((h >> 32) % 5000) - 2500;
    }
}

// ---- What a company needs ----
static int capacity(const CompanyType& t, int g) {              // of a store, minutes times ten
    if (t.group[0].weapon >= 0) return t.group[g].weapon >= 0 ? weapons[t.group[g].weapon].minutes * 10 : 0;
    int least = 0;
    for (auto& v : t.vehicles) if (v.vehicle >= 0) {
        const int w = g == 0 ? vehicles[v.vehicle].weapon : g == 1 ? vehicles[v.vehicle].gun : -1;
        if (w >= 0) least = least ? std::min(least, weapons[w].minutes * 10) : weapons[w].minutes * 10;
    }
    return least;
}
int Battle::capacity(const Company& c, int g) const { return sim::capacity(types[c.type], g); }
static bool full(const Company& c) {
    if (c.reserve <= 0) return true;
    for (int g = 0; g < kGroups; ++g) if (c.ammo[g] < capacity(types[c.type], g)) return false;
    return true;
}

// ---- Shooting ------------------------------------------------------------------------------------------------
Battle::Harm& Battle::harm(int j) {                            // a stray shell can wake a company nobody was near
    Work& w = work_;
    int& s = w.slot[size_t(j)];
    if (s < 0) {
        rest(companies[size_t(j)], tick - 1 - companies[size_t(j)].updated);
        s = int(w.active.size()), w.active.push_back(j), w.harm.push_back({});
    }
    return w.harm[size_t(s)];
}

// A battery that comes to a new place has to be laid, and to find its observers, before it can fire at what only they see. At what the
// gunners see themselves it can fire at once. British regiments were expected to be ready a quarter of an hour after the last halt, Polish
// ones needed fifty minutes and more in exercises (papers in docs/design.md); the quarter of an hour for all is ours.
bool Battle::laid(const Company& c) const { return without & Gunnery || (!c.moving && tick - c.halted >= kLay); }

// One company aims and fires for a minute, or for the rest of one if its target is gone: then `only` with that weapon, and
// the ammunition is spent already.
void Battle::aim(int i, float share, int only) {
    Work& w = work_;
    struct Aim { int j; float d, sight; bool hard, indirect, asked; };
    static thread_local std::vector<Aim> aims;
    const float day = 0.25f + 0.75f * light();
    Company& a = companies[size_t(i)];
    if (only < 0) a.aimed = a.aimSmoke = false, a.fired = false, a.target = -1;
    if (a.gone() || a.state == State::Routed) return;
    auto shot = [&](int target, int weapon, float men, float noise, float flank) { volleys.push_back({i, target, weapon, part(men * share), part(noise * share), part(flank * share), std::max(1, int(share * float(beats) + 0.5f))}); };
    {
        const CompanyType& ty = types[a.type];
        float skill = (0.6f + 0.8f * float(a.experience) / 1000) * (1 - 0.85f * float(a.suppression) / 1000);
        if (a.moving) skill *= a.order == Order::Assault ? 0.55f : 0.2f;
        if (a.state == State::Withdrawing) skill *= 0.4f;
        if (a.under(Word::Down, tick)) skill *= 0.6f;
        skill *= 1 - 0.25f * float(a.fatigue) / 1000;

        struct Arm { int weapon; float n; int ammo; };          // ammo: which store
        Arm arms[kGroups + 2 * kKinds];
        int n = 0, range = 0;
        for (int g = 0; g < kGroups; ++g) if (ty.group[g].weapon >= 0 && a.arms[g] > 0 && a.ammo[g] > 0) arms[n++] = {ty.group[g].weapon, float(a.arms[g]), g};
        for (int g = 0; g < kKinds; ++g) if (a.running[g] > 0) {
            const Vehicle& v = vehicles[ty.vehicles[g].vehicle];
            if (a.ammo[0] > 0) arms[n++] = {v.weapon, float(a.running[g]) * (ty.branch == Branch::Train ? 4.5f : 1.0f), 0};    // 19 machine guns
            if (v.gun >= 0 && a.ammo[1] > 0) arms[n++] = {v.gun, float(a.running[g]), 1};
        }
        if (only >= 0) n = int(std::remove_if(arms, arms + n, [&](const Arm& m) { return m.weapon != only; }) - arms);
        for (int g = 0; g < n; ++g) range = std::max(range, weapons[arms[g].weapon].range);

        aims.clear();
        nearby(a.x, a.y, range * 10, range * 10, [&](int j, const Quick& t) {
            if (t.side == uint8_t(a.side) || t.flags & fGone || t.seen < 300) return false;
            float dx = float(t.x - a.x) / 10, dy = float(t.y - a.y) / 10, d = std::sqrt(dx * dx + dy * dy);
            if (d <= float(range)) aims.push_back({j, d, 0, (t.flags & fHard) != 0, false, false});
            return false;
        });
        float bestOverall = 0;
        bool busy = false;
        const int shells = ty.branch == Branch::Artillery ? 0 : ty.branch == Branch::Train ? 1 : -1;       // their store
        const float left = shells >= 0 ? float(a.ammo[shells]) / float(sim::capacity(ty, shells)) : 1, thrift = 1 + 4 * (1 - left) * (1 - left);
        const bool ready = ty.branch != Branch::Artillery || laid(a), serving = ty.branch == Branch::Artillery && ready && serves(a);
        // A battery that has been laid on a place by name fires there, in the battles a player has asked for, and answers nobody else who calls: whoever comes at another battalion meanwhile comes without its shells.
        // Only what it sees itself, near by, it still fires at.
        bool laidOn = false;
        if (keen && serving && !a.moving && a.ammo[0] > 0) for (size_t k = size_t(asked_); k < wanted_.size() && !laidOn; ++k) if (const Fire& f = wanted_[k]; f.side == a.side && f.firm) laidOn = std::hypot(float(f.x - a.x / 10), float(f.y - a.y / 10)) < float(weapons[ty.group[0].weapon].range) && (!f.smoke || weapons[ty.group[0].weapon].smoke);
        uint8_t spent = 0;                                      // stores fired from this minute
        for (int g = 0; g < n; ++g) {
            const Weapon& wp = weapons[arms[g].weapon];
            const bool big = wp.indirect && shells >= 0;
            const Aim* best = nullptr;
            float bestValue = 0;
            for (Aim& m : aims) {
                const Quick& t = w.quick[size_t(m.j)];
                if (m.d > float(wp.range)) continue;
                if (m.hard && wp.pierce100 < 9 && !wp.indirect) continue;
                // Hidden anti-tank guns wait until they cannot miss.
                if (m.hard && (ty.branch == Branch::AntiTank || ty.branch == Branch::AntiAir) && m.d > 750 && a.dug > 300 && !a.fired) continue;
                if (laidOn && m.d > 1500) continue;
                if (!m.asked) m.asked = true, m.sight = sight(i, m.j), m.indirect = m.sight <= 0;
                float s = m.sight;
                if (m.indirect) {
                    if (!wp.indirect || t.seen < 600 || m.d < float(wp.least) || !ready) continue;
                    // Whoever sees him has to reach the guns, and they have to find the range: nothing falls in the first minutes.
                    if (big && !(without & Gunnery) && tick - companies[size_t(m.j)].found < kAnswer && !(serving && wanted(a.side, t.x, t.y))) continue;
                    // Not onto our own.
                    if (nearby(t.x, t.y, 2200, 2200, [&](int, const Quick& f) { return f.side == uint8_t(a.side) && !(f.flags & fGone); })) continue;
                    s = companies[size_t(m.j)].moving ? 0.25f : 0.6f;
                }
                // Guns fire for an attack as fast as they can. Otherwise they answer calls against whoever moves or shoots, a few
                // salvoes and a look at what they did: one minute in three.
                if (big && m.d > 1500 && !(serving && wanted(a.side, t.x, t.y)) && ((!(t.flags & fFired) && !companies[size_t(m.j)].moving) || (uint32_t(tick) + a.id) % 3)) continue;
                const float dug = float(companies[size_t(m.j)].dug) / 1000;
                const float walls = through(companies[size_t(m.j)], wp, behind(companies[size_t(m.j)], a));
                const float onArmour = arms[g].n * wp.shots * wp.hit500 * reach(m.d) * s * (m.indirect ? 0.15f : 1.0f), onMen = arms[g].n * wp.soft * s;
                // Batteries save their shells for shots worth taking, the more so the fewer they have.
                if (big && (m.hard ? onArmour : onMen * (1.0f - 0.7f * dug)) < (m.hard ? 0.30f : m.indirect ? 0.35f : 0.15f) * thrift) continue;
                float value = m.hard ? onArmour * (big ? 9 : 5) : onMen * (0.3f + 0.7f * walls) * std::clamp(1.25f - 1.1f * m.d / float(wp.range), 0.12f, 1.2f);
                value *= 1 + 500 / (m.d + 200);
                if (a.wordAt == m.j && a.under(Word::FireAt, tick)) value *= 50;
                if (value > bestValue || (value == bestValue && best && companies[size_t(m.j)].id < companies[size_t(best->j)].id)) bestValue = value, best = &m;
            }
            if (!best) continue;
            const Company& t = companies[size_t(best->j)];
            const float d = best->d, seen = best->indirect ? (t.moving ? 0.25f : 0.6f) : best->sight, force = arms[g].n * skill * day * seen;
            Cover c = ground.coverAt(t.x / 10, t.y / 10);
            // From the flank if the shot comes more than about 50 degrees off its front.
            const float fx = float(a.x - t.x), fy = float(a.y - t.y), l = std::sqrt(fx * fx + fy * fy) + 1;
            const bool flank = (fx * float(t.faceX) + fy * float(t.faceY)) / (l * 1000) < 0.64f;
            if (armoured(t)) {
                float hit = std::min(0.85f, wp.hit500 * reach(d)) * (best->indirect ? 0.15f : 1.0f);
                float noise = force * wp.soft * (wp.indirect ? 4.0f : 0.5f);    // shells bursting around make drivers stop
                float open = c == Wood || c == Buildings ? 0.25f : t.moving ? 0.55f : 0.50f;     // folds in the ground hide the rest
                int hits = draw(force * wp.shots * hit * open * share, a.id, pHits, g);
                float p = d < 100 ? wp.pierce100 : d < 500 ? wp.pierce100 + (wp.pierce500 - wp.pierce100) * (d - 100) / 400
                                                           : std::max(0.0f, wp.pierce500 + (wp.pierce1000 - wp.pierce500) * (d - 500) / 500);
                int total = t.vehiclesRunning();
                for (int q = 0; q < hits && total > 0; ++q) {
                    int pick = int(unit(a.id, pKind, g * 64 + q) * float(total)), kind = 0;
                    while (kind < kKinds - 1 && pick >= t.running[kind]) pick -= t.running[kind++];
                    const Vehicle& v = vehicles[types[t.type].vehicles[kind].vehicle];
                    float plate = flank ? v.side : v.front;
                    float through = std::clamp(0.5f + (p - plate) / (plate * 0.7f), 0.0f, 0.95f);
                    if (unit(a.id, pPierce, g * 64 + q) > through) { noise += 0.8f; continue; }
                    noise += 2.5f;                              // a hit tank stops the ones around it
                    float r = unit(a.id, pResult, g * 64 + q);
                    if (r < 0.62f) continue;                    // through, and still going
                    if (v.crew >= 20 && unit(a.id, pCrew, 32 + g * 64 + q) > 0.2f) continue;         // a wagon takes a lot of holes
                    // Whole, in one of the beats this minute's fire takes.
                    landing.push_back({i, best->j, arms[g].weapon, kind, r >= 0.89f, r < 0.89f ? unit(a.id, pCrew, g * 64 + q) < 0.5f : 2, int(unit(a.id, pWhen, g * 64 + q) * std::max(1.0f, share * float(beats)))});
                }
                shot(best->j, arms[g].weapon, 0, share > 0 ? noise / share : 0, 0);
            } else {
                float fall = std::clamp(1.25f - 1.1f * d / float(wp.range), 0.12f, 1.2f) * (d < 120 ? 1.5f : 1.0f);
                float open = t.state == State::Routed ? 0.6f : t.moving ? 1.25f : 0.5f - (wp.indirect ? 0.43f : 0.35f) * float(t.dug) / 1000;     // those who run scatter, those who lie find a fold in the ground
                if (c == Wood && !(without & Woods)) open *= 0.6f;
                if (c == Buildings) open *= 0.5f;
                const bool back = behind(t, a);
                open *= through(t, wp, back);
                float crowd = std::min(1.0f, float(t.men) / 120);
                float fire = force * wp.soft * fall;
                if (t.under(Word::Down, tick)) open *= 0.6f;
                shot(best->j, arms[g].weapon, fire * open * crowd, fire * wp.noise * (0.35f + 0.65f * std::min(1.0f, open)) * dulled(t, wp, back), flank && !best->indirect ? fire * wp.noise : 0);
            }
            if (only < 0 && !(spent & 1 << arms[g].ammo)) spent |= uint8_t(1 << arms[g].ammo), a.ammo[arms[g].ammo] = int16_t(std::max(0, a.ammo[arms[g].ammo] - (a.moving && armoured(a) ? 5 : 10)));       // short bursts on the move
            a.fired = true, busy = true;
            if (bestValue > bestOverall) bestOverall = bestValue, a.target = best->j;
        }
        // Nothing worth a shell? Then the fire plan.
        const Fire* f = busy || only >= 0 || !serving || a.ammo[0] <= 0 || a.moving || a.suppression >= 500 ? nullptr : planned(a);
        if (f) {
        a.ammo[0] = int16_t(std::max(0, a.ammo[0] - 10)), a.fired = true;
        a.aimed = true, a.aimSmoke = f->smoke, a.aimX = f->x, a.aimY = f->y;
        if (f->smoke) w.shells.push_back({f->x, f->y, 90 + 25 * a.arms[0], tick + 7});
        else {
            // Ten rounds a minute into a square of 440 m, each dangerous to men lying on some 130 square metres: about one man of
            // a company in the open every minute. Over the larger square of an unknown position less than half of that.
            const Weapon& wp = weapons[ty.group[0].weapon];
            const float fire = float(a.arms[0]) * wp.soft * (f->spread > 250 ? 0.25f : 0.6f) * skill;
            shot(-1, ty.group[0].weapon, fire, fire * wp.noise * 2, 0);
            volleys.back().x = f->x, volleys.back().y = f->y, volleys.back().spread = f->spread;
        }
        }
    }
    if (a.target >= 0 && !a.moving) {
        const Quick& t = w.quick[size_t(a.target)];
        float dx = float(t.x - a.x), dy = float(t.y - a.y), l = std::sqrt(dx * dx + dy * dy) + 1;
        a.faceX = int32_t(dx / l * 1000), a.faceY = int32_t(dy / l * 1000);
    }
}

void Battle::shoot() {
    Work& w = work_;
    w.harm.assign(w.active.size(), {}), w.shells.clear();
    // Whose target is gone aims anew for the rest of his minute.
    static thread_local std::vector<Volley> again;
    again.clear();
    std::erase_if(volleys, [&](const Volley& v) {
        if (v.spread || v.target >= 0) return false;
        again.push_back(v);
        return true;
    });
    // A company with three kinds of tanks has the same machine guns three times: once is enough.
    std::sort(again.begin(), again.end(), [](const Volley& a, const Volley& b) { return std::tie(a.shooter, a.weapon, b.left) < std::tie(b.shooter, b.weapon, a.left); });
    again.erase(std::unique(again.begin(), again.end(), [](const Volley& a, const Volley& b) { return a.shooter == b.shooter && a.weapon == b.weapon; }), again.end());
    for (int i : w.turn) aim(i, 1, -1);
    for (const Volley& v : again) if (companies[size_t(v.shooter)].fired) aim(v.shooter, float(v.left) / float(beats), v.weapon);
    // Smoke shells, now that nobody is looking for a target any more.
    std::sort(w.shells.begin(), w.shells.end(), [](const Smoke& a, const Smoke& b) { return std::tie(a.x, a.y, a.radius) < std::tie(b.x, b.y, b.radius); });
    for (const Smoke& m : w.shells) smokes.push_back(m);
    if (!beat) for (Strike& t : strikes) {
        if (!t.picked && t.tick >= tick && t.tick - tick <= Strike::kPicks) pick(t);
        if (t.tick == tick) bomb(t);
    }
    if (!outside.empty()) offshore();
    grapple();

    // What is in the air comes down: this beat's part of it.
    auto silent = [&](int i) { const Company& c = companies[size_t(i)]; return c.gone() || c.state == State::Routed; };
    std::erase_if(volleys, [&](const Volley& v) { return silent(v.shooter); });
    std::erase_if(landing, [&](const Hit& t) { return silent(t.shooter); });
    for (Volley& v : volleys) {
        if (beats > 1 && weapons[v.weapon].shell > 0.8f) tear(v);           // not on a staff's map
        if (weapons[v.weapon].calibre >= 15) pound(v, fired(v));
        const int32_t men = v.men / v.left, noise = v.noise / v.left, flank = v.flank / v.left;
        v.men -= men, v.noise -= noise, v.flank -= flank, --v.left;
        if (v.spread) {                                         // on whoever is there now
            nearby(v.x * 10, v.y * 10, v.spread * 10, v.spread * 10, [&](int j, const Quick& q) {
                if (q.flags & (fGone | fHard)) return false;
                const Company& t = companies[size_t(j)];
                const float open = (t.moving ? 1.1f : 0.5f - 0.43f * float(t.dug) / 1000) * (t.under(Word::Down, tick) ? 0.6f : 1.0f) * through(t, weapons[v.weapon]);     // a hole in the ground is made for this
                Harm& h = harm(j);
                h.men += int32_t(float(men) * open + 0.5f), h.noise += t.works ? int32_t(float(noise) * dulled(t, weapons[v.weapon])) : noise;
                tally[v.weapon].men[int(t.side)] += double(float(men) * open / kPart * kBlood);
                return false;
            });
            continue;
        }
        if (companies[size_t(v.target)].gone()) { v.target = -1; continue; }
        Harm& h = harm(v.target);
        h.men += men, h.noise += noise, h.flank += flank;
        tally[v.weapon].men[int(companies[size_t(v.target)].side)] += double(men) / kPart * kBlood;
    }
    std::erase_if(volleys, [](const Volley& v) { return v.left <= 0; });
    std::erase_if(landing, [&](Hit& t) {
        if (t.in-- > 0) return false;
        const Company& c = companies[size_t(t.target)];
        if (c.gone()) return true;
        Harm& h = harm(t.target);
        (t.wrecked ? h.wrecked : h.broken)[t.kind]++, h.crew = int16_t(h.crew + t.crew);
        ++tally[t.weapon].machines[int(c.side)], ++companies[size_t(t.shooter)].kills;
        return true;
    });
}

void Battle::grapple() {
    Work& w = work_;
    const float bit = 1 / float(beats);                         // rates here are for a minute
    auto odds = [&](float p) { return beats == 1 ? p : 1 - std::pow(1 - std::min(p, 0.99f), bit); };
    const size_t shooters = w.active.size();
    // At arm's length: tanks run over men and guns in the open; men in cover climb onto tanks.
    for (size_t k = 0; k < shooters; ++k) {
        const int i = w.active[k];
        const Company& a = companies[size_t(i)];
        if (types[a.type].branch != Branch::Tank && types[a.type].branch != Branch::Tankette) continue;
        if (a.gone() || a.state == State::Routed || a.state == State::Withdrawing) continue;
        nearby(a.x, a.y, 1300, 1300, [&](int j, const Quick& q) {
            if (q.side == uint8_t(a.side) || q.flags & (fGone | fHard)) return false;
            const Company& t = companies[size_t(j)];
            int64_t dx = a.x - t.x, dy = a.y - t.y;
            if (dx * dx + dy * dy > 1300 * 1300) return false;
            if (t.wire || t.mines) cut(i, j);
            if (roofed(t) >= 0.5f) return false;                 // nor do they run over concrete
            Cover c = ground.coverAt(t.x / 10, t.y / 10);
            float tanks = float(a.vehiclesRunning()) / 20, close = c == Open ? 0.25f : 1.0f;
            if (c == Open || crewed(t)) {
                Harm& h = harm(j);
                const float crushed = 2 * tanks * (1 - 0.5f * float(t.dug) / 1000) * bit;
                h.men += part(crushed), besides[byTracks].men[int(t.side)] += double(crushed * kBlood), h.noise += part(6 * tanks * bit);
                if (unit(a.id, pOverrun, int(t.id)) < odds(0.30f * tanks)) h.overrun = true;
            }
            int lost = draw(0.45f * bit * close * float(t.men) / 130 * (1 - float(t.suppression) / 1200), t.id, pAssault, int(a.id));
            for (int m = 0; m < lost; ++m) {
                int kind = 0, pick = int(unit(t.id, pKind, 900 + m) * float(std::max(1, a.vehiclesRunning())));
                while (kind < kKinds - 1 && pick >= a.running[kind]) pick -= a.running[kind++];
                harm(i).broken[kind]++;
            }
            return false;
        });
    }
    // Riflemen storm: into the holes of men who cannot lift their heads, or into the fire of those who can.
    for (size_t k = 0; k < shooters; ++k) {
        const int i = w.active[k];
        const Company& a = companies[size_t(i)];
        if (a.order != Order::Assault || armoured(a) || crewed(a) || a.state != State::Ready || a.suppression > 600) continue;
        nearby(a.x, a.y, 1500, 1500, [&](int j, const Quick& q) {
            if (q.side == uint8_t(a.side) || q.flags & (fGone | fHard)) return false;
            const Company& t = companies[size_t(j)];
            const float men = float(a.men) / 130 * bit, heads = 1 - std::min(1.0f, float(t.suppression) / 800);      // how many still shoot back
            Harm& h = harm(j);
            // There is room for two companies in front of one; the others wait behind them.
            int crowd = 0;
            nearby(t.x, t.y, 1500, 1500, [&](int, const Quick& o) { crowd += o.side == uint8_t(a.side) && o.flags & fEffective && !(o.flags & (fHard | fGuns)); return false; });
            if (t.wire || t.mines) cut(i, j);
            const float in = t.wire || t.works ? storm(i, j, heads) : 1;
            const float hurt = 2 * men * (1 - 0.6f * heads) * std::min(1.0f, 2 / float(std::max(1, crowd))) * in;
            h.men += part(hurt), besides[byStorm].men[int(t.side)] += double(hurt * kBlood), h.noise += part(4 * men * (1 - 0.75f * roofed(t)));
            if (heads < 0.4f && unit(t.id, pStorm, int(a.id)) < odds(0.25f * float(a.men) / 130) * in) h.overrun = true;
            Harm& o = harm(i);
            const float back = 5 * heads * float(t.men) / 130 * bit;
            o.men += part(back), besides[byStorm].men[int(a.side)] += double(back * kBlood), o.noise += part(back);
            return false;
        });
    }
}

// Can the carts and lorries come up to it? Not under fire, on the move, or in front of the enemy.
bool Battle::supplied(int i) const {
    const Company& c = companies[size_t(i)];
    if (roofed(c) >= 0.5f) return !c.moving && (!c.fired || types[c.type].branch == Branch::Artillery) && c.suppression <= 100 && !full(c);      // it lies in the cellar
    if (c.cut || c.moving || (c.fired && types[c.type].branch != Branch::Artillery) || c.suppression > 100 || full(c)) return false;      // a battery is fed while it fires
    return !nearby(c.x, c.y, 9000, 9000, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && q.flags & fEffective; });
}

// Where men go who have had enough: to where their battalion gathers, if that lies away from the enemy. Battalions move on and
// the place where they gathered this morning may be in his hands, or be the very line they are driven from. Then two
// kilometres off to wherever there is most room between them and him, rather back than sideways. In metres.
std::pair<int32_t, int32_t> Battle::haven(const Company& c) const {
    const Battalion& b = battalions[size_t(c.battalion)];
    const float px = float(c.x) / 10, py = float(c.y) / 10;
    std::vector<std::pair<float, float>> foes;
    nearby(c.x, c.y, 45000, 45000, [&](int, const Quick& q) { if (q.side != uint8_t(c.side) && q.flags & fEffective && q.seen >= 300) foes.push_back({float(q.x) / 10, float(q.y) / 10}); return false; });
    auto room = [&](float x, float y) { float d = 1e9f; for (auto& f : foes) d = std::min(d, std::hypot(f.first - x, f.second - y)); return d; };
    const float rx = float(b.rallyX), ry = float(b.rallyY), here = room(px, py), far = std::hypot(rx - px, ry - py);
    if (foes.empty() && far < 5000) return {b.rallyX, b.rallyY};
    if (far < 5000 && room(rx, ry) > std::max(1200.0f, here)) {
        bool past = false;                                      // him, on the way there
        for (float d = 200; d < far && !past; d += 200) past = room(px + (rx - px) * d / far, py + (ry - py) * d / far) < std::min(0.9f * here, 500.0f);
        if (!past) return {b.rallyX, b.rallyY};
    }
    const float w = float(ground.w * ground.cell), h = float(ground.h * ground.cell);
    float best = -1e9f, bx = px, by = py;
    for (int k = 0; k < 16; ++k) {
        const float a = float(k) * 0.39269908f, ux = std::cos(a), uy = std::sin(a), x = px + ux * 2000, y = py + uy * 2000;
        if (x < 100 || y < 100 || x > w - 100 || y > h - 100 || ground.coverAt(int32_t(x), int32_t(y)) == Water) continue;
        const float v = std::min(room(x, y), 3000.0f) + 2 * std::min(room(px + ux * 700, py + uy * 700), 1000.0f) - 600 * (ux * float(b.faceX) + uy * float(b.faceY)) / 1000;
        if (v > best) best = v, bx = x, by = y;
    }
    return {int32_t(std::lround(bx)), int32_t(std::lround(by))};
}

// Does an enemy who can still shoot stand across the way from a company to where it would go back to?
bool Battle::cutOff(const Company& c) const {
    if (c.battalion < 0) return false;
    const auto [hx, hy] = haven(c);
    const float dx = float(hx) * 10 - float(c.x), dy = float(hy) * 10 - float(c.y), l = std::sqrt(dx * dx + dy * dy);
    for (float d = 10000; d < std::min(l, 60000.0f); d += 8000)
        if (nearby(c.x + int32_t(dx / l * d), c.y + int32_t(dy / l * d), 5000, 5000, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && q.flags & fEffective && q.suppression < 500; })) return true;
    return false;
}

// ---- Suffering -----------------------------------------------------------------------------------------------
void Battle::suffer() {
    Work& w = work_;
    w.hush = true;                                              // nobody sees his neighbour break before the beat is over
    for (size_t k = 0; k < w.active.size(); ++k) {
        const Harm& h = w.harm[k];
        const int i = w.active[k];
        if (!companies[size_t(i)].gone() && (h.men || h.noise || h.crew || h.overrun || h.breached || h.wear || h.cut || h.swept || h.broken[0] || h.broken[1] || h.broken[2] || h.wrecked[0] || h.wrecked[1] || h.wrecked[2])) strike(i, h);
    }
    w.hush = false;
    for (int i : w.active) sync(size_t(i));
    if (!w.dents.empty()) crumble();
}

// What came down on a company in this beat.
void Battle::strike(int i, const Harm& h) {
    Company& c = companies[size_t(i)];
    const CompanyType& ty = types[c.type];
    int lost = h.men || h.crew ? std::min<int>(c.men, draw(float(h.men) / kPart * kBlood, c.id, pMen, 0) + h.crew) : 0, machines = 0, had = c.vehiclesRunning();
    if (c.works && (h.breached || h.wear)) lost = std::min<int>(c.men, lost + bury(i, h));
    if (h.cut || h.swept) c.wire = int16_t(std::max(0, c.wire - h.cut)), c.mines = int16_t(std::max(0, c.mines - h.swept));
    if ((h.cut || h.swept) && c.works) for (const int q : heldBy(i)) { Bunker& b = bunkers[size_t(q)]; b.wire = int16_t(std::max(0, b.wire - h.cut)), b.mines = int16_t(std::max(0, b.mines - h.swept)); }
    c.men = int16_t(c.men - lost), c.since.lost = int16_t(c.since.lost + lost);
    for (int k = 0; k < kKinds; ++k) {
        int w = std::min<int>(c.running[k], h.wrecked[k]);
        c.running[k] = int16_t(c.running[k] - w), c.wrecked[k] = int16_t(c.wrecked[k] + w);
        int b = std::min<int>(c.running[k], h.broken[k]);
        c.running[k] = int16_t(c.running[k] - b), c.broken[k] = int16_t(c.broken[k] + b);
        machines += w + b;
        for (int q = 0; q < w + b; ++q) {                       // it stays where it was hit
            const int number = c.broken[k] + c.wrecked[k] - q;
            hulks.push_back({c.x + int32_t(unit(c.id, pYield, number * 8 + k) * 3000) - 1500, c.y + int32_t(unit(c.id, pYield, number * 8 + k + 4) * 3000) - 1500, i, k, number, tick, q < w});
        }
    }
    c.since.machines = int16_t(c.since.machines + machines);
    // Weapons need crews. A company keeps its machine guns going longer than its rifles.
    if (lost) for (int g = 0; g < kGroups; ++g) if (ty.group[g].weapon >= 0) {
        int can = (ty.group[g].count * c.men * 5 / 4 + ty.men - 1) / ty.men;
        c.arms[g] = std::min(c.arms[g], int16_t(can));
    }
    if (h.overrun && crewed(c)) c.arms[ty.branch == Branch::Artillery ? 0 : 1] /= 2;

    if (h.noise) {                                              // it rises with every beat, and fades once a minute
        float s = float(c.suppression) + float(c.press) / 16;
        s += (1000 - s) * (1 - std::exp(-float(h.noise) / kPart / std::max(2.0f, float(armoured(c) ? 400 : c.men) / 26)));
        press(c, s);
        c.since.noise += h.noise, c.since.flank += h.flank;
    }
    const int all = machinesOf(ty);
    // A tenth lost stops an attack, a sixth breaks a company. The dozen in a post hold man by man: whoever falls was the only one at his loophole, not a sign that the company
    // melts away. They count as if they were a platoon of 60; ours.
    // That is for ordinary troops. What each man lost costs the others in heart is half as much for every 250 points of experience more, and twice as much for
    // as many less: recruits run from what a guard regiment bears. Ours; it was not there when the sailors at the Westerplatte broke off after twenty men.
    float drop = 2200.0f / kBlood * float(lost) / float(std::max<int>(c.start, roofed(c) >= 0.5f ? 60 : 1)) * std::exp2(float(500 - c.experience) / 250);
    if (had) drop += 3000.0f * float(machines) / float(all);     // three burning tanks of twenty stop an attack, four or five end it
    drop *= 1.35f - 0.7f * float(c.experience) / 1000;
    if (without & Fear) drop = 0;
    c.cohesion = int16_t(std::clamp(c.cohesion - int(drop + 0.5f) - (h.overrun ? int(250 * (1 - 0.6f * roofed(c))) : 0), 0, 1000)      /* in the trench, or only at its door */);
    waver(i);
}

void Battle::press(Company& c, float s) {
    const int v = int(std::clamp(s, 0.0f, 1000.0f) * 16 + 0.5f);
    c.suppression = int16_t(v / 16), c.press = int8_t(v % 16);
}

// The minute that lies behind a company: what fear, rest, digging, marching and the ammunition column did to it. `tick` is
// that minute.
void Battle::settle(int i, bool alone) {
    Company& c = companies[size_t(i)];
    const CompanyType& ty = types[c.type];
    const int all = machinesOf(ty), had = c.vehiclesRunning() + c.since.machines;
    c.lost = c.since.lost;
    // Men pinned to the ground lose heart even if few are hit: half an hour of it finishes most companies.
    float drop = c.suppression > 850 ? 24 : c.suppression > 650 ? 11 : c.suppression > 400 ? 3 : 0;
    const float roof = roofed(c);
    const bool walls = roof >= 0.5f;
    if (roof > 0) drop *= 1 - 0.75f * roof;                     // behind a wall pinned means that one cannot look out, not that the next one hits: ours
    if (!walls && c.since.flank * 3 > c.since.noise && c.suppression > 200) drop += 4;     // fire from the side frightens more than it hurts
    if (c.since.noise && nearby(c.x, c.y, 4000, 4000, [&](int j, const Quick& q) { return j != i && q.side == uint8_t(c.side) && q.flags & fRouted; })) drop += 4;
    drop *= 1.35f - 0.7f * float(c.experience) / 1000;
    if (without & Fear) drop = 0;
    float strength = had || armoured(c) ? float(c.vehiclesRunning()) / float(all) : float(c.men) / float(std::max<int>(c.start, 1));
    int cap = int(300 + 700 * strength), gain = !c.since.lost && !c.since.machines && c.suppression < 120 ? (c.moving ? 3 : 7 - 4 * c.fatigue / 1000) : 0;
    // Cut off, nobody recovers, and every hour of it costs more heart: they look over their shoulders.
    if ((uint32_t(tick) + c.id) % 5 == 0) c.cut = types[c.type].branch != Branch::Train && nearby(c.x, c.y, 40000, 40000, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && !(q.flags & fGone); }) && cutOff(c);
    if (c.cut && !walls) gain = 0, drop += 2.5f;               // nobody in works looks over his shoulder: he was told to stay
    if (without & Recovery && !had) gain = 0;
    c.cohesion = int16_t(std::clamp(int(float(c.cohesion) - drop) + (c.cohesion < cap ? gain : 0), 0, 1000));
    if (without & Digging) c.dug = 0;
    if (c.moving) c.dug = int16_t(std::max(0, c.dug - 200)), leaveWorks(c);
    else if (c.suppression < 300 && !armoured(c) && c.order == Order::Hold) c.dug = std::max(c.dug, int16_t(std::min(850, c.dug + 3)));      // a rifle pit in two or three hours

    // Tired by marching, more by fighting; an hour's rest takes away what twenty minutes of attack put there.
    const int toil = c.moving ? (c.order == Order::Assault ? 3 : 1) + (c.under(Word::Push, tick) ? 3 : 0) : c.suppression > 200 || c.fired ? 1 : -1;
    if (without & Weariness) c.fatigue = 0; else c.fatigue = int16_t(std::clamp(int(c.fatigue) + toil, 0, 1000));
    if (alone) feed(i);
    // Men who run with attacking riflemen among them give up. Tanks have nobody to lead them away, and who only beat an attack
    // off stays in his hole.
    if (c.state == State::Routed && !had && c.men > 0 && nearby(c.x, c.y, 1500, 1500, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && q.heed & 2 && !(q.flags & fHard); })) {
        const int yield = std::min<int>(c.men, draw(float(c.men) * 0.05f, c.id, pYield, 9));
        c.men = int16_t(c.men - yield), c.captured = int16_t(c.captured + yield), c.lost += yield;
    }
    c.since = {};
    waver(i);
    press(c, std::max(0.0f, (float(c.suppression) + float(c.press) / 16) * (0.74f - 0.14f * roof) - 8));
}

// Ammunition comes up, once it is known whether the company fires this minute.
void Battle::feed(int i) {
    Company& c = companies[size_t(i)];
    if (c.gone()) return;
    const CompanyType& ty = types[c.type];
    const int had = c.vehiclesRunning();
    if (without & Ammunition || (without & Shells && ty.branch == Branch::Artillery) || (without & Racks && had)) for (int g = 0; g < kGroups; ++g) c.ammo[g] = int16_t(sim::capacity(ty, g));
    if (c.fired && ty.branch == Branch::Artillery) {            // fed while it fires, never quite as fast
        if (c.reserve > 0 && supplied(i)) c.ammo[0] = int16_t(c.ammo[0] + 9), c.reserve = int16_t(std::max(0, c.reserve - 10));
    } else if ((uint32_t(tick) + c.id) % 5 == 0 && c.reserve > 0 && supplied(i)) {     // five minutes of filling up; empty to full takes an hour
        bool some = false;
        for (int g = 0; g < 2 + 2 * !had; ++g) {
            const int full = sim::capacity(ty, g), more = std::min(full - c.ammo[g], (full + 11) / 12);
            if (more > 0) c.ammo[g] = int16_t(c.ammo[g] + more), some = true;
        }
        if (some) c.reserve = int16_t(std::max(0, c.reserve - 83));
    }
}

// Does it go on, stop, fall back or run?
void Battle::waver(int i) {
    Company& c = companies[size_t(i)];
    if (c.works && holds(i)) return;
    const int slack = (500 - c.experience) / 5;                 // good troops bear more
    const int spur = c.under(Word::Push, tick) ? 80 : 0;         // and men who are shouted at, for a while
    const int stall = 600 + slack - spur, leave = 400 + slack - spur / 2, rout = 190 + slack / 2;
    const State was = c.state;
    // Told to hold at any cost they lie until they run: nobody slips back in time, and whoever runs from there runs under his fire.
    const bool told = c.order == Order::Hold && c.battalion >= 0 && battalions[size_t(c.battalion)].hq >= 0 && headquarters[size_t(battalions[size_t(c.battalion)].hq)].stands;
    if (c.men < c.start / 8 || (armoured(c) && !c.vehiclesRunning())) c.state = State::Gone;
    else if (c.cohesion < rout) c.state = State::Routed;
    else if (c.state == State::Routed) { if (c.cohesion > leave + 80) c.state = State::Withdrawing; }
    else if (c.cohesion < (told ? rout : c.order == Order::Hold && c.dug > 400 ? leave - 90 : leave)) c.state = State::Withdrawing;
    else if (c.state == State::Withdrawing) { if (c.cohesion > stall + 20 && c.path.empty()) c.state = State::Ready; }
    else if (c.order == Order::Assault && (c.cohesion < stall || c.suppression > 700 + spur)) c.state = State::Stalled;
    else if (c.state == State::Stalled) { if (c.cohesion > stall + 40 && c.suppression < 350 + spur) c.state = State::Ready; }
    else c.state = State::Ready;
    // Got there, and he is there too: on.
    if (c.state == was && (c.state == State::Withdrawing || c.state == State::Routed) && c.path.empty() && c.battalion >= 0 && types[c.type].branch != Branch::Train
        && nearby(c.x, c.y, 8000, 8000, [&](int, const Quick& q) { return q.side != uint8_t(c.side) && q.flags & fEffective && q.seen >= 300; })) {
        const auto [x, y] = haven(c);
        order(i, Order::FallBack, x, y, 0);
    }
    if (c.state == was) return;
    if (c.state == State::Gone) forget(i);
    if (c.state == State::Routed || c.state == State::Gone) say(c.name + (c.state == State::Gone ? " is finished as a unit" : " breaks and runs"), c.battalion, i);
    if ((c.state == State::Withdrawing || c.state == State::Routed) && was != State::Routed && c.battalion >= 0) {
        c.word = Word::None;
        const auto [x, y] = haven(c);
        order(i, Order::FallBack, x, y, 0);
    }
}

// Minutes behind a company, one of them if it stands near the enemy, up to an hour elsewhere.
void Battle::rest(Company& c, int minutes, bool alone) {
    if (c.gone()) c.updated = tick;
    if (c.gone() || minutes <= 0) return;
    const int now = tick, i = int(&c - companies.data());
    const int last = c.updated + minutes;
    for (int k = 0; k < minutes && !c.gone(); ++k) {
        const int before[6] = {c.suppression, c.cohesion, c.dug, int(c.state), c.fatigue, c.reserve};
        if (alone) c.seen = int16_t(std::max(0, c.seen - 45));
        tick = last - minutes + k, settle(i, alone);
        if (!c.seen && k > 5 && before[4] == c.fatigue && before[5] == c.reserve && before[0] == c.suppression && before[1] == c.cohesion && before[2] == c.dug && before[3] == int(c.state) && full(c)) break;     // settled
    }
    tick = now, c.updated = last;
}

void Battle::forget(int i) { companies[size_t(i)].knownTick = -1, std::erase(work_.known, i); }

// ---- Moving --------------------------------------------------------------------------------------------------
void Battle::order(int i, Order o, int32_t x, int32_t y, int delay) {
    Company& c = companies[size_t(i)];
    const int32_t gx = x * 10, gy = y * 10;
    if (!ground.prepared()) ground.prepare();
    const bool ready = size_t(i) < work_.quick.size();
    if (ready && c.updated < tick - 1) rest(c, tick - 1 - c.updated);
    const bool same = c.goalX == gx && c.goalY == gy && !c.path.empty();
    c.order = o, c.wait = int16_t(delay), c.goalX = gx, c.goalY = gy;
    if (!same) {
        c.path.clear();
        if (std::abs(gx - c.x) + std::abs(gy - c.y) >= 400) ground.path(c.x / 10, c.y / 10, x, y, moverOf(c), c.path);
        // As near as one can get, and we are there already.
        if (c.path.size() == 2 && std::abs(c.path[0] * 10 - c.x) + std::abs(c.path[1] * 10 - c.y) < 400) c.path.clear();
    }
    if (ready && !work_.hush) sync(size_t(i));
}

// A gap in a railway bank is one vehicle wide. Nobody drives through while guns bear on it or men with grenades lie beside
// it, unless their heads are kept down.
bool Battle::contested(const Company& c, int32_t x, int32_t y) const {
    if (without & Gaps || !ground.gap(x, y)) return false;
    return nearby(x * 10, y * 10, 5000, 5000, [&](int, const Quick& e) {
        if (e.side == uint8_t(c.side) || !(e.flags & fEffective) || e.flags & fHard || e.suppression >= 500) return false;
        return e.flags & fGuns || (std::abs(e.x / 10 - x) < 200 && std::abs(e.y / 10 - y) < 200);
    });
}

void Battle::move() {
    Work& w = work_;
    for (int i : w.active) move(i, true);
    for (int i : w.march) if (w.slot[size_t(i)] < 0) move(i, false);
    for (int i : w.active) sync(size_t(i));
    for (int i : w.march) sync(size_t(i));
}

void Battle::move(int i, bool contact) {
    Company& c = companies[size_t(i)];
    if (types[c.type].branch == Branch::Train) { if (contact) train(c); return; }
    const bool was = c.moving;
    c.moving = false;
    if (c.gone() || c.path.empty()) return;
    if (c.wait > 0) { c.wait = int16_t(c.wait - (beat == beats - 1)); return; }
    // Pinned down. With nobody near he recovers here, for nothing else looks after a company that has somewhere to go: then he goes on.
    if (c.state == State::Stalled) { if (!contact) rest(c, tick - c.updated); return; }
    if ((c.under(Word::Halt, tick) || c.under(Word::Down, tick)) && c.state == State::Ready) return;
    const CompanyType& ty = types[c.type];
    // Who only marches does not walk into an enemy: he goes to ground at rifle range, machine guns and guns where they can work
    // or where they are out of it, and goes on when the way is free. Going in is what an assault is for. Distances ours.
    if (contact && c.order == Order::Move && c.state == State::Ready && (!armoured(c) || ty.branch == Branch::ArmouredCar) && !c.under(Word::Push, tick)) {
        const size_t n = c.path.size();
        const float dx = float(c.path[n - 2] * 10 - c.x), dy = float(c.path[n - 1] * 10 - c.y), d = std::sqrt(dx * dx + dy * dy) + 1;
        const int room = ty.branch == Branch::Artillery ? 15000 : ty.branch == Branch::ArmouredCar ? 10000 : ty.branch == Branch::MachineGun || ty.branch == Branch::AntiTank || ty.branch == Branch::AntiAir ? 8000 : 5000;
        if (nearby(c.x, c.y, room, room, [&](int, const Quick& e) {
            if (e.side == uint8_t(c.side) || !(e.flags & fEffective) || e.seen < 300) return false;
            const float ex = float(e.x - c.x), ey = float(e.y - c.y), far = std::sqrt(ex * ex + ey * ey);
            return far < float(room) && ex * dx + ey * dy > 0.3f * far * d;
        })) return;
    }
    if (!contact && !was) rest(c, tick - c.updated);            // it stood still until now
    // Near a known enemy, everybody goes carefully.
    const bool close = contact && nearby(c.x, c.y, 13999, 13999, [&](int, const Quick& e) { return e.side != uint8_t(c.side) && !(e.flags & fGone) && e.seen >= 300; });
    float v = float(c.order == Order::Assault || close ? ty.assault : ty.march);
    if (c.state == State::Withdrawing || c.state == State::Routed) v = float(ty.assault) * 1.5f;
    v *= 1 - (c.state == State::Routed ? 0.4f : 0.8f) * float(c.suppression) / 1000;
    Cover k = ground.coverAt(c.x / 10, c.y / 10);
    if (k == Wood) v *= armoured(c) ? 0.4f : 0.7f;
    if (k == Buildings) v *= 0.8f;
    v *= (0.5f + 0.5f * light()) * (1 - 0.3f * float(c.fatigue) / 1000);
    if (c.under(Word::Push, tick)) v *= 1.15f;
    if (contact) v *= tangled(c);
    float left = v * 10 / float(beats);
    while (left > 0 && !c.path.empty()) {
        size_t n = c.path.size();
        float dx = float(c.path[n - 2] * 10 - c.x), dy = float(c.path[n - 1] * 10 - c.y), d = std::sqrt(dx * dx + dy * dy);
        if (contact && armoured(c) && contested(c, c.path[n - 2], c.path[n - 1])) break;
        if (d <= left) { c.x = c.path[n - 2] * 10, c.y = c.path[n - 1] * 10, left -= d, c.path.resize(n - 2); }
        else c.x += int32_t(std::lround(dx / d * left)), c.y += int32_t(std::lround(dy / d * left)), left = 0;
        if (d > 1) c.faceX = int32_t(dx / d * 1000), c.faceY = int32_t(dy / d * 1000);
    }
    c.moving = v > 3;
    if (c.moving) c.halted = tick;
    if (!contact && c.path.empty()) { ++tick, rest(c, tick - c.updated), --tick; c.moving = false; }     // arrived: settle the march
}

int Battle::add(const char* type, std::string name, int battalion, int32_t x, int32_t y, int experience, int dug) {
    Company c;
    c.type = typeByName(type);
    if (c.type < 0) return -1;
    const CompanyType& t = types[c.type];
    c.id = uint32_t(companies.size()), c.updated = tick;
    if (t.branch == Branch::Artillery) c.reserve = 1000;        // see data.cpp
    c.name = std::move(name), c.battalion = battalion, c.side = battalions[size_t(battalion)].side;
    c.x = x * 10, c.y = y * 10, c.goalX = c.x, c.goalY = c.y;
    c.men = c.start = int16_t(t.men), c.experience = int16_t(experience), c.dug = int16_t(dug);
    for (int g = 0; g < kGroups; ++g) c.arms[g] = int16_t(t.group[g].weapon >= 0 ? t.group[g].count : 0), c.ammo[g] = int16_t(sim::capacity(t, g));
    for (int k = 0; k < kKinds; ++k) if (t.vehicles[k].vehicle >= 0) c.running[k] = int16_t(t.vehicles[k].count);
    c.faceX = c.side == Side::Germany ? 1000 : -1000;
    if (dug >= 950 && !armoured(c) && !crewed(c)) c.wire = 1000;       // days in one place: src/units draws it from there on
    companies.push_back(std::move(c));
    battalions[size_t(battalion)].companies.push_back(int(companies.size()) - 1);
    changed();
    return int(companies.size()) - 1;
}

void Battle::step() { do pulse(); while (beat); }

void Battle::pulse() {
    Work& w = work_;
    if (!ground.prepared()) ground.prepare();
    if (tally.size() < size_t(weaponCount())) tally.resize(size_t(weaponCount()));
    sort();
    if (!beat) garrison();
    if (!beat) sky();
    w.turn.clear();
    for (int i : w.active) if (int(companies[size_t(i)].id % uint32_t(beats)) == beat) w.turn.push_back(i);
    w.hush = true;
    for (int i : w.turn) rest(companies[size_t(i)], tick - companies[size_t(i)].updated, false);
    w.hush = false;
    for (int i : w.turn) sync(size_t(i));
    look();
    hear();
    if (!beat) command();
    shoot();
    for (int i : w.turn) feed(i);
    suffer();
    move();
    // The rest of the army, a sixtieth of it every minute.
    if (!beat) for (size_t i = size_t(tick % 60); i < companies.size(); i += 60)
        if (w.slot[i] < 0 && !(w.quick[i].flags & (fGone | fMoving))) rest(companies[i], tick - companies[i].updated), sync(i);
    if (++beat < beats) return;
    if (tick % 60 == 59) salvage();
    beat = 0, ++tick;
}

// ---- What it does to the ground -------------------------------------------------------------------------------
// How many rounds one gun keeps up in a minute: as in data/oob/weapons.tsv, where its effect was worked out from the same.
static float keptUp(const Weapon& w) { return w.shell < 5 ? 4 : w.shell <= 16 ? 2.5f : w.shell <= 25 ? 2 : 1.5f; }

// Two answers to how much is fired, on purpose. fired() is the mean of a volley in a beat, for whoever draws from it where its shells fall and what they do to walls: tear(), pound(). rounds() is whole
// shots of one weapon slot as somebody would count them, for the picture and the sound, and nothing in the fight reads it. For guns that can fire over a hill both go by keptUp(); for flat ones rounds() has the aimed shots of weapons.tsv, and fired() what they throw at a wall.
float Battle::fired(const Volley& v) const {
    const Company& a = companies[size_t(v.shooter)];
    const CompanyType& ty = types[a.type];
    int guns = 0;
    for (int g = 0; g < kGroups; ++g) if (ty.group[g].weapon == v.weapon) guns += a.arms[g];
    for (int k = 0; k < kKinds; ++k) if (ty.vehicles[k].vehicle >= 0 && (vehicles[ty.vehicles[k].vehicle].gun == v.weapon || vehicles[ty.vehicles[k].vehicle].weapon == v.weapon)) guns += a.running[k];
    // Who is under fire himself fires less.
    return float(guns) * keptUp(weapons[v.weapon]) * (1 - 0.75f * float(a.suppression) / 1000) * (a.moving ? 0.6f : 1.0f) / float(beats);
}

int Battle::rounds(int company, int slot) const {
    const Company& a = companies[size_t(company)];
    if (!a.fired || a.gone()) return 0;
    const CompanyType& ty = types[a.type];
    int weapon = -1, n = 0;
    if (slot < kGroups) weapon = ty.group[slot].weapon, n = weapon >= 0 ? a.arms[slot] : 0;
    else if (const int k = (slot - kGroups) / 2; k < kKinds && ty.vehicles[k].vehicle >= 0) { const Vehicle& v = vehicles[ty.vehicles[k].vehicle]; weapon = (slot - kGroups) % 2 ? v.gun : v.weapon, n = a.running[k]; }
    if (weapon < 0 || n <= 0) return 0;
    const Weapon& w = weapons[weapon];
    float d = 0;                                                // to whom it fires; a battery that follows the fire plan has nobody
    if (a.target >= 0) { const Company& t = companies[size_t(a.target)]; d = std::hypot(float(t.x - a.x), float(t.y - a.y)) / 10; }
    else if (ty.branch != Branch::Artillery) return 0;
    if (d > float(w.range)) return 0;
    // The same shares as in aim(): under fire himself, on the move, told to keep down.
    float share = (1 - 0.85f * float(a.suppression) / 1000) * (a.moving ? a.order == Order::Assault ? 0.55f : 0.2f : 1.0f) * (a.under(Word::Down, tick) ? 0.6f : 1.0f), rate = w.rate;
    // Nobody keeps his practical rate up for minutes, he has not the cartridges: half of it at arm's length, a fifth at 400 m, less
    // and less beyond. No source gives a rate by range: this line is ours.
    if (rate > 0) share *= d < 400 ? 0.5f - 0.3f * d / 400 : 0.2f - 0.12f * std::min(1.0f, (d - 400) / 800);
    else rate = w.indirect ? keptUp(w) : w.shots;
    const float all = float(n) * rate * share;                  // of the minute; so split that its beats add up to it
    return int(all * float(beat + 1) / float(beats)) - int(all * float(beat) / float(beats));
}

void Battle::tear(const Volley& v) {
    const Weapon& w = weapons[v.weapon];
    if (!w.indirect && w.shell < 3) return;                     // solid shot, and shells too small to leave a mark
    const Company& a = companies[size_t(v.shooter)];
    int32_t x = v.x, y = v.y;
    float spread = float(v.spread);
    if (!v.spread) {
        if (v.target < 0) return;
        const Company& t = companies[size_t(v.target)];
        if (!w.indirect && armoured(t)) return;                 // direct fire at tanks is solid shot
        x = t.x / 10, y = t.y / 10, spread = w.indirect ? 130 : 40;
    }
    const float all = fired(v);
    const int salt = (v.weapon << 14) ^ int((v.target < 0 ? 0 : companies[size_t(v.target)].id + 1) & 0xff) << 6, n = int(all) + (unit(a.id, pRounds, salt) < all - float(int(all)));
    for (int k = 0; k < std::min(n, 64); ++k) {
        auto off = [&](int purpose) { return (unit(a.id, purpose, salt | k) + unit(a.id, purpose, salt | k | 1 << 22) - 1) * spread; };
        const auto u = x + int32_t(off(pFallX)), q = y + int32_t(off(pFallY));
        const Torn::Kind kind = w.shell <= 10 ? Torn::Light : w.shell <= 100 ? Torn::Heavy : Torn::Huge;
        tear(v.shooter, v.weapon, kind, u, q);
        // One in so many hits a house that burns: ours, from what of a village is roofs.
        if (ground.coverAt(u, q) == Buildings && unit(a.id, pLight, salt | k) < (kind == Torn::Light ? 0.012f : 0.02f)) kindle(u, q);
    }
}

uint64_t Battle::hash(bool shelled) const {
    uint64_t sum = uint64_t(tick);
    for (const Company& c : companies) {
        uint64_t h = c.id + 1;
        auto in = [&](int64_t v) { h = mix(h ^ uint64_t(v)) + 0x9e3779b97f4a7c15ull; };
        in(c.x), in(c.y), in(c.men), in(c.suppression), in(c.cohesion), in(c.seen), in(int(c.state)), in(int(c.order)), in(c.dug), in(c.fatigue), in(c.reserve), in(c.captured), in(c.cut), in(int64_t(c.path.size()));
        for (int k = 0; k < kKinds; ++k) in(c.running[k]), in(c.broken[k]), in(c.wrecked[k]);
        for (int g = 0; g < kGroups; ++g) in(c.arms[g]), in(c.ammo[g]);
        in(c.press), in(c.since.lost), in(c.since.machines), in(c.since.noise), in(c.since.flank), in(int(c.word)), in(c.wordUntil), in(c.wordAt), in(c.candles), in(c.call.at), in(int(c.call.word));
        if (c.knownSize) in(c.knownSize);
        if (c.works || c.wire || c.mines || c.knownWorks) in(c.works), in(c.posts), in(c.wire), in(c.mines), in(c.knownWorks);
        sum += h;
    }
    auto id = [&](int i) { return i < 0 ? 0u : companies[size_t(i)].id + 1; };
    for (const Volley& v : volleys) {
        uint64_t h = 1;
        for (int64_t x : {int64_t(id(v.shooter)), int64_t(id(v.target)), int64_t(v.weapon), int64_t(v.men), int64_t(v.noise), int64_t(v.flank), int64_t(v.left), int64_t(v.x), int64_t(v.y)}) h = mix(h ^ uint64_t(x)) + 0x9e3779b97f4a7c15ull;
        sum += h;
    }
    for (const Hit& t : landing) {
        uint64_t h = 2;
        for (int64_t x : {int64_t(id(t.shooter)), int64_t(id(t.target)), int64_t(t.weapon), int64_t(t.kind), int64_t(t.wrecked), int64_t(t.crew), int64_t(t.in)}) h = mix(h ^ uint64_t(x)) + 0x9e3779b97f4a7c15ull;
        sum += h;
    }
    if (planes[0] || planes[1]) sum += mix(uint64_t(planes[0]) << 32 ^ uint64_t(planes[1]) ^ 0x51);
    for (const Bridge& b : bridges) if (b.state != Bridge::Whole || b.spared) {
        uint64_t h = 4;
        for (int64_t x : {int64_t(b.id), int64_t(b.state), int64_t(b.by), int64_t(b.known), int64_t(b.since), int64_t(b.fuse) * 2 + (b.spared & 1) + (int64_t(b.spared >> 1) << 40)}) h = mix(h ^ uint64_t(x)) + 0x9e3779b97f4a7c15ull;
        sum += h;
    }
    for (const Bunker& b : bunkers) if (b.state != Bunker::Whole || b.holder >= 0 || b.left >= 0 || b.stands != b.built || b.spared || b.laid) {
        uint64_t h = 5;
        for (int64_t x : {int64_t(b.id), int64_t(b.state), int64_t(b.side), int64_t(b.by), int64_t(b.stands), int64_t(b.wire), int64_t(b.mines), int64_t(id(b.holder)), int64_t(b.left), int64_t(b.since), int64_t(b.laid) * 2 + (b.spared & 1) + (int64_t(b.spared >> 1) << 40), int64_t(b.known)}) h = mix(h ^ uint64_t(x)) + 0x9e3779b97f4a7c15ull;
        sum += h;
    }
    if (shelled) for (const Torn& t : torn) {
        uint64_t h = 3;
        for (int64_t x : {int64_t(t.x), int64_t(t.y), int64_t(t.count[0]), int64_t(t.count[1]), int64_t(t.count[2]), int64_t(t.count[3]), int64_t(t.lit)}) h = mix(h ^ uint64_t(x)) + 0x9e3779b97f4a7c15ull;
        sum += h;
    }
    return mix(sum + uint64_t(beat));
}
}  // namespace sim
