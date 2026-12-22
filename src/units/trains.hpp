// Trains with troops: an engine and its wagons along the line the war has given them (Game::transports).
#pragma once
#include "fire.hpp"
#include <map>

namespace units {

// A line on the map with its length worked out.
struct Line_ {
    std::shared_ptr<const std::vector<std::pair<double, double>>> of;
    std::vector<double> at;                                     // metres, at every point
    int used = 0;
};
class Trains {
public:
    // What a train is made of, front to back: the names are those of data/units/looks.tsv, `like` stands in for them.
    struct Wagon { const char* name; Model like; float length; bool open; };
    static std::vector<Wagon> made(const app::Transport& t);
    static constexpr float kEngine = 21, kBoxcar = 9.5f, kFlat = 9.0f, kSmoke = 1.9f;       // lengths over buffers, unless the model from Blender says another; from the buffers to the chimney
    // The deck of a flat wagon: of a short one, and of the long one of the German standard type, which carries two vehicles.
    static constexpr float kLong = 11, kDeck = 1.03f, kLongDeck = 1.37f;
    void draw(app::View& v, const app::Game& g, const Moment& m, Figures& f, Fire& smoke);
    int count = 0;
private:
    std::map<const void*, Line_> lines_;
};
// Where a line is after so many metres; beyond its ends it goes straight on.
void onLine(const std::vector<std::pair<double, double>>& p, const std::vector<double>& at, double s, double& x, double& y);
}  // namespace units
