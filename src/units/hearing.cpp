// Tells src/sound who is about near the camera: every company of a stage where it is drawn, what it consists of, and how
// much of that the player knows, by the same measures as the pictures.
#include "figures.hpp"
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
}  // namespace units
