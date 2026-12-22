// The air war by zones of 128 km. Every morning each group of squadrons is given one zone and one task for the day.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {

int Campaign::harried(int cell, uint8_t n) const {
    if (night() || zones_.empty()) return 0;
    const Zone& z = zones_[size_t(zoneOf(cell))];
    int worst = 0;
    for (int s = 0; s < kSides; ++s) if (against_[s] >> n & 1) worst = std::max<int>(worst, z.harm[s]);
    return worst;
}

void Campaign::air() {
    const Ground& g = *ground;
    const int n = int(zones_.size());
    std::fill(zones_.begin(), zones_.end(), Zone{});
    if (at_war_.empty()) return;
    bool open = false;                                          // nobody left to fight: the squadrons rest
    for (int m : at_war_) open |= !nations[size_t(m)].fallen;
    if (!open) return;
    // What there is to do in each zone, for each side: fighting to support, enemies on the move behind the front.
    std::vector<float> battle(size_t(n * kSides)), march(size_t(n * kSides)), enemyFighters(size_t(n * kSides));
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        int s = side(u.nation);
        if (s < 0 || !u.inField()) continue;
        int z = zoneOf(u.cell);
        if (u.mission == Mission::Attack && hostileNear(u.cell, u.nation)) battle[size_t(z * kSides + s)] += power(u, true);
        else if (hostileNear(u.cell, u.nation)) battle[size_t(z * kSides + s)] += 0.4f * power(u, false);
    }
    for (int m : at_war_) {
        int s = side(uint8_t(m));
        if (s >= 0 && !seen_[size_t(m)].empty()) for (auto [c, p] : seen_[size_t(m)]) march[size_t(zoneOf(c) * kSides + s)] += float(p) / 10;
    }
    auto centre = [&](int z) { return std::min(g.h - 1, z / zonesWide_ * kZone + kZone / 2) * g.w + std::min(g.w - 1, z % zonesWide_ * kZone + kZone / 2); };
    // Bombers choose first, then fighters go where bombers of either side will be. Sides choose without knowing the other's orders.
    std::vector<float> bombers(size_t(n * kSides)), fighters(size_t(n * kSides)), scouts(size_t(n * kSides));
    for (int pass = 0; pass < 2; ++pass) for (size_t i = 0; i < wings.size(); ++i) {
        Wing& w = wings[i];
        int s = side(w.nation);
        if ((w.role == Role::Fighter) != (pass == 1)) continue;
        w.zone = -1, w.sortie = Sortie::Rest;
        if (s < 0 || w.planes < 5) continue;
        // Airfields move up behind the front, and back when it comes too near.
        if (warAge() > 48 && (!friends(w.nation, owner[size_t(w.cell)]) || since() % 72 == 5)) {
            float best = 1e18f; int to = w.cell;
            const bool lost = !friends(w.nation, owner[size_t(w.cell)]);
            for (auto& q : g.cities) if (q.people > 25 && friends(w.nation, owner[size_t(q.cell)]) && track[size_t(q.cell)] >= 100) {
                float front = 1e9f;
                for (auto [c, p] : seen_[w.nation]) front = std::min(front, float(g.metres(c, q.cell)));
                if (front < 60000 || front > 1e8f) continue;
                float v = front + float(g.metres(q.cell, w.cell)) * (lost ? 0.3f : 1.0f);
                if (v < best) best = v, to = q.cell;
            }
            if (lost) { nations[w.nation].planesLost += w.planes / 5; w.planes = int16_t(w.planes * 4 / 5); }
            w.cell = to;
        }
        // The shares of the economy's sheet: against the plan of the first day, so that history's own shares change nothing.
        float weight[2] = {1, 1};
        if (home && w.nation == home.nation) {
            const auto front = frontOf(w.cell);
            auto part = [&](const nation::Policy& p, nation::Mission m2) { return float(p.air[front][m2] + 1) / float(p.air[front][nation::Support] + p.air[front][nation::Interdiction] + 2); };
            weight[0] = part(home.economy.policy, nation::Support) / part(home.files->start, nation::Support), weight[1] = part(home.economy.policy, nation::Interdiction) / part(home.files->start, nation::Interdiction);
        }
        float best = 0;
        for (int z = 0; z < n; ++z) {
            float d = float(g.metres(w.cell, centre(z))) / 1000;
            if (d > float(w.reach) + 64) continue;
            float b = battle[size_t(z * kSides + s)], m = march[size_t(z * kSides + s)], v;
            Sortie what;
            if (w.role == Role::Fighter) v = b + 0.5f * m + 0.4f * bombers[size_t(z * kSides + s)], what = Sortie::Superiority, v /= 1 + fighters[size_t(z * kSides + s)] / 60;
            else if (w.role == Role::Recon) v = 5 + b + m, what = Sortie::Scout, v /= 1 + scouts[size_t(z * kSides + s)] / 25;
            else {
                float close = b * (w.role == Role::Dive ? 1.5f : 0.7f) * weight[0], deep = m * (w.role == Role::Dive ? 0.5f : 0.9f) * weight[1];
                v = std::max(close, deep), what = close >= deep ? Sortie::Support : Sortie::Interdiction;
                v /= 1 + bombers[size_t(z * kSides + s)] / 150;
            }
            v *= 1 - 0.4f * d / float(w.reach + 64);
            v *= 0.85f + 0.3f * unit(int(i), 20, z);
            if (v > best + 0.5f) best = v, w.zone = int16_t(z), w.sortie = what;
        }
        if (w.zone >= 0 && home && w.nation == home.nation) {   // without spirit on its field a group stays there
            auto& d = home.depot[frontOf(w.cell)];
            const int64_t need = w.planes * home.files->data->get("avgas_per_sortie");
            if (d.avgas < need) w.zone = -1;
            else d.avgas -= need;
            d.usedAvgas += need;
        }
        if (w.zone < 0) { w.sortie = Sortie::Rest; continue; }
        float f = float(w.planes) * float(w.quality) / 100;
        (w.role == Role::Fighter ? fighters : w.role == Role::Recon ? scouts : bombers)[size_t(w.zone * kSides + s)] += f;
    }
    // Who rules each zone, what the bombers achieve there, and what it costs.
    for (int z = 0; z < n; ++z) {
        float most = 0, all = 0;
        for (int s = 0; s < kSides; ++s) { float f = fighters[size_t(z * kSides + s)]; all += f; if (f > most) most = f, zones_[size_t(z)].control = int8_t(s); }
        if (most < 10 || most < 0.65f * all) zones_[size_t(z)].control = -1;
    }
    for (size_t i = 0; i < wings.size(); ++i) {
        Wing& w = wings[i];
        if (w.zone < 0) continue;
        int s = side(w.nation);
        Zone& z = zones_[size_t(w.zone)];
        float mine = fighters[size_t(w.zone * kSides + s)], theirs = 0;
        for (int o = 0; o < kSides; ++o) if (o != s) {
            bool foes = false;
            for (int m : at_war_) if (side_[size_t(m)] == o && (against_[s] >> m & 1)) foes = true;
            if (foes) theirs += fighters[size_t(w.zone * kSides + o)];
        }
        float free = (mine + 20) / (mine + theirs + 20);        // how undisturbed they are
        float f = float(w.planes) * float(w.quality) / 100;
        // A hundred dive bombers in support add about a quarter to an attack. Invented; the cap keeps aircraft from deciding alone.
        if (w.sortie == Sortie::Support) z.support[s] = int16_t(std::min(45.0f, float(z.support[s]) + f * free * (w.role == Role::Dive ? 0.25f : 0.12f)));
        if (w.sortie == Sortie::Interdiction) z.harm[s] = int16_t(std::min(80.0f, float(z.harm[s]) + f * free * 0.25f));
        if (w.sortie == Sortie::Superiority && z.control == s) z.harm[s] = int16_t(std::min(80.0f, float(z.harm[s]) + f * 0.05f));
        // Losses: about one sortie group in a hundred a day to flak and accidents, more where enemy fighters are. Germany lost
        // some 285 of 1,900 aircraft in Poland in five weeks (Zaloga & Madej).
        float rate = w.sortie == Sortie::Rest ? 0 : 0.0012f + 0.012f * theirs / (mine + theirs + 30) * 100 / float(std::max<int>(30, w.quality));
        int lost = std::min<int>(w.planes, draw(float(w.planes) * rate, int(i), 21));
        w.planes = int16_t(w.planes - lost), nations[w.nation].planesLost += lost;
    }
}
}  // namespace campaign
