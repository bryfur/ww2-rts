// Division against division, an hour at a time. The rules mirror the company battle's (src/sim): fire keeps heads down and
// wears cohesion away long before it kills, an attack stalls below 600, a unit gives way below 400 and runs below 200.
// docs/campaign.md compares the two at Mokra; test_campaign.cpp holds them together.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
float fires(const Unit& u) { return 0.6f + 0.4f * std::min(1.0f, float(u.ammo) / 300); }          // ours; below 300 power() falls as well
constexpr float kLoose = 0.35f, kBank = 400;                    // across(): the part that is always there; Unit::dug with which a bank is held: two days' work. Ours
}


float Campaign::power(const Unit& u, bool attacking) const {
    const Type& t = types[size_t(u.type)];
    using namespace research;                                   // lab.cpp: all of these are 1 while everything is as in history
    const float foot = craft(u.nation, Foot), guns = 0.11f * craft(u.nation, Artillery) * (attacking ? 1.0f : craft(u.nation, QuickFire)), plate = craft(u.nation, Tank);
    float f = float(u.men) / 1000 * foot + float(u.guns) * guns + float(u.tanks) * (attacking ? 0.045f : 0.025f) * plate * (!attacking ? 1.0f : craft(u.nation, t.armoured ? Together : Spread));
    if (&u >= units.data() && &u < units.data() + aid_.size()) {        // with it, from its corps and army; not for a copy that is being thought about
        const Aid& a = aid_[size_t(&u - units.data())];
        f += a.men / 1000 * foot + a.guns * guns + a.tanks * (attacking ? 0.045f : 0.025f) * plate * craft(u.nation, Spread);
    }
    f *= 0.5f + float(u.experience) / 1000;
    f *= 1 + float(nations[u.nation].skill) / 100;
    f *= 0.25f + 0.75f * float(u.cohesion) / 1000;
    const int have = std::min(u.supply, u.ammo);
    f *= have >= 300 ? 1.0f : 0.45f + 0.55f * float(have) / 300;
    f *= 1 - 0.35f * float(u.fatigue) / 1000;
    if (u.state == State::Mobilising) f *= 0.5f;
    if (t.kind == Type::Fortress && attacking) f *= 0.3f;
    if (u.away) f *= 1 - float(u.away) / 1000;                  // quiet.cpp: at school behind the line
    if (!landings.empty() && &u >= units.data() && &u < units.data() + units.size()) f *= overBeach(int(&u - units.data()));        // landing.cpp: the rest of it is still on the ships
    return f;
}

float Campaign::shield(const Unit& u) const { return fence(u.nation, u.cell, u.dug); }
float Campaign::fence(uint8_t nation, int cell, int dug) const {
    const Ground& g = *ground;
    static const float land[] = {1, 1, 1.3f, 1.3f, 1.3f, 1.8f};
    float s = 1.2f * land[g.land[size_t(cell)]], more = 1 + 0.5f * float(dug) / 1000;
    if (friends(nation, law[size_t(cell)])) more += float(fort(cell)) / 100 * 2.0f;
    if (!earth.empty()) more += kField * float(made(cell, nation)) / 1000;
    if (int k = g.city[size_t(cell)]; k >= 0) { int p = g.cities[size_t(k)].people; more += p >= 1000 ? 3.0f : p >= 250 ? 0.7f : p >= 100 ? 0.4f : p >= 40 ? 0.2f : 0.0f; }
    return s * more;
}

// Ground without a tree, a ditch or a house for miles: the desert away from its towns.
bool Campaign::treeless(int cell) const { return ground->south() && ground->desert[size_t(cell)] && ground->city[size_t(cell)] < 0; }
// There a tank is stopped by a gun that goes through it and by nothing else. How much more those tanks are worth who meet too few: up to twice, one gun for four of them is enough.
float Campaign::naked(float tanks, float guns) const { return tanks < 20 ? 0 : std::clamp(1 - 4 * guns / tanks, 0.0f, 1.0f); }

// What is left of an attack that comes over water. All of that costs a great river half and any other a quarter, a third and an eighth with bridge builders, where somebody has dug in on the other bank; where
// he has only just come, or his trenches are lost, the crossings are not all watched, and bridges are built: little more than a third of it.
float Campaign::across(bool great, bool builders, float dug) {
    const float most = great ? builders ? 0.35f : 0.5f : builders ? 0.12f : 0.25f;
    return 1 - most * (kLoose + (1 - kLoose) * std::clamp(dug / kBank, 0.0f, 1.0f));
}

