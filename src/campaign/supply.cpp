// Supply: from the cities along whole railways to the railheads, and by road from there. Pockets live on what is in them.
#include "campaign.hpp"
#include "calendar.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {

// What the columns of a division carry when they are full, and for it those of corps, flak and bombers: kilograms. Ours, set so that the campaign in Poland uses about the
// 61,000 t of shells the sources give (data/nation/sources.tsv, LONG_AMMO).
int64_t shellLoad(const Type& t) { return t.men * 20 + t.guns * 12000 + t.tanks * 800; }
int64_t fuelLoad(const Type& t) { return t.trucks * 145 + t.tanks * 600; }
namespace {
constexpr float kFewShells = 20;                                 // thousandths of what a formation carries, in six hours. An hour of battle takes 15. Ours
constexpr float kFood = 0.6f, kAmmo = 0.65f, kFuel = 0.41f, kLittleFuel = 0.1f;       // points that fill a thousandth of each
constexpr int kMetres = 600;                                    // of track a day for each point of repair, above what the troops do themselves
// In the desert, all ours, by what both sides wrote of 1941: columns go twice as far as in Europe, for there is nothing else; and everything has its tons.
constexpr int kReach = 400, kFarther = 460;                     // kilometres of good road from a railhead; in the desert
constexpr int kCarts = 5;                                       // squares, 40 km: the horse columns of a pocket are there in a day and back the next. Ours
constexpr int kQuays = 500;                                     // tons a day: less does not draw the traffic of a land to that harbour
int brings(int haul) { return std::clamp(135 - haul * 100 / 340, 0, 100); }
int quayside(int tons) { return tons >= kQuays ? 0 : 30000 / std::max(1, tons); }
float eats(const Type& t) { return float(t.men) * 0.012f + float(t.trucks) * 0.05f + float(t.tanks) * 0.5f; }       // tons a day in a fight: some 130 for a division on foot, 300 to 350 for one on wheels
float parched(int dry) { return 1 + float(std::min(dry, 160)) / 80; }        // and the water that has to come with it
}  // namespace

float Campaign::tonsOf(const Unit& u) const { return eats(types[size_t(u.type)]) * parched(ground->south() ? ground->dry[size_t(u.cell)] : 0); }

// How much of what the units of each front want its depots can give: shells, fuel. Thousandths would do; it is not stored.
void Campaign::rations(Country& home) const {
    auto& share = home.share;
    for (auto& s : share) s[0] = s[1] = 1;
    int64_t want[nation::kFronts][2] = {};
    for (auto& u : units) if (u.nation == home.nation && !u.gone_() && u.state != State::OnTrain && u.state != State::OnShip && !u.cut && (companies || u.state != State::Away)) {
        const Type& t = types[size_t(u.type)];
        auto& w = want[home.frontOf(u.cell)];
        w[0] += shellLoad(t) * (1000 - u.ammo) / 1000, w[1] += fuelLoad(t) * (1000 - u.fuel) / 1000;
    }
    for (int f = 0; f < nation::kFronts; ++f) {
        // The guns need their own shells: a class that is missing counts as much as all the others together.
        const auto& d = home.depot[f];
        float all = 0, worst = 1;
        for (int c = 0; c < nation::kShells; ++c) {
            const float r = std::min(1.0f, float(d.shells[c]) * 1000 / float(std::max<int64_t>(1, want[f][0] * kParts[c])));
            all += r * float(kParts[c]) / 1000, worst = std::min(worst, r);
        }
        share[f][0] = (all + worst) / 2, share[f][1] = std::min(1.0f, float(d.fuel) / float(std::max<int64_t>(1, want[f][1])));
    }
}

