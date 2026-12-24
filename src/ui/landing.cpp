// A landing on an enemy's shore, and divisions that are taken off by sea: the slip on which the staff lays it out, how a landing gets on, and what of it is on the map. The gesture is the usual one: divisions
// or an army in hand, the right button on a shore over the sea. The rules are src/campaign/landing.cpp. docs/landings.md
#include "campaign/shores.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <bit>
#include <cmath>

namespace ui {
using campaign::Landing, campaign::Unit, campaign::Type, campaign::State, campaign::Hq, campaign::dateOf;
constexpr float kEdge = 12, kWide = 344;
constexpr int kStaff = app::Game::kStaffKey;
namespace {
std::string day(int hour) { const std::string d = dateOf(hour / 24); return d.substr(0, d.rfind(' ')); }          // "6 June"
std::string count(int n) { static const char* w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return n >= 0 && n <= 12 ? w[n] : std::to_string(n); }
std::string some(int64_t n) { return thousands(n < 1000 ? (n + 5) / 10 * 10 : n < 10000 ? (n + 50) / 100 * 100 : (n + 500) / 1000 * 1000); }
std::string by(double r) { return r < 1.25 ? "about as strong" : r < 1.75 ? "half as strong again" : r < 2.6 ? "twice as strong" : r < 3.6 ? "three times as strong" : "many times as strong"; }
std::string harbours(const campaign::Campaign& c, const std::vector<int>& from) {
    std::vector<std::string> all;
    for (int p : from) if (p >= 0) { const std::string n = campaign::english(c.sea.book->ports[size_t(p)].name); if (std::find(all.begin(), all.end(), n) == all.end()) all.push_back(n); }
    std::string s;
    for (size_t i = 0; i < all.size() && i < 3; ++i) s += (!i ? "" : i + 1 == all.size() || i == 2 ? " and " : ", ") + all[i];
    return s;
}
}  // namespace

// ---- What the staff thinks --------------------------------------------------------------------------------------------------
Ui::BeachWords Ui::beachWords(const app::Game& g, const Campaign::Sketch& s) const {
    const Campaign& c = *g.war;
    BeachWords w;
    const std::string port = s.port >= 0 ? c.shoreName(s.port) : "";
    const int all = int(s.units.size() + s.follow.size() + s.fly.size());
    auto line = [&](const char* head, const std::string& t, bool bad = false) { w.rows.push_back({head, capital(t), bad}); };
    if (s.away) {
        const bool out = s.leaves < s.men / 20;
        const int days_ = std::max(1, (s.hour - c.hour) / 24);
        w.verdict = out ? "All of them can be away by " + day(s.hour) + ", if the line holds that long." : s.leaves < s.men / 2 ? "Most of them can be got away, but not all: the line will not hold for " + count(days_) + " days." : "Only some of them can be got away before the line gives way.";
        w.mood = out ? 1 : s.leaves < s.men / 2 ? 0 : -1;
        w.fails = (s.guns || s.tanks ? "The men come off; " + (s.guns ? some(s.guns) + " guns" + (s.tanks ? " and " + some(s.tanks) + " tanks" : "") : some(s.tanks) + " tanks") + " and all the lorries stay on the beach." : "They leave everything behind that a man cannot carry.")
            + (out ? "" : " About " + some(s.leaves) + " men would stay with them.");
        line("Go", count(all) + (all == 1 ? " division, " : " divisions, ") + some(s.men) + " men");
        line("From", s.portSize ? c.place(s.place) + ", harbour and beaches" : (c.place(s.place).find(' ') == std::string::npos ? "the beach at " : "the beach ") + c.place(s.place));
        line("A day", "some " + some(s.perDay) + " men");
        line("Sky", s.skyTheirs < 10 ? "no enemy fighters reach it" : s.skyOurs < 10 ? say("theirs: %d fighters, none of ours reach it", s.skyTheirs) : say("%d of our fighters to %d", s.skyOurs, s.skyTheirs), s.skyTheirs > s.skyOurs * 13 / 10 + 10);
        w.main = w.rows.size();
        line("To", harbours(c, s.from) + ", " + (s.atSea < 36 ? say("%d hours", s.atSea) : count((s.atSea + 12) / 24) + " days"));
        line("Ships", say("%d at a time", s.ships));
        line("The line", s.stays >= 60 ? "holds as long as it takes" : "holds " + count(std::max(1, s.stays)) + (s.stays <= 1 ? " day" : " days") + ", the staff thinks", s.stays < days_);
        return w;
    }
    // How it would go, and what speaks against it most.
    static const std::pair<int, const char*> how[] = {{80, "We should get ashore"}, {60, "We will probably get ashore"}, {42, "It is an even chance whether we get ashore"}, {20, "We would probably be thrown back into the sea"}, {0, "It cannot succeed"}};
    for (auto& [from, t] : how) if (s.chance >= from) { w.verdict = t; break; }
    const int stays = s.stays * 100 / std::max(1, s.chance);
    using L = command::Landing;
    const bool near = s.port >= 0 && c.ground->apart(s.port, s.place) <= 6;
    if (s.chance >= 42 && stays >= 60) w.verdict += " and be able to stay.";
    else {
        L::What what = s.chance < 42 || s.sum.lacks() == L::Worth ? s.sum.lacks() : s.sum.food < s.sum.sea && s.sum.food < s.sum.sky ? L::Food : s.sum.sea < 0 && s.sum.sea <= s.sum.sky ? L::Sea : s.sum.sky < 0 ? L::Sky : L::Chance;
        if (what == L::Sky && s.skyTheirs <= s.skyOurs) what = s.sum.sea < 0 ? L::Sea : L::Chance;           // what stands above says the same as the line below
        const char* const j = s.chance >= 42 ? ", but " : ": ";
        w.verdict += j + std::string(what == L::Ships ? s.coast.craft < 60 ? "we have hardly any landing craft." : "we have too few ships." : what == L::Sea ? "the enemy's fleet rules that sea." : what == L::Sky ? "the enemy rules the sky over it." : what == L::Food ? "over the beach we can feed only " + count(std::max(0, s.feeds)) + (s.feeds == 1 ? " division." : " divisions.") : s.coast.theirsLater > s.coast.oursLater ? "the enemy can bring up more there than we can land." : "too much of it would be lost on the way.");
    }
    w.mood = s.chance >= 60 && stays >= 60 ? 1 : s.chance >= 42 ? 0 : -1;
    // What comes of it if it fails.
    if (s.chance >= 42 && s.feeds < all && near) w.fails = "If the harbour of " + port + " is not ours in ten days, " + (s.feeds <= 0 ? "all of them" : count(all - s.feeds) + " of the " + count(all) + " divisions") + " must come back.";
    else if (s.chance >= 42 && s.feeds < all) w.fails = std::string(s.port >= 0 ? "The nearest harbour is " + port + say(", %d km away", int(c.ground->metres(s.port, s.place) / 1000 + 5) / 10 * 10) : std::string("There is no harbour near")) + ": " + (s.feeds <= 0 ? "they cannot be fed over the beach for long." : "over the beach only " + count(s.feeds) + (s.feeds == 1 ? " division can" : " divisions can") + " be fed.");
    else { const int first = std::min(s.ashoreDay, 14000 * int(s.units.size())); w.fails = "If they are thrown back, some " + some(std::max(300, first * 6 / 10)) + " of our men will not come back."; }
    const int stay = int(std::count_if(beach_.units.begin(), beach_.units.end(), [&](int i) { return std::find(s.units.begin(), s.units.end(), i) == s.units.end() && std::find(s.follow.begin(), s.follow.end(), i) == s.follow.end() && std::find(s.fly.begin(), s.fly.end(), i) == s.fly.end(); }));
    line("Go", (all == 1 && !s.units.empty() ? c.units[size_t(s.units[0])].name : count(int(s.units.size())) + (s.units.size() == 1 ? " division" : " divisions")) + (s.fly.empty() ? "" : s.fly.size() == 1 ? ", one by air" : ", " + count(int(s.fly.size())) + " by air") + (s.follow.empty() ? "" : "; " + count(int(s.follow.size())) + (s.follow.size() == 1 ? " follows" : " follow")) + (stay ? "; " + count(stay) + (stay == 1 ? " is" : " are") + " not ready and" + (stay == 1 ? " stays" : " stay") : ""));
    line("Day", day(s.hour) + say(", %02d:00", s.hour % 24));
    w.day = w.rows.size() - 1;
    line("There", s.divisions + s.coming == 0 ? "nobody known near it" : (s.divisions ? count(s.divisions) + (s.divisions == 1 ? " division" : " divisions") + " known at the beach" : "nobody known at the beach") + (s.coming ? ", " + count(s.coming) + " within three days" : "") + (s.works >= 20 ? ", fortifications" : ""), s.sum.chance < -100);
    const double r = s.seaTheirs / std::max(1.0, s.seaOurs);
    const std::string sea = s.seaTheirs < 20 ? "no enemy fleet" : r > 1 ? "the enemy's fleet is " + by(r) : "our fleet is " + by(1 / std::max(0.01, r));
    const std::string sky = s.skyOurs < 8 && s.skyTheirs < 8 ? "no fighters of either side" : s.skyOurs < 8 ? "none of our fighters reach it" : s.skyTheirs < 8 ? "the sky is ours" : say("%d of our fighters to %d", s.skyOurs, s.skyTheirs);
    line("Sea, sky", sea + "; " + sky, s.sum.sea + s.sum.sky < -150);
    w.main = w.rows.size();
    line("From", harbours(c, s.from) + (s.ships ? say(": %d ships, ", s.ships) + (s.atSea < 36 ? say("%d hours at sea", s.atSea) : count((s.atSea + 12) / 24) + " days at sea") : ""));
    line("First hour", some(s.wave) + " men; " + (s.craft < 300 ? "ships' boats, hardly any landing craft" : "landing craft for " + some(s.craft)), s.coast.craft < 50);
    line("The shore", std::string(campaign::shores::words(campaign::shores::Kind(s.kind))) + (s.tide >= 2.5 ? say(", tide %.0f m", s.tide) : ""), s.kind == campaign::shores::Cliff);
    line("The night", s.moon > 0.75 ? "bright moon" : s.moon > 0.35 ? "half moon" : "dark, no moon to speak of");
    line("Supply", say("%s of %s tonnes a day over the beach", thousands(std::min(s.beachBrings, s.needs)).c_str(), thousands(s.needs).c_str()) + (near && s.portBrings ? ", " + thousands(s.portBrings / 100 * 100) + " by the harbour" : ""), s.feeds < all);
    if (s.lost >= 5) line("On the way", say("%d in 100 may drown", (s.lost + 5) / 10), s.lost >= 60);
    line("Ready in", count(s.days) + " days; " + "the enemy may notice");
    return w;
}

// ---- The slip ---------------------------------------------------------------------------------------------------------------
// Divisions of those in hand, one by one or by their staffs. False: that place is no matter for ships, and the usual orders hold.
bool Ui::landPoint(app::Game& g, Spot to) {
    if (!g.war || !g.war->sea || !g.war->war(g.nation)) return false;
    const Campaign& c = *g.war;
    int cell = c.ground->cellAt(to.x, to.y);
    if (cell >= 0 && !c.ground->land[size_t(cell)]) {           // on the water close to a coast he means the coast
        const int x = c.ground->x(cell), y = c.ground->y(cell);
        double near = 1e18;
        cell = -1;
        for (int b = -3; b <= 3; ++b) for (int a = -3; a <= 3; ++a) if (const int qx = x + a, qy = y + b; qx >= 0 && qy >= 0 && qx < c.ground->w && qy < c.ground->h) if (const int q = qy * c.ground->w + qx; c.ground->land[size_t(q)]) if (const Spot m = spot(g, q); std::hypot(m.x - to.x, m.y - to.y) < near) near = std::hypot(m.x - to.x, m.y - to.y), cell = q;
    }
    if (cell < 0) return false;
    std::vector<int> all;
    for (int k : g.formations) for (int i : k < kStaff ? std::vector<int>{k} : under(g, k - kStaff)) if (commanded(g, i) && c.units[size_t(i)].nation == g.nation && std::find(all.begin(), all.end(), i) == all.end()) all.push_back(i);
    if (all.empty()) return false;
    const uint8_t there = c.owner[size_t(cell)];
    const bool shore = c.enemies(g.nation, there) && !c.passes(g.nation, there);
    bool walks = false, pressed = false;
    for (int i : all) { const Unit& u = c.units[size_t(i)]; walks |= u.state != State::OnShip && c.ground->byLand(u.cell, cell); pressed |= u.inField() && (u.cut > 0 || c.hostileNear(u.cell, g.nation) > 0); }
    if (walks) return false;
    if (shore) return landOpen(g, all, cell, false);
    return pressed && c.passes(g.nation, there) && landOpen(g, all, -1, true);
}
bool Ui::landOpen(app::Game& g, std::vector<int> units, int cell, bool away, int day_) {
    const Campaign& c = *g.war;
    Campaign::Sketch s = away ? c.considerAway(g.nation, units, cell) : c.considerLanding(g.nation, units, cell, day_);
    if (!s.ok) { refusal_ = capital(s.no), refusedAt_ = -1, g.report("refused: " + s.no); return true; }
    const bool more = beach_.open && beach_.more;
    if (!beach_.open) slips_.lay({.which = kLanding, .his = true, .hand = g.formations, .about = [&g] { return g.war && g.war->war(g.nation); }, .gone = [this] { beach_ = {}; }}, around(g));
    beach_ = {}, beach_.open = true, beach_.more = more, beach_.units = std::move(units), beach_.cell = cell, beach_.day = day_, beach_.hour = c.hour, beach_.s = std::move(s);
    sound::play(sound::Cue::Pencil);
    g.report(std::string(away ? "evacuation: " : "landing: ") + c.place(beach_.s.place) + ", " + beachWords(g, beach_.s).verdict);
    return true;
}
bool Ui::landAway(const app::Game& g, const std::vector<int>& units) {
    const Campaign& c = *g.war;
    if (!c.sea || units.empty() || !c.war(g.nation)) return false;
    if (awayFor_.first == c.hour && awayFor_.second == units) return awayCan_;
    awayFor_ = {c.hour, units}, awayCan_ = false;
    std::vector<int> all;
    int pressed = 0;
    for (int i : units) if (const Unit& u = c.units[size_t(i)]; u.nation == g.nation && u.inField() && u.state != State::Mobilising && !c.landingOf(i)) all.push_back(i), pressed += u.cut > 12 || c.hostileNear(u.cell, g.nation) > 0;
    if (all.empty() || pressed * 2 < int(all.size())) return false;
    // At home nobody goes to sea because he is attacked: only whoever has no way back over land to his own capital.
    if (const int home = c.seat(g.nation); home >= 0 && c.landOf(g.nation, {c.units[size_t(all[0])].cell})[size_t(home)]) return false;
    return awayCan_ = c.wayOut(g.nation, all, c.units[size_t(all[0])].cell) >= 0;
}
void Ui::landClose(app::Game& g) { slips_.close(kLanding, around(g)), beach_ = {}; }
bool Ui::landSign(app::Game& g) {
    if (!beach_.open || !slips_.signs(kLanding, frame_)) return false;
    const Campaign::Sketch s = beach_.s;
    const int id = g.war->orderLanding(s);
    if (id < 0) { refusal_ = "That cannot be done now", refusedAt_ = -1; return true; }
    const Landing& l = *g.war->landing(id);
    news_.push_back({g.war->hour, s.away ? "Our divisions " + l.at() + " are to be taken off by sea." : "A landing " + l.at() + " is being prepared for " + day(l.hour) + ".", 0, 2, true, spot(g, l.place)});
    did("landing"), sound::play(sound::Cue::Stamp), g.report(std::string(s.away ? "evacuation" : "landing") + " signed: " + l.name + ", " + day(l.hour));
    landClose(g);
    if (l.hq >= 0) g.formations = {kStaff + l.hq};
    return true;
}
void Ui::beachSheet(Paint& p, app::Game& g) {
    if (!beach_.open || !slips_.shows(kLanding, frame_)) return;
    if (beach_.hour / 24 != g.war->hour / 24) { landOpen(g, beach_.units, beach_.cell, beach_.s.away, beach_.day); if (!beach_.open) return; }
    const Campaign& c = *g.war;
    const Campaign::Sketch& q = beach_.s;
    const BeachWords w = beachWords(g, q);
    const float s = p.s, l = std::max(1.0f, s), wide = kWide * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, inner = wide - 24 * s;
    const auto verdict = p.wrap(w.verdict, 14, inner), fails = p.wrap(w.fails, 13, inner);
    const size_t rows = beach_.more ? w.rows.size() : w.main;
    const float head = 70 * s;
    std::vector<std::vector<std::string>> facts;
    float tall = 0;
    for (size_t i = 0; i < rows; ++i) facts.push_back(p.lines(w.rows[i].text, 13, inner - head - (int(i) == int(w.day) && !q.away ? 44 * s : 0))), tall += 8 + 15 * float(facts.back().size());
    const float h = (46 + float(verdict.size()) * 17 + 5 + float(fails.size()) * 16 + 8 + tall + 24 + 46) * s;
    slip_ = {x1 - wide, y1 - h, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}, "landing:slip"});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, q.away ? "Away by sea" : "Landing " + Landing::at(c.shoreName(q.port >= 0 && c.ground->apart(q.port, q.place) <= 6 ? q.port : q.place)), 23, kInk, inner);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = slip_.y0 + 53 * s;
    for (auto& t : verdict) p.type(x, y, t, 14, w.mood > 0 ? kBlue : w.mood < 0 ? kRed : kInk), y += 17 * s;
    y += 5 * s;
    for (auto& t : fails) p.type(x, y, t, 13, kInk), y += 16 * s;
    y += 8 * s;
    for (size_t i = 0; i < rows; ++i) {
        p.t.box(x, y - 13 * s, r, y - 13 * s + l, kRule), p.sign(x, y + 1 * s, w.rows[i].head, 13, kFaint);
        if (int(i) == int(w.day) && !q.away) {                  // an earlier day, or a later one, that suits as well
            button(p, {r - 42 * s, y - 10 * s, r - 23 * s, y + 6 * s}, "<", 0, false, q.sooner >= 0 ? std::function<void()>([this, &g, at = q.sooner] { landOpen(g, beach_.units, beach_.cell, false, at); }) : std::function<void()>{}, kBlue, "landing:sooner");
            button(p, {r - 19 * s, y - 10 * s, r, y + 6 * s}, ">", 0, false, q.later >= 0 ? std::function<void()>([this, &g, at = q.later] { landOpen(g, beach_.units, beach_.cell, false, at); }) : std::function<void()>{}, kBlue, "landing:later");
        }
        for (auto& t : facts[i]) p.sign(x + head, y + 1 * s, t, 13, w.rows[i].bad ? kRed : kInk), y += 15 * s;
        y += 8 * s;
    }
    linkRow(p, {x, y - 14 * s, x + 90 * s, y + 6 * s}, beach_.more ? "Less" : "More", [this] { beach_.more = !beach_.more; }, "landing:more");
    y = y1 - 40 * s;
    const Rect ok{x, y, x + 150 * s, y + 28 * s};
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(kRed, 0.7f));
    stamp(p, ok, q.away ? "Take them off" : "Prepare", kRed);
    hots_.push_back({ok, [this, &g] { landSign(g); }, {}, "button:Landing"});
    button(p, {r - 52 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this, &g] { landClose(g); }, kBlue, "button:Cancel");
}

