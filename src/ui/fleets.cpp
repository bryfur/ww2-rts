// The navy in the player's hand: his fleets on the left paper with what the war at sea is about on top of it, one fleet with its ships, and the slip on which it is given a task and a sea.
// The gesture is that of the armies: take it in hand, choose what it shall do, click a stretch of sea or draw one, approve. What there is to know comes from src/navy/layer/fleets.cpp;
// single squadrons and their orders are sea.cpp. docs/sea-and-air.md.
#include "calendar.hpp"
#include "saying.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using navy::Charge, navy::Risk, navy::Standing, navy::Waters;
constexpr float kEdge = 12, kSlip = 330;
static const struct { Charge what; const char* word; const char* hint; } kTasks[] = {
    {Charge::Convoys, "Convoys", "Bring our merchant ships through"}, {Charge::Hunters, "Submarines", "Hunt the enemy's submarines"}, {Charge::Battle, "Battle", "Look for the enemy's fleet and fight it"},
    {Charge::Blockade, "Blockade", "Close a sea: stop every ship that sails for the enemy"}, {Charge::Raid, "Trade war", "Sink the enemy's merchant ships"}, {Charge::Threat, "Threat", "Stay in harbour as a threat, and sail when the odds are ours"},
    {Charge::Lay, "Lay mines", "Mines on the enemy's lanes"}, {Charge::Sweep, "Sweep mines", "Clear mines from our lanes"}, {Charge::Landing, "Landing", "Bring troops ashore and cover them with guns"}};
static const char* const kRisk[] = {"careful", "usual", "at any cost"};
std::string cut(Paint& p, std::string t, float size, float room) {
    auto wide = [&](const std::string& u) { return p.t.width(u, {size * p.s, 0, 0, 0.012f, Text::Sign}); };
    if (wide(t) <= room) return t;
    while (t.size() > 4 && wide(t + "\u2026") > room) chop(t);
    while (!t.empty() && (t.back() == ' ' || t.back() == ',' || t.back() == '.')) t.pop_back();
    return t + "\u2026";
}
std::string fitting(Paint& p, std::string t, float size, float room) {
    for (int k = 0; k < 2 && p.t.width(t, {size * p.s, 0, 0, 0.012f, Text::Sign}) > room; ++k) t = orderBrief(t);
    return cut(p, t, size, room);
}
static float wide(Paint& p, const std::string& t, float size) { return p.t.width(t, {size * p.s, 0, 0, 0.012f, Text::Sign}); }
static std::string tons(int64_t t) { return t >= 1000000 ? say("%.1f million tons", double(t) / 1e6) : thousands(t >= 10000 ? t / 1000 * 1000 : t / 100 * 100) + " tons"; }

void Ui::gaugeOf(Paint& p, Rect r, float share) const {
    share = std::clamp(share, 0.0f, 1.0f);
    const float mid = (r.y0 + r.y1) / 2, s = p.s;
    if (share >= 0.9f) return p.t.box(r.x0, mid - 1 * s, r.x0 + (r.x1 - r.x0) * share, mid + 1 * s, alpha(kInk, 0.30f));
    p.t.box(r.x0, r.y0 + s, r.x1, r.y1 - s, alpha(kInk, 0.13f)), p.t.box(r.x0, r.y0 + s, r.x0 + (r.x1 - r.x0) * share, r.y1 - s, share < 0.5f ? kRed : share < 0.8f ? kAmber : kWell);
}
int Ui::openFleet(const app::Game& g) const { return g.war && g.war->sea && aloft_ && g.formations.empty() && g.squadron < 0 && fleet_ >= 0 && size_t(fleet_) < g.war->sea.fleets.size() && g.war->sea.fleets[size_t(fleet_)].nation == g.nation ? fleet_ : -1; }
void Ui::takeFleet(app::Game& g, int fleet) {
    fleet_ = fleet, seaPick_.clear(), giving_ = false, seaTop_ = 0, tool_ = Tool::None, seaDraws_ = false;
    if (fleet < 0) return;
    g.formations.clear(), g.squadron = -1, offers_.clear(), waters_ = true, skies_ = countries_ = false, sound::play(sound::Cue::Paper);
}
// Worked out once an hour, and when something was ordered.
void Ui::seaNow(const app::Game& g) {
    const bool open = waters_ && papers_;                       // with the page shut only what the map needs
    if (fleetsAt_ == g.war->hour && fleetsWar_ == g.wars && (seaWhole_ || !open)) return;
    if (fleetsWar_ != g.wars) fleet_ = -1, standings_.clear(), seaPick_.clear(), notNow_.clear();
    fleetsAt_ = g.war->hour, fleetsWar_ = g.wars;
    fleetRows_ = app::fleetRows(g), seaConvoys_ = app::seaConvoys(g);
    if (seaWhole_ = open || seaPage_; !seaWhole_) return;
    seaBooks_ = app::seaBooks(g), seaLanes_ = app::seaLanes(g), seaIdeas_ = app::fleetIdeas(g);
    std::erase_if(seaIdeas_, [&](auto& i) { auto it = notNow_.find(i.why); return it != notNow_.end() && g.war->hour - it->second < 24 * 7; });
    // Where merchant ships went down in the last ten days, as far as the diary of both sides says.
    sunkAt_.clear();
    const auto& all = g.war->events;
    std::vector<std::string> flags;                             // "A British ship of ...": of ours, or of a friend's
    for (size_t n = 1; n < g.war->nations.size(); ++n) if (int(n) == g.nation || g.war->friends(g.nation, uint8_t(n))) flags.push_back("A " + people(g.war->nations[n].name) + " ship");
    for (size_t i = all.size(); i-- > 0 && g.war->hour - all[i].hour < 240;) if (const auto& e = all[i]; e.what == campaign::Event::Sea && e.cell >= 0 && g.war->hears(g.nation, e) && e.text.find(" tons ") != std::string::npos)
        sunkAt_.push_back({{g.war->ground->mapX(e.cell), g.war->ground->mapY(e.cell)}, std::any_of(flags.begin(), flags.end(), [&](auto& f) { return e.text.rfind(f, 0) == 0; })});
}
Standing Ui::fleetOrder(const app::Game& g, int fleet) const { auto it = standings_.find(fleet); return it != standings_.end() ? it->second : g.war->sea.fleets[size_t(fleet)].order; }

