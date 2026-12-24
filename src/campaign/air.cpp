// The air war. Every group of 10 to 50 aircraft lies on a field, has so many machines fit to fly, and is given one place and one
// task each morning, by the air command it belongs to. Places are zones of 32 km. Commands choose by themselves; one that the
// player (or a treaty between staffs) has given an order does that with everything it has.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// Ours, all of them, set so that a Gruppe of 30 dive bombers in support adds about an eighth to an attack on 32 km, and that Germany
// loses some 285 of 1,900 aircraft in Poland in five weeks (Zaloga & Madej).
constexpr float kDive = 0.42f, kLevel = 0.2f, kSupportMost = 45, kHarm = 0.45f, kHarmMost = 80;
constexpr int kMeadow = 60;                                     // aircraft a field beside a town takes, a small airfield as well; a large one takes five times that
constexpr int kLift = 2400;                                     // kilograms a transport aircraft brings in a day: two flights, some fail
}  // namespace

int Campaign::harried(int cell, uint8_t n) const {
    if (night() || zones_.empty()) return 0;
    const Zone& z = zones_[size_t(zoneOf(cell))];
    int worst = 0;
    for (int s = 0; s < kSides; ++s) if (against_[s] >> n & 1) worst = std::max<int>(worst, z.harm[s]);
    return worst;
}

const AirHq* Campaign::airOrder(const Wing& w) const {          // the lowest command above it that somebody has given an order
    for (int k = w.air, n = 0; k >= 0 && size_t(k) < airHqs.size() && n < 8; k = airHqs[size_t(k)].parent, ++n) if (airHqs[size_t(k)].held) return &airHqs[size_t(k)];
    return nullptr;
}

// Where the troops are that an order speaks of.
std::vector<int> Campaign::aims(const AirOrder& o) const {
    std::vector<int> z;
    if (o.cell >= 0) z.push_back(zoneOf(o.cell));
    else if (o.hq >= 0 && size_t(o.hq) < under_.size()) for (int i : under_[size_t(o.hq)]) if (const Unit& u = units[size_t(i)]; u.inField() && (o.what != Sortie::Support || hostileNear(u.cell, u.nation))) z.push_back(zoneOf(u.assault >= 0 ? u.assault : u.cell));
    std::sort(z.begin(), z.end()), z.erase(std::unique(z.begin(), z.end()), z.end());
    return z;
}

std::pair<int, int> Campaign::reach(int index, const AirOrder& o) const {
    std::pair<int, int> n{0, 0};
    const auto z = aims(o);
    for (auto& w : wings) {
        bool mine = false;
        for (int k = w.air, d = 0; k >= 0 && size_t(k) < airHqs.size() && d < 8 && !mine; k = airHqs[size_t(k)].parent, ++d) mine = k == index;
        if (!mine) continue;
        n.second += w.ready;
        if (std::any_of(z.begin(), z.end(), [&](int q) { return flight(w, q) <= w.reach + 16; })) n.first += w.ready;
    }
    return n;
}

// Two that can both bomb the other's towns do not begin with it while the war on the ground has not come to either of them, nor to a friend next
// door: from September 1939 to May 1940 neither side bombed the other's railways or towns in the west, for fear of the answer. A player may.
bool Campaign::spares(uint8_t a, uint8_t b) const {
    int bombers[2] = {}, home[2] = {-1, -1}, taken = 0;
    for (auto& w : wings) if (w.role == Role::Bomber) for (int k = 0; k < 2; ++k) if (w.nation == (k ? b : a)) bombers[k] += w.planes;
    if (std::min(bombers[0], bombers[1]) < 100) return false;
    for (auto& q : hqs) if (q.level == 2 && q.cell >= 0 && q.stance == Stance::Attack && (q.nation == a || q.nation == b)) {        // he is coming anyway
        const uint8_t other = q.nation == a ? b : a;
        for (int y = -20; y <= 20; ++y) for (int x = -20; x <= 20; ++x) if (const int qx = ground->x(q.cell) + x, qy = ground->y(q.cell) + y; qx >= 0 && qy >= 0 && qx < ground->w && qy < ground->h && law[size_t(qy * ground->w + qx)] == other) return false;
    }
    for (auto& q : ground->cities) if (q.capital) for (int k = 0; k < 2; ++k) if (country(q) == (k ? b : a)) home[k] = q.cell;
    std::vector<uint8_t> near(kNations);                        // of whom it is a matter: they and friends whose capital is not 1,000 km from theirs. Ours
    for (auto& q : ground->cities) if (q.capital) for (int k = 0; k < 2; ++k) if (const uint8_t n = country(q); n && friends(k ? b : a, n) && home[k] >= 0 && ground->metres(q.cell, home[k]) < 1e6) near[n] = uint8_t(k + 1);
    for (int c : ground->landCells) if (const uint8_t whose = law[size_t(c)], has = owner[size_t(c)]; near[whose] && near[has] && near[whose] != near[has]) ++taken;
    return taken < 16;                                          // a thousand square kilometres; the French advance on the Saar took some 200
}

