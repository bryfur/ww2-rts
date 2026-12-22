// Which shot knocked out which vehicle. The battle says that a tank burns in this beat and nearly always by whom; the list of
// shots says who fired and when it arrives. Here the two are brought together: the tank is hit in the second one of them comes
// down, at the place where it is then. Where the shooter has no shot to give in this beat, he gets one.
#include "field.hpp"
#include <algorithm>
#include <cmath>
#include "physics/flight.hpp"

namespace units {
namespace {
bool heavy(const sound::Shot& s) { return !sound::small(s.arm) || s.arm == sound::Arm::AtRifle; }
}  // namespace

void Field::judge(const sim::Battle& before, const sim::Battle& now) {
    verdicts_.clear();
    if (volleys.empty() || volleys.back().until != clock || quiet) return;
    struct Lost { int target, kind; bool wrecked; };
    std::vector<sim::Hit> air = before.landing;                 // those that can have come down in this beat
    const int beats = std::max(1, int(secs_ * float(now.beats) / 60 + 0.5f));
    std::erase_if(air, [&](const sim::Hit& h) { return h.in >= beats; });
    const int salt = clock;
    for (size_t i = 0; i < now.companies.size(); ++i) for (int k = 0; k < sim::kKinds; ++k) for (const bool wrecked : {true, false}) {
        const sim::Company &p = before.companies[i], &c = now.companies[i];
        if (p.gone() && c.gone()) continue;
        for (int n = wrecked ? c.wrecked[k] - p.wrecked[k] : c.broken[k] - p.broken[k], q = 0; q < n; ++q) {
            int by = -1, weapon = -1;
            if (auto h = std::find_if(air.begin(), air.end(), [&](const sim::Hit& h) { return h.target == int(i) && h.kind == k && h.wrecked == wrecked; }); h != air.end()) by = h->shooter, weapon = h->weapon, air.erase(h);
            else {                                              // aimed and arrived within the beat: whoever fires at it and has more to his credit now
                float best = 1e9f;
                for (size_t j = 0; j < now.companies.size(); ++j) {
                    const sim::Company& o = now.companies[j];
                    if (o.target != int(i) || o.kills <= before.companies[j].kills) continue;
                    if (const float d = std::hypot(float(o.x - c.x), float(o.y - c.y)); d < best) best = d, by = int(j);
                }
            }
            if (by < 0) continue;                               // bombs, or men with grenades
            // The one of his shots that comes down now, and is seen at any pace.
            const uint32_t luck = hashOf(uint32_t(i * 8 + size_t(k)), uint32_t(salt), uint32_t(q) * 2 + wrecked);
            Round* best = nullptr;
            double when = 0;
            float low = 2;
            for (Volley& v : volleys) for (uint32_t s = v.first[size_t(by)]; s < v.first[size_t(by) + 1]; ++s) {
                Round& r = v.shots[s];
                const double lands = v.from + double(r.s.at) + double(r.s.flight) - from_;
                if (r.s.kill || r.s.smoke || r.s.mark || !heavy(r.s) || lands < 0.06 * double(secs_) || lands > 0.94 * double(secs_)) continue;
                if (const float rank = r.s.chance + (r.s.armour ? 0.0f : 1.0f); rank < low) low = rank, best = &r, when = lands;
            }
            if (!best) {
                Volley& v = volleys.back();
                sound::Shot s{};
                const sim::Company& o = now.companies[size_t(by)];
                const sim::CompanyType& ty = sim::types[o.type];
                bool found = false;
                auto fits = [&](int w) { return w >= 0 && (weapon >= 0 ? w == weapon : sim::weapons[w].pierce100 > 9); };
                for (int g = 0; g < sim::kGroups && !found; ++g) if (fits(ty.group[g].weapon)) s.arm = sound::armOf(sim::weapons[ty.group[g].weapon], tracks[size_t(by)].cast->country, nullptr), s.group = int8_t(g), found = true;
                for (int g = 0; g < sim::kKinds && !found; ++g) if (ty.vehicles[g].vehicle >= 0) {
                    const sim::Vehicle& m = sim::vehicles[ty.vehicles[g].vehicle];
                    for (const int w : {m.gun, m.weapon}) if (!found && fits(w)) s.arm = sound::armOf(sim::weapons[w], tracks[size_t(by)].cast->country, m.name), s.group = int8_t(g), s.vehicle = true, found = true;
                }
                if (!found) continue;
                s.x = float(o.x) / 10, s.y = float(o.y) / 10, s.tx = tracks[i].s[2].mx, s.ty = tracks[i].s[2].my;
                s.flight = physics::flightOf(s.arm, std::hypot(s.tx - s.x, s.ty - s.y)).seconds, s.rounds = 1, s.company = int16_t(by), s.gun = uint8_t(luck % 64), s.chance = 0.02f * chance(luck);
                // It lands in the beat, but may have been fired before it: then nobody saw it go.
                when = double(secs_) * (0.1 + 0.8 * double(chance(hashOf(luck, 1)))), s.at = float(when) - s.flight;
                if (s.at < 0 && s.flight < 0.8f * secs_) when += double(-s.at), s.at = 0, when = std::min(when, 0.94 * double(secs_));
                const uint32_t at = v.first[size_t(by) + 1];
                v.shots.insert(v.shots.begin() + long(at), Round{s});
                for (size_t j = size_t(by) + 1; j < v.first.size(); ++j) ++v.first[j];
                for (Verdict& o_ : verdicts_) if (o_.volley == volleys.size() - 1 && o_.shot >= at) ++o_.shot;
                best = &v.shots[at];
            }
            best->s.kill = best->s.armour = true;
            for (size_t v = 0; v < volleys.size(); ++v) if (auto& s = volleys[v].shots; best >= s.data() && best < s.data() + s.size())
                verdicts_.push_back({int(i), k, wrecked, float(when / double(secs_)), v, uint32_t(best - s.data())});
        }
    }
}

// The next vehicle of this kind that is hit: when, and by which shot; that is aimed at it from now on. f stays as it is if nobody shot it.
Round* Field::sentence(int company, int kind, bool wrecked, float& f) {
    for (Verdict& v : verdicts_) if (v.target == company && v.kind == kind && v.wrecked == wrecked) {
        f = v.f, v.target = -1;
        return &volleys[v.volley].shots[v.shot];
    }
    return nullptr;
}
}  // namespace units
