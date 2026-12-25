// What every part of the running game shares: the clock, the battle, what is selected, and the layers that draw and
// listen. Layers never talk to each other directly; they go through Game.
#pragma once
#include "keys.hpp"
#include "pace.hpp"
#include "render/models.hpp"
#include "paper.hpp"
#include "render/terrain.hpp"
#include "render/text.hpp"
#include "physics/heap.hpp"
#include "scenario/mokra.hpp"
#include "sim/sim.hpp"
#include "sound/break.hpp"
#include "sound/fire.hpp"
#include "sound/raid.hpp"
#include "sound/troop.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>

union SDL_Event;
namespace campaign { class Campaign; }
namespace savefile { struct File; }

namespace app {

struct View {                               // valid during one frame
    Gpu& gpu;
    Terrain& terrain;                       // terrain.frame holds the matrices, as shaders see them
    render::Models& models;                 // made in Blender; add() to it in Layer::update, it draws by itself
    Text& text;
    Camera& camera;
    map::World& world;
    float w, h, scale;                      // pixels; scale is 1 at 1080 lines
    double time;                            // real seconds since start
    float dt;
    Format colour, depth;                   // of the main pass, for making pipelines
    int samples;
    // Map metres to screen pixels. False if behind the camera. z is height above sea in metres, before exaggeration.
    bool project(double x, double y, double z, float& sx, float& sy) const;
    // Screen pixels to map metres, on the ground. False above the horizon.
    bool pick(float sx, float sy, double& x, double& y) const;
};

class Layer;

// A kind of company as history had it: a line of data/oob/company_types.tsv. The battle's rules know fewer kinds than the
// armies had, so a company fights as the nearest one they know (sim::Company::type) and is drawn as what it was.
struct Outfit { std::string name, weapons, vehicles; sim::Branch branch = sim::Branch::Rifle; int men = 0; uint8_t nation = 0; std::string service; };      // weapons "rifles:120,81 mm mortars:6"; vehicles likewise; nation by the map's ids; service: "staff", "supply", "medical" and so on, empty for those who fight

// Troops to be seen on the ground, company by company: a battle that is being fought, led by the player or not, or one division
// that is in no battle, where it lines up, rests or marches. All are drawn by the same code. Divisions in no battle are never
// stepped by the battle's rules: src/campaign/deploy.* moves them minute by minute as the theatre says.
struct Stand {
    static constexpr int kBattle = 1 << 24, kLife = 1 << 22;   // kLife: the traffic behind the front, src/campaign/layer/behind.*: nobody's division
    int key = -1;                                               // the war's division (Campaign::units), or kBattle + a battle's number. The same as long as it stands here
    std::shared_ptr<const sim::Battle> before, now;             // a minute apart. When the clock runs fast minutes are left out: then before->tick is not the tick last seen
    float between = 1;                                          // 0 = before, 1 = now. Its own: not every stand is at the same tick
    scenario::Scene scene;                                      // where its ground lies on the map. If this changes, it begins anew
    bool fought = false;                                        // by the battle's rules
    bool contact = false;                                       // not fought, but in touch with the enemy: the theatre decides it by the hour. To be labelled so
    std::string name;                                           // "Mokra", or the division
    // Each may be empty, else one entry for every company.
    // Who it is, whatever stand it is in: division * kIds + its number there; -1 unknown. When divisions come together in a battle, or
    // come out of one, their companies are in another stand under the same number, on the same spot of the map.
    static constexpr int kIds = 1024, kTroops = 1 << 20;       // troops of corps and armies: (kTroops + troop) * kIds + number
    std::vector<int32_t> ids;
    // What it is drawn as: an index into Game::outfits, or -1 for what its type in the battle says. With an outfit, `men` and `running`
    // count the outfit's men and vehicles, in its order; when fewer run than it should have, the others are not there.
    std::vector<int16_t> outfits;
    std::vector<uint8_t> nations;                               // whose uniform, by the map's ids. Empty: Germany's and Poland's, by side
};

// A train with troops, standing or under way: an engine and what it draws behind it along a line.
struct Transport {
    int key = -1;                                               // the division * 64 + the how manieth of its trains
    std::string name;                                           // the division
    std::shared_ptr<const std::vector<std::pair<double, double>>> line;        // map metres
    double before = 0, now = 0;                                 // metres along it: the engine's front, a minute apart
    float between = 1;
    uint8_t nation = 0;
    enum Load : uint8_t { Men, Horses, Lorries, Guns, Tanks } load = Men;      // covered wagons, or flat ones with their load
};

// A ship to be seen near the camera, in this frame. src/navy/layer/fleet.cpp fills Game::vessels out of Campaign::sea and draws them.
struct Vessel {
    int key = -1;                                               // navy::Navy::ships; -1: a merchant ship, one of many, which has neither past nor fate
    std::string name;
    int model = -1;                                             // in View::models; -1: the file of models has none for it
    float length = 100;                                         // metres
    uint8_t nation = 0;
    double x = 0, y = 0;                                        // map metres, her middle
    float heading = 0, speed = 0;                               // radians from east; metres a second
    float size = 1;                                             // drawn so much larger than life
    float sunk = 0, list = 0;                                   // 0 afloat, 1 on the bottom; how far she leans to port, radians
    float harm = 0;                                             // 0 whole, 1 a wreck
    float fire = 0;                                             // how much of her burns
    bool moored = false;
};

// Something that only stands there, or moves by itself without being anybody's company: a parked aircraft or one that takes off, tents, crates.
struct Thing {
    uint64_t id = 0;                                            // the same as long as it is the same thing
    double x = 0, y = 0;                                        // map metres
    float yaw = 0, z = 0, pitch = 0, roll = 0;                  // yaw from east to the left, radians; z: metres above the ground; nose up; left wing up. All three 0: on the slope of the ground
    std::string name;                                           // a model of the pack, or what data/units/looks.tsv calls it
    uint8_t nation = 0;                                         // by the map's ids
};

// A war that is to be opened: the one that begins with `start`, led as `country`, or the one in a file, which says itself which that is.
struct Opening { std::string start, country; const savefile::File* file = nullptr; };

class Game {
public:
    // The battle as far as it is known, and as it was a beat of ten seconds before that, or a whole minute when the clock runs
    // faster than a minute a second; draw positions between() them. An order is given to now(), so it is late by a beat at most.
    // Null when no battle is loaded.
    const sim::Battle* now() const { return now_.get(); }
    const sim::Battle* before() const { return before_.get(); }
    float between() const { return float(fraction_); }          // 0 = before(), 1 = now()
    double minutes() const;                                     // on the one calendar (src/calendar.hpp): since midnight, 1 January 1936
    int begins = 0;                                             // midnight of the war's first day, in those minutes; the campaign layer keeps it