// ---- How it gets on -----------------------------------------------------------------------------------------------------------
// One of ours in hand: what is ready, when it sails, what has come ashore, what it lives on.
std::vector<std::string> Ui::landState(const app::Game& g, const Landing& l) const {
    const Campaign& c = *g.war;
    std::vector<std::string> out;
    int there = 0, men = 0, boards = 0, at_sea = 0, back = 0, home_ = 0;
    for (auto& p : l.parts) {
        const Unit& u = c.units[size_t(p.unit)];
        if (u.gone_()) continue;
        const navy::Voyage* v = c.sea.voyage(p.unit);
        if (p.is == Landing::Part::OnLand && u.inField()) ++there, men += u.men;
        if (p.is == Landing::Part::Boards) v && v->leg >= navy::Voyage::Sailing ? ++at_sea : ++boards;
        if (p.is == Landing::Part::Back) ++back, home_ += u.men;
    }
    const int n = int(l.parts.size()), dead = l.sum(&Landing::Part::fallen) + l.sum(&Landing::Part::drowned), taken = l.sum(&Landing::Part::taken);
    const std::string cost = (dead ? some(dead) + " dead or wounded" : "") + (taken ? (dead ? ", " : "") + some(taken) + " taken prisoner" : "");
    if (l.away) {
        int on = 0, left = 0;
        for (auto& p : l.parts) if (p.is == Landing::Part::Waits && !c.units[size_t(p.unit)].gone_()) on += p.ashore, left += c.units[size_t(p.unit)].men;
        if (l.phase == Landing::Gathers) out.push_back("The ships are there " + day(l.hour) + say(", %02d:00.", l.hour % 24));
        else out.push_back(some(on + home_) + " men are away, " + some(left) + " still on land.");
        if (!cost.empty()) out.push_back(capital(cost) + ".");
        return out;
    }
    switch (l.phase) {
    case Landing::Gathers:
        out.push_back((l.hour - c.hour < 48 ? say("In %d hours, ", l.hour - c.hour) : say("In %d days, ", (l.hour - c.hour) / 24)) + day(l.hour) + say(" at %02d:00.", l.hour % 24) + (boards ? " " + capital(count(boards)) + (boards == 1 ? " division goes on board." : " divisions go on board.") : ""));
        if (l.known) out.push_back("The enemy seems to know that something is coming.");
        if (l.delays) out.push_back(l.delays == 1 ? "Put off a day by the weather." : "Put off " + count(l.delays) + " days by the weather.");
        break;
    case Landing::Sails: out.push_back(capital(count(at_sea)) + (at_sea == 1 ? " division is at sea." : " divisions are at sea.") + " The first men go ashore " + day(l.hour) + say(", %02d:00.", l.hour % 24)); break;
    case Landing::Storms: {
        int on = 0;
        for (auto& p : l.parts) on += p.is == Landing::Part::Wades || p.is == Landing::Part::OnLand ? p.ashore : 0;
        out.push_back(some(on) + " men are ashore after " + (c.hour - l.begun < 2 ? "an hour" : say("%d hours", c.hour - l.begun)) + (there ? ", " + count(there) + " of " + count(n) + " divisions have their beach." : ". The beach is not ours yet."));
        if (!cost.empty()) out.push_back(capital(cost) + ".");
        break;
    }
    case Landing::Ashore:
        out.push_back(capital(count(there)) + (there == 1 ? " division" : " divisions") + " ashore, " + some(men) + " men" + (at_sea + boards ? "; " + count(at_sea + boards) + (at_sea + boards == 1 ? " on its way." : " on their way.") : "."));
        out.push_back(say("%s of %s tonnes a day arrive", thousands(std::min(l.brings, l.needs) / 10 * 10).c_str(), thousands(l.needs / 10 * 10).c_str()) + (l.port < 0 ? ", over the beach." : l.portAt < 0 ? ". " + c.shoreName(l.port) + " is not ours yet." : l.surprise ? " by the harbour." : ". The harbour is being cleared."));
        if (!cost.empty()) out.push_back(capital(cost) + ".");
        break;
    default: break;
    }
    return out;
}
const Landing* Ui::landShown(const app::Game& g) const {
    const int h = openHq(g);
    const Landing* l = nullptr;
    if (g.war) for (auto& k : g.war->landings) if (k.live() && k.nation == g.nation && ((h >= 0 && k.hq == h) || (k.away && !g.formations.empty() && g.formations[0] < kStaff && std::any_of(k.parts.begin(), k.parts.end(), [&](auto& q) { return q.unit == g.formations[0]; })))) l = &k;
    if (!l || beach_.open || ask_ || pool_ || lull_ || slips_.his() || pencils_.count(h) || (l->phase >= Landing::Ashore && !l->away)) return nullptr;
    return l;
}
void Ui::landStatus(Paint& p, app::Game& g) {
    const Landing* l = landShown(g);
    if (!l) return;
    const float s = p.s, line = std::max(1.0f, s), wide = 300 * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, inner = wide - 24 * s;
    std::vector<std::string> words;
    for (auto& t : landState(g, *l)) for (auto& u : p.wrap(t, 13.5f, inner)) words.push_back(u);
    const bool early = l->phase == Landing::Gathers && !l->away, can = l->phase < Landing::Storms || l->away;
    const float high = (48 + float(words.size()) * 17 + (can ? 40 : 6)) * s;
    slip_ = {x1 - wide, y1 - high, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}, "landing:state"});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, l->away ? "Away from " + l->name : "Landing " + l->at(), 21, kInk, inner);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + line, alpha(kInk, 0.6f));
    float y = slip_.y0 + 53 * s;
    for (auto& t : words) p.type(x, y, t, 13.5f, kInk), y += 17 * s;
    if (!can) return;
    y = y1 - 34 * s;
    const bool untouched = early && std::none_of(l->parts.begin(), l->parts.end(), [](auto& q) { return q.is != Landing::Part::Waits; });
    if (early) button(p, {x, y, x + 104 * s, y + 22 * s}, "Three days later", 0, false, untouched ? std::function<void()>([this, &g, id = l->id, at = l->hour + 72] { if (g.war->putOff(id, at)) sound::play(sound::Cue::Pencil), g.report("landing: put off to " + day(g.war->landing(id)->hour)); }) : std::function<void()>{}, kBlue, "landing:off");
    button(p, {r - 80 * s, y, r, y + 22 * s}, l->away ? "Stop" : "Call it off", 0, false, [this, &g, id = l->id] { if (g.war->callOff(id)) sound::play(sound::Cue::Paper), g.report("landing: called off"); }, kRed, "landing:stop");
}