// ---- Where: a click or a stroke -------------------------------------------------------------------------------
static Waters seaRound(const app::Game& g, Spot at) {
    const navy::Point p{int32_t(at.x), int32_t(at.y)};
    const auto& book = *g.war->sea.book;
    if (const int i = book.sea(p); i >= 0) return book.seas[size_t(i)];
    return {{p}, 120000, ""};
}
static Waters drawn(const app::Game& g, const std::vector<Spot>& raw) {
    const double all = length(raw);
    if (raw.size() < 2 || all < 25000) return seaRound(g, raw.empty() ? Spot{} : raw[0]);
    Waters w;
    if (std::hypot(raw.front().x - raw.back().x, raw.front().y - raw.back().y) < all * 0.22) {       // a ring: all that lies in it
        double x = 0, y = 0, far = 0;
        for (auto& s : raw) x += s.x / double(raw.size()), y += s.y / double(raw.size());
        for (auto& s : raw) far += std::hypot(s.x - x, s.y - y) / double(raw.size());
        w.line = {{int32_t(x), int32_t(y)}}, w.reach = int32_t(std::clamp(far, 40000.0, 500000.0));
        return w;
    }
    for (auto& s : thin(raw, std::max(6000.0, all / 60))) w.line.push_back({int32_t(s.x), int32_t(s.y)});
    w.reach = int32_t(std::clamp(all * 0.12, 45000.0, 90000.0));
    return w;
}
// What this fleet would most likely do there: its boats sink trade, its escorts guard, its great ships fight.
static Charge likely(const app::Game& g, int fleet, const Waters& w) {
    const auto& n = g.war->sea;
    int boats = 0, small = 0, great = 0, sweep = 0;
    for (auto& q : n.squadrons) if (q.fleet == fleet) for (int i : q.ships) { const auto k = n.ships[size_t(i)].kind; boats += k == navy::Kind::Submarine, small += k == navy::Kind::Destroyer || k == navy::Kind::Escort || k == navy::Kind::TorpedoBoat, great += k <= navy::Kind::Cruiser, sweep += k == navy::Kind::Minesweeper; }
    if (boats > small + great * 2) return Charge::Raid;
    if (sweep > small + great) return Charge::Sweep;
    const int ours = g.war->tradeAt(w, g.nation, false), theirs = g.war->tradeAt(w, g.nation, true);
    if (small > great * 2 && ours > theirs) return Charge::Convoys;
    return theirs > ours * 2 ? Charge::Blockade : Charge::Battle;
}
void Ui::giveSeaTo(app::Game& g, const Waters& w) {
    const int f = openFleet(g);
    if (f < 0) return;
    if (!g.war->sea.book->water.open(w.middle()) && g.war->sea.book->water.nearest(w.middle(), std::max(4, w.reach / 4000)) < 0) { refusal_ = "There is no sea there", refusedAt_ = -1; return; }
    Standing o = fleetOrder(g, f);
    o.where = w;
    if (seaWhat_ != Charge::None) o.what = seaWhat_;
    else if (o.what == Charge::None || o.what == Charge::Threat) o.what = likely(g, f, w);
    standings_[f] = o, seaWhat_ = Charge::None, tool_ = Tool::None, sound::play(sound::Cue::Pencil);
}
bool Ui::fleetPoint(app::Game& g, float x, float y) {
    Spot at;
    if (openFleet(g) < 0) return false;
    if (view_ && view_->pick(x, y, at.x, at.y)) giveSeaTo(g, seaRound(g, at));
    return true;
}
bool Ui::signFleet(app::Game& g) {
    const int f = openFleet(g);
    auto it = f < 0 ? standings_.end() : standings_.find(f);
    if (it == standings_.end()) return false;
    const auto e = g.war->orderFleet(f, it->second);
    if (!e.ok) { refusal_ = capital(e.no), refusedAt_ = -1; return true; }
    const Standing o = it->second;
    standings_.erase(it), fleetsAt_ = -1;
    const auto& t = g.war->sea.fleets[size_t(f)];
    const navy::Point m = o.where ? o.where.middle() : g.war->sea.book->ports[size_t(std::max(0, t.base))].at;
    news_.push_back({g.war->hour, t.name + ": " + app::fleetSentence(o), 0, 1, true, {double(m.x), double(m.y)}});
    g.report("fleet " + t.name + ": " + app::fleetSentence(o)), sound::play(sound::Cue::Stamp), did("navy");
    if (openFleet(g) == f && !giving_) fleet_ = -1, tool_ = Tool::None;         // signed, and out of his hand: its slip would lie over whatever he opens next
    return true;
}
bool Ui::leaveFleet(app::Game& g) {
    const int f = openFleet(g);
    if (f < 0) return false;
    standings_.erase(f), tool_ = Tool::None;
    if (g.war->sea.fleets[size_t(f)].order.what != Charge::None) g.war->sea.leave(f), g.report("fleet " + g.war->sea.fleets[size_t(f)].name + ": its staff leads it"), sound::play(sound::Cue::Pencil);
    fleetsAt_ = -1;
    return true;
}
void Ui::giveShips(app::Game& g, int to) {                      // the squadrons he has ticked; -1: to a fleet of their own
    auto& n = g.war->sea;
    if (seaPick_.empty()) return;
    std::string who;
    int ships = 0;
    if (to < 0) { const std::string name = app::freshName(g); const int k = *seaPick_.begin(), home = n.squadrons[size_t(k)].home; to = n.raise(g.nation, name, home >= 0 && !n.book->ports[size_t(home)].station ? home : n.fleets[size_t(std::max(0, fleet_))].base); }
    for (int k : seaPick_) who = n.squadrons[size_t(k)].name, ships += n.fit(n.squadrons[size_t(k)]), n.hand(k, to, true);
    const std::string what = seaPick_.size() == 1 ? who : say("%zu squadrons with %d ships", seaPick_.size(), ships);
    news_.push_back({g.war->hour, n.fleets[size_t(to)].name + ": " + what + (seaPick_.size() == 1 ? " joins it." : " join it."), 0, 1, false, {}});
    g.report("fleet " + n.fleets[size_t(to)].name + ": given " + what);
    seaPick_.clear(), giving_ = false, fleetsAt_ = -1, takeFleet(g, to), sound::play(sound::Cue::Stamp);
}