    // Time. What the player sets is the pace; main.cpp works out the speed from it once a frame, by how close one looks.
    Pace pace;
    double speed = 1;                                           // what it comes to: game minutes per real second
    Reel reel;                                                  // seconds on screen, for whatever has an age or a beat there
    bool paused = true;
    int stopAt = 0;                                             // pause once this tick has been shown; 0 for never. onMinute may pause too
    void advance(double realSeconds);                           // called once a frame, before drawing
    // Brings the whole war to this second, a beat or a full minute after the last: the campaign layer sets it. False: its divisions
    // are still being placed for the hour, and the clock waits; the picture goes on. When `patient`, it does not come back before it is done.
    std::function<bool(int seconds)> runner;
    bool wakes = false;                                         // Asia's war is to be fought on its squares from the next hour on: the campaign layer does it, and sets this back
    std::function<void()> settle;                               // the fields being made are finished first: an order must not go to a battle that is about to be replaced
    bool companies = false;                                     // a new war is fought by companies everywhere (ww2 --companies); else by the theatre's rules, with one battle led in person
    bool patient = false;                                       // for scripts and pictures: no frame to be kept, and the same war every time
    int seconds() const { return seconds_; }                    // to where the war has been brought; what is shown lies in the beat or minute before it
    int tick() const { return seconds_ / 60; }
    // Called whenever before() and now() have moved on, with both; and once more when a minute has been completed. What lies
    // between them is only about to be shown: whoever tells the player of it tells what before() knows, which he has seen.
    std::vector<std::function<void(const sim::Battle&, const sim::Battle&)>> onBeat, onMinute;
    // While the clock runs on to the next event (Pace::run): after every step of it, in the order in which the layers were made, however many there are
    // between two pictures. Whoever may have a question for the player lays it on his desk here, and whoever sets `paused` stops it in that very hour.
    std::vector<std::function<void()>> onRun;