void Campaign::fight() {
    const Ground& g = *ground;
    std::vector<std::pair<int, int>> attacks;                   // square attacked, by whom
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (u.assault < 0) continue;
        bool there = false;
        if (companies && u.state == State::Away) continue;      // what it attacks in its battle
        for (int j : at(u.assault)) there |= enemies(u.nation, units[size_t(j)].nation) && (companies || units[size_t(j)].state != State::Away);
        if (!u.inField() || u.state == State::Away || g.apart(u.cell, u.assault) != 1) { u.assault = -1; continue; }
        if (!there) {                                           // they have gone: follow
            if (u.next < 0 && cost(u, u.cell, g.direction(u.cell, u.assault)) >= 0 && at(u.assault).size() < 3) u.path.push_back(u.assault);
            u.assault = -1;
            continue;
        }
        attacks.push_back({u.assault, int(i)});
    }
    if (companies) return;                                      // battles open on them at the end of the hour
    std::sort(attacks.begin(), attacks.end());
    for (size_t a = 0; a < attacks.size();) {
        size_t b = a;
        while (b < attacks.size() && attacks[b].first == attacks[a].first) ++b;
        const int cell = attacks[a].first;
        const float tempo = (skies_ ? dark(cell) : night()) ? 0.35f : 1.0f;             // the days of winter are short
        float bare_ = 0;                                                                // how long the attackers are in the open, beside dry ground: the mean of them
        const uint8_t who = units[size_t(attacks[a].second)].nation;
        std::vector<int> defenders;
        for (int j : at(cell)) if (enemies(who, units[size_t(j)].nation) && units[size_t(j)].state != State::Away) defenders.push_back(j);
        if (defenders.empty()) { a = b; continue; }
        const Unit& first = units[size_t(defenders[0])];
        const Land land = Land(g.land[size_t(cell)]);
        const int city = g.city[size_t(cell)] >= 0 ? g.cities[size_t(g.city[size_t(cell)])].people : 0;
        const bool rough = land != Land::Plain || city >= 250;

        // The attack. Three divisions fill 8 km; more add little. Coming from several sides helps.
        float stops = 0;                                        // what they have that stops a tank
        for (int j : defenders) stops += aid(j).antiTank + float(types[size_t(units[size_t(j)].type)].antiTank) * float(units[size_t(j)].men) / float(std::max(1, units[size_t(j)].start)) + 0.4f * float(units[size_t(j)].guns);
        float bank = 0;                                         // how long they have been digging behind the water that lies before them
        for (int j : defenders) bank += float(units[size_t(j)].dug) / float(defenders.size());
        std::vector<float> each;
        int sides = 0;
        float armour = 0, all = 0, heavy = 0, sappers = 0;
        for (size_t k = a; k < b; ++k) {
            const Unit& u = units[size_t(attacks[k].second)];
            int d = g.direction(u.cell, cell);
            float p = power(u, true);
            float tanks = float(u.tanks) * 0.045f * (0.5f + float(u.experience) / 1000) * craft(u.nation, research::Tank);
            if (treeless(cell)) { const float more = tanks * naked(float(u.tanks), stops); p += more, tanks += more; }
            if (skies_) {
                // Tanks that stick do not fight, and of a division in a wood without roads only the head of the column does.
                const float stuck = tanks * (1 - float(afield(cell, true, 0)) / 100);
                p -= std::min(p * 0.8f, stuck), tanks -= stuck;
                p *= room(u, cell), bare_ += 100 / float(std::max(35, afield(cell, false, skis(u)))) / float(b - a);
            }
            if (rough) p -= std::min(p * 0.5f, tanks * (city >= 250 ? 0.9f : 0.6f));
            armour += tanks, all += p;
            const Aid& help = aid(attacks[k].second);
            heavy += help.heavy, sappers += help.engineers;
            const bool great = g.great[size_t(u.cell)] >> d & 1, over = (great || (g.river[size_t(u.cell)] >> d & 1)) && !frozenOver(u, u.cell, great);
            if (over) p *= across(great, help.engineers > 0.3f, bank);                                              // boats and bridges
            if (over) p *= std::min(1.5f, craft(u.nation, research::Bridge));
            each.push_back(p), sides |= 1 << d;
        }
        std::sort(each.rbegin(), each.rend());
        float attack = 0, shield_ = 0, defence = 0, guns = 0, ready = 0;
        for (size_t k = 0; k < each.size(); ++k) attack += each[k] * (k < 3 ? 1.0f : k < 5 ? 0.35f : 0.1f);
        int n = 0;
        for (int d = 0; d < 8; ++d) n += sides >> d & 1;
        bool behind = false;
        for (int d = 0; d < 4; ++d) behind |= (sides >> d & 1) && (sides >> (d + 4) & 1);
        attack *= behind ? 1.35f : n > 2 ? 1.2f : n > 1 ? 1.1f : 1.0f;
        if (n > 1) attack *= 1 + (craft(who, research::Step) - 1);

        // The defence, with a little help from the guns next door.
        std::vector<float> stand;
        for (int j : defenders) stand.push_back(power(units[size_t(j)], false));
        std::vector<float> sorted = stand;
        std::sort(sorted.rbegin(), sorted.rend());
        for (size_t k = 0; k < defenders.size(); ++k) {
            const Unit& u = units[size_t(defenders[k])];
            ready += float(u.dug) / 1000 * float(u.cohesion) / 1000 / float(defenders.size());
            // Heavy guns and engineers open works, trenches and houses: up to two fifths of what those are worth.
            const float bare = 1.2f * (land == Land::Mountain ? 1.8f : land == Land::Plain ? 1.0f : 1.3f), full = shield(u);
            guns += aid(defenders[k]).antiTank;
            shield_ += (bare + (full - bare) * (1 - std::min(0.4f, heavy * 0.006f + sappers * 0.07f) * craft(who, research::SetPiece))) * stand[k], defence += stand[k], guns += float(types[size_t(u.type)].antiTank) * float(u.men) / float(std::max(1, u.start)) + 0.4f * float(u.guns);
        }
        shield_ /= std::max(0.01f, defence), guns *= craft(first.nation, research::AntiTank);
        if (const float open = opened(cell, first.nation); open > 0) if (const float bare = 1.2f * (land == Land::Mountain ? 1.8f : land == Land::Plain ? 1.0f : 1.3f); shield_ > bare) shield_ -= (shield_ - bare) * open;       // quiet.cpp
        const Aid ships = fromSea(cell, who), theirs = fromSea(units[size_t(attacks[a].second)].cell, first.nation);        // guns from the sea, on either side
        attack += ships.guns * 0.11f, shield_ *= 1 - std::min(0.25f, ships.heavy * 0.004f), guns += theirs.guns * 0.4f;
        float usable = 0;
        for (size_t k = 0; k < sorted.size(); ++k) usable += sorted[k] * (k < 3 ? 1.0f : 0.3f);
        for (int d = 0; d < 8; ++d) if (int c = g.step(cell, d); c >= 0) for (int j : at(c)) {
            const Unit& u = units[size_t(j)];
            if (friends(u.nation, first.nation) && u.assault < 0 && u.state == State::Ready) usable += 0.10f * power(u, false);
        }
        defence = std::max(0.5f, usable * shield_);

        // Aircraft, and the luck of the day.
        if (tempo == 1) {
            const Zone& z = zones_[size_t(zoneOf(cell))];
            if (int s = side(who); s >= 0) attack *= 1 + float(z.support[s]) / 100;
            if (int s = side(first.nation); s >= 0) defence *= 1 + float(z.support[s]) / 200;
        }
        attack *= 0.75f + 0.5f * unit(ground->name(cell), 30, since() / 24) + 0.2f * (unit(ground->name(cell), 31) - 0.5f);
        const float r = std::clamp(attack / defence, 0.1f, 12.0f);

        // Their guns, for the look of the land: it decides nothing.
        for (size_t k = a; k < b; ++k) bombard(attacks[k].second, units[size_t(attacks[k].second)].cell, cell);
        for (size_t k = 0; k < defenders.size(); ++k) bombard(defenders[k], cell, units[size_t(attacks[a + k % (b - a)].second)].cell);

        // Men. At Mokra a brigade of 7,000 behind a railway lost 500 in a day to a panzer division, and cost it about as many.
        // What the defence costs the attacker is what it has to shoot with, and how near the ground lets him come unseen by it. How deep it sits is in its own losses and in how long it holds, not once more in his.
        const float fire = kFire * defence / std::max(1.0f, shield_) * (land == Land::Mountain ? 1.8f : land == Land::Plain ? 1.0f : 1.3f);
        // Most wounds are made by shells: whoever has none left still holds and still pushes, with half his strength (power()), but he kills fewer than that.
        float shellsA = 0, shellsD = 0;
        for (size_t k = a; k < b; ++k) shellsA += fires(units[size_t(attacks[k].second)]) / float(b - a);
        for (int j : defenders) shellsD += fires(units[size_t(j)]) / float(defenders.size());
        const float hurtD = 3.0f * shellsA * (1.25f - 0.75f * ready) * attack / std::max(1.0f, shield_) * tempo, hurtA = 1.5f * shellsD * (0.4f + 1.6f * ready) * std::min(fire, attack * 3) * tempo * (skies_ ? 0.5f + 0.5f * std::max(1.0f, bare_) : 1.0f);         // half of what fire costs goes by the time spent coming on
        for (size_t k = 0; k < defenders.size(); ++k) {
            Unit& u = units[size_t(defenders[k])];
            float share = stand[k] / std::max(0.01f, [&] { float s = 0; for (float v : stand) s += v; return s; }());
            int men = std::min<int>(u.men, draw(hurtD * share / craft(u.nation, research::Spare), defenders[k], 32));
            shareLoss(defenders[k], float(men) / float(std::max(1, u.men)), false);
            u.men -= men, u.lost += std::max(1, men), nations[u.nation].dead += men;
            if (u.tanks > 0) { int t = std::min<int>(u.tanks, draw(float(u.tanks) * 0.004f * std::min(3.0f, r) * tempo, defenders[k], 33)); u.tanks = int16_t(u.tanks - t), u.broken = int16_t(u.broken + t); }
            if (u.guns > 0) u.guns = int16_t(u.guns - std::min<int>(u.guns, draw(float(u.guns) * 0.0025f * std::min(4.0f, r) * tempo, defenders[k], 34)));
            float shaken = 14.0f * std::pow(r, 0.8f) * tempo * (armour > 0.3f * all && !rough ? 1.15f : 1.0f) / (0.6f + float(u.experience) / 1300);
            if (u.cut > 0) shaken *= 0.7f;                      // nowhere to go
            u.cohesion = int16_t(std::max(0, u.cohesion - draw(std::min(shaken, 90.0f), defenders[k], 35)));
            u.dug = int16_t(std::max(0, u.dug - draw(3 * r * tempo, defenders[k], 36)));
        }
        float whole = 0;
        for (float p : each) whole += p;
        for (size_t k = a; k < b; ++k) {
            const int i = attacks[k].second;
            Unit& u = units[size_t(i)];
            float share = power(u, true) / std::max(0.01f, whole);
            int men = std::min<int>(u.men, draw(hurtA * std::min(1.0f, share), i, 32));
            shareLoss(i, float(men) / float(std::max(1, u.men)), false);
            u.men -= men, u.lost += std::max(1, men), nations[u.nation].dead += men;
            if (u.tanks > 0) {                                  // about a quarter of those hit are beyond repair; historians count 217 to 236 of some 700
                // Guns dug in and laid beforehand cost many; ones caught on the move cost few.
                float hit = std::min(float(u.tanks) * 0.013f, 0.30f * (0.02f + 4.6f * ready * ready) * guns * std::min(1.0f, float(u.tanks) / 150)) * tempo / craft(u.nation, research::Tank);
                int out = std::min<int>(u.tanks, draw(hit, i, 33)), dead = draw(float(out) * 0.25f, i, 37);
                u.tanks = int16_t(u.tanks - out), u.broken = int16_t(u.broken + out - dead), nations[u.nation].tanksLost += dead;
            }
            float shaken = 11.0f / std::pow(r, 0.7f) * tempo / (0.6f + float(u.experience) / 1300);
            u.cohesion = int16_t(std::max(0, u.cohesion - draw(std::min(shaken, 60.0f), i, 35)));
            if (u.cohesion < kStalled) u.assault = -1;               // stalled
        }
        for (int j : defenders) {
            Unit& u = units[size_t(j)];
            if (u.gone_()) continue;
            if (u.men * 100 < u.start * 15) leave(u, State::Destroyed, 50);
            else if (float(u.cohesion) < 400 / craft(u.nation, research::Stand)) retreat(j, cell);
        }
        a = b;
    }
}

