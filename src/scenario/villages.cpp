// The villages of the battlefield. The map itself knows only the larger places.
#include "mokra.hpp"
#include <cmath>

namespace scenario {
namespace {
// GeoNames, geonames.org, CC BY 4.0, December 2026. Mokra First, Second and Third are the three hamlets of the accounts.
const struct { const char* name; double lat, lon; } kVillages[] = {
    {"Mokra", 50.96874, 18.91775}, {"Mokra I", 50.97507, 18.91025}, {"Mokra II", 50.96278, 18.90818}, {"Mokra III", 50.95629, 18.91072},
    {"Wilkowiecko", 50.95172, 18.86567}, {"Popowice", 50.9589, 18.87805}, {"Rębielice Królewskie", 50.99503, 18.85718},
    {"Rębielice Szlacheckie", 51.02109, 18.85433}, {"Kołaczkowice", 50.95397, 18.96026}, {"Izbiska", 50.98914, 18.95431},
    {"Wapiennik", 50.97016, 18.95794}, {"Zawady", 51.0232, 18.91949}, {"Kamieńszczyzna", 50.99703, 18.90313}, {"Walenczów", 50.92818, 18.86387},
    {"Zagórze", 50.91676, 18.93311}, {"Iwanowice Duże", 50.9748, 18.79847}, {"Iwanowice Małe", 50.95081, 18.78835}, {"Danków", 51.00063, 18.80561},
    {"Troniny", 51.01035, 18.828}, {"Szyszków", 51.02683, 18.87394}, {"Zbory", 51.03595, 18.90461}, {"Dębnik", 50.96393, 19.00664},
    {"Smugi", 50.91179, 18.97566}, {"Rybno", 50.89361, 18.88318}, {"Złochowice", 50.91522, 18.81776}, {"Borowa", 51.00746, 19.01513},
};
}
void villages(map::World& world) {
    const size_t known = world.places.size();
    for (auto& v : kVillages) {
        double x, y;
        map::project(v.lon, v.lat, x, y);
        bool have = false;
        for (size_t i = 0; i < known && !have; ++i) have = world.places[i].name == v.name && std::hypot(double(world.places[i].x) - x, double(world.places[i].y) - y) < 2500;
        if (have) continue;
        map::Place p{};
        p.x = float(x), p.y = float(y), p.rank = 13, p.name = v.name;
        world.places.push_back(p);                              // least important, so at the end
    }
}
}  // namespace scenario