    // Orders from the player. A company sets off after delay() minutes and is then held: its headquarters leaves it alone
    // until release(). False if it cannot obey, or there is no way there.
    sim::Side player = sim::Side::Germany;                      // on which side of the battles his country and its friends stand: the first is Germany's, whoever he is
    bool order(int company, sim::Order o, double mapX, double mapY);
    // Bridges of the battle on the table: engineers go and lay charges, they are fired, the bridge is to stand. false: it cannot be done.
    enum class Demolition { Charge, Fire, Spare, Unspare };
    bool demolish(size_t bridge, Demolition what, int company = -1);
    void release(const std::vector<int>& companies);            // and their battalions, if all of one is among them
    int delay(int company) const;
    // A new plan for a battalion, which takes command of all its companies again. It arrives after planDelay() minutes.
    bool plan(int battalion, std::vector<sim::Task> p, std::vector<sim::Cue> cues = {});
    int planDelay(int battalion, const std::vector<sim::Task>& p) const;       // p: all its lines, those with a cue last
    // The guns' plan, whole: every fire of ours that is still to come or going on. Nothing new starts for kGunDelay minutes.
    std::vector<int> throwIn(int hq, int32_t x, int32_t y, const std::vector<int>& only);                                // everybody of this division who has not been in: sim::Battle::everybody()
    void guns(std::vector<sim::FireTask> fires);
    sim::Battle* orders();                                      // for what he says to a staff (src/sim/reserve.cpp): the battle as it can take an order now; null without one
    // The staff above the battalions. Off by default: its planning still makes the game stutter. With it on, before
    // startMokra(), it lays its options before the player (Headquarters::options), and adopt() takes one.
    bool staff = false;
    bool adopt(int headquarters, size_t option);
    static constexpr int kGunDelay = 10;                        // minutes to lay the guns on something new. Invented
    void toMap(const sim::Company& c, double& x, double& y) const { x = scene.x + c.x / 10.0, y = scene.y + c.y / 10.0; }

    // Buttons that do what a key does: main.cpp sends these as if they had been pressed, by their usual names (keys.hpp).
    std::vector<SDL_Keycode> press;
    bool supplyShown = false, landsShown = true, groundShown = false;                // what the map shows, as its layers last said
    std::vector<uint32_t> lands;                                // colours for the countries in place of their own, by id, 0xAABBGGRR; empty: their own
    std::vector<uint32_t> realms;                               // the same for all lands of the world, by map::Globe::realms; then the globe's sheet alone is drawn, from edge to edge, and no chart. Empty: their own
    std::vector<std::pair<uint16_t, uint16_t>> taken;           // Campaign::farTaken: land beyond the chart that another holds than on the first day
    std::vector<map::World::Square> heldFar;                    // squares of the second chart an army holds for another than their land has: World::hold
    std::vector<uint32_t> beyond;                               // colours for the lands beyond the chart alone, by map::Globe::realms: the chart keeps its own. Empty: their own
    int askedLand = 0;                                          // the page of this country is wanted: whoever draws the globe asks, the interface opens it and empties this
    int bordersOf = -1;                                         // the map shows whose land was whose on this day, and nothing of the war; -1: as it stands in the war
    // Send the camera somewhere; main.cpp glides there. A distance of 0 keeps the height.
    void lookAt(double mapX, double mapY, double dist = 0) { look.wanted = true, look.x = mapX, look.y = mapY, look.dist = dist, look.fly = 0; }
    struct Look { bool wanted = false; double x = 0, y = 0, dist = 0; int hands = 0, sent = 0; double fly = 0, yaw = 0, tilt = 0; bool home = false; } look;      // counted for whoever leads the map: how often the player has moved it by wheel, keys or drag, and how often a click or a key of his has sent it elsewhere
    // The same, but as one flight of so many seconds that begins and ends at rest, with the map upright at its end.
    void flyTo(double mapX, double mapY, double dist, double seconds) { lookAt(mapX, mapY, dist), look.fly = seconds, look.yaw = look.tilt = 0, look.home = false; }
    void flyHome(double seconds) { flyTo(stage.x, stage.y, stage.dist, seconds), look.yaw = stage.yaw, look.tilt = stage.tilt, look.home = true; }        // to the title
    // The title: a place seen low, from a camera that hardly moves, in the light of one hour whatever the clock says; no names of towns.
    struct Stage { bool on = false; double x = 0, y = 0, dist = 3000, yaw = 0, tilt = 0, hour = 6, wander = 900; float cloud = 0.1f, haze = 0.35f; struct { float much = 0, floor = 0, deep = 60; } mist; } stage;
    // For tests: the player's orders as they are given, and where things are on the screen by name ("unit:3./Pz_36").
    bool trace = false;
    bool hashes = false;                                        // print the war's hash at every full hour: tools/webgpu/same-page
    std::vector<std::string> log;
    void report(const std::string& line);
    std::string unsaid;                                         // such a sentence that does not hold any more: the interface takes it down if it is still up
    std::string word;                                           // of another layer to the player, a sentence: the interface shows it once and empties it
    struct Target { std::string name; float x, y; };
    std::vector<Target> targets, links;                         // links: those of other layers, which the interface hands on with its own
    std::vector<Target> said;                                   // every word on the papers of this picture, for scripts (`say`, `sit`)
    bool quit = false;                                          // the player wants to leave

