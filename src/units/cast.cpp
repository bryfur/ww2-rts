#include "cast.hpp"
#include <cstring>
#include <map>
#include <string>

namespace units {
namespace {
using sim::Branch;
bool has(const char* s, const char* part) { return s && std::strstr(s, part); }

Model vehicleModel(const char* name, bool german) {
    if (has(name, "Panzer IV")) return Pz4;
    if (has(name, "Panzer II")) return Pz2;                      // and III, until there is one
    if (has(name, "Panzer I")) return Pz1;
    if (has(name, "command")) return PzCommand;
    if (has(name, "TK")) return Tks;
    if (has(name, "wz. 34")) return Wz34;
    if (has(name, "train")) return TrainGuns;
    return has(name, "car") ? (german ? Car222 : Wz34) : german ? Pz1 : Tks;
}
// What a weapon group looks like when it is more than something a man carries.
bool heavy(const char* name, bool german, Model& m, Model& tow, int& crew, float& reach) {
    if (has(name, "heavy machine")) { m = tow = german ? GermanHmg : PolishHmg, crew = 4, reach = 0; return true; }
    if (has(name, "mortar")) { m = tow = Mortar, crew = 4, reach = 0; return true; }
    if (has(name, "37 mm") || has(name, "anti-tank gun")) { m = german ? Pak36 : Bofors37, tow = german ? Pak36Tow : Bofors37Tow, crew = 5, reach = 2.1f; return true; }
    if (has(name, "105") || has(name, "150") || has(name, "howitzer")) { m = Howitzer105, tow = Howitzer105Tow, crew = 7, reach = 3.3f; return true; }
    if (has(name, "field gun") || has(name, "75 mm")) { m = Field75, tow = Field75Tow, crew = 7, reach = 2.7f; return true; }
    return false;
}

struct Maker {
    Cast& c;
    uint32_t seed;
    float r(float k) { seed = scramble(seed + 0x9e3779b9u); return (chance(seed) * 2 - 1) * k; }
    int add(Item i) { c.items.push_back(i); return int(c.items.size()) - 1; }
};

void make(Cast& c, const sim::CompanyType& t, bool german, uint32_t seed) {
    Maker k{c, seed};
    const Model rifle = german ? GermanRifle : PolishRifle, lmg = german ? GermanLmg : PolishLmg, bare = german ? GermanBare : PolishBare;
    const bool armour = t.vehicles[0].vehicle >= 0;
    if (t.branch == Branch::Train) {
        c.travel = Travel::Rail, c.room = 40;
        // Guns at both ends, the engine in the middle, flat wagons in front and behind. The engine and flats count for nothing.
        const Model m[] = {TrainFlat, TrainGuns, TrainAssault, TrainEngine, TrainAssault, TrainGuns, TrainFlat};
        const float len[] = {8.8f, 10.8f, 9.6f, 10.4f, 9.6f, 10.8f, 8.8f};
        float s = 34.4f;
        int wagon[2] = {};                                      // artillery wagons, assault wagons
        for (int i = 0; i < 7; ++i) {
            const bool counts = m[i] == TrainGuns || m[i] == TrainAssault;
            const int kind = m[i] == TrainAssault && t.vehicles[1].vehicle >= 0;
            s -= len[i] / 2;
            Item it{counts ? Item::Fighting : Item::Transport, m[i], m[i]};
            it.group = int8_t(counts ? kind : -1), it.index = int16_t(counts ? wagon[kind]++ : 0);
            for (Spot& p : it.at) p = {s, 0};
            k.add(it), s -= len[i] / 2;
        }
        return;
    }
    if (armour) {
        c.travel = Travel::Own;
        struct One { Model m; int kind, index; };
        std::vector<One> v, rear;
        int left[sim::kKinds] = {}, total = 0;
        for (int i = 0; i < sim::kKinds; ++i) if (t.vehicles[i].vehicle >= 0) total += left[i] = t.vehicles[i].count;
        for (int n = 0, more = 1; more; ++n) {
            more = 0;
            for (int i = 0; i < sim::kKinds; ++i) if (left[i] > 0) {
                Model m = vehicleModel(sim::vehicles[t.vehicles[i].vehicle].name, german);
                ((m == Pz4 || m == PzCommand) ? rear : v).push_back({m, i, t.vehicles[i].count - left[i]--}), more = 1;
            }
        }
        v.insert(v.end(), rear.begin(), rear.end());
        const int row = total > 14 ? 8 : total > 9 ? 7 : 5;
        for (int i = 0; i < total; ++i) {
            const int r = i / row, q = i % row, n = std::min(row, total - r * row);
            const float u = (float(q) - float(n - 1) / 2 + (r % 2 ? 0.3f : 0)) * 33;
            Item it{Item::Fighting, v[size_t(i)].m, v[size_t(i)].m};
            it.group = int8_t(v[size_t(i)].kind), it.index = int16_t(v[size_t(i)].index);
            it.at[Line] = {40 - float(r) * 48 - std::fabs(u) * 0.16f + k.r(7), u + k.r(6)};
            it.at[Rest] = {14 - float(r) * 15 + k.r(1.2f), (float(q) - float(n - 1) / 2) * 11 + k.r(0.8f)};
            it.at[Column] = {float(total) * 8.5f - float(i) * 17, k.r(0.6f)};
            k.add(it);
        }
        c.column = float(total) * 17;
        return;
    }

    c.travel = has(t.name, "motorcycle") ? Travel::Cycle : t.branch == Branch::Cavalry || (t.march >= 130 && t.march < 230) ? Travel::Horse : t.march >= 230 ? Travel::Truck : Travel::Foot;
    const bool horses = c.travel == Travel::Horse, trucks = c.travel == Travel::Truck, cycles = c.travel == Travel::Cycle, guns = t.branch == Branch::Artillery || t.branch == Branch::AntiTank;
    int men = t.men;

    // Transport first, since others keep to it.
    std::vector<int> carriers;
    if (trucks || cycles) {
        const int n = trucks ? std::max(2, (men + 12) / 14) : (men + 2) / 3, row = trucks ? 7 : 15;
        for (int i = 0; i < n; ++i) {
            Item it{Item::Transport, trucks ? GermanTruck : Motorcycle, trucks ? GermanTruck : Motorcycle};
            it.index = int16_t(i);
            const float gap = trucks ? 14.0f : 4.5f;
            it.at[Line] = {(guns ? -170.0f : -215.0f) - float(i / row) * gap * 1.1f + k.r(2), (float(i % row) - float(row - 1) / 2) * gap + k.r(1.5f)};
            it.at[Rest] = {-32 - float(i / row) * gap * (trucks ? 0.8f : 1), (float(i % row) - float(row - 1) / 2) * (trucks ? 7.0f : 3.4f) + k.r(0.4f)};
            const float gapc = guns ? 26.0f : 19.0f;
            it.at[Column] = trucks ? Spot{float(n) * gapc / 2 - float(i) * gapc, k.r(0.5f)} : Spot{float(n) * 2.6f - float(i / 2) * 10.4f + (i % 2 ? -4 : 0), i % 2 ? 1.7f : -1.1f};
            c.column = trucks ? float(n) * gapc : float(n) * 5.2f;
            carriers.push_back(k.add(it));
        }
    }

    // Heavy weapons and their crews.
    int heavies = 0, placed = 0;
    for (int g = 0; g < sim::kGroups; ++g) {
        Model m, tow; int crew; float reach;
        if (t.group[g].weapon >= 0 && heavy(sim::weapons[t.group[g].weapon].name, german, m, tow, crew, reach)) heavies += t.group[g].count;
    }
    const float spanGuns = t.branch == Branch::Artillery ? 105.0f : heavies <= 2 ? 90.0f : 225.0f;
    float tail = 0;                                             // how far down the column the guns reach
    std::vector<int> riders;                                    // items that find a horse of their own
    for (int g = 0; g < sim::kGroups; ++g) {
        Model m, tow; int crew; float reach;
        if (t.group[g].weapon < 0 || !heavy(sim::weapons[t.group[g].weapon].name, german, m, tow, crew, reach)) continue;
        for (int i = 0; i < t.group[g].count && men > 0; ++i, ++placed) {
            const float u = heavies > 1 ? (float(placed) / float(heavies - 1) - 0.5f) * spanGuns : 0;
            Item it{Item::Weapon, m, tow};
            it.group = int8_t(g), it.index = int16_t(i);
            it.at[Line] = {(m == Mortar ? -85.0f : t.branch == Branch::Artillery ? 8.0f : placed % 2 ? -22.0f : 6.0f) + k.r(5), u + k.r(4)};
            if (m == Mortar) it.at[Line].y *= 0.4f;
            it.at[Rest] = guns ? it.at[Line] : Spot{16 + k.r(1), (float(placed) - float(heavies - 1) / 2) * 4.5f};
            if (reach == 0) it.inside = true;                   // on a truck, a pack horse or a shoulder
            int limber = -1;
            if (reach > 0 && trucks) it.host = int16_t(carriers[size_t(i) % carriers.size()]), it.hosted = 1 << Column, it.at[Column] = {-2.95f - reach, 0};
            if (reach > 0 && horses) {
                Item l{Item::Transport, Limber, Limber};
                l.at[Line] = {-145 + k.r(4), u * 0.7f + k.r(3)}, l.at[Rest] = {-34, u * 0.5f};
                l.at[Column] = {-tail - 8, 0}, tail += 20;
                limber = k.add(l);
                for (int h = 0; h < 6; ++h) {
                    Item e{Item::Team, Horse, Horse};
                    e.host = int16_t(limber), e.hosted = 7, e.index = int16_t(h);
                    for (Spot& p : e.at) p = {2.3f + float(h / 2) * 2.7f, h % 2 ? -0.55f : 0.55f};
                    k.add(e);
                }
                it.host = int16_t(limber), it.hosted = 1 << Column, it.at[Column] = {-0.7f - reach, 0};
            }
            const int gun = k.add(it);
            static const Spot big[7] = {{-0.75f, 0.55f}, {-0.95f, -0.6f}, {-1.9f, -0.35f}, {-2.6f, 0.9f}, {-3.4f, -1.1f}, {-4.4f, 0.4f}, {-3.0f, 2.8f}};
            static const Spot small[5] = {{-0.75f, 0.25f}, {-0.7f, -0.42f}, {-1.55f, -0.5f}, {-1.9f, 0.8f}, {-2.8f, -1.4f}};
            static const Spot low[4] = {{-0.72f, 0.05f}, {-0.35f, 0.62f}, {-1.5f, -0.75f}, {-2.4f, 0.9f}};
            for (int q = 0; q < crew && men > 0; ++q, --men) {
                Item n{Item::Crew, bare, bare};
                n.host = int16_t(gun), n.hosted = 1 << Line | 1 << Rest, n.index = int16_t(q), n.group = int8_t(g);
                n.at[Line] = n.at[Rest] = crew == 7 ? big[q] : crew == 5 ? small[q] : low[q];
                if (limber >= 0 && q < 3) n.host = int16_t(gun), n.at[Column] = {-1000, float(q)};       // drives the team; see below
                k.add(n);
            }
        }
    }

    // The rest of the men: squads of riflemen, a few leaders, and those who stay with the horses and trucks.
    int arms = 0, light = 0;
    for (auto& g : t.group) if (g.weapon >= 0) { if (has(sim::weapons[g.weapon].name, "rifles") && !arms) arms = g.count; if (has(sim::weapons[g.weapon].name, "light machine")) light = g.count; }
    int behind = horses ? men / 4 : trucks || cycles ? men / 12 : 0, leaders = std::min(men, 4), line = std::max(0, men - behind - leaders);
    const int squads = std::max(1, std::min(9, line / 6)), per = (line + squads - 1) / squads;
    for (int i = 0; i < leaders; ++i, --men) {
        Item n{Item::Leader, i ? rifle : bare, rifle};
        n.index = int16_t(i);
        n.at[Line] = {-28 - float(i / 2) * 26 + k.r(4), (i % 2 ? 1.0f : -1.0f) * (12 + k.r(6))}, n.at[Rest] = {22 + k.r(2), k.r(6)};
        k.add(n);
    }
    for (int i = 0; i < line; ++i, --men) {
        const int s = i / per, p = i % per, platoon = squads >= 6 ? s / 3 : 0, inP = squads >= 6 ? s % 3 : s;
        const bool reserve = squads >= 6 && platoon == 2;
        const int squadsHere = squads >= 6 ? 3 : squads;
        float pu = squads >= 6 ? (reserve ? 0.0f : platoon ? 62.0f : -62.0f) : 0, pv = reserve ? -80.0f : 0;
        if (guns || t.branch == Branch::MachineGun) pv -= 48;               // they carry ammunition for the crews in front
        const float u = pu + (float(inP) - float(squadsHere - 1) / 2) * 39 + (float(p) - float(per - 1) / 2) * 2.5f;
        const bool gunner = s * light / squads != (s + 1) * light / squads && p == per / 2;
        Item n{Item::Rifleman, gunner ? lmg : rifle, gunner ? lmg : rifle};
        n.index = int16_t(s);
        n.at[Line] = {pv + (p % 2 ? -7.0f : 0.0f) - std::fabs(float(p) - float(per) / 2) * 0.35f + k.r(2.2f), u + k.r(0.9f)};
        const float a = float(p) / float(per) * 6.283f, rr = 2.6f + float(p % 3) * 0.9f;                  // sitting around in squads
        n.at[Rest] = {8 - float(s / 3) * 15 + std::cos(a) * rr + k.r(0.4f), (float(s % 3) - 1) * 17 + std::sin(a) * rr + k.r(0.4f)};
        k.add(n);
    }
    for (int i = 0; i < behind; ++i, --men) {
        Item n{Item::Holder, bare, rifle};
        n.index = int16_t(i);
        n.at[Line] = {(horses ? -188.0f : guns ? -164.0f : -208.0f) + k.r(5), (float(i) - float(behind - 1) / 2) * (horses ? 4.4f : 6.0f) + k.r(1)};
        n.at[Rest] = {-26 + k.r(3), (float(i) - float(behind - 1) / 2) * 1.8f};
        k.add(n);
    }

    // Places on the march.
    const size_t n = c.items.size();
    int j = 0;
    for (size_t i = 0; i < n; ++i) {
        Item& it = c.items[i];
        if (it.role != Item::Rifleman && it.role != Item::Leader && it.role != Item::Crew && it.role != Item::Holder) continue;
        if (it.at[Column].x == -1000) {                         // rides the left horses of the gun's team
            const Item& gun = c.items[size_t(it.host)];
            it.at[Column] = {2.3f + it.at[Column].y * 2.7f, 0.55f};
            it.inside = false;
            // The limber is the host on the march, the gun when deployed: keep the gun and measure from it.
            it.at[Column].x -= gun.at[Column].x, it.hosted = 7;
            continue;
        }
        if (trucks) { it.host = it.host >= 0 ? it.host : int16_t(carriers[size_t(j) % carriers.size()]), it.hosted |= 1 << Column, it.at[Column] = {-1, 0}, it.inside = true, ++j; continue; }
        if (cycles) {
            if (it.role == Item::Crew) { it.at[Column] = {k.r(60), 0}, it.inside = true; continue; }
            static const Spot seat[3] = {{0.0f, 0}, {-0.62f, 0}, {-0.18f, -0.72f}};
            it.host = int16_t(carriers[size_t(j / 3) % carriers.size()]), it.hosted = 1 << Column, it.at[Column] = seat[j % 3], ++j;
            continue;
        }
        const int files = horses ? 3 : 4;
        const float step = horses ? 3.4f : 1.5f;
        it.at[Column] = {-float(j / files) * step - tail + k.r(0.15f), (float(j % files) - float(files - 1) / 2) * (horses ? 1.25f : 0.95f) + k.r(0.1f)};
        ++j;
        if (horses) riders.push_back(int(i));
    }
    if (!trucks && !cycles) {                                   // centre the column on the company
        const int files = horses ? 3 : 4;
        c.column = tail + float(j / files) * (horses ? 3.4f : 1.5f);
        for (Item& it : c.items) if (!(it.hosted & 1 << Column)) it.at[Column].x += c.column / 2;
        for (size_t i = 0; i < riders.size(); ++i) {
            Item m{Item::Mount, Horse, Horse};
            m.index = int16_t(riders[i]), m.at[Column] = c.items[size_t(riders[i])].at[Column];
            const int row = 34, bunch = int(i) % 3, there = int(i) / 3;                  // each platoon's horses by themselves
            m.at[Line] = {-196 - float(bunch % 2) * 34 - float(there / 12) * 5.5f + k.r(1.6f), (float(bunch) - 1) * 52 + (float(there % 12) - 5.5f) * 2.7f + k.r(0.9f)};
            m.at[Rest] = {-34 - float(int(i) / row) * 6 + k.r(0.6f), (float(int(i) % row) - float(row - 1) / 2) * 1.7f + k.r(0.2f)};
            k.add(m);
        }
    }
}
}  // namespace

Mouths mouthsOf(int type, const Item& it) {
    if (it.role != Item::Fighting || it.group < 0) return {false, false, 0};
    const sim::Vehicle& v = sim::vehicles[sim::types[type].vehicles[it.group].vehicle];
    const bool gun = sim::weapons[v.weapon].shots > 0;
    return {v.gun >= 0 || gun, !gun, v.gun >= 0};
}

const Cast& castOf(int type, sim::Side side) {
    static std::map<std::pair<int, int>, Cast> all;
    auto [it, fresh] = all.try_emplace({type, int(side)});
    if (fresh) make(it->second, sim::types[type], side == sim::Side::Germany, hashOf(uint32_t(type), uint32_t(side), 99));
    return it->second;
}
}  // namespace units