// ---- The left paper -------------------------------------------------------------------------------------------
// Laid out before the sheet is drawn, so that it is as long as it has to be.
float Ui::layFleets(Paint& p, app::Game& g, float width, float most) {
    seaNow(g);
    seaItems_.clear();
    const float s = p.s, l = std::max(1.0f, s), inner = width - 24 * s;
    auto item = [&](float h, std::function<void(float x, float y, float r)> draw) { seaItems_.push_back({h * s, std::move(draw)}); };
    auto rule = [&] { item(9, [&p, s, l](float x, float y, float r) { p.t.box(x, y + 4 * s, r, y + 4 * s + l, kRule); }); };
    const auto& n = g.war->sea;
    const int open = openFleet(g);
    if (open < 0 && harbours_) { item(22, [this, &p, s](float x, float y, float r) { linkRow(p, {x - 7 * s, y, r + 7 * s, y + 21 * s}, "Back to all fleets", [this] { harbours_ = false; }, "fleets:all"); }); }
    if (open < 0 && !harbours_) {
        const bool war = g.war->war(g.nation);
        const auto& b = seaBooks_;
        auto fact = [&](const std::string& what, const std::string& value, float share, bool bad) {
            item(21, [this, &p, s, what, value, share, bad](float x, float y, float r) {
                const Rect row{x - 7 * s, y, r + 7 * s, y + 21 * s};
                if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f)), hint_ = "What comes by sea, what is sunk and what is built";
                p.sign(x, y + 15 * s, what, 13);
                const float gx = r - 44 * s;
                if (share >= 0) gaugeOf(p, {gx, y + 6 * s, r, y + 14 * s}, share);
                p.sign(share >= 0 ? gx - 7 * s : r, y + 15 * s, value, 13.5f, bad ? kRed : kInk, Right);
                hots_.push_back({row, [this] { seaPage_ = true, seaTab_ = 0, sound::play(sound::Cue::Paper); }, {}, "sea:books"});
            });
        };
        // The answer first: how much of what we live on gets through, and what runs short without it.
        std::vector<Figure> top;
        if (b.buys > 0) top.push_back({say("%d %%", int(b.gets * 100 / b.buys)), "of our imports arrive", b.gets * 100 < b.buys * 60});
        else if (b.plan > 0) { const float part = float(b.comes) / float(b.plan); top.push_back({say("%d %%", int(part * 100 + 0.5f)), "of our trade arrives", part < 0.6f}); }
        if (const auto k = std::find_if(b.goods.begin(), b.goods.end(), [](auto& q) { return q.vital; }); k != b.goods.end() && k->weeks < 104) { std::string t = k->name; t[0] = char(std::tolower(t[0])); top.push_back({k->weeks >= 10 ? say("%d months", int(k->weeks / 4.35 + 0.5)) : say("%d weeks", int(k->weeks + 0.5)), "of " + t + " without ships", k->weeks < 5}); }
        if (!top.empty()) item(43, [this, &p, s, top](float x, float y, float r) { figures(p, {x - 7 * s, y, r + 7 * s, y + 41 * s}, top, [this] { seaPage_ = true, seaTab_ = 0, sound::play(sound::Cue::Paper); }, "sea:books", "What comes by sea, what is sunk and what is built"); });
        if (war && !b.months.empty()) {
            const auto& m = b.months.back();
            static const char* const name[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
            if (m.sunk || m.built) fact(std::string("Ours sunk / built, ") + name[m.month % 12], thousands(m.sunk / 1000 * 1000) + " / " + thousands(m.built / 1000 * 1000), -1, m.sunk > m.built * 5 / 4 && m.sunk > 5000);
            if (m.theirs) fact("Sunk by our side", tons(m.theirs), -1, false);
        }
        if (g.war->drafting && !g.war->landId(g.nation).empty()) {                // yards.cpp
            yardsNow(g, false);
            int on = 0, soon = -1;
            for (size_t k = 0; k < yards_.docks.keels.size(); ++k) if (const auto& q = yards_.docks.keels[k]; q.state != campaign::Keel::Waits) { ++on; if (!q.stopped && (soon < 0 || q.need - q.work < yards_.docks.keels[size_t(soon)].need - yards_.docks.keels[size_t(soon)].work)) soon = int(k); }
            const std::string next = soon < 0 ? "" : "the " + keelName(g, yards_.docks.keels[size_t(soon)]) + " next";
            item(25, [this, &p, s, l, on, next](float x, float y, float r) {
                const Rect row{x, y + 2 * s, r, y + 23 * s};
                p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, over(row) ? 0.13f : 0.06f)), p.t.frame(row.x0, row.y0, row.x1, row.y1, l, alpha(kInk, 0.3f));
                p.sign(x + 7 * s, y + 17 * s, "Our yards", 13.5f), p.sign(r - 7 * s, y + 17 * s, fits(p, on ? say("%d ships", on) + (next.empty() ? "" : ", " + next) : "nothing on the slips", 12, r - x - 84 * s), 12, on ? kFaint : kRed, Right);
                if (over(row)) hint_ = "What lies on our slips, and what is laid down next";
                hots_.push_back({row, [this] { seaPage_ = true, seaTab_ = 4, sound::play(sound::Cue::Paper); }, {}, "sea:yards"});
            });
        }
        if (!seaIdeas_.empty()) {
            const app::FleetIdea i = seaIdeas_[0];
            const auto why = p.lines(i.why, 12.5f, inner - 16 * s), what = p.lines(i.what, 12.5f, inner - 16 * s);
            item(float(why.size() + what.size()) * 15 + 50, [this, &p, &g, s, i, why, what](float x, float y, float r) {
                const float h = (float(why.size() + what.size()) * 15 + 42) * p.s;
                p.t.box(x, y + 5 * s, r, y + 5 * s + h, alpha(kBlue, 0.07f)), p.t.box(x, y + 5 * s, x + 2.5f * s, y + 5 * s + h, kBlue);
                float ty = y + 20 * s;
                for (auto& t : why) p.sign(x + 10 * s, ty, t, 12.5f), ty += 15 * s;
                for (auto& t : what) p.sign(x + 10 * s, ty, t, 12.5f, kBlue), ty += 15 * s;
                button(p, {x + 10 * s, ty - 6 * s, x + 104 * s, ty + 14 * s}, "Look at it", 0, false, [this, &g, i] {
                    takeFleet(g, i.fleet), standings_[i.fleet] = i.order;
                    const auto m = i.order.where.middle();
                    g.lookAt(m.x, m.y, std::max(700e3, i.order.where.reach * 5.0));
                }, kBlue, "sea:idea");
                button(p, {x + 110 * s, ty - 6 * s, x + 172 * s, ty + 14 * s}, "Not now", 0, false, [this, i, h = g.war->hour] { notNow_[i.why] = h, fleetsAt_ = -1; }, alpha(kInk, 0.6f), "sea:notnow");
            });
        } else rule();
        // What all of them do alike is said once, over the list.
        const bool alike = fleetRows_.size() > 1 && std::all_of(fleetRows_.begin(), fleetRows_.end(), [&](auto& w) { return !w.ordered && !standings_.count(w.id) && (w.doing == fleetRows_[0].doing || w.distant); });
        item(18, [&p, s, alike, doing = alike ? fleetRows_[0].doing : std::string("Fleets")](float x, float y, float r) { p.sign(x, y + 13 * s, doing, 12, kFaint), p.sign(r, y + 13 * s, "ships fit to sail", 12, kFaint, Right); });
        const float high = alike ? 25 : 36;
        float used = 46 * s;
        for (auto& i : seaItems_) used += i.h;
        const size_t room = size_t(std::max(3.0f, (most - used - 24 * s) / (high * s)));
        seaTop_ = std::clamp(seaTop_, 0, std::max(0, int(fleetRows_.size()) - int(room)));
        for (size_t k = size_t(seaTop_); k < fleetRows_.size() && k < size_t(seaTop_) + room; ++k) item(high, [this, &p, &g, s, high, alike, w = fleetRows_[k]](float x, float y, float r) {
            const Rect row{x - 7 * s, y, r + 7 * s, y + high * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
            const float gx = r - 36 * s;
            const bool whole = w.fit * 10 >= w.all * 9;         // nothing to see to: the number alone
            p.sign(whole ? r : gx - 6 * s, y + 16 * s, say("%d", w.fit), 14, kInk, Right);
            if (!whole) gaugeOf(p, {gx, y + 7 * s, r, y + 15 * s}, float(w.fit) / float(std::max(1, w.all)));
            if (over({gx - 26 * s, y, r, y + 18 * s})) hint_ = say("%d of %d ships are fit to sail", w.fit, w.all);
            p.sign(x, y + 16 * s, cut(p, w.name + (alike && w.distant && w.name.find("verseas") == std::string::npos ? ", overseas" : ""), 14.5f, gx - 30 * s - x), 14.5f, w.ordered ? kBlue : kInk);
            if (!alike) p.sign(x, y + 30 * s, fitting(p, standings_.count(w.id) ? "In pencil: " + app::fleetSentence(standings_.at(w.id)) : w.doing, 11.5f, r - x), 11.5f, w.ordered ? kBlue : kFaint);
            hots_.push_back({row, [this, &g, w, view = p.v.camera.dist] { takeFleet(g, w.id); if (w.x && !w.distant && view > 2.6e6) g.lookAt(w.x, w.y, 1.5e6); }, [this](int d) { seaTop_ -= d; }, "fleet:" + w.name});
        });
        item(24, [this, &p, s](float x, float y, float r) { linkRow(p, {x - 7 * s, y + 3 * s, r + 7 * s, y + 23 * s}, "Every squadron, harbour by harbour", [this] { harbours_ = true, seaTop_ = 0; }, "sea:harbours"); });
        used = 46 * s;
        for (auto& i : seaItems_) used += i.h;
        photoItem(p, g, most - used, "ship");
    } else if (open >= 0) {
        const navy::Fleet& f = n.fleets[size_t(open)];
        const auto at = std::find_if(fleetRows_.begin(), fleetRows_.end(), [&](auto& w) { return w.id == open; });
        item(20, [this, &p, &g, s](float x, float y, float r) { linkRow(p, {x - 7 * s, y - 2 * s, r + 7 * s, y + 18 * s}, "Back to all fleets", [this, &g] { takeFleet(g, -1); }, "fleets:all"); });
        item(38, [this, &p, s, &f, base = f.base >= 0 ? n.book->ports[size_t(f.base)].name : std::string()](float x, float y, float r) {
            p.sign(x, y + 17 * s, cut(p, f.name, 17, r - x - 16 * s), 17, kInk);
            if (f.held) p.t.frame(r - 11 * s, y + 6 * s, r, y + 17 * s, 1.5f * s, kBlue), p.t.box(r - 8 * s, y + 9 * s, r - 3 * s, y + 14 * s, kBlue);
            const std::string who = (f.admiral.empty() ? "" : f.admiral + (base.empty() ? "" : ", ")) + base;
            p.sign(x, y + 33 * s, cut(p, who, 12, r - x), 12, kFaint);
        });
        const std::string order = f.order.what == Charge::None ? "Its staff leads it." + (at != fleetRows_.end() && at->sea ? " " + at->doing + "." : std::string()) : app::fleetSentence(f.order);
        const auto words = p.lines(order, 13, inner);
        item(float(words.size()) * 16 + 4, [&p, s, words, mine = f.order.what != Charge::None](float x, float y, float) { for (auto& t : words) p.sign(x, y + 13 * s, t, 13, mine ? kBlue : kInk), y += 16 * s; });
        std::vector<std::string> facts;
        for (auto& t : app::fleetAccount(g, open)) for (auto& u : p.lines(t, 12.5f, inner)) facts.push_back(u);
        if (!facts.empty()) item(float(facts.size()) * 15 + 3, [&p, s, facts](float x, float y, float) { for (auto& t : facts) p.sign(x, y + 12 * s, t, 12.5f), y += 15 * s; });
        std::vector<std::string> last;
        for (auto& t : app::fleetNews(g, open, 2)) { auto u = p.lines(plain(t), 11.5f, inner); if (u.size() > 2) u.resize(2), u[1] += "\u2026"; last.insert(last.end(), u.begin(), u.end()); }
        if (!last.empty()) item(float(last.size()) * 14 + 3, [&p, s, last](float x, float y, float) { for (auto& t : last) p.sign(x, y + 11 * s, t, 11.5f, kFaint), y += 14 * s; });
        rule();
        if (giving_) {                                          // to whom
            item(20, [&p, s, n_ = seaPick_.size()](float x, float y, float) { p.sign(x, y + 13 * s, n_ == 1 ? "This squadron goes to" : say("These %zu squadrons go to", n_), 12.5f, kFaint); });
            for (auto& w : fleetRows_) if (w.id != open) item(22, [this, &p, &g, s, w](float x, float y, float r) { linkRow(p, {x - 7 * s, y, r + 7 * s, y + 21 * s}, w.name + (w.base.empty() ? "" : ", " + w.base), [this, &g, id = w.id] { giveShips(g, id); }, "give:" + w.name); });
            item(26, [this, &p, &g, s](float x, float y, float r) { linkRow(p, {x - 7 * s, y, r + 7 * s, y + 21 * s}, "A new fleet", [this, &g] { giveShips(g, -1); }, "give:new"); });
            item(30, [this, &p, s](float x, float y, float) { button(p, {x, y + 2 * s, x + 74 * s, y + 24 * s}, "Cancel", 0, false, [this] { giving_ = false; }, alpha(kInk, 0.7f), "give:cancel"); });
        } else {
            // By kinds of ship, each with its number and how it stands; its squadrons at a click.
            static const char* const heads[] = {"Battleships and carriers", "Cruisers", "Destroyers", "Submarines", "Small ships"};
            auto group = [](navy::Kind k) { using K = navy::Kind; return k == K::Battleship || k == K::Carrier || k == K::CoastShip ? 0 : k == K::Cruiser ? 1 : k == K::Destroyer || k == K::TorpedoBoat ? 2 : k == K::Submarine ? 3 : 4; };
            struct Sum { std::vector<int> list; int ships = 0, sea = 0; double hull = 0, fuel = 0; } sums[5];
            auto stand = [&g](int k) {                          // ships fit to sail, what is left of their hulls, and the fuel of the shortest legged
                const auto& n = g.war->sea;
                double hull = 0, fuel = 1;
                int fit = 0;
                for (int i : n.squadrons[size_t(k)].ships) if (const auto& a = n.ships[size_t(i)]; a.fit()) hull += a.hull / 1000.0, ++fit, fuel = std::min(fuel, double(a.miles) / std::max(1, n.book->classes[size_t(a.type)].range));
                return std::tuple(fit, fit ? hull / fit : 0, fit ? fuel : 0);
            };
            for (int k = 0; k < int(n.squadrons.size()); ++k) if (const auto& q = n.squadrons[size_t(k)]; q.fleet == open && !q.ships.empty()) { auto& u = sums[group(q.kind)]; const auto [fit, hull, fuel] = stand(k); u.list.push_back(k), u.ships += fit, u.sea += q.sea() ? fit : 0, u.hull += hull * fit, u.fuel += fuel * fit; }
            for (auto& u : sums) std::stable_sort(u.list.begin(), u.list.end(), [&](int a, int b) { return n.strength(n.squadrons[size_t(a)]) > n.strength(n.squadrons[size_t(b)]); });
            float used = 46 * s;
            for (auto& i : seaItems_) used += i.h;
            const size_t room = size_t(std::max(3.0f, (most - used - (54 + 15 + 5 * 24) * s) / (20 * s)));
            item(15, [&p, s](float, float y, float r) { p.sign(r - 78 * s, y + 10 * s, "Ships", 10.5f, kFaint, Right), p.sign(r - 68 * s, y + 10 * s, "Hull", 10.5f, kFaint), p.sign(r - 32 * s, y + 10 * s, "Fuel", 10.5f, kFaint); });
            auto tick = [&p, s, l](float x, float y, bool on) { p.t.frame(x, y, x + 11 * s, y + 11 * s, l, alpha(kInk, 0.6f)); if (on) p.t.line(x + 2 * s, y + 5 * s, x + 5 * s, y + 9 * s, 1.8f * s, kBlue), p.t.line(x + 5 * s, y + 9 * s, x + 12 * s, y - 1 * s, 1.8f * s, kBlue); };
            for (int k = 0; k < 5; ++k) if (const Sum& u = sums[k]; !u.list.empty()) {
                const bool here = seaGroup_ == k;
                item(24, [this, &p, s, tick, k, here, name = heads[k], u](float x, float y, float r) {
                    const Rect row{x - 7 * s, y, r + 7 * s, y + 23 * s}, box{x - 7 * s, y, x + 15 * s, y + 23 * s};
                    if (here) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.06f));
                    if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f)), hint_ = u.sea ? say("%d of %d at sea", u.sea, u.ships) : std::string("All in harbour");
                    const bool all = std::all_of(u.list.begin(), u.list.end(), [&](int q) { return seaPick_.count(q) > 0; });
                    tick(x, y + 6 * s, all), p.sign(x + 17 * s, y + 16 * s, name, 13.5f, u.sea ? kBlue : kInk);
                    p.sign(r - 78 * s, y + 16 * s, say("%d", u.ships), 13, kInk, Right);
                    gaugeOf(p, {r - 68 * s, y + 8 * s, r - 38 * s, y + 16 * s}, float(u.hull / std::max(1, u.ships))), gaugeOf(p, {r - 32 * s, y + 8 * s, r - 2 * s, y + 16 * s}, float(u.fuel / std::max(1, u.ships)));
                    hots_.push_back({row, [this, k] { seaGroup_ = seaGroup_ == k ? -1 : k, seaTop_ = 0, sound::play(sound::Cue::Paper); }, {}, std::string("kind:") + name});
                    hots_.push_back({box, [this, u, all] { for (int q : u.list) if (all) seaPick_.erase(q); else seaPick_.insert(q); sound::play(sound::Cue::Pencil); }, {}, std::string("pick:") + name});
                });
                if (!here) continue;
                seaTop_ = std::clamp(seaTop_, 0, std::max(0, int(u.list.size()) - int(room)));
                for (size_t i = size_t(seaTop_); i < u.list.size() && i < size_t(seaTop_) + room; ++i) item(20, [this, &p, &g, s, tick, stand, k = u.list[i]](float x, float y, float r) {
                    const auto& q = g.war->sea.squadrons[size_t(k)];
                    const Rect row{x - 7 * s, y, r + 7 * s, y + 20 * s};
                    const bool on = seaPick_.count(k) > 0;
                    if (on) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
                    const auto [fit, hull, fuel] = stand(k);
                    tick(x + 17 * s, y + 5 * s, on), p.sign(x + 34 * s, y + 14 * s, cut(p, q.name, 12.5f, r - 98 * s - x - 34 * s), 12.5f, q.sea() ? kBlue : kInk);
                    p.sign(r - 78 * s, y + 14 * s, say("%d", fit), 12, kFaint, Right);
                    gaugeOf(p, {r - 68 * s, y + 7 * s, r - 38 * s, y + 14 * s}, float(hull)), gaugeOf(p, {r - 32 * s, y + 7 * s, r - 2 * s, y + 14 * s}, float(fuel));
                    if (over(row)) { const auto a = app::seaPaper(g, k); hint_ = a.doing.substr(0, a.doing.size() - 1) + (a.ships.size() == 1 ? "" : ". " + a.sub.substr(a.sub.find(':') + 2)); }
                    hots_.push_back({row, [this, k] { if (!seaPick_.erase(k)) seaPick_.insert(k); sound::play(sound::Cue::Pencil); }, [this](int d) { seaTop_ -= d; }, "squadron:" + q.name});
                });
                if (u.list.size() > room) item(16, [&p, s, more = u.list.size() - room](float x, float y, float) { p.sign(x + 34 * s, y + 11 * s, say("and %zu more: scroll", more), 11.5f, kFaint); });
            }
            item(32, [this, &p, &g, s, any = !seaPick_.empty(), one = seaPick_.size() == 1, led = f.order.what != Charge::None](float x, float y, float r) {
                button(p, {x, y + 6 * s, x + 80 * s, y + 28 * s}, "Give away", 0, false, any ? std::function<void()>([this] { giving_ = true; }) : nullptr, kInk, "sea:give");
                button(p, {x + 86 * s, y + 6 * s, x + 146 * s, y + 28 * s}, "Open", 0, false, one ? std::function<void()>([this, &g] { chooseSea(g, *seaPick_.begin()); }) : nullptr, kInk, "sea:open");
                button(p, {r - 118 * s, y + 6 * s, r, y + 28 * s}, "Its staff leads it", 'l', false, led ? std::function<void()>([this, &g] { leaveFleet(g); }) : nullptr, kBlue, "sea:leave");
            });
        }
    }
    float all = 0;
    for (auto& i : seaItems_) all += i.h;
    return all;
}
void Ui::drawFleetItems(Paint& p, Rect sheet) {
    const float s = p.s;
    float y = sheet.y0 + 40 * s;
    for (auto& i : seaItems_) i.draw(sheet.x0 + 12 * s, y, sheet.x1 - 12 * s), y += i.h;
}
void Ui::figures(Paint& p, Rect r, const std::vector<Figure>& all, std::function<void()> click, const std::string& name, const std::string& hint) {
    const float s = p.s, one = (r.x1 - r.x0 - 14 * s) / float(std::max<size_t>(1, all.size()));
    if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f)), hint_ = hint;
    for (size_t i = 0; i < all.size(); ++i) p.sign(r.x0 + 7 * s + one * float(i), r.y0 + 21 * s, all[i].number, 20, all[i].bad ? kRed : kInk), p.sign(r.x0 + 7 * s + one * float(i), r.y0 + 36 * s, cut(p, all[i].what, 12, one - 6 * s), 12, all[i].bad ? kRed : kFaint);
    hots_.push_back({r, std::move(click), {}, name});
}
void Ui::photoItem(Paint& p, app::Game& g, float room, const std::string& what, int kind) {
    const float s = p.s, high = std::min(room / s - 14, 166.0f);
    if (high >= 96 && !pictured(g, what, kind).empty()) seaItems_.push_back({(high + 12) * s, [this, &p, &g, s, high, what, kind](float x, float y, float r) { const float wide = high * 1.5f * s; portrait(p, g, {x, y + 6 * s, std::min(r, (x + r + wide) / 2), y + (6 + high) * s}, what, kind); }});
}
void Ui::linkRow(Paint& p, Rect r, const std::string& text, std::function<void()> click, const std::string& name) {
    const bool near = over(r);
    if (near) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
    p.sign(r.x0 + 7 * p.s, r.y0 + 14.5f * p.s, cut(p, text, 12.5f, r.x1 - r.x0 - 14 * p.s), 12.5f, near ? kBlue : kFaint);
    hots_.push_back({r, [click = std::move(click)] { sound::play(sound::Cue::Paper), click(); }, {}, name});
}

