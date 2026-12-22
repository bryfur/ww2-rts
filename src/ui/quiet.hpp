// Quiet times: what makes the clock stop that he has let run on with N, looking down on the map. Seen from the player's country and only from what he
// may know, once for every hour of the war, so that nothing is passed however many hours go by between two pictures. Knows no window; the hand and the
// picture are in quiet.cpp. The papers on his desk are watched there too: Game::papers.
#pragma once
#include "campaign/campaign.hpp"
#include <algorithm>
#include <set>
#include <string>

namespace ui {
class Quiet {
public:
    enum Kind : uint8_t { None, War, Attacked, Lost, Town, Asked, Arrived, Finished, Ready, Falls, Raid, kKinds };
    struct Why { Kind kind = None; std::string text; int32_t cell = -1; explicit operator bool() const { return kind != None; } };

    void begin(const campaign::Campaign& c, uint8_t me) {
        me_ = me, heard_ = c.events.size(), ours_.assign(c.units.size(), 0), staffs_.assign(c.hqs.size(), 0), attacked_.clear();
        for (size_t i = 0; i < c.units.size(); ++i) ours_[i] = mark(c.units[i]);
        for (size_t i = 0; i < c.hqs.size(); ++i) staffs_[i] = c.hqs[i].orderIn >= 0;
        for (auto& u : c.units) if (against(c, u)) attacked_.insert(u.assault);
        moved_ = c.hour, held_ = count(c);
    }
    // After every hour. The most pressing of what this hour has brought.
    Why hour(const campaign::Campaign& c) {
        using namespace campaign;
        Why best;
        auto say = [&](Kind k, std::string t, int32_t cell) { if (!best || k < best.kind) best = {k, std::move(t), cell}; };
        for (; heard_ < c.events.size(); ++heard_) {
            const Event& e = c.events[heard_];
            if (!c.hears(me_, e)) continue;
            const bool mine = e.nation == me_, foe = c.enemies(me_, e.nation);
            if (e.what == Event::War || e.what == Event::Demand) say(War, e.text, e.cell);
            else if (e.what == Event::Fallen) say(Falls, c.nations[e.nation].name + " gives up", e.cell);
            else if (e.what == Event::TownFalls && foe && e.other == me_) say(Town, e.text, e.cell);
            else if (!mine) continue;
            else if (e.what == Event::Lost || e.what == Event::Interned) say(Lost, e.text, e.cell);
            else if (e.what == Event::Asks) say(Asked, e.text, e.cell);
            else if (e.what == Event::Stuck) say(Finished, e.text, e.cell);
            else if (e.what == Event::Done && ((e.hq >= 0 && c.hqs[size_t(e.hq)].held) || (e.unit >= 0 && c.units[size_t(e.unit)].held))) say(Finished, e.text, e.cell);
            else if ((e.what == Event::Arrives || e.what == Event::Done) && e.unit >= 0 && size_t(e.unit) >= ours_.size()) say(Ready, e.text, e.cell);
        }
        // Orders of his that have reached those they are for, and divisions that can fight from now on.
        ours_.resize(c.units.size(), 0), staffs_.resize(c.hqs.size(), 0);
        for (size_t i = 0; i < c.hqs.size(); ++i) {
            const Hq& q = c.hqs[i];
            const uint8_t now = q.orderIn >= 0;
            if (q.nation == me_ && q.held && staffs_[i] && !now) say(Arrived, q.name + " has its orders", q.cell);
            staffs_[i] = now;
        }
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            const uint8_t now = mark(u), was = ours_[i];
            if (u.nation == me_ && u.held && (was & 1) && !(now & 1)) say(Arrived, u.name + " has its orders", u.cell);
            if (u.nation == me_ && (was & 2) && !(now & 2) && !u.gone_()) say(Ready, u.name + " is ready", u.cell);
            ours_[i] = now;
            if (against(c, u) && attacked_.insert(u.assault).second) say(Attacked, "We are attacked " + where(c, u.assault), u.assault);
        }
        std::erase_if(attacked_, [&](int32_t cell) { return std::none_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.assault == cell && against(c, u); }); });
        if (const int64_t now = count(c); now != held_) held_ = now, moved_ = c.hour;
        return best;
    }
    // Whether a front of his moves, or a division of his attacks: then N goes by the day and not by the month.
    bool moving(const campaign::Campaign& c) const {
        if (!c.war(me_)) return false;
        if (c.hour - moved_ < 24) return true;
        return std::any_of(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == me_ && !u.gone_() && u.assault >= 0; });
    }

private:
    uint8_t me_ = 0;
    size_t heard_ = 0;
    std::vector<uint8_t> ours_, staffs_;                        // of a unit: 1 an order on its way, 2 not yet fit to fight
    std::set<int32_t> attacked_;                                // squares of ours under attack
    int32_t moved_ = 0;                                         // the last hour in which land changed hands
    int64_t held_ = 0;
    static uint8_t mark(const campaign::Unit& u) { return uint8_t((u.nextTarget >= 0 || u.nextIn > 0) | (u.state == campaign::State::Mobilising) << 1); }
    static std::string where(const campaign::Campaign& c, int cell) { const std::string p = c.place(cell); return p.find(' ') == std::string::npos ? "at " + p : p; }
    bool against(const campaign::Campaign& c, const campaign::Unit& u) const {
        if (u.assault < 0 || u.gone_() || !c.enemies(me_, u.nation)) return false;
        return std::any_of(c.units.begin(), c.units.end(), [&](auto& o) { return o.nation == me_ && o.cell == u.assault && o.inField(); });
    }
    // A number that changes when land goes from us to them or back.
    int64_t count(const campaign::Campaign& c) const {
        int64_t n = 0;
        for (size_t i = 0; i < c.owner.size(); ++i) if (c.owner[i] == me_) n += int64_t(i) + 1;
        return n;
    }
};
}  // namespace ui
