// What a staff reckons with, for those who plan (staff.cpp) and for what stands in reserve (reserve.cpp).
#pragma once
#include "sim.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
inline Branch branchOf(const Battle& b, const Battalion& n) {          // of most of its companies
    int count[16] = {}, best = 0;
    for (int i : n.companies) if (!b.companies[size_t(i)].gone()) ++count[int(types[b.companies[size_t(i)].type].branch)];
    for (int k = 1; k < 16; ++k) if (count[k] > count[best]) best = k;
    return Branch(best);
}
inline bool foot(Branch b) { return b == Branch::Rifle || b == Branch::MotorRifle || b == Branch::Cavalry || b == Branch::MachineGun; }

// What a company is worth in a fight, very roughly: 1 for a full rifle company.
inline float worthOf(int type, float share, int cohesion) {
    const CompanyType& t = types[type];
    float w = 0;
    for (int g = 0; g < kGroups; ++g) if (t.group[g].weapon >= 0) w += float(t.group[g].count) * std::min(0.12f, weapons[t.group[g].weapon].soft + weapons[t.group[g].weapon].shots * weapons[t.group[g].weapon].hit500 * 0.12f);
    for (int k = 0; k < kKinds; ++k) if (t.vehicles[k].vehicle >= 0) w += float(t.vehicles[k].count) * 0.10f;
    return w * share * float(cohesion) / 1000;
}
// After so many of a hundred a battalion of foot breaks its attack off. Ordinary troops at five; what they are worth doubles it or halves it for every
// 125 points of experience: the sailors who went against the Westerplatte twice in one morning lost nearly a third. Ours.
inline int dear(const Battle& b, const Battalion& n) {
    int sum = 0, of = 0;
    for (int i : n.companies) if (const Company& c = b.companies[size_t(i)]; !c.gone()) sum += c.experience, ++of;
    return of ? std::clamp(int(5 * std::exp2((float(sum) / float(of) - 500) / 125) + 0.5f), 2, 30) : 5;
}
inline float share(const Company& c) {
    const CompanyType& t = types[c.type];
    const int all = t.vehicles[0].count + t.vehicles[1].count + t.vehicles[2].count;
    return armoured(c) ? float(c.vehiclesRunning()) / float(std::max(1, all)) : float(c.men) / float(std::max<int>(1, c.start));
}
}  // namespace sim