// ---- The slip with its task -----------------------------------------------------------------------------------
void Ui::fleetSlip(Paint& p, app::Game& g) {
    const int f = openFleet(g);
    if (f < 0 || ask_ || pool_ || lull_ || slips_.his()) return;                // what asks him something comes first
    const auto& t = g.war->sea.fleets[size_t(f)];
    const bool changed = standings_.count(f) > 0, aims = tool_ == Tool::Sea;
    const Standing o = fleetOrder(g, f);
    const Charge what = aims ? seaWhat_ : o.what;
    const float s = p.s, l = std::max(1.0f, s), inner = (kSlip - 24) * s;
    // What it would mean, worked out once for an hour and an order.
    const std::string key = std::to_string(g.war->hour) + "|" + std::to_string(f) + "|" + std::to_string(int(o.what)) + std::to_string(int(o.risk)) + "|" + o.where.name + std::to_string(o.where ? o.where.middle().x + o.where.reach : 0);
    if (o.what != Charge::None && key != seaMeansFor_) { seaMeansFor_ = key; const auto e = g.war->considerFleet(f, o); seaMeans_ = app::fleetMeans(g, o, e, seaBad_), seaWay_.clear(); for (auto& q : e.way) seaWay_.push_back({double(q.x), double(q.y)}); }
    const std::string say_ = aims ? "Click a sea, or draw a line through the water it is to watch." : o.what == Charge::None ? "Its staff leads it. Choose what it is to do, or click a sea with the right button." : app::fleetSentence(o);
    const auto words = p.lines(say_, 13.5f, inner), means = aims || o.what == Charge::None ? std::vector<std::string>{} : p.lines(seaMeans_, 12.5f, inner);
    const float high = (44 + 3 * 25 + 8 + 27 + 10 + float(words.size()) * 17 + float(means.size()) * 15 + 48) * s;
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    slip_ = {x1 - kSlip * s, y1 - high, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, "Orders", 23);
    p.sign(r, slip_.y0 + 26 * s, cut(p, t.name, 13, inner - 84 * s), 13, kFaint, Right);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = slip_.y0 + 43 * s;
    const float gap = 4 * s, tw = (inner - 2 * gap) / 3;
    for (int i = 0; i < 9; ++i) {
        const auto& k = kTasks[i];
        const Rect b{x + float(i % 3) * (tw + gap), y + float(i / 3) * 25 * s, x + float(i % 3) * (tw + gap) + tw, y + float(i / 3) * 25 * s + 21 * s};
        if (button(p, b, k.word, 0, what == k.what, [this, &g, f, w = k.what] {
            Standing n = fleetOrder(g, f);
            if (w == Charge::Threat) { n.what = w, n.where = {}, standings_[f] = n, tool_ = Tool::None, seaWhat_ = Charge::None; return; }
            if (n.where) { n.what = w, standings_[f] = n, tool_ = Tool::None, seaWhat_ = Charge::None; return; }        // the same sea, another task
            seaWhat_ = w, tool_ = Tool::Sea;
        }, kBlue, std::string("task:") + k.word)) hint_ = k.hint;
    }
    y += 3 * 25 * s + 6 * s;
    p.sign(x, y + 14 * s, "Risk", 13, kFaint);
    for (int i = 0; i < 3; ++i) {
        const Rect b{x + 44 * s + float(i) * (84 * s + gap), y, x + 44 * s + float(i) * (84 * s + gap) + 84 * s, y + 20 * s};
        static const char* const why[] = {"They ask for good odds, turn back early and rest every other time", "By the usual rules of their staffs", "They fight at bad odds, stay out when they are hurt, and nobody rests long"};
        if (button(p, b, kRisk[i], 0, int(o.risk) == i && o.what != Charge::None, o.what == Charge::None ? nullptr : std::function<void()>([this, &g, f, i] { Standing n = fleetOrder(g, f); n.risk = Risk(i), standings_[f] = n; }), i == 2 ? kRed : kBlue, std::string("risk:") + kRisk[i])) hint_ = why[i];
    }
    y += 27 * s + 14 * s;
    for (auto& w : words) p.sign(x, y, w, 13.5f, o.what != Charge::None || aims ? kBlue : kInk), y += 17 * s;
    for (auto& w : means) p.sign(x, y, w, 12.5f, seaBad_ ? kRed : kFaint), y += 15 * s;
    y = slip_.y1 - 40 * s;
    const Rect ok{x, y, x + 150 * s, y + 28 * s};
    if (changed && !aims) {
        p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f));
        p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(kRed, 0.7f));
        stamp(p, ok, "Approve", kRed);
        hots_.push_back({ok, [this, &g] { signFleet(g); }, {}, "button:Approve"});
    } else p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, l, alpha(kFaint, 0.3f)), stamp(p, ok, "Approve", alpha(kFaint, 0.35f));
    if (changed || aims) button(p, {r - 58 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this, f] { standings_.erase(f), tool_ = Tool::None, seaWhat_ = Charge::None; });
    else if (o.where) button(p, {r - 92 * s, y + 3 * s, r, y + 25 * s}, "Another sea", 0, false, [this, w = o.what] { seaWhat_ = w, tool_ = Tool::Sea; }, kBlue, "sea:another");
}

