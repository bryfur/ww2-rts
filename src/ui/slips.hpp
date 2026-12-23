// The slips that ask something of the player and stop the clock while they lie there: one place that knows which lies on top, who has stopped the clock and may start it
// again, and for whose hand and what matter each was laid. No graphics and no war: test_slips.
//   lay(slip, t)      it stops the clock, brings the papers back and comes to lie on top. A second one for his hand takes the place of the first
//   tend(t)           once a picture, before anybody lays something: what is over goes
//   close(which, t)   signed, dropped or answered
//   shows(which, f)   asked by whoever draws it: true if it is the one on top; then it has been seen in this picture
//   signs(which, f)   Return: only what he sees
#pragma once
#include <cstddef>
#include <functional>
#include <vector>

namespace ui {
// What comes before him, and when. The one table for slips, news and "run on": whoever tells him something asks here how much it matters to him, by what has happened and not by the
// kind of event it came as: matterOf() in quiet.hpp. The same at every speed of the clock and under "run on".
//   Stops   within the hour it lies before him, and the clock stands
//   Waits   with the evening's reports, all that waits together: class Evening. "Run on" stops when that slip comes, and not before
//   Told    a slip, and the clock goes on; "run on" stops
//   Noted   in the diary or under its button. It stops nothing, "run on" neither
// Whether it holds is looked at in every game that a script plays: Ui::audit().
enum class Heed : unsigned char { Noted, Told, Waits, Stops };
enum class Matter : unsigned char { WarOnUs, StatePaper, CapitalFalls, CountryFalls, AimDecided, ShutIn, FrontGone, Gathering, FlankBare, WayOpen, AttackStands, ArmyAsks, HeldUp, PocketBeside, NewDivisions, QuietFront, FrontThin, OwnRaid, ThinPlace, Raid, PatrolNews, DivisionReady, StrangersArmy, AllyComes, AllyLeaves, DealAnswered, kAll };
constexpr Heed kHeed[] = {
    Heed::Stops,        // WarOnUs        somebody declares war on us, or we on him; each of them. His own setting on the page of the clock goes before it
    Heed::Stops,        // StatePaper     a paper for his signature
    Heed::Stops,        // CapitalFalls   of a country in this war
    Heed::Stops,        // CountryFalls   it gives up
    Heed::Stops,        // AimDecided     an aim he has signed is reached or missed
    Heed::Stops,        // ShutIn         divisions of his are cut off
    Heed::Stops,        // FrontGone      the front an army of his held is no more
    Heed::Stops,        // Gathering      patrols: many of them have come up opposite, an attack may come
    Heed::Stops,        // FlankBare      of an attack on its way: he comes through there today
    Heed::Stops,        // WayOpen        nobody before the fast ones: in the evening somebody is
    Heed::Stops,        // AttackStands   an attack he has drawn has stopped: nobody moves until he has answered
    Heed::Waits,        // ArmyAsks       it is where he sent it, or has not carried it through
    Heed::Waits,        // HeldUp         on a course, and goes on trying. Not asked again while he has said "Go on": Ui::settle
    Heed::Waits,        // PocketBeside   a chance beside the way of a course
    Heed::Waits,        // NewDivisions   on every third evening, and before the oldest of them would go by itself
    Heed::Waits,        // QuietFront     what its men are to do with the weeks
    Heed::Told,         // FrontThin      too few troops for it; and what became of an attack prepared in peace
    Heed::Told,         // OwnRaid        the raid he has sent is back
    Heed::Noted,        // ThinPlace      in their line: the sheet "From the line" has it, and offers a raid
    Heed::Noted,        // Raid           by night, a few men on either side
    Heed::Noted,        // PatrolNews     who lies opposite
    Heed::Noted,        // DivisionReady  "run on" goes past it; the slip of the new divisions tells it
    Heed::Noted,        // StrangersArmy  how a neighbour orders his army in peace
    Heed::Noted,        // AllyComes      what an ally sends, and each corps that has landed
    Heed::Stops,        // AllyLeaves     and that he takes them home: an event of weight 3
    Heed::Told,         // DealAnswered   what a government says to something he has asked it
};
static_assert(sizeof kHeed == size_t(Matter::kAll));
constexpr Heed heed(Matter m) { return kHeed[size_t(m)]; }

// When what waits may come: in the evening, when armies report, for the next morning. No sooner than so many seconds of the running clock after the last time, however fast
// the days go by, and no later than a day and a half after the first of them has asked.
class Evening {
public:
    static constexpr int kHour = 20, kLongest = 36;             // of the day; hours
    static constexpr double kBreath = 20;                       // seconds at the table
    static bool between(int from, int to) { return (to + 24 - kHour) / 24 > (from + 24 - kHour) / 24; }        // an evening lies after the first and not after the second
    bool due(int asked, int now, double ran) const { return between(asked, now) && (ran - last_ >= kBreath || now - asked >= kLongest); }
    void came(double ran) { last_ = ran; }
    void anew() { last_ = -1e9; }

private:
    double last_ = -1e9;
};

class Slips {
public:
    struct Slip {
        int which = 0;
        bool his = false;                                       // for those he has in hand: it goes when he takes others, a tool, or puts the papers away. Else it waits below until he has answered
        std::vector<int> hand = {};
        std::function<bool()> about = {};                       // false: what it was about is no more
        std::function<void()> gone = {};                        // whoever has laid it forgets what was on it
        bool ran = false;                                       // the clock ran, and this has stopped it, or the news that brought it an instant before
        double minute = 0;
        int drawn = -10;
    };
    struct Table { bool& paused; bool& papers; const std::vector<int>& hand; double minute; bool tool = false, modal = false; };       // modal: a page lies over all of them