// `points` arrive by road; bread, shells and fuel share them by what is lacking.
Campaign::Loads Campaign::loads(const Unit& u, float points) const {
    const Type& t = types[size_t(u.type)];
    // In a pocket there is the town's bread. Shells are what was inside when it closed, and in a fortified town a little from its
    // arsenal; petrol there is none, and the depots of the front are outside.
    const Country* k0 = books(u.nation);
    const bool shut = u.cut > 0, ours = k0 && !shut;
    const nation::Front f = ours ? k0->frontOf(u.cell) : nation::East;
    const float fuel = t.motorised ? kFuel : kLittleFuel;
    float food = float(1000 - u.supply) * kFood, ammo = float(1000 - u.ammo) * kAmmo * (ours ? k0->share[f][0] : 1), drive = float(1000 - u.fuel) * fuel * (ours ? k0->share[f][1] : 1);
    // A half of a country at war with itself has few works, and what comes over the sea is counted in shiploads: a division that has fought for three days needs two weeks for its next attack.
    if (!splits.empty() && !k0 && splitOf(u.nation)) ammo = std::min(ammo, kFewShells * kAmmo);
    if (shut) ammo = stronghold(u.cell) ? std::min(ammo, points / 4) : 0, drive = 0;
    const float all = food + ammo + drive, k = all > points ? points / all : 1;
    return {int(food * k / kFood), int(ammo * k / kAmmo), int(drive * k / fuel)};
}
// What the road brings to a square in six hours. Horse columns reach less far than lorries.
float Campaign::road(const Unit& u) const {
    int f = flow[size_t(u.cell)];
    if (ground->south() && ground->desert[size_t(u.cell)]) return float(std::min(100, f * 2)) * 1.3f;      // everybody has columns there; how many share the road: supplies()
    if (!types[size_t(u.type)].motorised) f = std::max(0, f - std::max(0, int(haul[size_t(u.cell)]) - 60) / 4);
    if (arrays && ground->sheet(u.cell)) for (auto& m : arrays->tempers) if (m.nation == u.nation) f = std::max<int>(f, m.lives);       // what villages and carriers bring, wherever it is
    return float(f) * 1.3f;
}
int Campaign::shellsIn(const Unit& u, int ammo, int hours) const {
    if (u.cut > 0) return 0;
    Unit v = u;
    v.ammo = int16_t(std::clamp(ammo, 0, 1000));
    for (int h = 0; h + 6 <= hours; h += 6) { const Loads l = loads(v, road(v)); v.supply = int16_t(std::min(1000, v.supply + l.food)), v.ammo = int16_t(v.ammo + l.ammo), v.fuel = int16_t(v.fuel + l.fuel); }
    return v.ammo - std::clamp(ammo, 0, 1000);
}
void Campaign::feed(Unit& u, float points) {
    const Type& t = types[size_t(u.type)];
    Country* k0 = books(u.nation);
    const bool ours = k0 && u.cut <= 0;
    const nation::Front f = ours ? k0->frontOf(u.cell) : nation::East;
    const auto [bread, a, d] = loads(u, points);
    u.supply = int16_t(std::min(1000, u.supply + bread)), u.ammo = int16_t(u.ammo + a), u.fuel = int16_t(u.fuel + d);
    if (!ours) return;
    auto& q = k0->depot[f];
    const int64_t shells = shellLoad(t) * a / 1000, petrol = std::min(q.fuel, fuelLoad(t) * d / 1000);
    for (int c = 0; c < nation::kShells; ++c) q.shells[c] -= std::min(q.shells[c], shells * kParts[c] / 1000);
    q.usedShells += shells, q.fuel -= petrol, q.usedFuel += petrol;
}

// Tonnes that go to a division on a usual day of the front: bread and what its own country does not give, fodder, shells and petrol for what its columns have used up, spread over two days.
int64_t Campaign::wants(const Unit& u) const {
    const Type& t = types[size_t(u.type)];
    return (int64_t(u.men) * 2 + int64_t(t.horses) * 5 + (shellLoad(t) * (1000 - u.ammo) + fuelLoad(t) * (1000 - u.fuel)) / 2000) / 1000 + 1;
}
// How much of that gets there, per cent: everybody on the way back to the railway wants the same road, and it carries what it carries. The way is the one supplies() has just found.
std::vector<uint8_t> Campaign::carried(std::vector<int32_t>* load) const {
    const Ground& g = *ground;
    std::vector<uint8_t> out(units.size(), 100);
    if (!skies_) return out;
    // In the desert whoever lives by one road shares it already, by the ton, in supplies(): not a second time here.
    auto sand = [&](int c) { return g.south() && g.desert[size_t(c)]; };
    static thread_local std::vector<int32_t> asked, stamp;      // [square]: tonnes a day over it
    static thread_local std::vector<int> touched;
    if (asked.size() != g.size()) asked.assign(g.size(), 0);
    touched.clear();
    auto back = [&](int c) {                                    // a step nearer to the railway: 8 km at the least
        int best = -1, far = haul[size_t(c)];
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && haul[size_t(q)] >= 0 && haul[size_t(q)] < far && friends(owner[size_t(c)], owner[size_t(q)])) far = haul[size_t(q)], best = q;
        return best;
    };
    auto fed = [&](const Unit& u) { return u.inField() && war(u.nation) && (companies || u.state != State::Away) && haul[size_t(u.cell)] > 0 && !sand(u.cell); };
    for (auto& u : units) if (fed(u)) { const auto w = int32_t(wants(u)); for (int c = u.cell; c >= 0 && haul[size_t(c)] > 0 && !sand(c); c = back(c)) { if (!asked[size_t(c)]) touched.push_back(c); asked[size_t(c)] += w; } }
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; fed(u)) {
        int64_t part = 100;
        for (int c = u.cell; c >= 0 && haul[size_t(c)] > 0 && !sand(c); c = back(c)) part = std::min(part, roadTons(c) * 100 / std::max(1, asked[size_t(c)]));
        out[i] = uint8_t(std::clamp<int64_t>(part, 0, 100));
    }
    if (load) *load = asked;
    for (int c : touched) asked[size_t(c)] = 0;
    return out;
}

