// The account of one war of the player's: when it began, whom it was against, what had been lost before it, and how it ended. One war at a time: whoever was
// beaten in an earlier one stays an enemy on paper and has no part in the next. Knows no window; the sheet is Ui::overSheet().
#pragma once
#include "campaign/campaign.hpp"

namespace ui {
struct Account {
    enum End : int { None, Fell, Armistice, Peace, Won };       // our army is gone; the shooting stops where all stand; at least one signed for terms; all are beaten
    bool open = false;                                          // it goes on
    int end = None;                                             // how the last one ended
    Nations foes;                                               // who fought us in it, by country
    Nations paper;                                              // enemies already beaten when it began
    int from = -1, until = -1;                                  // hours
    struct Cost { int64_t dead = 0, prisoners = 0, tanks = 0, planes = 0; } before;
    // The last war that is over, as the sheet tells it: another may have begun before he has read it.
    struct Closed { int end = None, from = -1, until = -1; Nations foes; Cost lost; int days() const { return std::max(1, (until - from) / 24 + 1); } } closed;

    static Cost cost(const campaign::Nation& n) { return {n.dead, n.prisoners, n.tanksLost, n.planesLost}; }
    static Nations live(const std::vector<campaign::Nation>& all, uint8_t me) {         // enemies who still fight
        Nations l;
        for (size_t i = 1; i < all.size() && i < 64; ++i) if (!all[i].fallen) l |= all[me].foes & Nations{i};
        return l;
    }
    static bool fighting(const std::vector<campaign::Nation>& all, uint8_t one = 0) {   // does anybody still fight, or: does this one
        for (size_t i = 1; i < all.size() && i < 64; ++i) if ((!one || i == one) && !all[i].fallen && live(all, uint8_t(i))) return true;
        return false;
    }
    // Once an hour. True when the war has just ended.
    bool step(const std::vector<campaign::Nation>& all, uint8_t me, int hour) {
        const campaign::Nation& us = all[me];
        const Nations now = live(all, me);
        if (!open) {
            if (!now || us.fallen) return false;
            const bool first = from < 0;                        // or a war opened from a file that knew no accounts
            open = true, end = None, foes = now, paper = us.foes & ~now, from = first && us.warSince >= 0 ? us.warSince : hour, until = -1, before = first ? Cost{} : cost(us);
            return false;
        }
        foes |= us.foes & ~paper;
        if (us.fallen) end = us.foes ? Fell : Armistice;
        else if (now & foes) return false;
        else {
            end = Won;
            for (size_t i = 1; i < all.size() && i < 64; ++i) if (foes.has(i) && !all[i].fallen && !us.foes.has(i)) end = Peace;
        }
        open = false, until = hour;
        close(cost(us));
        return true;
    }
    void close(const Cost& now) { closed = {end, from, until, foes, {now.dead - before.dead, now.prisoners - before.prisoners, now.tanks - before.tanks, now.planes - before.planes}}; }
    int days() const { return std::max(1, (until - from) / 24 + 1); }
};
}  // namespace ui