// ---- On the map ---------------------------------------------------------------------------------------------------------------
void Ui::drawLandings(Paint& p, app::Game& g) {
    if (!g.war || !g.war->sea || plans_ == 2 || p.v.camera.dist > 6e6) return;
    const Campaign& c = *g.war;
    const float s = p.s;
    const double dist = p.v.camera.dist, now = g.minutes() / 60;
    auto at_ = [&](navy::Point q) { return p.at({double(q.x), double(q.y)}); };
    if (beach_.open) {                                          // in pencil
        std::vector<Pixel> way;
        for (auto q : beach_.s.way) way.push_back(at_(q));
        if (way.size() > 1) p.arrow(way, 2.2f * s, 3 * s, 14 * s, {kBlue, kHalo, 1.5f * s, 0, true});
        for (int b : beach_.s.beaches) if (const Pixel q = p.at(spot(g, b)); q.ok) p.t.disc(q.x, q.y, 4 * s, kPaper, kBlue);
    }
    for (auto& l : c.landings) if (l.live() && (c.friends(g.nation, l.nation) || (l.phase >= Landing::Storms && !l.away))) {
        const bool ours = c.friends(g.nation, l.nation);
        const uint32_t ink = ours ? kBlue : kRed;
        const Pixel mark = p.at(spot(g, l.place));
        for (auto& q : l.parts) if (const navy::Voyage* v = c.sea.voyage(q.unit); v && ours) {
            // The way they still have to go, and where they are.
            if (v->leg <= navy::Voyage::Sailing && dist < 4e6) {
                std::vector<Pixel> way;
                const navy::Merchant m = c.sea.steamer(*v, std::min(v->ships - 1, std::countr_one(v->sunk)), now);
                const navy::Point here{int32_t(m.x), int32_t(m.y)};
                size_t from = 0;
                double least = 1e18;
                if (v->leg == navy::Voyage::Sailing) { for (size_t k = 0; k < v->way.size(); ++k) if (const double d = navy::apart(v->way[k], here); d < least) least = d, from = k; way.push_back(at_(here)); if (from + 1 < v->way.size() && navy::apart(v->way[from + 1], here) < navy::apart(v->way[from + 1], v->way[from])) ++from; }
                for (size_t k = from; k < v->way.size(); ++k) way.push_back(at_(v->way[k]));
                if (way.size() > 1) p.arrow(way, 1.6f * s, 2 * s, 10 * s, {alpha(ink, 0.75f), alpha(kHalo, 0.7f), 1.1f * s, 7 * s, true});
                if (v->leg == navy::Voyage::Sailing && dist > 60e3) if (const Pixel a = at_(here); a.ok) for (int k = 0; k < std::min<int>(8, v->ships - std::popcount(v->sunk)); ++k) {        // so many hulls in two columns
                    const float cx = a.x + float(k % 2) * 6 * s - 3 * s, cy = a.y + float(k / 2) * 5 * s - 7 * s;
                    p.t.line(cx - 2.6f * s, cy, cx + 2.6f * s, cy, 3.4f * s, kHalo), p.t.line(cx - 2.2f * s, cy, cx + 2.2f * s, cy, 2 * s, ink);
                }
            }
            // Waves on their way to the beach: short strokes that run in, one behind the other, as long as anybody is still on board.
            if (v->leg == navy::Voyage::Landing && v->what.shore && q.beach >= 0 && dist < 900e3) {
                const Pixel a = at_(v->way.back()), b = p.at(spot(g, q.beach));
                if (!a.ok || !b.ok) continue;
                const float dx = b.x - a.x, dy = b.y - a.y, n = std::hypot(dx, dy) + 0.01f, ux = dx / n, uy = dy / n, reach = std::max(n, 26 * s);
                for (int k = 0; k < 4; ++k) {
                    const float t = float(std::fmod(now * 0.9 + k * 0.25, 1.0)), cx = b.x - ux * reach * (1 - t), cy = b.y - uy * reach * (1 - t), w = 7 * s;
                    p.t.line(cx - uy * w, cy + ux * w, cx + uy * w, cy - ux * w, 2 * s, alpha(ink, 0.25f + 0.6f * t));
                }
            }
        }
        if (l.phase < Landing::Storms) {                        // where it goes: a ring in pencil
            if (mark.ok && ours) p.t.disc(mark.x, mark.y, 4.5f * s, kPaper, ink);
            continue;
        }
        if (l.away || dist > 2.5e6) continue;
        // The beachhead has its front like any other; here is what it lives on.
        if (mark.ok && ours && dist < 1.6e6) {
            const float share = l.needs > 0 ? std::min(1.0f, float(l.brings) / float(l.needs)) : 1;
            const std::string t = l.name + (l.phase == Landing::Storms ? "" : say(": %d %% supplied", int(share * 100 + 0.5f)));
            const float w = p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}), x = mark.x - w / 2, y = mark.y + 26 * s;
            p.sign(x, y, t, 13, share < 0.5f ? kRed : ink, Left, kHalo);
            if (l.phase == Landing::Ashore) p.gauge({x, y + 4 * s, x + w, y + 9 * s}, share, share < 0.5f ? kRed : kWell);
        }
    }
}
}  // namespace ui