    struct Keep { std::string file; float x0 = 0, y0 = 0, x1 = 0, y1 = 0; } keep;        // the interface wants this piece of the next picture kept as a file

    // Whole games: saves.cpp
    std::vector<Layer*> layers;                                 // all of them; main.cpp fills these two in
    map::World* world = nullptr;                                // Europe's
    // The charts that are open, side by side on one table of metres (map::kTable). [1], Asia's, is null until it has been read, and another object once the day has come from
    // which its rivers and railways are others: keep the pointer for as long as you read.
    std::shared_ptr<map::World> worlds[map::kCharts];
    std::shared_ptr<map::World> worldAt(double x) const { const int c = map::chartOf(x); return c < map::kCharts ? worlds[c] : nullptr; }
    const map::Weather* weather = nullptr;                      // of the whole war; its hours count from 1 January 1936
    struct Saved { std::string path, line; int64_t minutes, written; };
    std::string folder() const;
    std::vector<Saved> saved() const;                           // the newest first
    bool save(const std::string& name, const std::string& line, std::string& error);
    bool load(const std::string& path, std::string& error);     // a file that is refused changes nothing
    std::string broken;                                         // why the first war, which lies behind the title, cannot be read: then there is no game (main.cpp)
    int wars = 0;                                               // goes up with every war that is begun or opened: whoever keeps something of the war from frame to frame looks here, and not at the clock
    std::string start;                                          // which one: an id of data/starts.tsv; empty: the first
    bool newWar(std::string* error = nullptr);                  // that of `start` and `country`, on its eve. False: it cannot be begun; the war before goes on, and both name that one again
    void eve(int startHour) { begins = startHour / 24 * 1440, clock((startHour * 60 + 45) * 60); }      // of a war that begins at this hour of the calendar
    void clock(int seconds) { leave(), seconds_ = seconds, fraction_ = 1; }
    bool front = false;                                         // begin with the front page
    std::string music;                                          // the folder of the score's files: beside the models
    float paper = 1;                                            // size of papers, counters and letters
    // What the player has set; the interface's settings page writes these.
    Keys keys;
    bool asksKey = false;                                       // the settings wait for the next one, whichever it is
    float travel = 1;                                           // how fast the map moves under the keys and the wheel
    int quality = -1;                                           // of the picture: 0 plain, 1 middle, 2 fine; -1: as the card is judged
    bool keepSettings = false;                                  // one of them has been changed outside their page: the interface writes them down
    bool dayMap = true, dayBattle = false;                      // the land is drawn as at eleven in the morning, whatever the clock says: over the map, and at a battle one leads. For the eyes alone
    bool& daylight() { return now_ ? dayBattle : dayMap; }
    bool clearColours = false;                                  // for those who cannot tell red from green: the enemy's counters are yellow, ours a cold dark grey
    uint32_t shade(uint32_t c) const {                          // of a counter, 0xAABBGGRR
        if (!clearColours) return c;
        return c == 0xff4b5548u ? 0xff4a3f36u : c == 0xff2d24b8u ? 0xff1c9ee8u : (c & 0xffffff) == 0x22278c || (c & 0xffffff) == 0x24247a ? 0xff2f6ab8u : c;
    }