// From its field to the middle of a zone.
double Campaign::flight(const Wing& w, int zone) const {
    const Ground& g = *ground;
    return double(g.metres(w.cell, std::min(g.h - 1, zone / zonesWide_ * kZone + kZone / 2) * g.w + std::min(g.w - 1, zone % zonesWide_ * kZone + kZone / 2))) / 1000;
}

Answer Campaign::fly(int index, const AirOrder& o) {
    if (index < 0 || size_t(index) >= airHqs.size()) return Answer::Gone;
    AirHq& q = airHqs[size_t(index)];
    if (player && !friends(player, q.nation)) return Answer::Foreign;
    if (o.hq >= 0 && (size_t(o.hq) >= hqs.size() || !friends(q.nation, hqs[size_t(o.hq)].nation))) return Answer::Foreign;
    if (o.cell >= 0 && (size_t(o.cell) >= ground->size() || (!passes(q.nation, owner[size_t(o.cell)]) && !against(q.nation, owner[size_t(o.cell)])))) return Answer::Neutral;
    if (o.hq < 0 && o.cell < 0 && o.what != Sortie::Rest) return Answer::NoWay;
    q.order = o, q.held = true;                                 // flown from the next morning on
    return Answer::Yes;
}
void Campaign::releaseAir(int index) { if (index >= 0 && size_t(index) < airHqs.size()) airHqs[size_t(index)].held = false, airHqs[size_t(index)].order = {}; }

// Fields move up behind the front, and back when it comes too near. The ground staff follows by road, so this happens every third day,
// or at once when the field is lost: then what cannot fly is lost with it.
void Campaign::bases() {
    const Ground& g = *ground;
    std::vector<int> full(g.size());
    for (auto& w : wings) if (w.planes > 0) full[size_t(w.cell)] += w.planes;
    for (size_t i = 0; i < wings.size(); ++i) {
        Wing& w = wings[i];
        if (w.planes <= 0) continue;
        const bool lost = !passes(w.nation, owner[size_t(w.cell)]);
        if (!lost && (!war(w.nation) || seen_[w.nation].empty() || (since() / 24 + int(i)) % 3 || warAge() < 48)) continue;
        auto front = [&](int c) { float f = 1e9f; for (auto& s : seen_[w.nation]) f = std::min(f, float(g.metres(s.first, c))); return f; };
        float best = lost ? 1e18f : front(w.cell) < 60000 ? 1e17f : front(w.cell) - 20000;      // moving costs days: only for something
        int to = lost ? -1 : w.cell;
        bool any = false;                                       // out of a lost field to wherever there is one
        auto look = [&](int c, int room) {
            if (c == w.cell || !passes(w.nation, owner[size_t(c)]) || track[size_t(c)] < 100 || full[size_t(c)] + w.planes > room) return;
            const float f = seen_[w.nation].empty() ? 1e6f : front(c);
            if (f < 60000 && !any) return;
            if (const float v = f + float(g.metres(c, w.cell)) * (lost ? 0.3f : 0.8f); v < best) best = v, to = c;
        };
        for (int round = 0; round < (lost ? 2 : 1) && (round == 0 || to < 0); ++round) {
            any = round == 1;
            for (auto& f : g.fields) look(f.cell, kMeadow * f.size);
            for (auto& q : g.cities) if (q.people > 25) look(q.cell, any ? 4 * kMeadow : kMeadow);
        }
        if (to == w.cell) continue;
        if (lost) {
            const int stay = std::min<int>(w.planes, (w.planes - w.ready) + w.ready / 10);
            nations[w.nation].planesLost += stay, w.planes = int16_t(w.planes - stay), w.ready = std::min(w.ready, w.planes);
            say(Event::FallsBack, w.nation, w.cell, 0, w.name + " loses its airfield").other = 0;
        }
        if (to < 0) { nations[w.nation].planesLost += w.planes, w.planes = w.ready = 0; continue; }       // nowhere to go
        full[size_t(w.cell)] -= w.planes, full[size_t(to)] += w.planes, w.cell = to;
    }
}

