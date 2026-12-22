// Any sector of the theatre as a company battle on the real ground, and its result carried back. Nothing here runs a
// clock: whoever steps the battle decides when, how far and how many at a time.
//
//   Clash k = clashes(war, nation)[0];                 // where divisions fight now, or will in the next hours
//   Field f = raise(world, chart, layout, war, k, error);     // opens the sector, builds the battle, starting at the theatre's hour
//   ... f.battle->step() as often as wanted, for hours or days ...
//   war.close(settle(war, f, *f.battle));              // losses, spirit, supply and places go back to the divisions
#pragma once
#include "campaign.hpp"
#include "scenario/field.hpp"
#include <map>

namespace deploy { class Chart; }
namespace battlefield {

struct Clash {
    int cell = -1;                                  // the square attacked
    std::vector<int> attackers, defenders;          // campaign units. The defenders are the truth: show a player sightings() instead
    int hours = 0;                                  // until it can begin; 0: it is going on
};
std::vector<Clash> clashes(const campaign::Campaign& c, uint8_t nation);        // those this nation takes part in, the greatest first

struct Row { std::string type, company, role; int count = 0; };                 // data/oob/company_layout.tsv
// company_types.tsv, and behind them the staffs, columns and hospitals of support_units.tsv, cut into companies: those have a `service`.
struct Kind { std::string name, branch, weapons, vehicles; int men = 0; uint8_t nation = 0; bool inGame = false; std::string service; int horses = 0; int type = -1; int march = 0, lorries = 0; };        // march: metres a minute; lorries: those that carry it and pull its guns, 0 on foot and with horses. type: sim::types, if the battle knows it
struct Support { std::string type; int kind = 0, count = 0; };                 // of a division type, by structure.tsv: an index into Layout::kinds
// Where a part of a division really stood on 1 September 1939 at 04:45: positions.tsv. Regiment and battalion count as company_layout.tsv does; 0: not said.
struct Part { std::string unit, job; int regiment = 0, battalion = 0; double x = 0, y = 0, faceX = 1, faceY = 0, width = 3000; bool line = false, works = false; int cell = -1; };       // map metres; line: holds or attacks, else it waits; works: mans its stretch of the fortified line; cell: where the war has the division then
// Where a battalion, or a division's guns or engineers, live in peace: the garrison town of its regiment (positions_1936-01-01.tsv), or its division's. `place`: the how manieth barracks of that town.
struct Piece { std::string model; double forward = 0, left = 0, turn = 0; };       // of a plan of data/map/barracks.tsv: metres from the middle of its square, the gate ahead; radians
struct Quarter { std::string job; int number = 0; double x = 0, y = 0; int place = 0; };        // job as in Part; number: of its kind in the division; map metres
// The fortified line a garrison holds, from one end to the other, in steps of half a kilometre, and its great works with guns. A frontier guard or a
// fortress sector keeps thirty kilometres and more, though the war has it on one square.
// When something was built, by data/map/forts.tsv: day of the calendar it was begun and finished; what stands in between is drawn by lot, each work's own (map::things.cpp has the same).
struct Built { int from = -(1 << 28), to = -(1 << 28); float lot = 0; bool by(int day) const { return day >= to || (day >= from && lot < float(day - from + 1) / float(std::max(1, to - from))); } };
struct Works { struct At { double x, y, faceX, faceY; int stands = 0; Built when = {}; };       // stands: sim::Company::works, 0 for a place without concrete
    int cell = -1; std::vector<At> line, great; };
struct Layout { std::map<std::string, Works> works;
    std::map<uint8_t, std::shared_ptr<std::vector<Works::At>>> concrete;        // [nation]: every single work of its lines, for whoever holds the front there
    struct Ring { double x, y, reach; int stands, posts; Built when = {}; std::vector<Works::At> all; };      // works round a place: old forts whose casemates still stand something, or a few new ones; posts: for a company; all: each of them
    std::map<uint8_t, std::shared_ptr<std::vector<Ring>>> rings;                 // [nation]
    std::map<std::string, std::vector<Quarter>> quarters;       // [division], for every one there is at the start, and for those whose barracks stand empty; for all: quartersOf()
    std::map<std::pair<int, int>, int> yards;                   // [town, to three kilometres]: how many barracks those have there
    std::map<std::string, std::vector<Piece>> plans;            // foot, horse, motor, range, ammunition
    struct Look { std::string old, fresh, tent, hangar; int share = 0; };        // by country, * for all others: data/map/garrisons.tsv
    std::map<std::string, Look> looks;
    const Look& look(const std::string& country) const { static const Look none; auto it = looks.find(country); if (it == looks.end()) it = looks.find("*"); return it == looks.end() ? none : it->second; }
    struct Rest { int from = -(1 << 28), until = 1 << 28; bool sixth = false; std::vector<int> days; int camp = 0, home = 0, turn = 0; };        // when garrisons do not work, and when they are in camp: data/oob/days_off.tsv; days: month * 100 + day
    std::map<std::string, std::vector<Rest>> rests;             // by country, * for all others
    enum Day { Work, Short, Off };                              // Short: only till noon
    static Day dayOff(const std::vector<Rest>& r, int day);     // of the calendar
    static bool inCamp(const std::vector<Rest>& r, const Quarter& q, int day);      // under canvas outside the town: battalions of foot only
    const std::vector<Rest>& restsOf(const std::string& country) const { static const std::vector<Rest> none; auto it = rests.find(country); if (it == rests.end()) it = rests.find("*"); return it == rests.end() ? none : it->second; }
    std::vector<Row> rows; std::vector<Kind> kinds; std::vector<Support> services; std::vector<Part> parts;
    // For finding things: rows of a division type; a kind by its name; the kinds the battle knows.
    std::map<std::string, std::vector<int>> rowsOf;
    std::map<std::string, int> kindOf;
    std::vector<int> known;
};
// Where a division lives in peace, also one that was raised or called up later: in its town, in the next yards that are free. The same whenever one asks.
std::vector<Quarter> quartersOf(const Layout& l, const campaign::Campaign& c, int unit);
bool readLayout(const std::string& oob, const campaign::Campaign& c, Layout& out, std::string& error);

struct Share {                                      // how a division is represented in the battle
    int unit = -1;                                  // of the campaign
    int troop = -1;                                 // or these: corps troops lent to that division, in companies of their own
    std::vector<int> companies;                     // of the battle
    std::vector<int16_t> numbers;                   // of each in its division: deploy::Roll::companies. Empty in a battle made by hand
    int hq = -1;                                    // of the battle: the division's staff
    int men = 0, tanks = 0, guns = 0;               // in those companies at the start; the rest of the division is behind the line
    int shells = 0;                                 // with their columns then, as Company::reserve counts them
};
struct Tie {                                        // all it takes to settle, saved beside the battle
    int sector = 0, hour = 0, start = 0;            // Sector::id; the theatre's hour and the battle's tick when it was opened
    std::string scene;                              // names the ground: "sector:51.0123:18.9050:3", or "mokra"
    double x = 0, y = 0;                            // map metres of the ground's south-west corner
    std::vector<Share> shares;
    std::vector<campaign::Force> forces;            // as they were when the sector was opened
    std::vector<uint8_t> save() const;
    bool load(const std::vector<uint8_t>& bytes);
};
struct Field { Tie tie; scenario::Scene scene; std::unique_ptr<sim::Battle> battle; std::vector<std::string> notes; };

// Null battle and an error when it cannot be done. `c` is changed only when it can: its divisions are Away from then on.
Field raise(map::World& world, deploy::Chart& chart, const Layout& layout, campaign::Campaign& c, const Clash& k, std::string& error, int minute = -1);       // minute: of the clock, if the hour has begun already
// The hand-made battle of Mokra as a sector of the war: 4th Panzer Division and the Volhynian brigade.
Tie joinMokra(campaign::Campaign& c, const sim::Battle& b, const scenario::Scene& scene);
// The ground of a scene, for a battle loaded from a file. False if the name says nothing to this program.
bool ground(map::World& world, const std::string& scene, sim::Battle& b, scenario::Scene& at, int day, deploy::Chart* chart = nullptr);       // chart: quicker, and the same
// The works on a piece of ground, map metres, as the war has left them: for a battle there. By whoever holds the land.
std::vector<sim::Bunker> works(const Layout& l, const campaign::Campaign& c, double x, double y, double wide, double high);
sim::Bunker bunker(const Works::At& a, const campaign::Campaign& c, double x, double y, sim::Side side);      // one of them, on ground that begins at (x, y)
// At any time, also in the middle. The divisions' men behind the line are counted in.
campaign::Outcome settle(const campaign::Campaign& c, const Tie& t, const sim::Battle& b);

}  // namespace battlefield
