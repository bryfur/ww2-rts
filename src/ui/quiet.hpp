// Quiet times: what makes the clock stop that he has let run on with N, looking down on the map. Seen from the player's country and only from what he
// may know, once for every hour of the war, so that nothing is passed however many hours go by between two pictures. Knows no window; the hand and the
// picture are in quiet.cpp. The papers on his desk are watched there too: Game::papers.
#pragma once
#include "campaign/campaign.hpp"
#include "slips.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <string>

namespace ui {
// What has happened, for the table in slips.hpp. Of what patrols and raids bring home (src/campaign/quiet.cpp) by its words.
inline Matter fromTheLine(const std::string& t) {
    auto has = [&](const char* w) { return t.find(w) != std::string::npos; };
    if (has("the enemy is gathering opposite us") || has("An attack may come") || has("They expect to attack")) return Matter::Gathering;
    if (t.starts_with("A raid on the ") || t.starts_with("An enemy raid by night")) return Matter::Raid;
    if (has(": a weak spot in the enemy line")) return Matter::ThinPlace;
    if (has(" has left its position ")) return Matter::PatrolNews;
    if (has("What should it do?") || has("have been in the line too long") || has("are tired of the work") || has("it has nothing more to gain from what it is doing")) return Matter::QuietFront;       // an army asks what to do
    return Matter::OwnRaid;
}
// An army of his that asks: an attack he has drawn (it has a phase) and a course of its staff are not the same.
inline Matter matterOf(const campaign::Hq& q) {
    using campaign::Hq;
    if (q.ended == Hq::CutOff) return Matter::ShutIn;
    if (q.phase == Hq::Stands) return Matter::AttackStands;
    if (q.wants == Hq::Pressed) return q.phase == Hq::Goes ? Matter::FlankBare : Matter::ShutIn;
    if (q.wants == Hq::Chance) return q.phase == Hq::Goes ? Matter::WayOpen : Matter::PocketBeside;
    return q.wants == Hq::HeldUp ? Matter::HeldUp : Matter::ArmyAsks;
}
inline Matter matterOf(const campaign::Campaign& c, const campaign::Event& e) {
    if (e.what == campaign::Event::Asks && c.waits && e.hq >= 0) return matterOf(c.hqs[size_t(e.hq)]);
    if (e.what == campaign::Event::Line) return fromTheLine(e.text);
    if (e.what == campaign::Event::Front) return e.text.find(" are surrounded ") != std::string::npos ? Matter::ShutIn : e.text.find(" no front any more and halt") != std::string::npos ? Matter::FrontGone : Matter::FrontThin;
    return Matter::kAll;
}

class Quiet {
public:
    enum Kind : uint8_t { None, War, Attacked, Lost, Town, Asked, Arrived, Finished, Ready, Falls, Raid, kKinds };
    struct Why { Kind kind = None; std::string text; int32_t cell = -1; explicit operator bool() const { return kind != None; } };