    void lay(Slip s, Table t) {
        look(t);
        s.ran |= !t.paused, s.minute = t.minute, s.drawn = -10;
        for (size_t i = lying_.size(); i-- > 0;) if (lying_[i].which == s.which || (s.his && lying_[i].his)) s.ran |= take(i).ran;
        t.paused = t.papers = true;
        lying_.push_back(std::move(s));
    }
    void tend(Table t) {
        look(t);
        for (size_t i = lying_.size(); i-- > 0;) if (i < lying_.size()) {
            const Slip& s = lying_[i];
            if ((s.his && (t.hand != s.hand || !t.papers || t.tool)) || (s.about && !s.about())) end(i, t);
        }
    }
    void close(int which, Table t) { look(t); for (size_t i = lying_.size(); i-- > 0;) if (i < lying_.size() && lying_[i].which == which) end(i, t); }
    void clear() { while (!lying_.empty()) take(lying_.size() - 1); }                       // another war
    bool has(int which) const { for (auto& s : lying_) if (s.which == which) return true; return false; }
    bool his() const { for (auto& s : lying_) if (s.his) return true; return false; }
    bool top(int which) const { return !lying_.empty() && lying_.back().which == which; }
    bool shows(int which, int frame) { if (!top(which)) return false; lying_.back().drawn = frame; return true; }
    bool signs(int which, int frame) const { return top(which) && lying_.back().drawn >= frame - 1; }

private:
    // Whoever has let the clock run while a slip lay there has it in his own hand from then on; what stops it later is not the slip.
    void look(Table t) { for (auto& s : lying_) if (!t.paused || t.minute != s.minute) s.ran = false, s.minute = t.minute; }
    Slip take(size_t i) {
        Slip s = std::move(lying_[i]);
        lying_.erase(lying_.begin() + long(i));
        if (s.gone) s.gone();
        return s;
    }
    void end(size_t i, Table t) {
        if (!take(i).ran) return;
        if (i < lying_.size()) lying_[i].ran = true;            // another one lies over it: that lets it run when it goes
        else if (!t.modal) t.paused = false;
    }
    std::vector<Slip> lying_;
};
}  // namespace ui