// ---- On the map -----------------------------------------------------------------------------------------------
// The edge of a stretch of sea: a circle about a point, or about a line a band with round ends.
static std::vector<Spot> edge(const Waters& w) {
    std::vector<Spot> out;
    if (!w) return out;
    const double r = w.reach;
    if (w.line.size() == 1) { for (int i = 0; i <= 64; ++i) { const double a = i / 64.0 * 6.283185; out.push_back({w.line[0].x + std::cos(a) * r, w.line[0].y + std::sin(a) * r}); } return out; }
    auto side = [&](bool back) {
        const size_t n = w.line.size();
        for (size_t k = 0; k < n; ++k) {
            const size_t i = back ? n - 1 - k : k, a = back ? std::min(n - 1, i + 1) : i ? i - 1 : 0, b = back ? (i ? i - 1 : 0) : std::min(n - 1, i + 1);
            const double dx = double(w.line[b].x) - w.line[a].x, dy = double(w.line[b].y) - w.line[a].y, l = std::hypot(dx, dy) + 1;
            out.push_back({w.line[i].x - dy / l * r, w.line[i].y + dx / l * r});
            if (k + 1 == n) for (int j = 1; j < 10; ++j) { const double t = std::atan2(dx, -dy) - j / 10.0 * 3.14159265; out.push_back({w.line[i].x + std::cos(t) * r, w.line[i].y + std::sin(t) * r}); }
        }
    };
    side(false), side(true);
    if (!out.empty()) out.push_back(out.front());
    return out;
}
void Ui::drawWaters(Paint& p, const Waters& w, uint32_t ink, float strength, bool pencil, const std::string& name) {
    const auto rim = edge(w);
    if (rim.size() < 3) return;
    std::vector<Pixel> px;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (auto& s : rim) { px.push_back(p.at(s)); if (px.back().ok) x0 = std::min(x0, px.back().x), y0 = std::min(y0, px.back().y), x1 = std::max(x1, px.back().x), y1 = std::max(y1, px.back().y); }
    if (x1 < 0 || y1 < 0 || x0 > p.v.w || y0 > p.v.h) return;
    // A light hatching, as one shades a sea on a chart with the flat of the pencil: lines across the rim's shape.
    const float s = p.s, step = 9 * s;
    for (float c = std::floor((x0 + y0) / step) * step; c < x1 + y1; c += step) {        // where x + y = c
        std::vector<float> cross;
        for (size_t i = 0; i + 1 < px.size(); ++i) if (px[i].ok && px[i + 1].ok) { const float a = px[i].x + px[i].y - c, b = px[i + 1].x + px[i + 1].y - c; if ((a < 0) != (b < 0)) cross.push_back(px[i].x + (px[i + 1].x - px[i].x) * a / (a - b)); }
        std::sort(cross.begin(), cross.end());
        for (size_t i = 0; i + 1 < cross.size(); i += 2) p.t.line(cross[i], c - cross[i], cross[i + 1], c - cross[i + 1], 1.1f * s, alpha(ink, 0.26f * strength));
    }
    p.stroke(px, 2.2f * s, 2.2f * s, {alpha(ink, strength), alpha(kHalo, 0.7f * strength), 1.4f * s, pencil ? 0 : 9 * s, true});
    if (!name.empty()) if (const float cx = (std::max(x0, 0.0f) + std::min(x1, p.v.w)) / 2, tw = wide(p, name, 13); x1 - x0 > tw * 0.7f) p.sign(cx, std::clamp(y0 + 18 * s, 100 * s, p.v.h - 90 * s), name, 13, alpha(ink, strength), Centre, kHalo);
}
void Ui::drawFleets(Paint& p, app::Game& g) {
    g.seaOpen = waters_ && papers_, g.fleet = openFleet(g);
    if (!g.war || !g.war->sea || plans_ == 2) return;
    seaNow(g);
    const float s = p.s;
    const double dist = p.v.camera.dist;
    const auto& n = g.war->sea;
    const auto& book = *n.book;
    const bool open = waters_ && papers_;
    if (dist < 60e3 || dist > 7e6) return;
    if (open) {
        // The lanes: as wide as what they carry, in the colour of what arrives. The enemy's in his; others' faintly.
        const bool look = inside_ && !busy() && !hot(mx_, my_) && counterAt(g, mx_, my_) < 0 && seaAt(g, mx_, my_) < 0 && tool_ == Tool::None;
        float near = 9 * s;
        const app::SeaLane* under = nullptr;
        for (int pass = 0; pass < 3; ++pass) for (auto& l : seaLanes_) {
            if ((l.ours ? 2 : l.theirs ? 1 : 0) != pass) continue;
            const auto& r = book.routes[size_t(l.route)];
            const bool ours = l.ours;
            if (!ours && !l.theirs && dist > 3e6) continue;
            const double heavy = double(std::max<int64_t>(l.tons, int64_t(l.ships) * 900));
            const float w = std::clamp(float(std::sqrt(heavy / 1e6)) * 3.6f, 1.0f, 6.5f) * s;
            const uint32_t ink = ours ? (l.share >= 800 ? kBlue : l.share >= 400 ? kAmber : kRed) : l.theirs ? rgb(0x7a2d25) : rgb(0x3a4a52);
            const float a = ours ? 0.62f : l.theirs ? (l.share < 100 ? 0.14f : 0.42f) : 0.13f;
            std::vector<Pixel> way;
            for (auto& q : r.way) way.push_back(p.at({double(q.x), double(q.y)}));
            for (size_t i = 0; i < way.size();) {               // the pieces that are in the picture
                size_t j = i;
                while (j < way.size() && way[j].ok) ++j;
                if (j - i > 1) p.stroke({way.begin() + long(i), way.begin() + long(j)}, w, w, {alpha(ink, a), alpha(kHalo, ours ? 0.35f : 0), ours ? 1.2f * s : 0, ours ? 0 : l.theirs ? 10 * s : 0, true});
                for (size_t k = i; look && k + 1 < j; ++k) {
                    const float dx = way[k + 1].x - way[k].x, dy = way[k + 1].y - way[k].y, len = dx * dx + dy * dy, t = len > 0 ? std::clamp(((mx_ - way[k].x) * dx + (my_ - way[k].y) * dy) / len, 0.0f, 1.0f) : 0;
                    if (const float d = std::hypot(mx_ - way[k].x - dx * t, my_ - way[k].y - dy * t); d < near) near = d, under = &l;
                }
                i = std::max(j, i + 1);
            }
        }
        if (under) hint_ = under->name + ": " + under->cargo + (under->tons ? ". " + tons(under->tons) + " a month, " : say(". %d ships a month, ", under->ships)) + (under->share >= 995 ? "all of it arrives" : say("%d %% arrives", under->share / 10)) + (under->why.empty() ? "" : ", " + under->why);
        for (auto& [at, ours] : sunkAt_) if (const Pixel q = p.at(at); q.ok && q.x > 0 && q.y > 0 && q.x < p.v.w && q.y < p.v.h) p.cross(q.x, q.y, 3.2f * s, 3 * s, kHalo), p.cross(q.x, q.y, 3.2f * s, 1.5f * s, ours ? kRed : kBlue);
    }
    // Convoys: a few dashes in a row, along their course.
    const double t = std::clamp(g.minutes() / 60 - g.war->hour, 0.0, 1.0);
    if (dist < 4.5e6) for (auto& c : seaConvoys_) {
        const Pixel q = p.at({c.x + std::cos(c.heading) * t * 16000, c.y + std::sin(c.heading) * t * 16000}), e = p.at({c.x + std::cos(c.heading) * (t * 16000 + 20000), c.y + std::sin(c.heading) * (t * 16000 + 20000)});
        if (!q.ok || !e.ok || q.x < 0 || q.y < 0 || q.x > p.v.w || q.y > p.v.h) continue;
        const float l = std::hypot(e.x - q.x, e.y - q.y) + 0.01f, ux = (e.x - q.x) / l, uy = (e.y - q.y) / l;
        for (int k = -1; k <= 1; ++k) for (int m = 0; m < 2; ++m) {
            const float cx = q.x + ux * float(k) * 5.5f * s - uy * (float(m) - 0.5f) * 4.6f * s, cy = q.y + uy * float(k) * 5.5f * s + ux * (float(m) - 0.5f) * 4.6f * s;
            p.t.line(cx - ux * 1.9f * s, cy - uy * 1.9f * s, cx + ux * 1.9f * s, cy + uy * 1.9f * s, 3.2f * s, rgb(0xf6efdc, 200)), p.t.line(cx - ux * 1.6f * s, cy - uy * 1.6f * s, cx + ux * 1.6f * s, cy + uy * 1.6f * s, 1.9f * s, c.escorts ? kBlue : kInk);
        }
        if (open && inside_ && std::hypot(q.x - mx_, q.y - my_) < 10 * s && !hot(mx_, my_)) hint_ = "Convoy " + c.name + say(": %d ships, ", c.ships) + (c.escorts ? say("%d escorts", c.escorts) : std::string("no escort"));
    }
    // Which fleet has which sea.
    const int mine = openFleet(g);
    if (open || mine >= 0) for (auto& w : fleetRows_) {
        const bool pencil = standings_.count(w.id) > 0;
        if (w.id == mine && tool_ == Tool::Sea) continue;
        const Standing o = fleetOrder(g, w.id);
        if (!o.where || (!pencil && !w.ordered)) continue;
        std::string sea = o.where.name.rfind("the ", 0) == 0 ? o.where.name.substr(4) : o.where.name;
        drawWaters(p, o.where, kBlue, w.id == mine ? 1.0f : 0.45f, pencil, w.id == mine ? capital(sea) : w.name);
        if (w.id == mine && pencil && seaWay_.size() > 1) { std::vector<Pixel> way; for (auto& q : seaWay_) way.push_back(p.at(q)); p.arrow(way, 1.6f * s, 2.2f * s, 11 * s, {alpha(kBlue, 0.8f), kHalo, 1.2f * s, 7 * s, true}); }
    }
    if (tool_ == Tool::Sea && inside_ && !hot(mx_, my_)) {      // what a click or this stroke would give it
        Spot at;
        if (seaDraws_ && seaStroke_.size() > 1) drawWaters(p, drawn(g, seaStroke_), kBlue, 0.9f, true, "");
        else if (p.v.pick(mx_, my_, at.x, at.y)) { const Waters w = seaRound(g, at); drawWaters(p, w, kBlue, 0.75f, true, w.name.empty() ? "" : capital(w.name.rfind("the ", 0) == 0 ? w.name.substr(4) : w.name)); }
    }
}
void Ui::seaBegin(Spot at) { seaDraws_ = true, seaStroke_ = {at}; }
void Ui::seaOn(Spot at, double least) { if (seaStroke_.empty() || std::hypot(seaStroke_.back().x - at.x, seaStroke_.back().y - at.y) > least) seaStroke_.push_back(at); }
void Ui::seaEnd(app::Game& g) { seaDraws_ = false; if (!seaStroke_.empty()) giveSeaTo(g, drawn(g, seaStroke_)); seaStroke_.clear(); }
}  // namespace ui