bool Campaign::besieged(const Unit& u) const {
    int closed = 0;
    for (int d = 0; d < 8; ++d) {
        bool foe = false;
        // A great river closes a side when the other bank is his: nobody brings a garrison out over a bridge that ends there.
        if (const int c = ground->step(u.cell, d); c >= 0 && ground->great[size_t(u.cell)] >> d & 1 && enemies(u.nation, owner[size_t(c)]) && !frozenOver(u, u.cell, true)) foe = true;
        for (int c = ground->step(u.cell, d), k = 0; c >= 0 && k < 2 && !foe; c = ground->step(c, d), ++k) {
            foe = !ground->land[size_t(c)];                     // the sea closes a side as well
            for (int j : at(c)) foe |= enemies(u.nation, units[size_t(j)].nation);
        }
        closed += foe;
    }
    return closed >= 6;
}

int Campaign::laying(uint8_t n) const { return n == soviet_ ? 9 : books(n) ? std::clamp(20 + books(n)->metres / kMetres, 20, 60) : nations[n].skill > 0 ? 30 : 15; }

// Where nobody shoots any more the lines are put back all the same: once a day, from every sound end of a line, as fast as behind a front without an enemy.
void Campaign::relay() {
    const Ground& g = *ground;
    std::vector<int> next;
    for (int c : g.landCells) if (const uint8_t o = owner[size_t(c)]; g.rail[size_t(c)] && track[size_t(c)] < 100 && o && !war(o))
        for (int d = 0; d < 8; ++d) if (const int q = g.rail[size_t(c)] >> d & 1 ? g.step(c, d) : -1; q >= 0 && track[size_t(q)] >= 100 && !enemies(o, owner[size_t(q)])) { next.push_back(c); break; }
    for (int c : next) {
        auto down = std::find_if(bridges.begin(), bridges.end(), [&](const Bridge& b) { return b.cell == c && b.rail && b.state == Bridge::Blown && !b.battle; });
        if (down != bridges.end()) mend(*down, 24);
        else track[size_t(c)] = uint8_t(std::min(100, track[size_t(c)] + laying(owner[size_t(c)]) * 2 * 4));
    }
}

// The square by which supply reaches this one: the neighbour nearest to a railhead. -1: there is one here.
int Campaign::comesBy(int c) const {
    int best = -1, far = haul[size_t(c)];
    if (far <= 0) return -1;
    for (int d = 0; d < 8; ++d) if (const int q = ground->step(c, d); q >= 0 && haul[size_t(q)] >= 0 && haul[size_t(q)] < far && ground->land[size_t(q)] && friends(owner[size_t(c)], owner[size_t(q)])) far = haul[size_t(q)], best = q;
    return best;
}

