// Cutting a battlefield out of the map: ground, railway banks, rivers. Shared by every scenario.
#pragma once
#include "mokra.hpp"

namespace scenario {
constexpr int at(int h, int m = 0) { return h * 60 + m; }

class Field {
public:
    Field(map::World& world, sim::Battle& battle, Scene& scene) : world_(world), b(battle), scene_(scene) {}
    // The ground around a point, at 32 m: so many map tiles of 8 km each way.
    void cut(double lat, double lon, int tilesEast, int tilesNorth);
    void place(double lat, double lon, int32_t& x, int32_t& y) const;           // to metres on the ground
    // Railways between two longitudes become banks that stop vehicles; also the line an armoured train runs on.
    bool railway(double west, double east);
    void crossing(double lat, double lon);                                      // a way through a bank, or a bridge
    // Units and plans
    int unit(const char* name, sim::Side side, double rallyLat, double rallyLon, int delay);
    int stand(int battalion, const char* type, const char* name, double lat, double lon, int experience, int dug);
    sim::Task task(int start, sim::Mission m, double lat, double lon, double fromLat, double fromLon, int width, int end) const;
    sim::Task task(int start, sim::Mission m, double lat, double lon, int width) const { return task(start, m, lat, lon, 0, 0, width, 0); }
    void plan(int battalion, std::initializer_list<sim::Task> l) { b.battalions[size_t(battalion)].plan = l; }
    void strike(sim::Side side, int tick, double lat, double lon, int aircraft);
    int headquarters(const char* name, sim::Side side, sim::Mission m, double goalLat, double goalLon, int start, int end, int delay, bool automatic);
    void guess(int hq, const char* type, double lat, double lon, int dug);
    void line(int hq, double lat0, double lon0, double lat1, double lon1);

private:
    map::World& world_;
    sim::Battle& b;
    Scene& scene_;
};
}  // namespace scenario
