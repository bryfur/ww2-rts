// The war fought by companies: every fight on the map as a battle of its own, all the time, whether anybody looks or not.
// Battles open, grow, join and end because of the state of the war and of nothing else.
//
//   Fights fights(world, layout);
//   war.companies = true;
//   war.step(), fights.until(war.hour * 60, threads), fights.hour(war);        // an hour of both, over and over
//
// Battles never touch one another, so they may run on any number of threads and ahead of the picture up to the next full
// hour. There hour() books what happened in order of their numbers, and gives them the orders, shells and aircraft of the
// next. The same seed gives the same war: hash() covers the theatre and every battle.
#pragma once
#include "battlefield.hpp"
#include "deploy.hpp"
#include "savefile.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace battlefield {

struct Fight {
    int id = 0;                                     // Sector::id: its number as long as it is open
    std::string name;                               // "Mokra", "north of Radom"
    int cell = -1, hour = 0;                        // where and when it was opened
    int shot = 0;                                   // the last minute in which somebody fired
    Tie tie;
    scenario::Scene scene;
    std::shared_ptr<sim::Battle> battle;
    struct Member {                                 // a division that is or was in it
        int unit = -1;
        sim::Side side = sim::Side::Germany;
        bool here = true;
        int came = 0, quiet = 0;                    // hour; hours without an enemy near
        int men = 0, tanks = 0, menNow = 0, tanksNow = 0;       // when it came in; as last booked
        int ammo = -1;                              // Unit::ammo when last looked at: what is above it has come up since
        int up = 0;                                 // that, on its way to the companies this hour
        bool beaten = false;                        // it has lost its square
    };
    std::vector<Member> members;
    // For drawing: with `watched` the battle as it was a minute ago is kept as well. Changes no result.
    bool watched = false;
    std::shared_ptr<sim::Battle> before;
    struct Count { int men = 0, tanks = 0, broken = 0, wrecked = 0, guns = 0, taken = 0; std::vector<int16_t> shells; };        // shells: with each company's column, -1 when it is gone
    std::vector<Count> counts;                      // of each share, as last booked
    int64_t contact = 0, firing = 0;                // company-minutes in touch with an enemy, and with weapons going: for measuring, not saved
    int led = -1;                                   // the country a player commands here: its staffs give no orders of their own, nor do those of divisions that come later
    int attacks = 0;                                // battalion-hours under orders to attack
    int down[2] = {};                               // aircraft of each side shot down over it, as last booked
};

