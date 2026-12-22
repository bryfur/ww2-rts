// What an interface may show of the sea, and the orders it may give there. Everything is what the player's own side knows. Asking changes nothing.
#pragma once
#include "app/game.hpp"
#include "navy/navy.hpp"

namespace app {
struct SeaPaper {                                               // of one squadron
    std::string title, sub;                                     // "Destroyer Flotilla 1"; "Germany: 4 destroyers"
    std::string doing, why, next;                               // "On patrol off Hel."; "As the command had planned."; an order on its way, or empty
    std::string last;                                           // what came of it: the last thing that happened to it, with hour and place
    struct Line { std::string name, kind, state; float hull = 1, guns = 1, engine = 1, fuel = 1, shells = 1; };
    std::vector<Line> ships;
    bool ours = false, held = false, friendly = false;
    int seen = 0;                                               // hours since it was reported, if it is an enemy's
};
struct SeaOrder {
    navy::Task task;
    std::string text;                                           // "Patrol off Hel"
    bool ok = false;
    std::string no;                                             // why not
    int arrives = 0, hours = 0;                                 // until it has the order; under way after that
    std::vector<std::pair<double, double>> way;                 // map metres
};
struct SeaRow { int depth = 0; std::string name, commander; int ready = 0, all = 0; bool held = false; int key = -1; };       // key: a squadron, or -1: a heading

SeaPaper seaPaper(const Game& g, int squadron);
std::vector<SeaOrder> seaOrders(const Game& g, int squadron, double x, double y);              // what a click there may mean, the likeliest first
bool giveSea(Game& g, int squadron, const SeaOrder& o);
void releaseSea(Game& g, int squadron);
std::vector<SeaRow> seaRows(const Game& g);                     // the player's own navy, by station
}  // namespace app