// Gives way: to the best square behind it. With none, it fights on until it can no more.
void Campaign::retreat(int i, int from) {
    Unit& u = units[size_t(i)];
    const Ground& g = *ground;
    const Type& t = types[size_t(u.type)];
    float best = -1e9f;
    int to = -1;
    int away[2] = {0, 0};
    float chase = 1;                                            // whoever comes after it
    for (int d = 0; d < 8; ++d) if (int c = g.step(from, d); c >= 0) for (int j : at(c)) if (enemies(u.nation, units[size_t(j)].nation)) away[0] -= kDx[d], away[1] -= kDy[d], chase = std::max(chase, craft(units[size_t(j)].nation, research::Pursue));
    for (int d = 0; d < 8; ++d) {
        int c = g.step(from, d);
        if (c < 0 || cost(u, from, d) < 0) continue;
        bool taken = false;
        int crowd = 0;
        for (int j : at(c)) taken |= enemies(u.nation, units[size_t(j)].nation), ++crowd;
        if (taken || crowd >= 4) continue;
        float v = float(kDx[d] * away[0] + kDy[d] * away[1]) * 1.5f - 2.5f * float(hostileNear(c, u.nation)) + (friends(u.nation, owner[size_t(c)]) ? 4.0f : -4.0f) + (friends(u.nation, law[size_t(c)]) ? 5.0f : 0.0f) + 2 * unit(i, 40, d);
        if (g.great[size_t(from)] >> d & 1) v -= 1.0f;
        int here = haul[size_t(from)], there = haul[size_t(c)];
        if (there >= 0 && (here < 0 || there < here)) v += 2;
        if (u.target >= 0 && u.target != from) v += 2.0f * float(g.apart(from, u.target) - g.apart(c, u.target));
        if (v > best) best = v, to = c;
    }
    const bool city = g.city[size_t(from)] >= 0 && g.cities[size_t(g.city[size_t(from)])].people >= 100;
    // Fortress troops and garrisons do not leave; nor does a unit whose only way out leads past the enemy, until it must.
    const bool caught = to >= 0 && hostileNear(to, u.nation) > 1 && hostileNear(from, u.nation) > 2;
    if (to < 0 || t.kind == Type::Fortress || (city && u.cut > 24)) {
        // A garrison with bread, cartridges and men holds on from house to house, however shaken. It gives up when one of the three runs
        // out: Warsaw on the 28th with 140,000 men, after three days of storm, for want of water and food.
        const bool holds = stronghold(from) && std::min(u.supply, u.ammo) > 100 && u.men * 100 > u.start * 40;
        if (holds) u.cohesion = int16_t(std::max<int>(u.cohesion, 130));
        else if (u.cohesion < 130 || (u.supply == 0 && u.cohesion < 250)) leave(u, State::Captured, 85);
        return;
    }
    if (u.cohesion < 60) { leave(u, State::Destroyed, 60); return; }
    // Thrown out of its camp on foot in the desert it has neither water nor cover, and whoever comes after it on wheels is there before it: a third is collected on the first evening, and half a division
    // that is thrown out once more lays down its arms.
    bool overtaken = false;
    if (g.south() && g.desert[size_t(from)] && !t.motorised) for (int d = 0; d < 8; ++d) if (const int c = g.step(from, d); c >= 0) for (int j : at(c)) if (const Unit& o = units[size_t(j)]; enemies(u.nation, o.nation) && types[size_t(o.type)].motorised && o.fuel >= kDry && o.assault == from) overtaken = true;
    if (overtaken && u.men * 100 < u.start * 72) { leave(u, State::Captured, 90); return; }
    int lost = int(float(u.men) * (0.015f + (overtaken ? 0.30f : 0.0f) + (caught ? 0.06f : 0.0f) + (u.cohesion < 200 ? 0.06f : 0.0f)) * (0.6f + 0.8f * unit(i, 41)) * chase / craft(u.nation, research::Spare));
    u.men -= lost, u.lost += lost, nations[u.nation].prisoners += lost;
    u.guns = int16_t(u.guns - u.guns * (u.cohesion < 200 ? 20 : 4) / 100);
    nations[u.nation].tanksLost += u.broken, u.broken = 0;      // the workshops are overrun
    u.state = u.cohesion < 200 ? State::Routed : State::Withdrawing;
    u.assault = -1, u.next = -1, u.gone = 0, u.path.clear(), u.dug = 0;
    u.fatigue = int16_t(std::min(1000, u.fatigue + 60));
    put(i, to);
    if (enemies(u.nation, owner[size_t(to)])) take(to, u.nation);
    if (u.mission == Mission::Hold || u.mission == Mission::Stand || u.mission == Mission::Attack) {
        // Two more squares back to gather itself, unless its staff says otherwise first.
        int c = to;
        for (int k = 0; k < 2; ++k) {
            int next = -1; float v = -1e9f;
            for (int d = 0; d < 8; ++d) {
                int q = g.step(c, d);
                if (q < 0 || cost(u, c, d) < 0 || !friends(u.nation, owner[size_t(q)])) continue;
                float w = float(kDx[d] * away[0] + kDy[d] * away[1]) - 5.0f * float(hostileNear(q, u.nation)) - float(at(q).size());
                if (w > v) v = w, next = q;
            }
            if (next < 0) break;
            u.path.insert(u.path.begin(), next), c = next;
        }
        if (u.mission != Mission::Attack) u.target = c;
        u.nextTarget = -1;                                      // whatever was on its way to it has been overtaken
    }
}
}  // namespace campaign