// From the place back to wherever its supply can come from, over our land and the enemy's: what a staff reckons before it goes there.
Campaign::Living Campaign::living(uint8_t n, int cell) const {
    const Ground& g = *ground;
    Living l;
    if (cell < 0 || !g.south() || !g.desert[size_t(cell)] || !g.land[size_t(cell)] || haul.empty()) return l;
    int64_t sum = 0, many = 0;
    const int dry = g.dry[size_t(cell)];
    const uint8_t whose = master(owner[size_t(cell)]);
    for (auto& u : units) if (!u.gone_() && u.inField() && friends(n, u.nation) && g.desert[size_t(u.cell)]) {
        const Type& t = types[size_t(u.type)];
        const bool whole = t.men >= 5000;
        if (u.nation == n && whole) sum += int64_t(eats(t)), ++many;
        if (g.apart(u.cell, cell) <= 3) l.here += whole ? 2 : 1;
    }
    l.want = int((many ? float(sum) / float(many) : 160.0f) * parched(dry)), l.dry = dry;
    // Outwards in buckets of a kilometre; the way back is where each square was reached from.
    std::vector<int16_t> far(g.size(), -1);
    std::vector<int32_t> to(g.size(), -1);
    std::vector<std::vector<int>> bucket(size_t(kFarther) + 1);
    far[size_t(cell)] = 0, bucket[0].push_back(cell);
    int best = kFarther + 1;
    for (int k = 0; k <= kFarther && k < best; ++k) for (size_t i = 0; i < bucket[size_t(k)].size(); ++i) {
        const int c = bucket[size_t(k)][i];
        if (far[size_t(c)] != k) continue;
        const uint8_t o = owner[size_t(c)];
        if (friends(n, o)) {
            if (g.rail[size_t(c)] && haul[size_t(c)] == 0 && track[size_t(c)] >= 100 && k < best) best = k, l.from = c, l.port = -1;
            for (auto& q : g.harbours) if (q.cell == c && q.tons > 0 && k + quayside(q.tons) < best) best = k + quayside(q.tons), l.from = c, l.port = int(&q - g.harbours.data());
        }
        for (int d = 0; d < 8; ++d) if (const int p = g.step(c, d); p >= 0 && g.land[size_t(p)] && (friends(n, owner[size_t(p)]) || against(n, owner[size_t(p)]) || master(owner[size_t(p)]) == whose)) {       // or, in peace, his whom he thinks of
            float km = (d & 1 ? 11.3f : 8.0f) * 100 / float(std::max<int>(8, g.road[size_t(c)]));
            const Land w = Land(g.land[size_t(c)]);
            km *= w == Land::Mountain ? 2.0f : w == Land::Marsh ? 1.6f : w == Land::Hills ? 1.2f : 1.0f;
            if (g.great[size_t(c)] >> d & 1) km += 10;
            const int v = k + std::max(1, int(km));
            if (v <= kFarther && (far[size_t(p)] < 0 || v < far[size_t(p)])) far[size_t(p)] = int16_t(v), to[size_t(p)] = c, bucket[size_t(v)].push_back(p);
        }
    }
    if (l.from < 0) return l.why = Living::Nothing, l;
    float tons = l.port >= 0 ? float(g.harbours[size_t(l.port)].tons) * float(convoys(n)) / 1000 : 1e6f, metres = 0;
    if (l.port >= 0) l.why = Living::Port;
    int narrow = 1 << 20;                                       // the road for the last 160 km, where the depots can lie
    for (int c = to[size_t(l.from)], before = l.from; c >= 0; before = c, c = to[size_t(c)]) {
        if (g.desert[size_t(c)] && g.metres(c, cell) <= 160e3) narrow = std::min<int>(narrow, g.lorries[size_t(c)]);
        metres += float(g.metres(before, c));
        const int part_ = brings(best - far[size_t(c)]);
        if (const float t = float(g.lorries[size_t(c)]) * float(part_) / 100; g.desert[size_t(c)] && t < tons) tons = t, l.why = part_ < 70 ? Living::Far : Living::Road;
    }
    l.km = int(metres / 1000), l.tons = tons > 1e5f ? 9999 : int(tons), l.divisions = int(float(l.tons) / float(std::max(1, l.want)) + 0.4f);
    if (l.divisions >= 12) l.why = Living::Plenty;
    l.stock = laid(n, cell), l.can = std::max(l.tons, std::min(l.stock / 10, narrow));
    return l;
}
std::string Campaign::tells(const Living& l) const {
    static const char* const kMany[] = {"No division", "One division", "Two divisions", "Three divisions", "Four divisions", "Five divisions", "Six divisions", "Seven divisions", "Eight divisions", "Nine divisions", "Ten divisions", "Eleven divisions"};
    const std::string water = l.dry > 40 ? "there is no water for " + std::to_string(l.dry / 5 * 5) + " km" : l.dry > 15 ? "there is little water" : "";
    if (!l || l.why == Living::Plenty) return "";
    if (l.why == Living::Nothing) return "Nobody can live there: no harbour or railway of ours is near enough" + (water.empty() ? "" : ", and " + water) + ".";
    const std::string whence = l.port >= 0 ? ground->harbours[size_t(l.port)].name : place(l.from), tons = std::to_string(l.tons / 10 * 10) + " tons a day";
    return std::string(kMany[std::clamp(l.divisions, 0, 11)]) + " can live there: " + (l.why == Living::Port ? "the harbour of " + whence + " lands " + tons : "the road from " + whence + ", " + std::to_string(l.km) + " km, " + (l.why == Living::Far ? "brings no more than " : "takes ") + tons)
         + (water.empty() ? "" : ", and " + water) + "." + (l.stock >= 100 ? " Our depots near by hold " + std::to_string(l.stock / 100 * 100) + " tons." : "");
}