// ---- The page of the war at sea -------------------------------------------------------------------------------
namespace ui {
void Ui::seaBooksSheet(Paint& p, app::Game& g) {
    seaNow(g);
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1080 * s, p.v.w - 24 * s), h = std::min(640 * s, p.v.h - 24 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(works_.open ? std::min(62 * s, p.v.h - h) : p.v.h / 2 - h / 2);        // over Production the bar stays in sight
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 44);
    p.sheet({x0, y0, x0 + w, y0 + h}, 44);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 34 * s, e = x0 + w - 34 * s;
    p.sign(e, y0 + 42 * s, calendar::words(g.war->hour / 24), 15, kFaint, Right);
    static const char* const pages[] = {"What comes by sea", "Sunk and built", "Warships lost", "Reports", "Yards"};
    float tx = x;
    for (int i = 0; i < 5; ++i) {
        const float tw = wide(p, pages[i], 17) + 24 * s;
        const Rect r{tx, y0 + 24 * s, tx + tw, y0 + 54 * s};
        const bool here = seaTab_ == i;
        if (here) p.t.box(r.x0, r.y0, r.x1, r.y1, kInk); else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.1f));
        p.sign(tx + 12 * s, y0 + 44 * s, pages[i], 17, here ? kPaper : kInk);
        hots_.push_back({r, [this, i] { seaTab_ = i, seaTop_ = 0, sound::play(sound::Cue::Paper); }, {}, say("seapage:%d", i + 1)});
        tx += tw + 4 * s;
    }
    p.t.box(x, y0 + 54 * s, e, y0 + 54 * s + 2 * l, kInk);
    const Rect r{x, y0 + 72 * s, e, y0 + h - 54 * s};
    const auto& b = seaBooks_;
    const float mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.62f);
    if (seaTab_ == 4) yardsPage(p, g, {x, y0 + 68 * s, e, y0 + h - 52 * s});      // yards.cpp
    else if (seaTab_ == 0) {
        // Each lane: what it carries, how much in a month, and how much of that arrives.
        p.title(r.x0, r.y0 + 16 * s, "Our lanes", 22);
        p.sign(mid - 24 * s, r.y0 + 14 * s, b.plan ? tons(b.comes) + " of " + tons(b.plan) + " a month arrive, both ways" : "", 13.5f, b.comes * 10 < b.plan * 6 ? kRed : kInk, Right);
        float y = r.y0 + 28 * s;
        const float step = 34 * s;
        for (auto& a : b.lanes) {
            if (y + step > r.y1) break;
            const Rect row{r.x0 - 6 * s, y, mid - 18 * s, y + step - 2 * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
            const float bx = mid - 190 * s, be = mid - 74 * s;
            p.sign(r.x0, y + 13 * s, cut(p, a.name, 14, bx - r.x0 - 80 * s), 14), p.sign(r.x0, y + 27 * s, cut(p, a.cargo, 11.5f, bx - r.x0 - 12 * s), 11.5f, kFaint);
            p.sign(bx - 10 * s, y + 13 * s, tons(a.tons), 12.5f, kInk, Right);
            p.t.box(bx, y + 5 * s, be, y + 13 * s, alpha(kInk, 0.12f)), p.t.box(bx, y + 5 * s, bx + (be - bx) * std::min(1.0f, float(a.share) / 1000), y + 13 * s, a.share >= 800 ? kBlue : a.share >= 400 ? kAmber : kRed);
            p.sign(be + 8 * s, y + 13 * s, say("%d %%", a.share / 10), 13, a.share >= 400 ? kInk : kRed);
            if (!a.why.empty()) p.sign(bx, y + 27 * s, cut(p, a.why, 11.5f, mid - 22 * s - bx), 11.5f, kFaint);
            hots_.push_back({row, [this, &g, k = a.route] { const auto& way = g.war->sea.book->routes[size_t(k)].way; const auto q = way[way.size() / 2]; seaPage_ = works_.open = false, g.lookAt(q.x, q.y, 2.0e6); }, {}, "lane:" + a.name});
            y += step;
        }
        if (b.lanes.empty()) p.sign(r.x0, y + 16 * s, "Nothing we live on comes by sea.", 13.5f, kFaint);
        p.t.box(mid - 6 * s, r.y0, mid - 6 * s + l, r.y1, alpha(kInk, 0.25f));
        const float hx = mid + 12 * s;
        p.title(hx, r.y0 + 16 * s, "What it means at home", 22);
        y = r.y0 + 42 * s;
        for (auto& t : p.lines("How long our stores would last if nothing more came by sea.", 12.5f, r.x1 - hx)) p.sign(hx, y, t, 12.5f, kFaint), y += 15 * s;
        y += 6 * s;
        for (auto& q : b.goods) {
            if (y + 34 * s > r.y1) break;
            const bool bad = q.weeks < 6;
            const float gx = hx + 118 * s, ge = r.x1 - 76 * s;
            p.sign(hx, y + 12 * s, q.name, 14, bad ? kRed : kInk);
            p.t.box(gx, y + 3 * s, ge, y + 12 * s, alpha(kInk, 0.12f)), p.t.box(gx, y + 3 * s, gx + (ge - gx) * float(std::clamp(q.weeks / 40, 0.01, 1.0)), y + 12 * s, bad ? kRed : q.weeks < 13 ? kAmber : kWell);
            p.sign(r.x1, y + 12 * s, q.weeks >= 104 ? "over 2 years" : say("%d weeks", int(q.weeks + 0.5)), 13, bad ? kRed : kInk, Right);
            p.sign(gx, y + 26 * s, q.comes >= 1000 ? tons(q.comes) + " a month, " + (q.share >= 995 ? "all of it arrives" : say("%d %% of the plan", q.share / 10)) : std::string("nothing comes"), 11.5f, kFaint);
            y += 36 * s;
        }
        if (b.goods.empty()) for (auto& t : p.lines("Our ministries keep no books of what they have in store.", 13, r.x1 - hx)) p.sign(hx, y + 10 * s, t, 13, kFaint), y += 16 * s;
    } else if (seaTab_ == 1) {
        int64_t sunk = 0, built = 0, prey = 0, yards = 0, most = 1;
        int seamen = 0, ships = 0;
        for (auto& m : b.months) sunk += m.sunk, built += m.built, prey += m.theirs, yards += m.yards, seamen += m.seamen, ships += m.ships, most = std::max({most, m.sunk, m.built, m.theirs, m.yards});
        const bool war = g.war->war(g.nation);
        const float half = std::floor((r.x0 + r.x1) / 2);
        p.title(r.x0, r.y0 + 16 * s, "Our merchant fleet", 22);
        if (war) p.title(half + 24 * s, r.y0 + 16 * s, "The enemy's", 22);
        auto chart = [&](float a, float z, bool ours) {
            const float top = r.y0 + 60 * s, foot = r.y1 - 118 * s, high = foot - top - 16 * s;
            p.t.box(a, foot, z, foot + l, alpha(kInk, 0.6f));
            const float step = std::min(90 * s, (z - a) / float(std::max<size_t>(1, b.months.size())));
            float bx = a;
            for (auto& m : b.months) {
                const int64_t lost = ours ? m.sunk : m.theirs, made = ours ? m.built : m.yards;
                const float bw = step * 0.32f, h1 = high * float(lost) / float(most), h2 = high * float(made) / float(most);
                p.t.box(bx + step * 0.12f, foot - h1, bx + step * 0.12f + bw, foot, ours ? kRed : kBlue), p.t.box(bx + step * 0.16f + bw, foot - h2, bx + step * 0.16f + 2 * bw, foot, alpha(kInk, 0.45f));
                if (step > 50 * s) for (int of : {0, 1}) if (const int64_t t = ((of ? made : lost) + 500) / 1000) p.sign(bx + step * (of ? 0.64f : 0.28f), foot - (of ? h2 : h1) - 4 * s, thousands(t), 11.5f, of ? kFaint : ours ? kRed : kBlue, Centre);
                if (step > 30 * s) { static const char* const name[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}; p.sign(bx + step * 0.42f, foot + 15 * s, name[m.month % 12], 12, kFaint, Centre); }
                if (over({bx, top, bx + step, foot + 18 * s})) hint_ = say("Sunk %s, built %s", tons(lost).c_str(), tons(made).c_str()) + (ours && m.ships ? say(": %d ships, some %d seamen dead", m.ships, m.seamen) : !ours && m.prey ? say(": %d ships", m.prey) : "");
                bx += step;
            }
            p.t.box(a, top - 24 * s, a + 10 * s, top - 14 * s, ours ? kRed : kBlue), p.sign(a + 15 * s, top - 14 * s, ours ? "sunk" : "sunk or taken", 12.5f), p.t.box(a + 108 * s, top - 24 * s, a + 118 * s, top - 14 * s, alpha(kInk, 0.45f)), p.sign(a + 123 * s, top - 14 * s, "built", 12.5f), p.sign(z, top - 14 * s, "in thousand tons", 12, kFaint, Right);
        };
        if (war) chart(r.x0, half - 24 * s, true), chart(half + 24 * s, r.x1, false);
        if (war) p.t.box(half, r.y0, half + l, r.y1, alpha(kInk, 0.25f));
        float y = war ? r.y1 - 78 * s : r.y0 + 46 * s;
        const std::string ours = !war ? "We are at peace, and nobody sinks our ships. Our yards launch " + tons(b.months.empty() ? 0 : g.war->sea.book->built(g.nation, g.war->hour / 24) * 30 / 1000) + " a month."
            : sunk ? (ships == 1 ? std::string("One ship") : say("%d ships", ships)) + " of ours with " + tons(sunk) + " sunk since the war began, " + tons(built) + " built." + (sunk > built ? " We lose more than we build." : " We build more than we lose.") + (seamen ? say(" Some %s seamen did not come home.", thousands(seamen < 100 ? seamen : seamen / 10 * 10).c_str()) : "") : "No merchant ship of ours has been sunk. " + tons(built) + " have been built since the war began.";
        for (auto& t : p.lines(ours, 13.5f, half - 24 * s - r.x0)) p.sign(r.x0, y, t, 13.5f, sunk > built && war ? kRed : kInk), y += 17 * s;
        if (war) {
            y = r.y1 - 78 * s;
            for (auto& t : p.lines(prey ? "Our side has sunk or taken " + tons(prey) + ", " + tons(yards) + " were built in enemy yards." + (prey > yards ? " The enemy's fleet shrinks." : " The enemy's fleet grows all the same.") : "Our side has not sunk an enemy merchant ship yet.", 13.5f, r.x1 - half - 24 * s)) p.sign(half + 24 * s, y, t, 13.5f), y += 17 * s;
        }
    } else if (seaTab_ == 3) {                                  // every shot of the last days, the newest first: what is too small for the diary
        p.title(r.x0, r.y0 + 16 * s, "Reports from the sea", 22);
        const auto& events = g.war->events;
        float y = r.y0 + 30 * s;
        int skip = seaTop_ = std::max(0, seaTop_), day = -1;
        hots_.push_back({r, {}, [this](int d) { seaTop_ -= d; }});
        for (size_t i = events.size(); i-- > 0 && y + 20 * s < r.y1;) {
            const auto& q = events[i];
            if (q.what != campaign::Event::Sea || !g.war->hears(g.nation, q) || (q.nation != g.nation && q.other != g.nation && !g.war->friends(g.nation, q.nation))) continue;
            if (skip-- > 0) continue;
            if (q.hour / 24 != day) { day = q.hour / 24; const std::string d = campaign::dateOf(day); y += 16 * s, p.sign(r.x0, y, d.substr(0, d.rfind(' ')), 12.5f, kFaint), y += 5 * s; if (y + 20 * s > r.y1) break; }
            const Rect line{r.x0 - 6 * s, y, r.x1 + 6 * s, y + 19 * s};
            if (over(line)) p.t.box(line.x0, line.y0, line.x1, line.y1, kWash);
            p.sign(r.x0, y + 14 * s, say("%02d:%02d", q.hour % 24, int(q.minute)), 12.5f, kFaint), p.sign(r.x0 + 50 * s, y + 14 * s, cut(p, plain(q.text), 13, r.x1 - r.x0 - 54 * s), 13, q.weight >= 2 ? kInk : alpha(kInk, 0.8f));
            if (q.cell >= 0) hots_.push_back({line, [this, &g, at = spot(g, q.cell)] { seaPage_ = works_.open = false, g.lookAt(at.x, at.y, 300e3); }, [this](int d) { seaTop_ -= d; }, "report"});
            y += 19 * s;
        }
        if (day < 0) p.sign(r.x0, y + 18 * s, "Nothing to report.", 13.5f, kFaint);
    } else {
        const auto all = app::shipsLost(g);
        float y = r.y0 + 16 * s;
        p.title(r.x0, y, "Warships lost", 22);
        int dead = 0, n = 0;
        for (auto& o : all) if (o.ours) dead += o.dead, ++n;
        p.sign(r.x1, y, n ? say("%d of ours, with %s men", n, thousands(dead).c_str()) : "None of ours", 13.5f, n ? kRed : kInk, Right);
        y += 14 * s;
        const int room = int((r.y1 - y) / (22 * s));
        seaTop_ = std::clamp(seaTop_, 0, std::max(0, int(all.size()) - room));
        hots_.push_back({r, {}, [this](int d) { seaTop_ -= d; }});
        for (size_t i = size_t(seaTop_); i < all.size() && y + 22 * s < r.y1; ++i, y += 22 * s) {
            const auto& o = all[i];
            const std::string when = campaign::dateOf(o.hour / 24);
            p.sign(r.x0, y + 15 * s, when.substr(0, when.find(' ') + 4), 13, kFaint), p.sign(r.x0 + 70 * s, y + 15 * s, cut(p, o.name, 14, 190 * s), 14, o.ours ? kRed : kInk);
            p.sign(r.x0 + 270 * s, y + 15 * s, cut(p, o.kind, 13, 250 * s), 13), p.sign(r.x0 + 530 * s, y + 15 * s, o.fate, 13);
            p.sign(r.x1, y + 15 * s, o.dead ? say("%s of %s men lost", thousands(o.dead).c_str(), thousands(o.aboard).c_str()) : "her crew was saved", 13, o.ours ? kRed : kFaint, Right);
            p.t.box(r.x0, y + 21 * s, r.x1, y + 21 * s + l, alpha(kRule, 0.6f));
        }
        if (all.empty()) p.sign(r.x0, y + 20 * s, "No warship has been lost on either side.", 13.5f, kFaint);
    }
    button(p, {e - 100 * s, y0 + h - 44 * s, e, y0 + h - 18 * s}, "Close", 0, false, [this] { seaPage_ = false, sound::play(sound::Cue::Slide); }, kInk, "sea:away");
}

