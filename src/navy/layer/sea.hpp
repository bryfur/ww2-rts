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
Crossing crossing(const Game& g, const std::vector<int>& units, int cell);        // as many as he likes, a dozen in some eight milliseconds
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

// ---- Fleets, and what the war at sea is about: fleets.cpp ---------------------------------------------------------
struct FleetRow {
    int id = -1;                                                // navy::Navy::fleets
    std::string name, admiral, base, doing;                     // doing: "Guards convoys in the Western Approaches", or what most of it is about while its staff leads it
    bool held = false, ordered = false, distant = false;        // distant: all of it beyond the map
    int fit = 0, all = 0, squadrons = 0, sea = 0;               // ships; sea: squadrons at sea
    double strong = 0;
    navy::Kind kind = navy::Kind::Destroyer;                    // of its greatest ship
    std::string first;                                          // that ship's name
    double x = 0, y = 0;                                        // the middle of it
};
std::vector<FleetRow> fleetRows(const Game& g);                 // the player's, the strongest first, those beyond the map last
std::string fleetSentence(const navy::Standing& o);             // "Guard convoys in the Western Approaches, whatever it costs."
std::vector<std::string> fleetAccount(const Game& g, int fleet);                   // what came of its order: one to three lines
std::vector<std::string> fleetNews(const Game& g, int fleet, int most);            // what its ships did last, the newest first, with hour
std::string fleetMeans(const Game& g, const navy::Standing& o, const navy::Navy::Estimate& e, bool& bad);        // before it is signed
struct FleetIdea { int fleet = -1; navy::Standing order; std::string why, what; };               // one thing worth doing: why, and what it proposes
std::vector<FleetIdea> fleetIdeas(const Game& g);
std::string freshName(const Game& g);                           // for a fleet he raises

struct SeaLane { int route = -1; std::string name, cargo, why; int64_t tons = 0, arrives = 0; int share = 1000, ships = 0; bool ours = false, theirs = false; };      // tonnes a month; share of 1000 that arrives; why the rest does not. ours: of our own country
std::vector<SeaLane> seaLanes(const Game& g);
struct SeaGood { std::string name; double weeks = 0; int share = 1000; int64_t comes = 0; bool vital = true; };     // weeks its store lasts if nothing more came by sea; tonnes a month that come; vital: what a country lives by: oil, bread, ore, rubber
struct SeaMonth { int month = 0; int64_t sunk = 0, built = 0, theirs = 0, yards = 0; int ships = 0, seamen = 0, prey = 0; };           // tons of ours sunk and launched; of the enemy's sunk by our side, and launched by him
struct SeaBooks {
    int64_t plan = 0, comes = 0;                                // tonnes a month for our country, as in peace and now
    int64_t buys = 0, gets = 0;                                 // what our country buys and has brought by ship, a month, kilograms, and what of it arrives, where its books are kept: Campaign::cargo
    std::vector<SeaLane> lanes;                                 // ours, the greatest first
    std::vector<SeaGood> goods;                                 // what runs short first comes first
    std::vector<SeaMonth> months;                               // those of this war, the last is this one
};
SeaBooks seaBooks(const Game& g);
struct ShipLost { std::string name, kind, fate; int hour = 0, aboard = 0, dead = 0; bool ours = false; };
std::vector<ShipLost> shipsLost(const Game& g);                 // warships of ours, our friends and our enemies, the last first
// A fight at sea that is going on or has just ended, as far as it has come at this minute.
struct SeaFight {
    bool on = false, ours = false, over = false;
    int from = 0, until = 0;                                    // seconds of the hour
    double x = 0, y = 0;
    std::string place, name;
    struct Side { std::string who, ships; double strong = 0; int fit = 0; };
    Side mine, his;
    std::vector<std::string> told;                              // blow by blow, by the minute, the newest last
    std::vector<int> squadrons;                                 // of our own country
    int ask = -1;                                               // the second at which it hangs in the balance; -1: not
    std::string balance;                                        // why he is asked
    bool turns = false;                                         // what the captains do by themselves: they break off
};
std::vector<SeaFight> seaFights(const Game& g);                 // of the hour laid out, those of our own country first
}  // namespace app