void Campaign::supplies() {
    const Ground& g = *ground;
    const int age = warAge();
    static thread_local std::vector<int> queue, area;
    static thread_local std::vector<std::vector<int>> bucket;
    area.assign(g.size(), 0);
    std::vector<uint8_t> main{0};                               // [area]: joined to its country
    std::vector<int> eaters{0};
    std::vector<int> byShip{-1};                                // [area]: of landings, the one through whose beaches and harbour it lives: landing.cpp
    std::vector<float> quay{0};                                 // [area]: tons a day over its harbours in the south, if it lives by them; 0: by its own towns
    for (int c : g.landCells) if (war(owner[size_t(c)])) flow[size_t(c)] = 0, haul[size_t(c)] = -1;

    std::vector<uint8_t> lives_(kNations);
    if (arrays) for (auto& m : arrays->tempers) lives_[m.nation] = uint8_t(m.lives);
    // Rivers with water enough this month for launches and barges are railways to whoever holds both banks: Hankow's army lived by the Yangtze. Boats for less than so many tons feed no division.
    constexpr int kDraught = 7, kBarge = 60;                    // decimetres; tons. Ours
    std::vector<std::pair<int32_t, int32_t>> boats;             // from square to square, both ways, in order
    if (arrays) for (auto& r : arrays->rivers) if (r.tons >= kBarge && r.draught[calendar::dateOf(hour / 24).month - 1] >= kDraught)
        for (size_t k = 1; k < r.cells.size(); ++k) if (friends(owner[size_t(r.cells[k - 1])], owner[size_t(r.cells[k])])) boats.push_back({r.cells[k - 1], r.cells[k]}), boats.push_back({r.cells[k], r.cells[k - 1]});
    std::sort(boats.begin(), boats.end());
    // Areas: land of one side that hangs together.
    for (int c0 : g.landCells) {
        uint8_t o = owner[size_t(c0)];
        if (!war(o) || area[size_t(c0)]) continue;
        const int id = int(main.size());
        queue.clear(), queue.push_back(c0), area[size_t(c0)] = id;
        int sources = 0;
        bool beside = false;                                    // an enemy's land
        for (size_t i = 0; i < queue.size(); ++i) {
            int c = queue[i];
            if (int k = g.city[size_t(c)]; k >= 0) {
                const City& q = g.cities[size_t(k)];
                if (country(q) == owner[size_t(c)] && q.people >= 40) ++sources;
            }
            for (int d = 0; d < 8; ++d) if (int q = g.step(c, d); q >= 0 && !area[size_t(q)] && g.land[size_t(q)] && owner[size_t(q)] && friends(o, owner[size_t(q)])) area[size_t(q)] = id, queue.push_back(q); else if (q >= 0 && !beside) beside = enemies(o, owner[size_t(q)]);
        }
        // A land with a town that no enemy lies beside, Northern Ireland, is shut in by nobody: a division in Belfast had laid down its arms.
        // A ring around one city is a siege; a country is something with land and several towns. 450 squares is 29,000 square km.
        // In a country at war with itself every piece of it lives by itself for a while, on its own harvest, its workshops and its coast: a town and the land about it will do.
        main.push_back((queue.size() >= 450 && sources >= 3) || (!splits.empty() && sources >= 1 && queue.size() >= 20 && splitOf(o)) || (!beside && sources >= 1)), eaters.push_back(0), byShip.push_back(-1), quay.push_back(0);
        // On Asia's chart an army at home lives in its towns and villages, with a railway or without one; and who has the sea feeds his by it, up the great rivers too. docs/asia.md, row F, has the rest to do
        std::vector<int> stores_;
        if (g.sheet(c0)) {
            const Beyond* b = beyondOf(o);
            const bool ships = b ? b->tons >= kFleet : true;
            std::vector<int> beaches;
            size_t home_ = 0;
            for (int c : queue) {
                home_ += law[size_t(c)] == owner[size_t(c)];
                if (ships) for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && !g.land[size_t(q)]) { beaches.push_back(c); break; }
                if (const int k = g.city[size_t(c)]; k >= 0 && g.cities[size_t(k)].people >= 40) {
                    bool wet = g.great[size_t(c)] != 0;
                    for (int d = 0; d < 8 && !wet; ++d) if (const int q = g.step(c, d); q >= 0) wet = !g.land[size_t(q)];
                    if (law[size_t(c)] == owner[size_t(c)] || (ships && wet)) stores_.push_back(c);
                }
            }
            if (stores_.empty()) stores_ = std::move(beaches);
            if (!stores_.empty() || home_ >= 100) main.back() = 1;
        }
        // In the desert a land lives by what is unloaded, and is no pocket as long as ships come.
        std::vector<int> open;
        for (auto& q : g.harbours) if (area[size_t(q.cell)] == id && q.tons > 0 && !hostileNear(q.cell, owner[size_t(q.cell)])) { open.push_back(int(&q - g.harbours.data())); if (!main.back()) quay.back() += std::max(1.0f, float(q.tons) * float(convoys(master(o))) / 1000); }
        if (!open.empty()) main.back() = 1;
        std::vector<int> quays;
        // What is left of a country with its great towns gone is still one, if it is large and has a harbour of its own: it lives on what comes there. The north of Norway in 1940.
        if (!main.back() && queue.size() >= 450 && sea) for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && area[size_t(c)] == id && law[size_t(c)] == o) quays.push_back(c), main.back() = 1;
        if (!landings.empty() && !main.back()) for (size_t k = 0; k < landings.size(); ++k) if (const Landing& l = landings[k]; !l.away && (l.phase == Landing::Ashore || l.phase == Landing::Storms || (!l.live() && l.end == Landing::Joined)) && friends(l.nation, o)) {
            auto at_ = [&](int c) { if (c >= 0 && area[size_t(c)] == id && std::find(quays.begin(), quays.end(), c) == quays.end()) quays.push_back(c), byShip.back() = int(k); };
            if (l.portAt >= 0) at_(l.port);
            for (auto& p : l.parts) if (!p.flies) at_(p.beach);
            if (byShip.back() == int(k) && (l.brings > 0 || l.phase == Landing::Storms)) { main.back() = 1; break; }
        }
        // A country taking back its strength in another's land counts by its army's way home, so an area without a source but
        // touching the sea (an expeditionary force) would be cut off; nobody is in that position in 1939.
        if (!main.back()) continue;

        // Along the rails from every town that can feed an army.
        auto& rail = queue;                                     // reuse: start again with the sources
        std::vector<int> land(queue.begin(), queue.end());
        rail.clear();
        for (int c : land) if (int k = g.city[size_t(c)]; k >= 0 && g.cities[size_t(k)].people >= 40 && country(g.cities[size_t(k)]) == owner[size_t(c)] && g.rail[size_t(c)] && track[size_t(c)] >= 100) haul[size_t(c)] = 0, rail.push_back(c);
        // Columns of some thousand men live on what lies at the next station, wherever that is.
        if (!splits.empty() && splitOf(o)) for (int c : land) if (g.rail[size_t(c)] && track[size_t(c)] >= 100 && haul[size_t(c)] < 0 && !threat_[owner[size_t(c)]].empty() && !threat_[owner[size_t(c)]][size_t(c)]) haul[size_t(c)] = 0, rail.push_back(c);
        for (int c : stores_) if (haul[size_t(c)] < 0) haul[size_t(c)] = 0, rail.push_back(c);
        for (int c : quays) if (haul[size_t(c)] < 0) haul[size_t(c)] = 0, rail.push_back(c);
        for (int i : open) if (const auto& q = g.harbours[size_t(i)]; haul[size_t(q.cell)] < 0 && q.tons >= kQuays) haul[size_t(q.cell)] = 0, rail.push_back(q.cell);
        for (size_t i = 0; i < rail.size(); ++i) {
            int c = rail[i];
            for (auto b = std::lower_bound(boats.begin(), boats.end(), std::pair{int32_t(c), int32_t(-1)}); b != boats.end() && b->first == c; ++b) if (const auto q = size_t(b->second); area[q] == id && haul[q] < 0 && !(!threat_[owner[q]].empty() && threat_[owner[q]][q])) haul[q] = 0, rail.push_back(b->second);
            for (int d = 0; d < 8; ++d) if (g.rail[size_t(c)] >> d & 1) {
                int q = g.step(c, d);
                if (q < 0 || area[size_t(q)] != id || haul[size_t(q)] >= 0) continue;
                bool front = !threat_[owner[size_t(q)]].empty() && threat_[owner[size_t(q)]][size_t(q)] > 0;
                if (track[size_t(q)] >= 100 && !front) haul[size_t(q)] = 0, rail.push_back(q);
                else if (track[size_t(q)] < 100 && !front) {    // engineers work outwards from the railhead
                    // German railway troops put lines in Poland back at roughly 10 km a day each. Invented: others are slower;
                    uint8_t o2 = owner[size_t(q)];
                    // First the bridge, if one is down there. Only while they are there does it go on.
                    if (auto down = std::find_if(bridges.begin(), bridges.end(), [&](const Bridge& b) { return b.cell == q && b.rail && b.state == Bridge::Blown && !b.battle; }); down != bridges.end()) { mend(*down, 6); continue; }
                    // the Soviet Union also has to change the gauge. Without an enemy left they get on twice as fast.
                    int rate = laying(o2) * (quiet_[o2] ? 2 : 1);
                    track[size_t(q)] = uint8_t(std::min(100, track[size_t(q)] + rate));
                }
            }
        }
        // By road, in buckets of a kilometre.
        const int most = g.south() ? kFarther : kReach;
        bucket.resize(size_t(most) + 1);
        for (auto& b : bucket) b.clear();
        for (int c : rail) bucket[0].push_back(c);
        for (int i : open) if (const auto& q = g.harbours[size_t(i)]; haul[size_t(q.cell)] < 0 && quayside(q.tons) <= most) haul[size_t(q.cell)] = int16_t(quayside(q.tons)), bucket[size_t(haul[size_t(q.cell)])].push_back(q.cell);
        for (int k = 0; k <= most; ++k) for (size_t i = 0; i < bucket[size_t(k)].size(); ++i) {
            int c = bucket[size_t(k)][i];
            if (haul[size_t(c)] != k) continue;
            for (int d = 0; d < 8; ++d) {
                int q = g.step(c, d);
                if (q < 0 || area[size_t(q)] != id) continue;
                float km = (d & 1 ? 11.3f : 8.0f) * 100 / float(std::max<int>(g.south() ? 8 : 30, g.road[size_t(q)]));
                Land l = Land(g.land[size_t(q)]);
                km *= l == Land::Mountain ? 2.0f : l == Land::Marsh ? 1.6f : l == Land::Hills ? 1.2f : 1.0f;
                if (skies_) { const Soil& s = skies_->at(q); km *= 200 / float(s.wheels + s.horse); }         // lorries and carts, by the ground of today
                if (g.great[size_t(c)] >> d & 1 && !bears(c, 5, true)) km += 10;
                if (!threat_[owner[size_t(q)]].empty() && threat_[owner[size_t(q)]][size_t(q)]) km *= at(q).empty() ? 3.0f : 1.3f;       // under fire, or past enemies
                km *= 1 + float(harried(q, owner[size_t(q)])) / 200;
                int v = k + std::max(1, int(km));
                if (v <= (g.south() && g.desert[size_t(q)] ? kFarther : kReach) && (haul[size_t(q)] < 0 || v < haul[size_t(q)])) haul[size_t(q)] = int16_t(v), bucket[size_t(v)].push_back(q);
            }
        }
        for (int c : land) if (haul[size_t(c)] >= 0) flow[size_t(c)] = uint8_t(g.south() && g.desert[size_t(c)] ? brings(haul[size_t(c)]) : std::clamp(118 - haul[size_t(c)] * 100 / 210, 0, 100));     // full to 40 km, nothing beyond 250
        if (arrays && g.sheet(c0)) for (int c : land) if (lives_[owner[size_t(c)]] > flow[size_t(c)]) flow[size_t(c)] = lives_[owner[size_t(c)]];
    }

    for (auto& u : units) if (u.inField() && war(u.nation)) ++eaters[size_t(area[size_t(u.cell)])];
    std::vector<float> part;                                    // [unit]: of what it needs in the desert, what road and harbour have room for
    if (g.south()) {                                            // what is unloaded is shared by all who live on it, and so is every kilometre of the road
        std::vector<float> want(main.size());
        static thread_local std::vector<float> load;
        load.assign(g.size(), 0), part.assign(units.size(), 1);
        std::vector<int> there;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.inField() && war(u.nation)) if (const int a = area[size_t(u.cell)]; a && g.desert[size_t(u.cell)] && main[size_t(a)]) {
            const float w = eats(types[size_t(u.type)]) * parched(g.dry[size_t(u.cell)]);
            if (quay[size_t(a)] > 0) want[size_t(a)] += w;
            if (haul[size_t(u.cell)] < 0) continue;
            there.push_back(int(i));
            for (int c = u.cell; c >= 0; c = comesBy(c)) load[size_t(c)] += w;
        }
        for (size_t a = 1; a < quay.size(); ++a) if (quay[a] > 0) quay[a] = std::min(1.0f, quay[a] / std::max(1.0f, want[a]));
        for (auto& q : g.harbours) if (load[size_t(q.cell)] > float(q.tons) && haul[size_t(q.cell)] == quayside(q.tons)) load[size_t(q.cell)] = -float(q.tons) / load[size_t(q.cell)];        // below 0: no more than that of it
        for (int i : there) for (int c = units[size_t(i)].cell; c >= 0; c = comesBy(c)) {
            const float l = load[size_t(c)];
            if (l < 0) part[size_t(i)] = std::min(part[size_t(i)], -l);
            else if (g.desert[size_t(c)] && haul[size_t(c)] > 0) part[size_t(i)] = std::min(part[size_t(i)], float(g.lorries[size_t(c)]) * float(flow[size_t(c)]) / 100 / std::max(1.0f, l));
        }
    }
    // And from the depots what the road does not bring: points in, points out.
    auto carted = [&](const Unit& u, float points) {
        const float need = std::min(130.0f, float(1000 - u.supply) * kFood + float(1000 - u.ammo) * kAmmo + float(1000 - u.fuel) * (types[size_t(u.type)].motorised ? kFuel : kLittleFuel));
        const float room = dumps.empty() ? 0 : 130 * roomShare(u);          // the lorries from a depot take the same road
        if (std::min(need, room) <= points) return points;
        const float day = std::max(1.0f, tonsOf(u)) / 4;
        return points + fetch(u, (std::min(need, room) - points) / 130 * day) / day * 130;
    };
    // A pocket lives by the stores of its towns, as far as its carts go and come back in two days: an army 100 km off does not eat what lies in the capital.
    std::vector<int> eaten(g.cities.size()), larders;
    for (size_t k = 0; k < g.cities.size(); ++k) if (const int a = area[size_t(g.cities[k].cell)]; stock[k] > 0 && a && !main[size_t(a)]) larders.push_back(int(k));
    auto larder = [&](const Unit& u, int a) {
        int best = -1, near = kCarts + 1;
        for (int k : larders) if (area[size_t(g.cities[size_t(k)].cell)] == a && stock[size_t(k)] > eaten[size_t(k)]) if (const int d = g.apart(g.cities[size_t(k)].cell, u.cell); d < near) near = d, best = k;
        return best;
    };
    std::vector<float> landed_;                                 // troops in an ally's land over the sea: allies.cpp
    std::vector<std::vector<uint8_t>> whole;                    // the land that hangs together with the ally's capital: whoever stands there with a harbour is not cut off, however small it is
    for (auto& f : overseas) landed_.push_back(landed(f)), whole.push_back(seat(f.host) >= 0 && friends(f.nation, owner[size_t(seat(f.host))]) && f.hq >= 0 ? landOf(f.nation, {seat(f.host)}) : std::vector<uint8_t>(g.size()));
    // What comes over a beach is shared by those who stand there; on the first day they live on what they carry.
    for (auto& l : landings) if (!l.away) l.needs = 0;
    for (auto& u : units) if (u.inField() && war(u.nation)) if (const int k = byShip[size_t(area[size_t(u.cell)])]; k >= 0 && friends(landings[size_t(k)].nation, u.nation)) landings[size_t(k)].needs += 450 * std::min(10, types[size_t(u.type)].men / 1400) / 10;
    if (home) rations(home);
    for (auto& k : lands) rations(k);
    const std::vector<uint8_t> comes = carried();
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (u.gone_() || !war(u.nation) || u.state == State::OnTrain || u.state == State::OnShip || (u.state == State::Away && !companies)) continue;       // away in a battle opened by hand: it comes back with what it has
        int a = area[size_t(u.cell)];
        if (!friends(u.nation, owner[size_t(u.cell)])) a = 0;
        const bool guest = !a && passes(u.nation, owner[size_t(u.cell)]) && !war(owner[size_t(u.cell)]);        // an ally at peace, Malta say, feeds it
        if (guest) u.cut = 0, u.supply = int16_t(std::min(1000, u.supply + 100));
        else if (a && main[size_t(a)]) {
            u.cut = 0;
            const int over = landed_.empty() ? -1 : this->guest(u);
            const bool sand = g.south() && g.desert[size_t(u.cell)];     // there the lorries share by the ton; elsewhere all who stand behind one road share it: sky.cpp
            const float points = sand ? carted(u, haul[size_t(u.cell)] < 0 ? 0 : 130 * std::min(part[i], quay[size_t(a)] > 0 ? quay[size_t(a)] : 1)) : road(u) * float(comes[i]) / 100;
            const int ships = byShip[size_t(a)];
            feed(u, ships >= 0 ? points * std::min(1.0f, float(landings[size_t(ships)].brings) / float(std::max(1, landings[size_t(ships)].needs))) : over < 0 ? points : points * landed_[size_t(over)]);
            if (age > 48 && haul[size_t(u.cell)] < 0 && !g.sheet(u.cell)) u.cut = 1;
        } else if (const Afield::Way* w = g.sheet(u.cell) ? wayOf(u.nation) : nullptr; w && w->bands && friends(u.nation, law[size_t(u.cell)])) {
            u.cut = 0, feed(u, road(u));                        // partisans among their own people: nobody can cut them off from anything
        } else if (const int over = landed_.empty() ? -1 : this->guest(u); over >= 0 && landed_[size_t(over)] > 0.25f && whole[size_t(over)][size_t(u.cell)]) {
            u.cut = 0;
            feed(u, 60 * landed_[size_t(over)]);
        } else {
            u.cut = int16_t(std::min(9999, u.cut + 6));
            if (const int k = a ? larder(u, a) : -1; k >= 0) feed(u, 60), eaten[size_t(k)] += 6;
            else if (g.south() && g.desert[size_t(u.cell)]) feed(u, carted(u, 0));
        }
        u.siege = int16_t(u.cut && besieged(u) ? std::min(9999, u.siege + 6) : u.cut ? u.siege : 0);              // a post of the ring that is changed for a night does not begin the siege anew
        // Bread, oats and cattle from the land; in a pocket that is eaten bare in some days.
        // A post of some companies lives by its oasis, however far from everybody it is.
        const bool post = g.south() && u.men < 3500 && g.road[size_t(u.cell)] <= 80 && g.oasis(u.cell);
        if (post) u.cut = 0, u.supply = int16_t(std::max<int>(u.supply, 600));
        else if (g.south() && g.dry[size_t(u.cell)] > 20) {          // the desert gives nothing, and far from a well a man lives by what is brought to him
            if (const int thirst = g.dry[size_t(u.cell)] > 60 ? (g.dry[size_t(u.cell)] - 60) / 4 : 0) u.supply = int16_t(std::max(0, u.supply - thirst));
        } else u.supply = int16_t(std::min(1000, u.supply + (types[size_t(u.type)].motorised ? 7 : 23) * std::clamp(144 - u.cut, 0, 96) / 96));
    }
    for (int k : larders) stock[size_t(k)] = int16_t(std::max(0, stock[size_t(k)] - eaten[size_t(k)]));
    roadsAt_ = -1, depots_();
}
}  // namespace campaign
