// The holes, pits and trenches of companies near the point looked at, cut into the ground itself (physics::Earth). What a company has
// dug stays when it goes, as long as somebody looks.
#pragma once
#include "figures.hpp"
#include <map>

namespace units {
class Digger {
public:
    void begin(app::View& v);
    void draw(app::View& v, Field& field, const Moment& m, Track& t, uint64_t key);         // of one company; key: its own, the same as long as it is in this stand
    void wire(app::View& v, const Moment& m, Track& t, Figures& f);     // that before its front
    void end(app::View& v);                                     // takes away what is out of reach
    // Is the ground itself cut there, finely enough to stand in? Else the models with their dark floors have to do.
    static bool fine(const app::View& v, double x, double y);
    int count = 0;                                              // holes given to the ground
private:
    struct Site { std::vector<physics::Dig> digs; double x = 0, y = 0; int seen = 0, cached = -2; uint32_t turn = 0; bool left = false; };
    std::map<uint64_t, Site> sites_;
    int frame_ = 0;
    uint64_t serial_ = 0;
};
}  // namespace units
