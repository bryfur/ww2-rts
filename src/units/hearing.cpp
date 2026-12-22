// Tells src/sound who is about near the camera: every company of a stage where it is drawn, what it consists of, and how
// much of that the player knows, by the same measures as the pictures.
#include "figures.hpp"
#include "physics/flight.hpp"
#include "sound/troop.hpp"

namespace units {
void troops(const Stage& s, sim::Side player, std::vector<sound::Troop>& out) {
    using sound::Troop;
    static_assert(int(Travel::Foot) == Troop::Foot && int(Travel::Horse) == Troop::Horse && int(Travel::Truck) == Troop::Truck && int(Travel::Cycle) == Troop::Cycle && int(Travel::Bicycle) == Troop::Bicycle && int(Travel::Own) == Troop::Own && int(Travel::Rail) == Troop::Rail);
    out.assign(s.field.tracks.size(), {});
    for (size_t i = 0; i < out.size() && i < s.now->companies.size() && i < s.drawn.size(); ++i) {
        const Track& t = s.field.tracks[i];
        const sim::Company &c = s.now->companies[i], &o = s.before->companies[i];
        Troop& a = out[i];
        a.id = int64_t(s.key) << 20 | int64_t(i), a.ours = c.side == player, a.known = known(s, player, int(i));
        if (c.gone() || !t.cast) continue;
        const Stance& now = t.s[2];
        a.x = float(s.drawn[i].x - s.ox), a.y = float(s.drawn[i].y - s.oy), a.dirX = std::cos(now.dir), a.dirY = std::sin(now.dir);
        a.way = Troop::Way(t.cast->travel), a.pace = now.moving ? now.step : 0, a.firing = c.fired && s.fought, a.running = c.fired || now.moving || o.moving, a.men = c.men;
        // In quarters nobody need be where the war has them: heard, and looked for by scripts, where one of them is.
        if (const size_t n = t.bodies.size(); now.form == Rest && !now.moving && n == t.cast->items.size() && (t.held || t.cached == t.shown))
            for (size_t k = n / 2; k < n; ++k) if (man(t.cast->items[k].model) && !t.bodies[k].hide1 && !t.left(k, s.f)) { a.x = t.bodies[k].x1, a.y = t.bodies[k].y1; break; }
        if (now.form == Column) a.length = t.cast->column;
        else if (a.pace > 5 && a.way != Troop::Own && a.way != Troop::Rail) a.way = Troop::Foot;       // deployed: horses and lorries are left behind
        if (std::hypot(s.drawn[i].x - s.m.ex, s.drawn[i].y - s.m.ey) > 4500 || a.way == Troop::Rail) continue;
        for (size_t k = 0; k < t.cast->items.size(); ++k) {
            const Item& it = t.cast->items[k];
            if ((it.role != Item::Fighting && it.role != Item::Transport) || t.left(k, s.f)) continue;
            const Model m = it.model;
            if (m == PolishCart || m == Limber || m == Wagon || m == Kitchen) ++a.carts;
            else if (it.role != Item::Fighting) continue;
            else if (m == Car222 || m == Wz34 || m == Ba10) ++a.cars;
            else if (m == Pz1 || m == PzCommand || m == Tks || m == Tk3 || m == T37) ++a.light;
            else if (m >= Pz1 && m <= T37Turret) ++a.heavy;
        }
    }
}

// Vehicles that were lost: heard to go in the second they are seen to go, and burning where they lie. As in Figures, one burnt
// tank in four throws its turret.
void wrecks(const Stage& s, sim::Side player, std::vector<sound::Break>& breaks, std::vector<sound::Fire>& fires) {
    using sound::Break;
    std::erase_if(breaks, [](const Break& b) { return b.kind == Break::Burnt || b.kind == Break::Knocked || b.kind == Break::Turret; });
    fires.clear();
    const double now = s.minutes();
    int old = 0;
    for (auto f = s.field.fallen.rbegin(); f != s.field.fallen.rend() && old < 600; ++f) {
        const double age = now - f->born;                       // minutes; they are in the list some seconds before their time
        if (age > 45) { ++old; continue; }
        if ((f->kind != Fallen::Burnt && f->kind != Fallen::Broken) || !s.field.shows(*f, player)) continue;
        const double at = f->born * 60;
        if (age < 1.5) {
            breaks.push_back({f->kind == Fallen::Burnt ? Break::Burnt : Break::Knocked, at, f->x, f->y, 6});
            if (f->kind == Fallen::Burnt && f->hash % 4 == 0) {
                float t = 0.8f;                                 // it turns as long as it is in the air
                while (t < 3 && physics::tossOf(f->hash, t, 1.4f).yaw != physics::tossOf(f->hash, t + 0.02f, 1.4f).yaw) t += 0.02f;
                const physics::Toss o = physics::tossOf(f->hash, t, 1.4f);
                breaks.push_back({Break::Turret, at + (0.15 + double(t)) * (s.m.reel ? s.m.reel->stretch(at) : 1.0), f->x + o.x, f->y + o.y, 3});
            }
        }
        const float lasts = 18 + float(f->hash % 23);
        if (f->kind == Fallen::Burnt && age > 0 && age < double(lasts) && std::hypot(s.ox + double(f->x) - s.m.ex, s.oy + double(f->y) - s.m.ey) < 2500)
            fires.push_back({uint64_t(f->hash) << 8 | 1, s.ox + double(f->x), s.oy + double(f->y), 5, std::clamp(float(lasts - float(age)) / 8, 0.15f, 1.0f)});
    }
}
}  // namespace units