    bool startMokra(map::World& world);
    // One battle of companies at a time lies on the table. The campaign layer opens it out of the war and books its
    // result; the interface only asks: for the fight a division of ours is in, or to give a battle back to the staffs.
    void enter(std::unique_ptr<sim::Battle> b, const scenario::Scene& where, std::string name);        // as the first battle of a war, which is its number from then on
    void leave();                                               // the clock runs on
    // Another battle on the table, or the same as it stands now: nothing is copied, stepped or stopped by it. Both must stay as they are
    // until this is called again. Null: an empty table.
    void table(int key, std::shared_ptr<sim::Battle> before, std::shared_ptr<sim::Battle> now, const scenario::Scene& where, const std::string& name);
    int tableKey() const { return now_ ? key_ : -1; }
    std::shared_ptr<sim::Battle> laid(bool before = false) const { return before ? before_ : now_; }        // for the campaign layer, which steps it
    std::string place;                                          // where it is fought: "Mokra"
    int battles = 0;                                            // so far; layers notice a new one by it
    // Many battles at once. The one on the table is only the one that papers and orders act on: now(), before(), scene, place,
    // order(), plan(), guns(). Which one that is opens, closes and changes nothing. Keys are Stand::key's, kBattle + the battle's
    // number, which it keeps as long as it is open, and in saves.
    struct Fight {                                              // the campaign layer lists every open battle here, hourly, the greatest first
        int key = -1;
        std::string name;                                       // "Mokra"
        int cell = -1, hour = 0;                                // the war's square, and the hour it was opened
        std::vector<int> ours, theirs;                          // Campaign::units. Theirs are the truth: show sightings() instead
        struct Side { int men = 0, tanks = 0, menNow = 0, tanksNow = 0; } us, them;       // when each division came in, those that left included; as last booked
        bool mine = false;                                      // the player commands: our headquarters there do not plan
    };
    std::vector<Fight> fights;
    int focus = -1;                                             // the interface asks for this battle on the table; -1: none. The campaign layer clears it when that battle has closed
    struct Command { int key; bool mine; };                     // our headquarters there give no orders of their own, or do again; given back, what the player held is released
    std::vector<Command> commands;                              // asked by the interface, done by the campaign layer between two minutes
    // Before that: one battle at a time. These two go when every fight is a battle.
    int takeOver = -1;                                          // a campaign division
    bool handOver = false;
    scenario::Scene scene;                                      // where the battle's ground lies on the map
    std::vector<int> selected;                                  // companies
    int hovered = -1;
    float pointX = -1, pointY = -1;                             // the pointer, pixels of the picture; below 0 while it is elsewhere or on a part of the interface
    // Where the units layer draws each company this frame, map metres; empty when it draws none. Formations and road
    // columns stand off the battle's own position, so pick and mark companies here and not at toMap().
    struct Spot { double x, y; };
    std::vector<Spot> drawn;
    // Everybody to be drawn: the battle on the table first, if there is one (now(), before(), scene), then other battles and the
    // divisions near the camera. Game keeps the first, the campaign layer the others, once a frame. Nothing here changes a result.
    std::vector<Stand> stands;
    std::vector<Transport> transports;                          // near the camera; filled as the stands are
    std::vector<Vessel> vessels;                                // near the camera, and only those the player's side knows of
    int squadron = -1;                                          // chosen on the map: navy::Navy::squadrons
    bool seaOpen = false;                                       // the page of the navy lies there: his ships are shown in peace too, and from farther away
    int fleet = -1;                                             // the fleet in hand: navy::Navy::fleets
    struct SeaCounter { int squadron; std::vector<int> squadrons; float x0, y0, x1, y1; };      // as drawn, topmost last; the first of `squadrons` is the greatest
    std::vector<SeaCounter> seaCounters;                        // filled by src/navy/layer
    std::vector<std::pair<int, int>> elsewhere;                 // Campaign::wings on the airfields near by, and how many of its aircraft are not shown there for want of room
    std::vector<Thing> things;                                  // within some kilometres of the camera; filled anew every frame by the campaign layer
    bool loading = false;                                       // somebody who should be among them is still being worked out
    std::vector<Outfit> outfits;                                  // of all armies; never changes once the layers are up
    std::vector<Paper> papers;                                  // open ones, of everybody; see paper.hpp
    std::string refused;                                        // why what he wanted to begin cannot be done; "" when it is begun
    std::vector<PaperAnswer> answers;                           // given by the player, until their owners take them
    bool reckoned = true;                                       // the short account of a war that is over has been read, or there is none: longer ones may come
    bool veiled = false;                                        // the front page or the menu lies over a war: no counters, no fronts
    bool hushed = false;                                        // the menu: of all names only those of the countries
    bool typing = false;                                        // he writes a name: letters are letters and no commands
    int books = 0;                                              // asked for: 1 the pages of the economy, which the interface draws; 2 the books behind them, which are src/nation/layer's; 3 the same, open at the report
    bool sheet = false;                                         // a paper covers the map: the keys do not move it
    // The war above the battles. The campaign layer runs it and sets this; null without one. The player's orders go straight to it.
    campaign::Campaign* war = nullptr;
    std::string country;                                        // whom the next war is begun as, by the map's name; empty: Germany. Beside `start`
    uint8_t nation = 0;                                         // the player's country, by the map's ids
    // Divisions' and headquarters' counters as drawn last frame, topmost last. Key: a division, or a headquarters + kStaffKey.
    static constexpr int kStaffKey = 1 << 20;
    struct Counter { int key; std::vector<int> units; float x0, y0, x1, y1; };
    std::vector<Counter> counters;
    struct Box { float x0, y0, x1, y1; bool great = false; };  // great: a town above half a million, which no counter may cover
    std::vector<Box> names;                                     // where the map has written the names of its towns in this picture
    std::vector<int> formations;                                // selected, by key
    int pointed = -1;                                           // key of the counter under the pointer
    // Whether the camera is down at the battle, or looks at the war.
    bool atBattle(const Camera& c) const { return now_ && c.dist < 100000 && std::hypot(c.x - scene.x - 11000, c.y - scene.y - 11000) < 45000; }
    // What there is to hear near the camera: one entry for each stand that is drawn, under its key, the battle on the table
    // first. Where nobody fights by the battle's rules shots are empty and both ends 0. Shots and raids are in metres from (x, y), the corner of its ground on the map, and shots are
    // counted from `from`; both ends in seconds of the calendar. A new `until` is a new beat; within a beat the
    // muzzles may move once more, when somebody comes near enough to see them, but no shot comes or goes.
    // Everybody's fire is in it, seen or not: sound may come from where it comes from, but must not say who fires.
    struct Heard { int key = -1; double x = 0, y = 0; int from = 0, until = 0; std::vector<sound::Shot> shots; std::vector<sound::Raid> raids; std::vector<sound::Troop> troops; std::vector<sound::Break> breaks; std::vector<sound::Fire> fires; };       // troops: one for each company; fires: vehicles
    std::vector<Heard> heard;
    // Fires and clouds of dust that belong to houses and trees: src/physics says where, the units layer draws them with the rest of its smoke.
    struct Ember { double x, y; float up, size, strong, age; uint32_t id; enum Kind : uint8_t { House, Dust, Burst } kind; };      // map metres; metres over the ground and across; 0 to 1; seconds on the screen
    std::vector<Ember> embers;
    // Bridges that are blown now: by whoever has set their state in the world. src/physics takes them from here and lets them fall.
    struct Blown { uint64_t id; double at; };                   // map::Bridge::id; seconds of the calendar
    std::vector<Blown> blown;
    // What the war has left of houses and trees round the camera, by tiles: src/physics writes it, whoever puts men and vehicles there reads it.
    physics::Lefts left;
    // Where vehicles near the camera drive in the beat being shown, piece by piece: src/physics takes them from here, for what they press down.
    struct Track { double at, x0, y0, x1, y1; float half, tonnes, apart = 0.8f; bool chains = false, road = false; };        // seconds of the calendar; map metres; apart: from the middle to a wheel or chain
    std::vector<Track> tracks;
    // Camera distance, metres, over which battalions give way to divisions.
    static constexpr double kHandOverNear = 70000, kHandOverFar = 130000;
    struct Mark { int company; float x0, y0, x1, y1; };         // counters as drawn last frame, in pixels, topmost last; for picking.
    std::vector<Mark> marks;                                    // A battalion's counter gives each of its companies the same box.
    struct Shown { int stand; Mark mark; double x, y; bool vague; };                   // the same for companies that are not fought; stand: its key, not its index. vague: we do not know who that is, so he has no name
    std::vector<Shown> others;
    bool everything = false;                                    // F7: whatever is there is shown, known or not; for looking at the war, not for playing it

private:
    bool open(const Opening& o, std::string& error);            // the one way from a war to another: saves.cpp
    void wipe();                                                // everything here that belonged to the last war
    void present();                                             // puts the battle on the table first among `stands`
    bool table_ = false;                                        // it is there
    std::shared_ptr<sim::Battle> now_, before_;
    double fraction_ = 1;
    int stopped_ = -1;
    int seconds_ = 285 * 60, span_ = 60, key_ = -1;             // the last step was a minute, or a beat
};

class Layer {
public:
    virtual ~Layer() = default;
    virtual void init(View&, Game&) {}                          // once, before the first frame
    virtual bool event(const SDL_Event&, View&, Game&) { return false; }     // true: handled, the map does not see it
    virtual void update(View&, Game&) {}                        // each frame, outside any render pass; upload here
    virtual void shadow(View&, Game&) {}                        // inside the sun's depth pass (D32, terrain.frame.sunView)
    virtual void draw(View&, Game&) {}                          // inside the main pass
    virtual void under(View&, Game&) {}                         // adds to view.text what lies on the map, below every counter
    virtual void overlay(View&, Game&) {}                       // adds to view.text; drawn last
    // Another war is opened in two steps. read() makes whatever this layer needs of it aside; if one layer refuses, all drop() what they have, and nothing has
    // changed. Else take() puts it in the place of the last war in every layer, between two frames, the campaign's before the interface's; it cannot fail.
    virtual bool read(Game&, const Opening&, std::string&) { return true; }
    virtual void drop(Game&) {}
    virtual void take(Game&, const Opening&) {}
    virtual void save(Game&, savefile::File&) {}                // adds its parts
    virtual void shutdown(Gpu&) {}
};

// One factory per area, each in its own file. main.cpp calls them in this order; the first to take an event keeps it.
std::unique_ptr<Layer> makeCover();                             // src/render/cover.cpp: grass, stubble, clods, stones close up
std::unique_ptr<Layer> makeWorld();                             // src/ui/world.cpp: before the interface, for the lands beyond the chart are its own
std::unique_ptr<Layer> makeUi();                                // src/ui/
std::unique_ptr<Layer> makePhysics();                           // src/physics/layer/: before units, which draws its smoke
std::unique_ptr<Layer> makePall();                              // src/physics/layer/pall.cpp: the smoke of burning towns from far off
std::unique_ptr<Layer> makeUnits();                             // src/units/
std::unique_ptr<Layer> makeViewer(const std::string& what);     // models on a field instead of the war: src/app/viewer.cpp
std::unique_ptr<Layer> makeSound();                             // src/sound/
std::unique_ptr<Layer> makeCampaign();                          // src/campaign/layer/
std::unique_ptr<Layer> makeFleet();                             // src/navy/layer/
std::unique_ptr<Layer> makeEconomy();                           // src/nation/layer/; first, since its sheet covers the others

}  // namespace app
