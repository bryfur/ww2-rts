// The divisions near the camera, company by company: takes them from deploy.* and puts them among Game::stands. All the
// work is done by a thread of its own, some minutes ahead of the clock, so that no frame waits for it. It looks at the war
// and never changes it.
#pragma once
#include "app/game.hpp"
#include "behind.hpp"
#include "campaign/deploy.hpp"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <thread>

namespace app {

class Stage {
public:
    ~Stage() { stop(); }
    void init(map::World& world, const battlefield::Layout& layout, Game& g);
    // Once a frame, when the war has been brought up to the clock. `known`: how well the player knows of a division, 0 to 1000.
    // `fights`: its companies are in a battle, which is drawn as a stand of its own; only its staffs and columns are left for us.
    void update(View& v, Game& g, const campaign::Campaign& c, const std::function<int(int)>& known, const std::function<bool(int)>& fights);
    // Says of a battle's companies who they are and what they wear, so that they look the same in it as before.
    void dress(Stand& s, const battlefield::Tie& t, const campaign::Campaign& c) const;
    void heard(const campaign::Campaign& c) { behind_.heard(c); }        // after every hour of the war, also when many pass at once
    void clear(Game& g);                                        // another war
    void stop();
    deploy::Chart& chart() { return *chart_; }

private:
    struct News {                                               // what the war says of a division at an hour
        campaign::Unit unit;
        int hour = -1, seen = 1000, paper = 1;                  // paper: men at full strength
        bool contact = false, fortress = false;
    };
    struct Frame { std::shared_ptr<const sim::Battle> battle; scenario::Scene scene; };
    struct Show {
        int unit = -1, type = -1;
        bool away = false;                                      // in a battle: only those who do not fight are shown here
        std::vector<int> lent;                                  // Campaign::troops with it
        double unwanted = 0;                                    // seconds since the camera left it
        Stand stand;                                            // as last shown
        std::vector<Stand> former;                              // how the division was shown before this: until this one is ready, and its battle is drawn
        double waits = 0;                                       // seconds of that
        bool parted = false;                                    // only those who do not fight are left in it
        // Under the lock:
        News news;
        bool fresh = false;                                     // news not yet looked at
        int wanted = 0;                                         // minute on the clock
        double lookX = 0, lookY = 0;                            // where the camera is
        double sawX = 1e18, sawY = 0;                           // where it was when that was last asked
        bool leapt = false;                                     // it has gone further since than from one town to the next, and the division lies in several
        std::deque<Frame> ready;                                // one a minute, in order; where the ground changes, the same minute on both
        // The worker's own:
        News now;
        double atX = 0, atY = 0;
        std::unique_ptr<deploy::Division> division;
        deploy::Roll roll;                                      // until the division is made of it
        std::shared_ptr<const campaign::Ground> ground;
        sim::Side side = sim::Side::Germany;
        sim::Battle battle;
        scenario::Scene scene;
        bool placed = false, over = false;
        Frame last;                                             // the newest made
    };
    struct Rail { campaign::Unit unit; bool motor = false, armour = false; std::vector<Transport> made; int tick = -1; };      // a division on trains
    void work();
    void trains(Rail& r, const campaign::Ground& ground, int tick);
    void minute(Show& s, int tick);                             // brings its battle up to this minute
    std::shared_ptr<Show> open(const campaign::Campaign& c, int unit, bool away);
    std::unique_ptr<deploy::Chart> chart_;
    Behind behind_;                                             // after the chart, which it uses
    const battlefield::Layout* layout_ = nullptr;
    std::vector<std::shared_ptr<Show>> shows_;                  // the nearest first; the list under the lock
    std::vector<std::shared_ptr<Rail>> rails_;                  // under the lock
    std::shared_ptr<const campaign::Ground> ground_;
    int hour_ = -1, tick_ = 0;
    std::vector<Stand> fought_;                                 // the battles of the last frame
    std::mutex mutex_;
    std::condition_variable wake_;
    bool quit_ = false;
    std::thread thread_;
};
}  // namespace app
