// Room for so many of many things: pages of textures, or pieces of shapes, on the graphics card. What a picture shows most of comes
// first. When all places are taken, something wanted gets the place of what is worth less than half as much, so that nothing goes to
// and fro. Worth is counted in pixels covered, and halves every 0.7 s once a thing is out of sight. No lock: its owner has one.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace render {

class Shelf {
public:
    enum class State : uint8_t { Away, Coming, Here, Elsewhere };
    std::vector<int32_t> next;                          // to be fetched, the most wanted first
    int wanted = 0, missing = 0, starved = 0;           // of the last picture: how many it showed; how many of those are on their way; how many there is no room for

    // The first `elsewhere` of them are none of its business: they stand somewhere else for good.
    void start(size_t things, uint32_t places, size_t elsewhere = 0) {
        state_.assign(things, State::Away), std::fill_n(state_.begin(), std::min(elsewhere, things), State::Elsewhere), place_.assign(things, -1), now_.assign(things, 0), worth_.assign(things, 0);
        next.clear(), free_.clear(), wanted = missing = starved = 0;
        for (uint32_t i = places; i--;) free_.push_back(int32_t(i));
    }
    size_t size() const { return state_.size(); }
    int32_t place(size_t i) const { return place_[i]; }                 // -1: not here
    bool here(size_t i) const { return place_[i] >= 0; }
    bool shown(size_t i) const { return worth_[i] > 0.01f; }
    void see(size_t i, float pixels) { now_[i] += std::max(pixels, 0.02f); }     // in this picture

    // Once a picture, after it: what to fetch now. `ahead`: so many may be on their way that nobody has asked for, while places are free.
    void picture(float seconds, int ahead) {
        const float fade = std::exp2(-seconds / 0.7f);
        std::vector<int32_t> away, old;
        int coming = 0;
        wanted = missing = starved = 0;
        for (size_t i = 0; i < state_.size(); ++i) {
            const bool now = now_[i] > 0;
            worth_[i] = std::max(now_[i], worth_[i] * fade), now_[i] = 0;
            wanted += now, coming += state_[i] == State::Coming, missing += now && state_[i] == State::Coming;
            if (state_[i] == State::Away && now) away.push_back(int32_t(i));
            if (state_[i] == State::Here) old.push_back(int32_t(i));
        }
        std::sort(away.begin(), away.end(), [&](int a, int b) { return worth_[size_t(a)] > worth_[size_t(b)]; });
        std::sort(old.begin(), old.end(), [&](int a, int b) { return worth_[size_t(a)] < worth_[size_t(b)]; });
        next.clear();
        int places = int(free_.size()) - coming;                        // below 0: so many of the old have to go for those on their way
        for (size_t k = 0; k < away.size(); ++k) {
            const size_t o = size_t(std::max(0, -(places - 1)));        // which of the old would have to go for this one
            if (places <= 0 && (o - 1 >= old.size() || !less(old[o - 1], away[k]))) { starved = int(away.size() - k); break; }
            --places, ++missing;
            next.push_back(away[k]);
        }
        for (size_t i = 0; next.empty() && places > 0 && coming + int(next.size()) < ahead && i < state_.size(); ++i) if (state_[i] == State::Away) next.push_back(int32_t(i)), i = state_.size();
    }
    int32_t take() {                                    // a loader takes the first
        if (next.empty()) return -1;
        const int32_t i = next.front();
        next.erase(next.begin()), state_[size_t(i)] = State::Coming;
        return i;
    }
    // It has come: true if there is a place for it; `gone` is what had to go for it, or -1. Else it is away again.
    bool put(size_t i, int32_t& gone) {
        gone = -1;
        if (free_.empty()) {
            for (size_t k = 0; k < state_.size(); ++k) if (state_[k] == State::Here && (gone < 0 || worth_[k] < worth_[size_t(gone)])) gone = int32_t(k);
            if (gone < 0 || !less(gone, int32_t(i))) return gone = -1, state_[i] = State::Away, false;
            free_.push_back(place_[size_t(gone)]), place_[size_t(gone)] = -1, state_[size_t(gone)] = State::Away;
        }
        place_[i] = free_.back(), free_.pop_back(), state_[i] = State::Here;
        return true;
    }

private:
    bool less(int32_t old, int32_t wanted) const { return worth_[size_t(old)] * 2 < worth_[size_t(wanted)]; }
    std::vector<State> state_;
    std::vector<int32_t> place_, free_;
    std::vector<float> now_, worth_;                    // in this picture; and lately
};
}  // namespace render
