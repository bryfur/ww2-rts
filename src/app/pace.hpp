// How fast the clock runs, and how long ago on the screen a moment of the game was.
#pragma once
#include <algorithm>
#include <cmath>
#include <deque>

namespace app {

// The pace of the clock, in game seconds a real second ("times"). There are two speeds that the player sets, one for the
// field and one for the map, and closeness only ever brakes them. docs/design.md, section 3; all numbers are to be tuned.
class Pace {
public:
    // The map's: a day in 2 minutes, 30, 10 and 5 seconds. In the calm years before a war: in 30, 8, 3 and 1 (docs/prewar.md, section 3).
    static constexpr double kWish[3][4] = {{1, 3, 10, 60}, {720, 2880, 8640, 17280}, {2880, 10800, 28800, 86400}};
    static constexpr double kField = 20000, kMap = 30000;       // metres of camera distance: below the one the field's speed, above the other the map's
    double ease = 1;                                            // above 1: nothing happens where he looks, columns march; then closeness brakes the less. Whoever knows sets it, once a frame
    int notch[3] = {2, 0, 2};                                   // the player's speeds, one for each row
    bool peace = false;                                         // no war of ours and no crisis: whoever knows sets it, once a frame
    int row() const { return map ? peace ? 2 : 1 : 0; }
    bool map = true, locked = false;                            // which of them counts; locked: that one, and no brake, wherever one looks from

    static double brake(double dist) { return dist <= kField ? std::max(3.0, dist / 120) : kField / 120 * std::pow(dist / kField, 2.5); }
    double wish() const { return kWish[row()][notch[row()]]; }
    void set(int n) { notch[row()] = std::clamp(n, 0, 3), held_ = 0, run = 0; }                      // the player knows best: a call lets go
    // Something happened: no faster than this for some real seconds, then on as before. Not again for twenty: false.
    bool hold(double most, double seconds = 5) {
        ++calls;
        if (rest_ > 0) return false;
        if (rest_ = 20; !locked && times_ > most) most_ = most, held_ = seconds;
        return true;
    }
    void release() { held_ = 0; }                               // it has been answered, or he has gone away from it
    // Once a frame. dist: the camera's, or where the zoom is going if that is nearer, so that slowing leads the glide.
    void step(double dt, double dist) {
        choose(dist);
        if (held_ > 0) held_ -= dt;
        rest_ -= dt;
        const double gap = std::log(target(dist) / times_);
        if (gap < 0) times_ *= std::exp(std::max(gap, -(4 - 14 * gap) * dt));             // down within three tenths of a second
        else times_ *= std::exp(std::min(gap, std::min(std::log(2.0) / 0.5, 0.15 + 4 * gap) * dt));       // up by no more than double in half a second
        braked_ = brake(dist) * ease < wish();
    }
    void snap(double dist) { choose(dist), times_ = target(dist), braked_ = brake(dist) * ease < wish(); }        // for a picture out of the blue
    double times() const { return times_; }
    // Looking down on the map with nothing to do the days go by, eight of them a second in peace and six in a war, if the machine can. The calendar must
    // still be read, and what was sent for must stop it: ui::Ui::everyHour looks after each hour, not after each picture.
    static constexpr double kDays[2] = {6 * 86400, 8 * 86400};
    void halt() { run = 0, times_ = std::min(times_, wish()); }         // at once: slowing down from there would take days
    int calls = 0;                                              // how often somebody has asked for less speed: whoever lets it run looks here
    // The hour whose light lies on the land. Where days go by in less than a second night and day would flicker: then it is always early afternoon.
    double light(double hours, double dt) {
        const double want = std::clamp(std::log(times_ / kWish[1][3]) / std::log(4), 0.0, 1.0), day = std::floor(hours / 24) * 24;
        noon_ = std::clamp(want, noon_ - 2 * dt, noon_ + 2 * dt);
        return noon_ > 0 ? day + (hours - day) * (1 - noon_) + 13 * noon_ : hours;
    }
    double run = 0;                                             // on to the next event at this pace, wherever one looks from; 0: not running on. The interface ends it
    double test = 0;                                            // for films: exactly this, whatever else
    enum Why { Own, Close, Call, Locked, On };                      // what sets it now
    Why why() const { return run > 0 ? On : locked ? Locked : held_ > 0 ? Call : braked_ ? Close : Own; }

private:
    void choose(double dist) { if (!locked) map = dist > kMap || (map && dist > kField); }
    double target(double dist) const {
        if (test > 0) return test;
        if (run > 0) return run;
        const double t = locked ? wish() : std::min(wish(), brake(dist) * ease);
        return held_ > 0 && !locked ? std::min(t, most_) : t;
    }
    double times_ = 720, most_ = 0, held_ = 0, rest_ = 0, noon_ = 0;
    bool braked_ = false;
};

// The clock on the wall of the cinema. A shell burst lasts as long on screen at any pace, so whatever has an age or a beat
// asks here: seconds on screen, added up frame by frame. (Game time divided by the pace would jump by minutes whenever the
// pace changes a little.) It stands still when the game does.
class Reel {
public:
    static constexpr double kFastest = 90;                      // game seconds in one on screen; beyond that the picture stops hurrying
    void run(double game, double times) {                       // once a frame: the game has come this far, in seconds
        if (knots_.empty() || game < game_) knots_.assign(1, {game, screen_, times}), game_ = game;       // the first time, or another battle
        const double was = knots_.back().stretch();
        if (std::fabs(times / knots_.back().times - 1) > 0.002) knots_.push_back({game_, screen_, times});
        const double ran = (game - game_) / knots_.back().stretch();
        screen_ += ran, game_ = game;
        if (ran > 0) unrest_ = std::max(unrest_ * std::exp(-3 * ran), std::min(3.0, std::fabs(std::log(knots_.back().stretch() / was)) / ran));
        while (knots_.size() > 1 && screen_ - knots_[1].screen > 150) knots_.pop_front();
    }
    double now() const { return screen_; }
    double at(double game) const {                              // when that was; or will be, if the pace stays
        const Knot& k = knot(game);
        return game >= game_ ? screen_ + (game - game_) / k.stretch() : k.screen + (game - k.game) / k.stretch();
    }
    double since(double game) const { return screen_ - at(game); }
    double times(double game) const { return knot(game).times; }             // the pace then
    double stretch(double game) const { return knot(game).stretch(); }       // game seconds in one on screen, then
    double times() const { return knots_.empty() ? 1 : knots_.back().times; }
    double unrest() const { return unrest_; }                   // how quickly the pace changes, or did a moment ago: what is still to come is not when one thought

private:
    struct Knot { double game, screen, times; double stretch() const { return std::clamp(times, 1.0, kFastest); } };      // from here on, this pace
    const Knot& knot(double game) const {
        static const Knot none{0, 0, 1};
        if (knots_.empty()) return none;
        size_t lo = 0, hi = knots_.size();                      // the last that is not later
        while (hi - lo > 1) { const size_t m = (lo + hi) / 2; (knots_[m].game <= game ? lo : hi) = m; }
        return knots_[lo];
    }
    std::deque<Knot> knots_;
    double game_ = 0, screen_ = 0, unrest_ = 0;
};
}  // namespace app
