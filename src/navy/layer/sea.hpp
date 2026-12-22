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
enum class SeaDoing : uint8_t { Harbour, AtSea, Fighting };     // the later, the more it matters
struct SeaRow {
    int depth = 0;
    std::string name, commander;
    int ready = 0, all = 0;
    bool held = false;
    int key = -1;                                               // a squadron, or -1: a heading
    std::string where;                                          // "Freetown", "off Hel"; empty where its heading says it
    SeaDoing doing = SeaDoing::Harbour;                         // of a heading: the greatest of its squadrons
};
struct SeaChoice { std::string text; double x = 0, y = 0; bool any = false; };      // what the squadron could be sent to do: at that place, or with `any` at every place of the kind
struct SeaConvoy { std::string name; double x = 0, y = 0; float heading = 0; int ships = 0, escorts = 0; int32_t code = 0; };      // "Methil to Southend"; code: navy::Task::squadron of an escort
struct SeaLoss { int month = 0; const char* cause = ""; int ships = 0; int64_t tons = 0; bool ours = false; };        // merchant ships: month as calendar::monthOf; ours: under our flag, else sunk by us

// Troops over the sea, where no way leads by land. title: "By sea to Le Havre"; words: ships, hours, what may be lost; no: why not, for the player.
struct Crossing { bool ok = false; std::string title, words, no; int lands = 0, go = 0, wait = 0, refused = 0; };       // lands: hours until the last of them is ashore; wait: for ships that come back
Crossing crossing(const Game& g, const std::vector<int>& units, int cell);        // as many as he likes, about a third of a millisecond each
Crossing giveCrossing(Game& g, const std::vector<int>& units, int cell);             // orders it
bool aboard(const Game& g, int unit, double& x, double& y);      // where its ships are, if it is on board
std::string crossingNow(const Game& g, int unit);               // of a division that is on its way by sea: "At sea to Le Havre, ashore in 12 hours."; else empty

SeaPaper seaPaper(const Game& g, int squadron);
std::vector<SeaOrder> seaOrders(const Game& g, int squadron, double x, double y);              // what a click there may mean, the likeliest first
bool giveSea(Game& g, int squadron, const SeaOrder& o);
void releaseSea(Game& g, int squadron);
std::vector<SeaRow> seaRows(const Game& g);                     // the player's own navy, by station: the strongest first, overseas last
std::vector<SeaChoice> seaChoices(const Game& g, int squadron);  // nearest first, the ones with `any` before all; a dozen at most. Once an hour is enough
std::vector<SeaConvoy> seaConvoys(const Game& g);               // of ours and our friends; an enemy's never
std::vector<SeaLoss> seaLosses(const Game& g);                  // by month and cause
}  // namespace app