// ---- A fight while it goes on ---------------------------------------------------------------------------------
// The clock stops when it hangs in the balance; what he says holds from that minute on, and the rest of the hour is laid out anew.
void Ui::seaWatch(app::Game& g) {
    if (!g.war || !g.war->sea || !aloft_) return;
    const int minute = int(g.minutes());
    if (minute == seaMinute_ && !fight_.dirty) return;
    seaMinute_ = minute, fight_.dirty = false;
    const auto& n = g.war->sea;
    // A cheap look first: hardly an hour has a fight of ours in it.
    const bool any = std::any_of(n.clashes.begin(), n.clashes.end(), [&](auto& c) { return std::any_of(c.squadrons.begin(), c.squadrons.end(), [&](int k) { return n.squadrons[size_t(k)].nation == g.nation && n.squadrons[size_t(k)].kind != navy::Kind::Submarine; }); });
    if (!any) { if (fight_.open && fight_.hour < n.hour) fight_.over = true, fight_.asks = false; return; }        // the clock has run on without his word: they have done as they saw fit
    const auto all = app::seaFights(g);
    auto take = [&](const app::SeaFight& f) { fight_.shows = f, fight_.over = f.over, fight_.hour = n.hour, fight_.from = f.from; };
    auto shared = [&](const app::SeaFight& f) { return std::any_of(f.squadrons.begin(), f.squadrons.end(), [&](int k) { return std::find(fight_.shows.squadrons.begin(), fight_.shows.squadrons.end(), k) != fight_.shows.squadrons.end(); }); };
    // The one he is looking at, in this hour or as it goes on in the next.
    const app::SeaFight* now = nullptr;
    if (fight_.open) for (auto& f : all) if (f.ours && f.on && (fight_.hour == n.hour ? f.from == fight_.from : !fight_.asks && shared(f))) { now = &f; break; }
    if (now) take(*now); else if (fight_.open && fight_.hour < n.hour) fight_.over = true, fight_.asks = false;
    if (fight_.asks || modal()) return;
    // Another in which it is his word that counts.
    const int second = (minute - n.hour * 60) * 60 + 59;
    for (auto& f : all) if (f.ours && f.on && f.ask >= 0 && second >= f.ask && !seaAsked_.count({n.hour, f.from})) {
        seaAsked_.insert({n.hour, f.from});
        const bool ran = !g.paused;
        fight_ = {}, take(f), fight_.over = false, fight_.open = fight_.asks = true, fight_.ran = ran;
        hush(g), sound::play(sound::Cue::Telephone), g.report("war held: a fight at sea " + f.place);
        return;
    }
}
void Ui::seaDecide(app::Game& g, bool away) {
    const int second = std::clamp((int(g.minutes()) - g.war->sea.hour * 60) * 60, 0, 3540);
    for (int k : fight_.shows.squadrons) g.war->decideSea(k, second, away);
    fight_.asks = false, fight_.dirty = true, fight_.said = away ? "We break off." : "We go on.";
    g.report(std::string("fight at sea: ") + (away ? "break off" : "go on"));
    news_.push_back({g.war->hour, "The fight " + fight_.shows.place + ": " + (away ? "you order our ships to break off." : "you order our ships to go on."), 0, 1, true, {fight_.shows.x, fight_.shows.y}});
    if (fight_.ran && g.paused) g.paused = false, g.pace.hold(180, 20);
    sound::play(sound::Cue::Stamp);
}
void Ui::seaFightSlip(Paint& p, app::Game& g) {
    if (!fight_.open || modal()) return;
    const auto& f = fight_.shows;
    if (fight_.over && !fight_.asks) { if (fight_.ended < 0) fight_.ended = time_; if (time_ - fight_.ended > 25 && !g.paused) { fight_.open = false; return; } }
    const float s = p.s, l = std::max(1.0f, s), w = 500 * s, inner = w - 32 * s, x0 = std::floor(p.v.w / 2 - w / 2);
    std::vector<std::string> told;
    for (auto& t : f.told) for (auto& u : p.lines(t, 13, inner)) told.push_back(u);
    const size_t most = 7;
    if (told.size() > most) told.erase(told.begin(), told.end() - long(most));
    const auto mine = p.lines(f.mine.ships, 13, inner / 2 - 14 * s), his = p.lines(f.his.ships.empty() ? f.his.who : f.his.ships, 13, inner / 2 - 14 * s);
    const float sides = float(std::max(mine.size(), his.size())) * 15;
    const float high = (40 + 18 + sides + 16 + float(told.size()) * 16 + 14 + (fight_.asks ? 22 : 0) + 38) * s;
    const float y1 = p.v.h - 70 * s, y0 = std::floor(y1 - high);
    const Rect sheet{x0, y0, x0 + w, y1};
    const Laid laid = lay(p, 45);
    p.sheet(sheet, 45);
    hots_.push_back({sheet, {}, {}});
    const float x = x0 + 16 * s, r = x0 + w - 16 * s, half = x0 + w / 2;
    p.title(x, y0 + 27 * s, fight_.over ? "The fight is over" : "A fight at sea", 21);
    p.sign(r, y0 + 26 * s, cut(p, capital(f.place), 13, w * 0.55f), 13, kFaint, Right);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 51 * s;
    p.sign(x, y, cut(p, f.mine.who, 13.5f, inner / 2 - 14 * s), 13.5f, kBlue), p.sign(half + 14 * s, y, cut(p, f.his.who, 13.5f, inner / 2 - 14 * s), 13.5f, kRed);
    y += 15 * s;
    for (size_t i = 0; i < std::max(mine.size(), his.size()); ++i, y += 15 * s) { if (i < mine.size()) p.sign(x, y, mine[i], 13); if (i < his.size()) p.sign(half + 14 * s, y, his[i], 13); }
    // Whose weight is the greater, by guns and what is left of them.
    const float part = float(std::clamp(f.mine.strong / std::max(0.1, f.mine.strong + f.his.strong), 0.03, 0.97));
    p.t.box(x, y - 6 * s, x + inner * part - s, y, kBlue), p.t.box(x + inner * part + s, y - 6 * s, r, y, kRed);
    y += 16 * s;
    for (auto& t : told) p.sign(x, y, t, 13, t.find("lost") != std::string::npos ? kRed : kInk), y += 16 * s;
    y += 6 * s;
    if (fight_.asks) p.sign(x, y + 6 * s, f.balance + (f.turns ? " If you say nothing, they turn away when it gets too hot." : " If you say nothing, they fight on."), 13.5f), y += 22 * s;
    const float by = y1 - 36 * s;
    if (fight_.asks) {
        button(p, {x, by, x + 110 * s, by + 26 * s}, "Go on", 0, false, [this, &g] { seaDecide(g, false); }, kRed, "seafight:on");
        button(p, {x + 118 * s, by, x + 228 * s, by + 26 * s}, "Break off", 0, false, [this, &g] { seaDecide(g, true); }, kBlue, "seafight:off");
        button(p, {x + 236 * s, by, x + 352 * s, by + 26 * s}, "Leave it to them", 0, false, [this, &g] { fight_.asks = false; if (fight_.ran && g.paused) g.paused = false, g.pace.hold(180, 20); }, alpha(kInk, 0.75f), "seafight:leave");
    } else if (!fight_.said.empty()) p.sign(x, by + 17 * s, fight_.said, 13.5f, kBlue);
    button(p, {r - 118 * s, by, r - 66 * s, by + 26 * s}, "See it", 0, false, [&g, x = f.x, y = f.y] { g.lookAt(x, y, 14000); }, alpha(kInk, 0.75f), "seafight:see");
    if (!fight_.asks) button(p, {r - 58 * s, by, r, by + 26 * s}, "Close", 0, false, [this] { fight_.open = false; }, alpha(kInk, 0.75f), "seafight:close");
}
}  // namespace ui
