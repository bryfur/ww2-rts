// A small invented land for tests that need a war and no map.
#pragma once
#include "campaign.hpp"

namespace campaign::invented {
// 90 by 50 squares: country 1 in the west, 2 in the east, neutral 3 along the north. A railway runs through the middle.
// `day` of the calendar: when its war begins. Nothing but dates may hang on that.
inline Campaign land(int day = 0) {
    auto g = std::make_shared<Ground>();
    g->w = 90, g->h = 50;
    const size_t n = 90 * 50;
    g->land.assign(n, uint8_t(Land::Plain)), g->wood.assign(n, 0), g->river.assign(n, 0), g->great.assign(n, 0), g->rail.assign(n, 0), g->fort.assign(n, 0), g->road.assign(n, 100), g->pact.assign(n, 0), g->city.assign(n, -1), g->home.assign(n, 0);
    for (int c = 0; c < int(n); ++c) {
        int x = g->x(c), y = g->y(c);
        g->home[size_t(c)] = y >= 44 ? 3 : x < 45 ? 1 : 2;
        g->landCells.push_back(c);
        if (y == 25) g->rail[size_t(c)] = uint8_t((x < 89 ? 1 : 0) | (x > 0 ? 16 : 0));
    }
    auto city = [&](const char* name, int x, int y, int people, uint8_t country, bool capital) { int c = y * 90 + x; g->city[size_t(c)] = int16_t(g->cities.size()), g->cities.push_back({name, c, people, country, capital}); };
    city("Westburg", 10, 25, 900, 1, true), city("Weston", 25, 25, 120, 1, false), city("Westfield", 38, 25, 90, 1, false);
    city("Eastburg", 78, 25, 900, 2, true), city("Easton", 65, 25, 120, 2, false), city("Eastfield", 52, 25, 90, 2, false);
    Campaign c;
    c.ground = g;
    c.nations.assign(kNations, {});
    c.nations[1].name = "West", c.nations[2].name = "East", c.nations[3].name = "North";
    c.nations[1].skill = 20, c.nations[1].planHours = 6, c.nations[1].boldness = 115, c.nations[1].replace = 90;
    c.nations[2].planHours = 18, c.nations[2].boldness = 170;
    auto type = [&](const char* name, uint8_t nation, int men, int tanks, int guns, int at, int speed, bool motor, bool armour, Type::Kind k) { Type t; t.name = name, t.nation = nation, t.men = men, t.tanks = tanks, t.guns = guns, t.antiTank = at, t.speed = speed, t.motorised = motor, t.armoured = armour, t.kind = k, c.types.push_back(t); };
    type("panzer division", 1, 11800, 341, 24, 48, 120, true, true, Type::Panzer);
    type("infantry division", 1, 17700, 0, 48, 75, 28, false, false, Type::Infantry);
    type("infantry division", 2, 16500, 0, 48, 27, 30, false, false, Type::Infantry);
    type("cavalry brigade", 2, 7184, 21, 16, 18, 50, false, false, Type::Cavalry);
    c.stock.assign(g->cities.size(), 240);
    c.start = day * 24 + 4;
    Turn t;
    t.hour = day * 24, t.nation = 1, t.against = 2, t.what = Turn::Enter, t.text = "Invades East";
    c.timeline.push_back(t);
    return c;
}
inline int add(Campaign& c, int type, int x, int y, int dug, const char* name = "unit") {
    Unit u;
    const Type& t = c.types[size_t(type)];
    u.id = u.name = name, u.type = int16_t(type), u.nation = t.nation, u.cell = y * c.ground->w + x, u.men = u.start = t.men, u.tanks = int16_t(t.tanks), u.guns = int16_t(t.guns), u.dug = int16_t(dug), u.experience = 540;
    c.units.push_back(u);
    return int(c.units.size()) - 1;
}
}  // namespace campaign::invented