void Campaign::air() {
    const Ground& g = *ground;
    const int n = int(zones_.size());
    std::fill(zones_.begin(), zones_.end(), Zone{});
    for (auto& w : wings) {                                     // yesterday goes into the sum
        for (auto k : {&AirToll::flown, &AirToll::lost, &AirToll::hurt, &AirToll::shot, &AirToll::cuts, &AirToll::tons}) w.total.*k += w.today.*k;
        w.today = {};
    }
    std::vector<int> burnt(g.size());                           // [square]: aircraft destroyed on the field there this morning
    // Mechanics work through the night: a quarter of what stands in the hangars.
    for (size_t i = 0; i < wings.size(); ++i) {
        Wing& w = wings[i];
        // Where the economy reckons with spares, no more can fly than it has parts for.
        const Country* k = books(w.nation);
        const int most = k && k->economy.fit() ? w.planes * k->economy.fit() / 1000 : w.planes;
        if (w.ready < most) w.ready = int16_t(std::min<int>(most, w.ready + draw(float(w.planes - w.ready) * 0.25f, int(i), 22)));
        else w.ready = int16_t(most);
    }
    for (auto& m : airMoves) if (!m.done && hour >= m.hour && war(wings[size_t(m.wing)].nation) && passes(wings[size_t(m.wing)].nation, owner[size_t(m.cell)])) wings[size_t(m.wing)].cell = m.cell, m.done = true;
    if (at_war_.empty()) return;
    bool open = false;                                          // nobody left to fight: the squadrons rest
    for (int m : at_war_) open |= !nations[size_t(m)].fallen;
    if (!open) return;
    bases();

    // What there is to do in each zone, for each side: fighting to support, enemies on the move behind the front, his fields and railways.
    const size_t all = size_t(n * kSides);
    std::vector<float> battle(all), march(all), parked(all), lines(all);
    std::vector<uint64_t> shy(kNations);
    auto slot = [&](int cell, int s) { return size_t(zoneOf(cell) * kSides + s); };
    for (auto& u : units) {
        const int s = side(u.nation);
        if (s < 0 || !u.inField() || !hostileNear(u.cell, u.nation)) continue;
        battle[slot(u.cell, s)] += u.mission == Mission::Attack ? power(u, true) : 0.4f * power(u, false);
    }
    for (int m : at_war_) if (const int s = side(uint8_t(m)); s >= 0) {
        for (auto [c, p] : seen_[size_t(m)]) march[slot(c, s)] += float(p) / 10;
        for (auto& w : wings) if (enemies(uint8_t(m), w.nation) && w.planes > 0) parked[slot(w.cell, s)] += float(w.planes);
        // Junctions his trains use, not farther than 200 km behind the front.
        for (auto& q : g.cities) if (q.people >= 60 && g.rail[size_t(q.cell)] && enemies(uint8_t(m), owner[size_t(q.cell)]) && track[size_t(q.cell)] >= 100 && expected(uint8_t(m), q.cell, 25) > 0) lines[slot(q.cell, s)] += 6 + float(trains[size_t(q.cell)]);
    }
    // In zones of a country one spares its railways and fields are left alone.
    for (int m : at_war_) if (const int s = side(uint8_t(m)); s >= 0) for (int o : at_war_) if (enemies(uint8_t(m), uint8_t(o)) && spares(uint8_t(m), uint8_t(o))) shy[size_t(m)] |= 1ull << o;
    auto spared = [&](uint8_t n, int z) {
        const int c = std::min(g.h - 1, z / zonesWide_ * kZone + kZone / 2) * g.w + std::min(g.w - 1, z % zonesWide_ * kZone + kZone / 2);
        return shy[n] >> law[size_t(c)] & 1;
    };
    std::vector<int> places;
    for (int z = 0; z < n; ++z) for (int s = 0; s < kSides; ++s) if (const size_t k = size_t(z * kSides + s); battle[k] + march[k] + parked[k] + lines[k] > 0) { places.push_back(z); break; }

    // Bombers choose first, then fighters go where bombers of either side will be. Sides choose without knowing the other's orders.
    std::vector<float> bombers(all), fighters(all), scouts(all), railmen(all), raiders(all);
    for (int pass = 0; pass < 2; ++pass) for (size_t i = 0; i < wings.size(); ++i) {
        Wing& w = wings[i];
        const int s = side(w.nation);
        if ((w.role == Role::Fighter) != (pass == 1)) continue;
        w.zone = -1, w.sortie = Sortie::Rest;
        if (s < 0 || w.ready < 3 || w.role == Role::Transport) continue;
        // The shares of the economy's sheet: against the plan of the first day, so that history's own shares change nothing.
        float weight[2] = {1, 1};
        if (const Country* own = books(w.nation)) {
            const Country& home = *own;
            const auto front = home.frontOf(w.cell);
            auto part = [&](const nation::Policy& p, nation::Mission m2) { return float(p.air[front][m2] + 1) / float(p.air[front][nation::Support] + p.air[front][nation::Interdiction] + 2); };
            weight[0] = part(home.economy.policy, nation::Support) / part(home.files->start, nation::Support), weight[1] = part(home.economy.policy, nation::Interdiction) / part(home.files->start, nation::Interdiction);
        }
        const AirHq* told = airOrder(w);
        const Sortie only = told ? told->order.what : Sortie::Rest;
        if (told && only == Sortie::Rest) continue;             // to be rested and repaired
        const std::vector<int> at = told ? aims(told->order) : places;
        float best = 0;
        for (int z : at) {
            const float d = float(flight(w, z));
            if (d > float(w.reach) + 16) continue;
            const size_t k = size_t(z * kSides + s);
            float v = 0;
            Sortie what = Sortie::Rest;
            auto offer = [&](Sortie t, float x) { if (told && t != only) return; if (told) x += 5; if (x > v) v = x, what = t; };
            if (w.role == Role::Fighter) {
                v = battle[k] + 0.5f * march[k] + 0.6f * bombers[k] + 0.3f * parked[k] + (told ? 5.0f : 0.0f), what = Sortie::Superiority, v /= 1 + fighters[k] / 40;
            } else if (w.role == Role::Recon) {
                if (told && only != Sortie::Scout) continue;
                v = 5 + battle[k] + march[k], what = Sortie::Scout, v /= 1 + scouts[k] / 10;
            } else {
                const bool dive = w.role == Role::Dive;
                const float crowd = 1 / (1 + bombers[k] / 45);
                offer(Sortie::Support, battle[k] * (dive ? 1.5f : 0.7f) * weight[0] * crowd);
                offer(Sortie::Interdiction, march[k] * (dive ? 0.5f : 0.9f) * weight[1] * crowd);
                if (told || !spared(w.nation, z)) offer(Sortie::Rails, lines[k] * (dive ? 0.4f : 1.0f) * weight[1] / (1 + railmen[k] / 20));
                if (told || !spared(w.nation, z)) offer(Sortie::Airfields, parked[k] * (dive ? 0.25f : 0.4f) / (1 + raiders[k] / 40));
            }
            v *= 1 - 0.4f * d / float(w.reach + 64);
            v *= 0.85f + 0.3f * unit(int(i), 20, ground->zoneName(z, zonesWide_));
            if (v > best + 0.2f) best = v, w.zone = int32_t(z), w.sortie = what;
        }
        if (Country* own = books(w.nation); w.zone >= 0 && own) {    // without spirit on its field a group stays there
            Country& home = *own;
            auto& d = home.depot[home.frontOf(w.cell)];
            const int64_t need = w.ready * home.files->data->get("avgas_per_sortie");
            if (d.avgas < need) w.zone = -1;
            else d.avgas -= need;
            d.usedAvgas += need;
        }
        if (w.zone < 0) { w.sortie = Sortie::Rest; continue; }
        const float f = float(w.ready) * float(w.quality) / 100 * wingCraft(w);
        const size_t k = size_t(w.zone * kSides + s);
        if (w.sortie == Sortie::Superiority) {                  // over their zone, and half as much over the ones around it
            const int x = w.zone % zonesWide_, y = w.zone / zonesWide_;
            for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (x + a >= 0 && y + b >= 0 && x + a < zonesWide_ && y + b < zonesHigh_) fighters[size_t(((y + b) * zonesWide_ + x + a) * kSides + s)] += a || b ? f / 2 : f;
        } else (w.sortie == Sortie::Scout ? scouts : w.sortie == Sortie::Rails ? railmen : w.sortie == Sortie::Airfields ? raiders : bombers)[k] += f;
    }
    // Who rules each zone, what the bombers achieve there, and what it costs.
    for (int z = 0; z < n; ++z) {
        float most = 0, sum = 0;
        for (int s = 0; s < kSides; ++s) { const float f = fighters[size_t(z * kSides + s)]; sum += f; if (f > most) most = f, zones_[size_t(z)].control = int8_t(s); }
        if (most < 6 || most < 0.65f * sum) zones_[size_t(z)].control = -1;
    }
    for (size_t i = 0; i < wings.size(); ++i) {
        Wing& w = wings[i];
        if (w.zone < 0) continue;
        const int s = side(w.nation);
        Zone& z = zones_[size_t(w.zone)];
        const float mine = fighters[size_t(w.zone * kSides + s)], better = wingCraft(w);
        float theirs = 0;
        for (int o = 0; o < kSides; ++o) if (o != s) {
            bool foes = false;
            for (int m : at_war_) if (side_[size_t(m)] == o && (against_[s] >> m & 1)) foes = true;
            if (foes) theirs += fighters[size_t(w.zone * kSides + o)];
        }
        if (w.role != Role::Fighter) theirs /= craft(w.nation, research::Cover);
        const float free = (mine + 20) / (mine + theirs + 20), f = float(w.ready) * float(w.quality) / 100 * better;        // free: how undisturbed they are
        if (w.sortie == Sortie::Support) {
            z.support[s] = int16_t(std::min(kSupportMost, float(z.support[s]) + f * free * (w.role == Role::Dive ? kDive : kLevel) * craft(w.nation, research::Support)));
            z.planes[s] = int16_t(std::min(1000, z.planes[s] + int(f * free)));
        }
        if (w.sortie == Sortie::Interdiction) z.harm[s] = int16_t(std::min(kHarmMost, float(z.harm[s]) + f * free * kHarm));
        if (w.sortie == Sortie::Superiority && z.control == s) z.harm[s] = int16_t(std::min(kHarmMost, float(z.harm[s]) + f * 0.1f));
        if (w.sortie == Sortie::Rails) {                        // a junction out of use for a day or two; his railwaymen are at it at once
            int best = -1;
            for (auto& q : g.cities) if (zoneOf(q.cell) == w.zone && g.rail[size_t(q.cell)] && enemies(w.nation, owner[size_t(q.cell)]) && track[size_t(q.cell)] >= 100) if (best < 0 || trains[size_t(q.cell)] > trains[size_t(best)]) best = q.cell;
            if (best >= 0 && unit(int(i), 23) < 0.02f * f * free * craft(w.nation, research::Rails)) {
                track[size_t(best)] = uint8_t(30 + int(40 * unit(int(i), 24))), ++w.today.cuts;
                say(Event::Raid, w.nation, best, 0, w.name + " knocks out the railway junction at " + place(best)).other = owner[size_t(best)];
            }
        }
        if (w.sortie == Sortie::Airfields) for (size_t j = 0; j < wings.size(); ++j) if (Wing& o = wings[j]; o.planes > 0 && zoneOf(o.cell) == w.zone && enemies(w.nation, o.nation)) {
            const int hit = std::min<int>(o.planes, draw(f * free * 0.015f * float(o.planes) / std::max(1.0f, parked[size_t(w.zone * kSides + s)]), int(i), 25, int(j)));      // dispersed and hidden, most of them survive
            o.planes = int16_t(o.planes - hit), o.ready = std::min(o.ready, o.planes), nations[o.nation].planesLost += hit, w.today.shot += hit, burnt[size_t(o.cell)] += hit;
        }
        // Losses to flak and accidents, more where enemy fighters are: from Germany's 285 of 1,900 in five weeks, of which two thirds flew
        // on a usual day. Several times as many come home with holes or worn engines and stand in the hangar.
        // In a war by companies the battle itself counts whom the guns at the front bring down, shotDown(): half of the two in a thousand is theirs. Ours.
        const float rate = (companies && w.sortie == Sortie::Support ? 0.001f : 0.002f) + 0.012f * theirs / (mine + theirs + 30) * 100 / float(std::max<int>(30, w.quality)) / better;
        const int lost = std::min<int>(w.ready, draw(float(w.ready) * rate, int(i), 21)), hurt = std::min<int>(w.ready - lost, draw(float(w.ready) * (rate * 5 + 0.05f), int(i), 26));
        w.today.flown += w.ready, w.today.lost += lost, w.today.hurt += hurt;
        w.planes = int16_t(w.planes - lost), w.ready = int16_t(w.ready - lost - hurt), nations[w.nation].planesLost += lost;
    }
    for (int c : g.landCells) if (burnt[size_t(c)] > 5) say(Event::Raid, owner[size_t(c)], c, burnt[size_t(c)] > 20 ? 1 : 0, std::to_string(burnt[size_t(c)]) + " aircraft are destroyed on the ground at " + place(c));

    // Transport aircraft bring to those who have run dry, spearheads and pockets, what they lack most. A third of their crews fly on a bad day.
    for (size_t i = 0; i < wings.size(); ++i) {
        Wing& w = wings[i];
        if (w.role != Role::Transport || w.ready < 3 || !war(w.nation)) continue;
        w.zone = -1, w.sortie = Sortie::Rest;
        const AirHq* told = airOrder(w);
        float best = 0;
        int to = -1;
        for (size_t j = 0; j < units.size(); ++j) if (const Unit& u = units[j]; friends(w.nation, u.nation) && u.inField() && u.state != State::Mobilising) {
            if (told && told->order.what == Sortie::Supply && !(told->order.cell >= 0 ? g.apart(u.cell, told->order.cell) <= 1 : told->order.hq >= 0 && std::count(under_[size_t(told->order.hq)].begin(), under_[size_t(told->order.hq)].end(), int(j)))) continue;
            if (told && told->order.what == Sortie::Rest) continue;
            const float d = float(g.metres(w.cell, u.cell)) / 1000;
            if (d > float(w.reach) || stores(u) >= 300 || flow[size_t(u.cell)] > 25) continue;
            if (const float v = (400 - float(stores(u))) * (types[size_t(u.type)].motorised ? 1.5f : 1.0f) * power(u, true) / (100 + d); v > best) best = v, to = int(j);
        }
        if (to < 0) continue;
        Unit& u = units[size_t(to)];
        const Type& t = types[size_t(u.type)];
        int64_t kg = int64_t(w.ready) * kLift;
        // Petrol first for those who live by it, then shells, then bread: up to a third of what the columns hold.
        auto bring = [&](int16_t& store, int64_t load) { if (store >= 350 || kg <= 0 || load <= 0) return int64_t(0); const int64_t need = load * (350 - store) / 1000, give = std::min(kg, need); store = int16_t(store + give * 1000 / load), kg -= give; return give; };
        const int64_t petrol = t.motorised ? bring(u.fuel, fuelLoad(t)) : 0, shells = bring(u.ammo, shellLoad(t));
        bring(u.supply, int64_t(t.men) * 14 + int64_t(t.horses) * 40);
        if (Country* own = books(u.nation)) {
            auto& q = own->depot[own->frontOf(w.cell)];
            q.fuel -= std::min(q.fuel, petrol), q.usedFuel += petrol, q.usedShells += shells;
            for (int c = 0; c < nation::kShells; ++c) q.shells[c] -= std::min(q.shells[c], shells * kParts[c] / 1000);
        }
        w.zone = int32_t(zoneOf(u.cell)), w.sortie = Sortie::Supply, w.today.flown += w.ready, w.today.tons += int32_t((int64_t(w.ready) * kLift - kg) / 1000);
        const float foe = float(harried(u.cell, w.nation));
        const int lost = std::min<int>(w.ready, draw(float(w.ready) * (0.002f + 0.0004f * foe), int(i), 27)), hurt = std::min<int>(w.ready - lost, draw(float(w.ready) * 0.06f, int(i), 28));
        w.today.lost += lost, w.today.hurt += hurt;
        w.planes = int16_t(w.planes - lost), w.ready = int16_t(w.ready - lost - hurt), nations[w.nation].planesLost += lost;
        say(Event::Arrives, w.nation, u.cell, 0, w.name + " flies supplies to " + u.name, true).unit = to;
    }
}

void Campaign::shotDown(const std::vector<int>& zones, int s, int planes) {
    // One after another from the largest of the groups that flew there: a flight of nine is one group's.
    for (; planes > 0; --planes) {
        Wing* best = nullptr;
        for (Wing& w : wings) if (w.sortie == Sortie::Support && w.planes > 0 && side(w.nation) == s && std::find(zones.begin(), zones.end(), w.zone) != zones.end() && (!best || w.planes > best->planes)) best = &w;
        if (!best) return;                                      // it has gone elsewhere since
        --best->planes, best->ready = std::min(best->ready, best->planes), ++best->today.lost, ++nations[best->nation].planesLost;
    }
}
}  // namespace campaign