    void begin(const campaign::Campaign& c, uint8_t me) {
        near_ = around(c, me), war_ = &c, at_ = c.hour, me_ = me, heard_ = c.events.size(), ours_.assign(c.units.size(), 0), staffs_.assign(c.hqs.size(), 0), attacked_.clear();
        for (size_t i = 0; i < c.units.size(); ++i) ours_[i] = mark(c.units[i]);
        for (size_t i = 0; i < c.hqs.size(); ++i) staffs_[i] = c.hqs[i].orderIn >= 0;
        fleets_.assign(c.sea.squadrons.size(), 0);
        for (size_t i = 0; i < c.sea.squadrons.size(); ++i) fleets_[i] = mark(c.sea.squadrons[i]);
        for (auto& u : c.units) if (against(c, u)) attacked_.insert(u.assault);
        ready_.clear(), readyAt_ = -1000, fought_.clear(), moved_ = c.hour - 24, owner_ = c.owner;
    }
    // After every hour. The most pressing of what this hour has brought.
    Why hour(const campaign::Campaign& c) {
        using namespace campaign;
        Why best;
        at_ = c.hour, great_ = false;
        auto say = [&](Kind k, std::string t, int32_t cell) { if (!best || k < best.kind) best = {k, std::move(t), cell}; };
        for (; heard_ < c.events.size(); ++heard_) {
            const Event& e = c.events[heard_];
            if (!c.hears(me_, e)) continue;
            const bool mine = e.nation == me_, foe = c.enemies(me_, e.nation);
            const bool word = e.what == Event::Note || e.what == Event::War || e.what == Event::Demand;        // what governments say and do; ships and towns only when all of Europe talks of them
            // How a stranger orders his army; and what he has signed himself two weeks ago, now that it is done.
            const bool arms = e.what == Event::Note && c.cabinets && std::any_of(c.cabinets.data->acts.begin(), c.cabinets.data->acts.end(), [&](auto& r) { return e.nation == me_ ? !r.text.empty() && e.text == r.text : r.army && r.text == e.text; });
            great_ |= e.weight >= 3 || (e.weight == 2 && word && (!arms || heed(Matter::StrangersArmy) != Heed::Noted) && (e.other == me_ || near_ >> e.nation & 1));
            if (e.what == Event::War || e.what == Event::Demand) say(War, e.text, e.cell);
            else if (e.what == Event::Fallen) say(Falls, c.nations[e.nation].name + " stops fighting", e.cell);
            else if (e.what == Event::TownFalls && foe && e.other == me_) say(Town, e.text, e.cell);
            else if (!mine) continue;
            else if (e.what == Event::Note && e.unit >= 0 && c.displaced(c.units[size_t(e.unit)]) && std::none_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == me_ && u.bound >= 0; })) say(Finished, "All the divisions you moved have reached their new garrisons", e.cell);
            else if (e.what == Event::Lost || e.what == Event::Interned) say(Lost, e.text, e.cell);
            // What waits for the evening stops the days when its slip comes; and what has been answered for him already asks no more.
            else if (e.what == Event::Asks && (!c.waits || (e.hq >= 0 && c.hqs[size_t(e.hq)].wants != Hq::Nothing && heed(matterOf(c, e)) > Heed::Waits))) say(Asked, e.text, e.cell);
            else if (e.what == Event::Front && heed(matterOf(c, e)) != Heed::Noted) say(Asked, e.text, e.cell);
            else if (const Heed k = heed(fromTheLine(e.text)); e.what == Event::Line && (e.weight > 1 || e.cell < 0) && (k == Heed::Stops || k == Heed::Told)) say(Asked, e.text, e.cell);          // quiet.cpp: patrols have found something, or his raid is back
            else if (e.what == Event::Stuck) say(Finished, e.text, e.cell);
            else if (e.what == Event::Done && ((e.hq >= 0 && c.hqs[size_t(e.hq)].held) || (e.unit >= 0 && c.units[size_t(e.unit)].held))) say(Finished, e.text, e.cell);
            else if ((e.what == Event::Arrives || e.what == Event::Done) && e.unit >= 0 && size_t(e.unit) >= ours_.size() && c.units[size_t(e.unit)].nation == me_) ready_.push_back(e.unit);
        }
        // Orders of his that have reached those they are for, and divisions that can fight from now on.
        ours_.resize(c.units.size(), 0), staffs_.resize(c.hqs.size(), 0);
        for (size_t i = 0; i < c.hqs.size(); ++i) {
            const Hq& q = c.hqs[i];
            const uint8_t now = q.orderIn >= 0;
            if (q.nation == me_ && q.held && staffs_[i] && !now) say(Arrived, q.name + " has received its orders", q.cell);
            staffs_[i] = now;
        }
        fleets_.resize(c.sea.squadrons.size(), 0);
        for (size_t i = 0; i < c.sea.squadrons.size(); ++i) {   // his ships: the order is there; they lie in a port again
            const navy::Squadron& q = c.sea.squadrons[i];
            const uint8_t now = mark(q), was = fleets_[i];
            fleets_[i] = now;
            if (q.nation != me_ || !q.held || q.ships.empty()) continue;
            if ((was & 1) && !(now & 1)) say(Arrived, q.name + " has received its orders", q.path.empty() ? -1 : c.ground->cellAt(q.path[0].x, q.path[0].y));
            if ((was & 2) && q.port >= 0) say(Finished, q.name + " is back in port at " + c.sea.book->ports[size_t(q.port)].name, c.ground->cellAt(c.sea.book->ports[size_t(q.port)].at.x, c.sea.book->ports[size_t(q.port)].at.y));
        }
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            const uint8_t now = mark(u), was = ours_[i];
            if (u.nation == me_ && u.held && (was & 1) && !(now & 1)) say(Arrived, u.name + " has received its orders", u.cell);
            if (u.nation == me_ && (was & 2) && !(now & 2) && !u.gone_()) ready_.push_back(int(i));
            ours_[i] = now;
            if (!against(c, u)) continue;
            // An attack where none has been near by for a day; the next ones of the same battle are no news.
            const bool fresh = attacked_.insert(u.assault).second && std::none_of(fought_.begin(), fought_.end(), [&](auto& f) { return c.hour - f.second < 24 && c.ground->metres(f.first, u.assault) < kNear; });
            fought_[u.assault] = c.hour;
            if (fresh) say(Attacked, "The enemy attacks " + where(c, u.assault), u.assault);
        }
        std::erase_if(fought_, [&](auto& f) { return c.hour - f.second >= 24; });
        // When an army is called up a division is ready every few hours: they are told together, the first at once and the next no sooner than three days after.
        std::erase_if(ready_, [&](int i) { return c.units[size_t(i)].gone_(); });
        if (heed(Matter::DivisionReady) == Heed::Noted) ready_.clear();
        if (!ready_.empty() && c.hour - readyAt_ >= 72) {
            const auto& u = c.units[size_t(ready_[0])];
            if (say(Ready, ready_.size() == 1 ? u.name + " is ready" : ready_.size() == 2 ? u.name + " and " + c.units[size_t(ready_[1])].name + " are ready" : u.name + " and " + std::to_string(ready_.size() - 1) + " more are ready", u.cell); best.kind == Ready) readyAt_ = c.hour, ready_.clear();
        }
        std::erase_if(attacked_, [&](int32_t cell) { return std::none_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.assault == cell && against(c, u); }); });
        for (size_t i = 0; i < owner_.size(); ++i) if (const uint8_t was = owner_[i], now = c.owner[i]; was != now) {      // from us to them, or back; what friends hand over is no front
            owner_[i] = now;
            if ((was == me_ && c.enemies(me_, now)) || (now == me_ && c.enemies(me_, was))) moved_ = c.hour;
        }
        return best;
    }
    // Whether a front of his moves, or a division of his attacks: then N goes by the day and not by the month.
    bool moving(const campaign::Campaign& c) const {
        if (!c.war(me_)) return false;
        if (c.hour - moved_ < 24) return true;
        return std::any_of(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == me_ && !u.gone_() && u.assault >= 0; });
    }

    const campaign::Campaign* war() const { return war_; }
    bool great() const { return great_; }                       // this hour has brought news that a head of government is woken for: of his own country, of his neighbours, friends and enemies
    int at() const { return at_; }                              // the hour it has seen last

