// What each division did hour by hour, as far back as it still matters to where its companies are. deploy.cpp reads it.
#include "campaign.hpp"
#include <algorithm>

namespace campaign {
namespace {
constexpr int kSettled = 12;                                    // hours after which everybody is where he belongs: deploy.cpp sees to that in ten
constexpr int kWheel = 4;                                       // and before a line turns to face somebody else. Invented, both
}

void Campaign::record() {
    const Ground& g = *ground;
    std::vector<int> here;
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        const Post* last = u.been.empty() ? nullptr : &u.been.back();
        Post p;
        p.hour = hour, p.cell = u.cell, p.facing = u.facing, p.gone = 0;
        if (u.gone_()) p.kind = Post::Gone;
        else if (u.state == State::Away) p.kind = Post::Battle;
        else if (u.train >= Rail::Loading) {
            p.kind = u.train == Rail::Loading ? Post::Loading : u.train == Rail::Riding ? Post::Riding : Post::Unloading;
            p.gone = p.kind == Post::Riding ? 0 : last && last->kind == p.kind ? last->gone : u.wait;                // hours it takes, from when it began
        } else if (u.next >= 0) p.kind = Post::March, p.next = u.next, p.gone = u.gone;
        else if (u.assault < 0 && !u.path.empty() && g.apart(u.path.back(), u.cell) == 1) p.kind = Post::March, p.next = u.path.back();       // through this square and on
        else if (u.assault >= 0) p.kind = Post::Assault, p.facing = int8_t(g.direction(u.cell, u.assault));
        else {
            // In line where an enemy may come: next to him, or on the border he is about to cross.
            bool line = u.front > 0 || hostileNear(u.cell, u.nation) > 0;
            if (u.state != State::Mobilising) for (int d = 0; d < 8 && !line; ++d) if (int c = g.step(u.cell, d); c >= 0 && g.land[size_t(c)] && against(u.nation, owner[size_t(c)])) {
                line = true;
                if (!hostileNear(u.cell, u.nation)) p.facing = int8_t(d);
            }
            // Whoever is to attack stays as close up between two attacks as he was.
            if (!line && u.home && u.state == State::Mobilising && !u.tents) p.kind = Post::Garrison, p.facing = 0;
            if (line) p.kind = u.mission == Mission::Attack && hostileNear(u.cell, u.nation) > 0 ? Post::Assault : Post::Line;
        }
        // In a pocket, or with the enemy past it, there is no rear: its services cannot lie where the enemy is.
        if (p.kind == Post::Line || p.kind == Post::Assault) {
            const int back = g.step(u.cell, (p.facing + 4) & 7);
            p.shut = back < 0 || !g.land[size_t(back)] || !friends(u.nation, owner[size_t(back)]) || hostileNear(back, u.nation) > 1;
            if (last && last->cell == u.cell && last->shut && hour - last->hour < kWheel) p.shut = 1;
        }
        // Who stands on the same square: everybody keeps his part of it, whoever comes takes a free one.
        if (p.kind != Post::March && p.kind != Post::Garrison && u.inField() && u.state != State::Away) {
            here = at(u.cell);
            std::erase_if(here, [&](int j) { return units[size_t(j)].next >= 0 || !friends(u.nation, units[size_t(j)].nation); });
            uint32_t taken = 0;
            for (int j : here) if (size_t(j) != i) if (const Unit& o = units[size_t(j)]; !o.been.empty() && o.been.back().cell == u.cell && o.been.back().kind != Post::March && o.been.back().kind != Post::Garrison) taken |= 1u << std::min<int>(31, o.been.back().slot);
            const bool stays = last && last->cell == u.cell && last->kind != Post::March && last->kind != Post::Riding && last->kind != Post::Garrison;
            int slot = stays && !(taken >> last->slot & 1) ? last->slot : 0;
            while (slot < 31 && (taken >> slot & 1)) ++slot;
            uint32_t all = taken | 1u << slot;
            int most = 0;
            for (int k = 0; k < 32; ++k) if (all >> k & 1) most = k + 1;
            p.slot = uint8_t(slot), p.slots = uint8_t(most);
            if (stays && last->kind == p.kind && u.assault < 0 && p.facing != last->facing && (p.kind == Post::Rest || hour - last->hour < kWheel)) p.facing = last->facing;
        }
        if (last && last->hour == hour && !last->same(p)) u.been.back() = p;        // the first morning is looked at twice, for who shares what with whom
        else if (!last || !last->same(p)) u.been.push_back(p);
        // What nobody will ask for again. On a long march five squares behind it are enough: no column is longer.
        size_t keep = u.been.size() - 1;
        auto settles = [](const Post& q) { return q.kind != Post::March && q.kind != Post::Loading && q.kind != Post::Riding && q.kind != Post::Unloading; };
        const bool rides = u.train >= Rail::Loading;            // then everything since it began to load: its other trains are still on the way
        if (hour - u.been.back().hour < kSettled || !settles(u.been.back())) {
            int cells = 0;
            while (keep > 0) {
                const Post &b = u.been[keep], &a = u.been[keep - 1];
                if (b.hour - a.hour >= kSettled && settles(a)) { --keep; break; }
                if (a.kind == Post::Battle || (a.kind == Post::Riding && !rides) || a.kind == Post::Gone) { --keep; break; }
                if (rides && b.kind == Post::Loading && u.train != Rail::Loading) break;
                cells += a.cell != b.cell;
                if (cells > 5 && b.kind == Post::March && hour - b.hour >= 2 * kSettled) break;
                --keep;
            }
        }
        if (keep) u.been.erase(u.been.begin(), u.been.begin() + long(keep));
        if (!u.stood.empty() && u.state != State::Away && !(u.been.front().kind == Post::Battle && u.been.size() > 1)) u.stood.clear();
    }
}
}  // namespace campaign
