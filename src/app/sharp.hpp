// How sharply the land is drawn. A weak card, or a very fine screen, gets fewer pixels of land rather than fewer frames;
// text and papers always have all the pixels of the screen. Nothing of the game depends on it.
#pragma once
#include <algorithm>
#include <vector>

namespace app {

class Sharp {
public:
    static constexpr double kSteps[] = {0.5, 0.59, 0.7, 0.84, 1};      // of the screen's width and of its height; each half as much work again as the one before, nearly
    static constexpr int kMost = 4;
    double aim = 1 / 60.0;                      // seconds a frame may take
    double fixed = 0;                           // the player's own wish; 0: as the card allows
    double share() const { return fixed > 0 ? fixed : kSteps[at_]; }

    // Once a frame, seconds: from the last frame to this one, and what the graphics card and the processor spent on one.
    // card: 0 where it cannot be measured. True if share() has changed.
    bool step(double whole, double card, double processor) {
        if (fixed > 0) return false;
        now_ += whole, whole_.push_back(whole), card_.push_back(card), processor_.push_back(processor);
        if (whole_.size() < kFrames) return false;
        // A browser that cannot keep up shows two pictures in time and then none for three: the mean tells, not the middle one. The longest
        // is left out, a hitch is no reason.
        const double w = mean(whole_), c = middle(card_), p = middle(processor_);
        const bool first = fresh_;              // the first lot after a change has frames of before, and the change itself
        fresh_ = false;
        if (first) return false;
        const bool late = w > aim * 1.12;
        if (tried_ >= 0) {                      // did the last change do what it was for?
            const int from = tried_;
            tried_ = -1;
            if (from < at_ && late) { wait_ = std::min(wait_ * 2, 240.0), rest_ = now_ + wait_, dear_ = card0_; return set(from); }
            if (from < at_) wait_ = 15;
            if (from > at_ && late && w > before_ * 0.95) { pause_ = std::min(pause_ * 2, 240.0), rest_ = blame_ = now_ + pause_; return set(from); }     // it was not the pixels
        }
        if (late && now_ > blame_ && at_ > 0 && (c > 0 ? c > w * 0.6 : p < w * 0.6)) {
            const double most = aim * 0.9 / (c > 0 ? c : w);              // of today's pixels
            int to = at_ - 1;
            while (to > 0 && square(kSteps[to] / kSteps[at_]) > most) --to;
            before_ = w, tried_ = at_, rest_ = now_ + 3;
            return set(to);
        }
        if (c > 0 && c < dear_ * 0.8) rest_ = now_, dear_ = 0, wait_ = 15;       // another view, less to draw: what failed may do now
        if (!late && at_ < kMost && now_ >= rest_ && c < aim) {
            // Up when there is room for certain, and else now and then to see: a card with little to do runs slowly and seems busy.
            const bool room = c > 0 && c * square(kSteps[at_ + 1] / kSteps[at_]) < aim * 0.8;
            if (!room && now_ < rest_ + wait_) return false;
            tried_ = at_, card0_ = c;
            return set(at_ + 1);
        }
        return false;
    }

private:
    static constexpr size_t kFrames = 24;
    static double square(double x) { return x * x; }
    static double mean(std::vector<double>& v) {
        double sum = 0, most = 0;
        for (double x : v) sum += x, most = std::max(most, x);
        const double m = (sum - most) / double(v.size() - 1);
        v.clear();
        return m;
    }
    static double middle(std::vector<double>& v) {
        std::nth_element(v.begin(), v.begin() + long(v.size() / 2), v.end());
        const double m = v[v.size() / 2];
        v.clear();
        return m;
    }
    bool set(int to) { at_ = to, fresh_ = true; return true; }
    std::vector<double> whole_, card_, processor_;
    int at_ = kMost, tried_ = -1;               // the step before the last change, while that is on trial
    bool fresh_ = true;
    double now_ = 0, rest_ = 0, blame_ = 0, before_ = 0, wait_ = 15, pause_ = 15;        // no step up before rest_, none down before blame_
    double card0_ = 0, dear_ = 0;               // the card's time before the last step up, and before the last one that failed
};
}  // namespace app