// How a battle ends that has moved nothing on the map though who came for the place is on it: in the diary, and read there by the slip.
inline constexpr const char* kWeStand = "we are on the objective, but the enemy has not given it up";
inline constexpr const char* kTheyStand = "the enemy is in our position, but we have not given it up";
class Fights {
public:
    Fights(map::World& world, const Layout& layout) : world_(world), layout_(layout), chart_(world) {}
    std::vector<Fight> list;                        // in order of id
    void command(const campaign::Campaign& c, int id, uint8_t nation, bool yes);        // Fight::led: its divisions only, not its friends'
    void hour(campaign::Campaign& c);               // all battles stand at c.hour * 60
    // The same in two steps, for a program that draws meanwhile: begin() books and decides, at once; the fields are then made
    // by threads of their own, on copies; when ready(), or by waiting for it, finish() puts them in place. In between nobody
    // steps, saves or loads; orders may be given to the war.
    void begin(campaign::Campaign& c);
    bool ready() const { return done_ == jobs_.size(); }
    bool busy() const { return begun_; }
    void finish(campaign::Campaign& c);
    ~Fights();
    void until(int tick, int threads) { reach(tick * 60, threads); }        // every battle on to this minute
    void reach(int seconds, int threads);           // or beat
    int threads = 4;                                // for making fields
    int minute(int threads);                        // one minute of all; the tick they are at then
    Fight* find(int id) { for (auto& f : list) if (f.id == id) return &f; return nullptr; }
    int of(int unit) const { for (auto& f : list) for (auto& m : f.members) if (m.here && m.unit == unit) return f.id; return 0; }
    // For a war that is decided by the theatre's rules (Campaign::companies false): only battles somebody asks for. lead() opens the fight
    // this division is in or is about to begin, at this minute, and returns its number, 0 if there is none; give() ends it.
    int lead(campaign::Campaign& c, int unit, int tick);
    void give(campaign::Campaign& c, int id);
    // The hand-made battle of Mokra, if the war comes to it as history had it. False if its divisions are elsewhere.
    bool join(campaign::Campaign& c, std::shared_ptr<sim::Battle> mokra, const scenario::Scene& at);
    void save(savefile::File& f) const;             // a part for each battle
    bool load(const savefile::File& f);             // a file that does not fit leaves this one as it was
    uint64_t hash(const campaign::Campaign& c) const;
    deploy::Chart& chart() { return chart_; }
    std::vector<std::string> notes;                 // what could not be done
    std::vector<std::string> journal;               // a line for every battle that is over
    struct { int opened = 0, joined = 0, merged = 0, closed = 0, refused = 0, most = 0, companies = 0; } tally;      // for measuring

private:
    void book(campaign::Campaign& c);
    void bridges(campaign::Campaign& c, Fight& f, bool over);
    void part(campaign::Campaign& c);               // who has nothing left to do in a battle goes; empty battles close
    void meet(campaign::Campaign& c);               // open, join, merge: decides
    void serve(campaign::Campaign& c, Fight& f);    // orders, shells and aircraft for the next hour
    void recount(const campaign::Campaign& c, Fight& f);
    bool roomy(const Fight& f) const;
    std::string over(campaign::Campaign& c, Fight& f, const char* why, const bool stood[2]);          // stood: who came for the place held it at the end. Tells both sides, and in one line what it was
    bool stage(const campaign::Campaign& c, Fight& f, const std::vector<int>& cells, const std::vector<deploy::Extent>& troops);        // the ground under it, or a larger one
    struct Job {                                    // a field to be made or enlarged this hour
        Fight f;                                    // as it will be
        int tick = -1;                              // a new one begins at this minute, with everybody where he is then; -1: at the full hour
        std::vector<std::shared_ptr<const sim::Battle>> others;      // battles that become part of it, and what ties them to the war
        std::vector<Tie> ties;
        std::vector<int> shots;
        bool changed = false;
        std::vector<int> cells;
        std::vector<std::pair<int, deploy::Aim>> aims;       // the divisions that come
        std::vector<std::string> notes;
    };
    void enlist(campaign::Campaign& c, Job& job, const std::vector<int>& units);
    void build(const campaign::Campaign& c, Job& job);
    std::vector<Job> jobs_;
    void decide(const campaign::Campaign&, Fight&), carry(campaign::Campaign&);
    std::vector<std::pair<int, int>> won_;                      // division, square: decided in this hour's booking, carried out when the beaten one has left
    std::atomic<size_t> next_{0}, done_{0};
    std::vector<std::thread> pool_;                             // making fields
    // Hands for until(): asleep between calls, for a game asks for a minute at a time.
    void run();
    void help();
    std::vector<std::thread> crew_;
    std::mutex mutex_;
    std::condition_variable wake_, rest_;
    std::vector<std::pair<int, size_t>> work_;
    std::atomic<size_t> at_{0};
    int to_ = 0, round_ = 0, busy_ = 0, wanted_ = 0;
    bool quit_ = false;
    std::shared_ptr<const campaign::Campaign> then_;            // the war as it was when the fields were begun
    bool begun_ = false;
    void dismiss(campaign::Campaign& c, Fight& f, Fight::Member& m, campaign::Outcome& home);
    map::World& world_;
    const Layout& layout_;
    deploy::Chart chart_;
};

// Which side of a battle a country is on: 0 with Germany's, 1 against it. Whoever fights a country of one side is on the other.
std::vector<uint8_t> camps(const campaign::Campaign& c);

}  // namespace battlefield