private:
    const campaign::Campaign* war_ = nullptr;
    uint64_t near_ = 0;                                         // countries: ours, those we border on, those that look to us or we to them, those we fear or that fear us
    bool great_ = false;
    static uint64_t around(const campaign::Campaign& c, uint8_t me) {
        uint64_t to = 1ull << me;
        const auto& g = *c.ground;
        for (int q : g.landCells) if (c.owner[size_t(q)] == me) for (int d = 0; d < 8; ++d) if (const int o = g.step(q, d); o >= 0 && c.owner[size_t(o)] < 64) to |= 1ull << c.owner[size_t(o)];
        if (!c.cabinets) return to;
        const auto& all = c.cabinets.data->powers;
        const int us = c.cabinets.power[me];
        // Whom a looks to, or has learnt to fear by so many points at least (5 is what everybody has of everybody); and whoever's fleet and money weigh in all of Europe.
        auto minds = [&](int a, int b, int least) {
            const auto& p = all[size_t(a)];
            return std::find(p.leans.begin(), p.leans.end(), b) != p.leans.end() || std::any_of(p.wary.begin(), p.wary.end(), [&](auto& w) { return w.first == b && w.second >= least; });
        };
        for (size_t n = 1; us >= 0 && n < c.nations.size() && n < 64; ++n) if (const int p = c.cabinets.power[n]; p >= 0 && p != us && (minds(us, p, 1) || minds(p, us, 10) || all[size_t(p)].weight >= 20)) to |= 1ull << n;
        return to;
    }
    int at_ = -1;
    uint8_t me_ = 0;
    size_t heard_ = 0;
    std::vector<uint8_t> ours_, staffs_, fleets_;               // of a unit: 1 an order on its way, 2 not yet fit to fight; of a squadron: 1 the same, 2 at sea
    static constexpr double kNear = 80000;                      // metres: about an army's front
    std::map<int32_t, int32_t> fought_;                         // [square of ours]: when it was last under attack
    std::vector<int> ready_;                                    // units fit to fight of which he has not been told
    int32_t readyAt_ = -1000;
    std::set<int32_t> attacked_;                                // squares of ours under attack
    int32_t moved_ = 0;                                         // the last hour in which land changed hands
    std::vector<uint8_t> owner_;
    static uint8_t mark(const navy::Squadron& q) { return uint8_t((q.nextIn >= 0) | q.sea() << 1); }
    static uint8_t mark(const campaign::Unit& u) { return uint8_t((u.nextTarget >= 0 || u.nextIn > 0) | (u.state == campaign::State::Mobilising || u.afoot) << 1); }           // out in peace with a third of its men is not ready
    static std::string where(const campaign::Campaign& c, int cell) { const std::string p = c.place(cell); return p.find(' ') == std::string::npos ? "at " + p : p; }
    bool against(const campaign::Campaign& c, const campaign::Unit& u) const {
        if (u.assault < 0 || u.gone_() || !c.enemies(me_, u.nation)) return false;
        return std::any_of(c.units.begin(), c.units.end(), [&](auto& o) { return o.nation == me_ && o.cell == u.assault && o.inField(); });
    }
};
}  // namespace ui
