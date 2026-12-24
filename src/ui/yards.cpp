// The yards, a page of the Navy: each yard with its slips, what lies on them and how far it is, what is being fitted out, what comes next; beside it the ship he looks at, or what he could lay down. And the drawing
// board for a ship of his own (a sort of drafting, arsenal.cpp). The rules are src/campaign/yards.cpp and src/arsenal/ship.cpp; until he changes something the page shows what history had there.
#include "arsenal/arsenal.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using campaign::Drawing;
using campaign::Keel;
namespace {
constexpr uint32_t kDraft = rgb(0x2f5a86);
const char* const kKind[] = {"battleship", "aircraft carrier", "heavy cruiser", "light cruiser", "destroyer", "submarine", "escort"};
const char* const kKinds[] = {"Battleships", "Carriers", "Heavy cruisers", "Light cruisers", "Destroyers", "Submarines", "Escorts"};
const char* const kKindTab[] = {"Battleship", "Carrier", "Heavy cruiser", "Light cruiser", "Destroyer", "Submarine", "Escort"};
// "Lion class", "Type 1936": as one speaks of it. What stands in brackets is for the files.
std::string classed(std::string name, bool own = false) { if (const size_t b = name.find(" ("); b != std::string::npos && !own) name.resize(b); return own || name.empty() || name.find("Type") == 0 || name.find("class") != std::string::npos || name.find(" as a carrier") != std::string::npos || name.find("Narvik") != std::string::npos ? name : name + " class"; }
std::string month(int day) { const auto d = calendar::dateOf(day); return std::string(calendar::monthName(d.month)) + " " + std::to_string(d.year); }
std::string months(int days) { const int n = (days + 15) / 30; return n < 2 ? say("%d weeks", (days + 3) / 7) : say("%d months", n); }
Outline outlineOf(const arsenal::Vessel& v, int turrets, int each) {
    Outline o;
    o.kind = Outline::Ship;
    const int funnels = v.kind == arsenal::Submarine ? 0 : v.kind == arsenal::Escort || v.tons < 1200 ? 1 : v.kind == arsenal::Battleship || v.kind == arsenal::Carrier ? 1 : 2;
    o.v = {float(v.length), float(v.beam), float(v.tons), float(v.kind), float(turrets), float(each), float(v.calibre), float(v.belt), float(v.flak), float(funnels), float(v.planes), float(v.tubes)};
    return o;
}
Outline outlineOf(const arsenal::Vessel& v) {                   // of a class that is only known by its guns: as they are usually divided
    const int each = v.kind == arsenal::Destroyer ? v.guns > 6 ? 2 : 1 : v.kind >= arsenal::Submarine || v.guns < 4 ? 1 : v.guns % 3 == 0 && v.guns >= 9 ? 3 : v.guns >= 10 && v.calibre > 300 ? 4 : 2;
    return outlineOf(v, std::max(1, (v.guns + each - 1) / each), each);
}
arsenal::Vessel vesselOf(const navy::Class& c, int kind, int tons) {
    arsenal::Vessel v;
    v.kind = kind, v.tons = tons, v.length = c.length, v.beam = c.beam, v.draught = c.draught, v.knots = c.knots, v.cruise = c.cruise, v.range = c.range, v.belt = c.belt, v.deck = c.deck, v.guns = c.guns.number, v.calibre = c.guns.calibre, v.reach = c.guns.range, v.flak = c.flak, v.tubes = c.tubes, v.torpedoes = c.torpedoes, v.asw = c.asw, v.men = c.men;
    if (kind == arsenal::Carrier) v.planes = std::clamp(tons / 500, 12, 60);
    return v;
}
}  // namespace

// What the page is made of, worked out when something has changed: a day has passed, or he has said something. When everything will be ready takes longer to reckon: only for the page, and once a week.
void Ui::yardsNow(const app::Game& g, bool ahead) {
    auto& q = yards_;
    const int day = g.war->hour / 24;
    if (q.war != g.wars) q = {}, q.war = g.wars;
    const bool same = q.day == day && !q.dirty;
    if (same && (!ahead || q.foreseen >= 0)) return;
    if (!same) {
        std::vector<std::pair<int, int>> was;                   // what was foreseen for whom, while the row stays the same
        for (auto& k : q.docks.keels) was.push_back({k.ship, k.row});
        const campaign::Docks* d = g.war->docksOf(g.nation);
        q.docks = d ? *d : g.war->asItWas(g.nation), q.touched = d != nullptr, q.plans = g.war->shipPlans(g.nation);
        bool still = !q.dirty && day < q.foreseen + 7 && was.size() == q.docks.keels.size();
        for (size_t i = 0; still && i < was.size(); ++i) still = was[i] == std::pair<int, int>{q.docks.keels[i].ship, q.docks.keels[i].row};
        if (!still) q.foreseen = -1;
    }
    q.day = day, q.dirty = false;
    if (ahead && q.foreseen < 0) q.ahead = g.war->yardsAhead(q.docks, &q.rows), q.foreseen = day;
    if (!q.name.empty() && !q.naming) q.name.clear();
    q.pot = g.war->yardPot(q.docks, day), q.ask = 0;
    for (auto& k : q.docks.keels) if (k.state != Keel::Waits && !k.stopped) q.ask += k.cost / std::max<int64_t>(1, k.need / 1000);
    for (auto& w : q.docks.rows) if (w.left && !w.stopped && day >= w.begins) q.ask += q.pot * w.share / 100;
}
std::string Ui::keelName(const app::Game& g, const Keel& k) const { return k.ship >= 0 ? g.war->sea.ships[size_t(k.ship)].name : k.row >= 0 ? g.war->drafting->laid[size_t(k.row)].name : ""; }
// Does something to a ship in the yards. Those that no list has are ships only from his first word on.
void Ui::yardDo(app::Game& g, const Keel& k, const std::function<void(int ship)>& what) {
    const std::string name = keelName(g, k);
    if (!g.war->takeYards(g.nation)) return;
    for (auto& d : g.war->docks) if (d.nation == g.nation) for (auto& q : d.keels) if (g.war->sea.ships[size_t(q.ship)].name == name) { what(q.ship); break; }
    yards_.dirty = true, yards_.chosen = name, did("yards"), sound::play(sound::Cue::Pencil);
}
bool Ui::yardKey(int k) {
    auto& q = yards_;
    if (!q.naming) return false;
    if (k == SDLK_RETURN || k == SDLK_ESCAPE) q.naming = false;
    else if (k == SDLK_BACKSPACE) { if (!q.name.empty()) chop(q.name); }
    else if (q.name.size() < 26) if ((k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') || k == ' ' || k == '-' || k == '.') { const bool first = q.name.empty() || q.name.back() == ' ' || q.name.back() == '-'; q.name += char(first && k >= 'a' && k <= 'z' ? k - 32 : k); }
    return true;
}

// Whoever lives on what comes by sea needs escorts, as many as there are boats to hunt; whoever is the weaker at sea needs boats; and whoever has neither to fear, great ships.
std::string Ui::yardIdea(const app::Game& g, int& kind) const {
    const auto& c = *g.war;
    int boats = 0, hunters = 0, mine = 0, great = 0, theirs = 0;
    std::map<int, int> whose;                                   // [country]: battleships
    for (auto& s : c.sea.ships) if (!s.gone() && s.state != navy::State::Building) {
        if (s.nation == g.nation) { hunters += s.kind == navy::Kind::Escort || s.kind == navy::Kind::Destroyer, mine += s.kind == navy::Kind::Submarine, great += s.kind == navy::Kind::Battleship; continue; }
        if (c.friends(g.nation, s.nation)) continue;
        boats += s.kind == navy::Kind::Submarine;
        if (s.kind == navy::Kind::Battleship) ++whose[s.nation];
    }
    int most = 0;
    for (auto& [n, k] : whose) if (k > theirs) theirs = k, most = n;
    int coming = 0;
    for (auto& k : yards_.docks.keels) coming += k.kind == arsenal::Escort || k.kind == arsenal::Destroyer;
    const std::string id = c.landId(g.nation);
    if ((id == "GB" || id == "FR") && hunters + coming < boats * 3) { kind = arsenal::Escort; return say("Other navies have %d submarines. We have %d destroyers and escorts for all our convoys, and an escort takes eight months.", boats, hunters); }
    if (great * 2 < theirs && mine < 150) { kind = arsenal::Submarine; return say("The %s fleet has %d battleships, we have %d. We shall not catch up in ten years; a submarine is ready within the year.", people(c.nations[size_t(most)].name).c_str(), theirs, great); }
    if (hunters < 40) { kind = arsenal::Destroyer; return say("We have %d destroyers and escorts. Our great ships cannot leave harbour without them.", hunters); }
    return "";
}

void Ui::yardsPage(Paint& p, app::Game& g, Rect r) {
    auto& q = yards_;
    const float s = p.s, l = std::max(1.0f, s);
    const auto& c = *g.war;
    if (!c.drafting || !c.sea || c.landId(g.nation).empty()) { p.sign(r.x0, r.y0 + 20 * s, "This country builds no warships of its own.", 14); return; }
    yardsNow(g, true);
    const auto& D = *c.drafting;
    const std::string id = c.landId(g.nation);
    const float mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.665f), wide = mid - 18 * s;
    const int today = c.hour / 24;

    // ---- The yards, a line each: great slips, middle ones, and the small ones as little boxes ----
    std::vector<int> mine;
    for (size_t i = 0; i < D.yards.size(); ++i) if (D.yards[i].nation == id) mine.push_back(int(i));
    const float foot = r.y1 - 74 * s, row = std::min(34.0f * s, (foot - r.y0 - 14 * s) / float(std::max<size_t>(1, mine.size())));
    p.sign(r.x0 + 158 * s, r.y0 + 8 * s, "on the slips: great, middle and small ones", 11.5f, kFaint), p.sign(wide, r.y0 + 8 * s, "at the quay, being fitted out", 11.5f, kFaint, Right);
    float y = r.y0 + 13 * s;
    auto choose = [this](const std::string& name) { return [this, name] { yards_.chosen = name, yards_.lays = false, sound::play(sound::Cue::Paper); }; };
    auto cell = [&](Rect b, const Keel* k, size_t at, bool small) {
        const std::string name = k ? keelName(g, *k) : "";
        const bool on = k && q.chosen == name && !q.lays;
        if (!k) {
            for (float x = b.x0; x < b.x1 - 2 * s; x += 6 * s) p.t.box(x, b.y1 - l, x + 3 * s, b.y1, alpha(kInk, 0.35f));
            if (!small) p.t.frame(b.x0, b.y0, b.x1, b.y1, l, alpha(kInk, 0.13f));
            return;
        }
        const float share = float(std::clamp(double(k->work) / double(std::max<int64_t>(1, k->state == Keel::Afloat ? k->need : k->slip)), 0.0, 1.0));
        const uint32_t ink = k->stopped ? kRed : k->first ? kBlue : alpha(kInk, 0.75f);
        if (small) {
            p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kInk, over(b) ? 0.28f : 0.12f)), p.t.box(b.x0, b.y1 - (b.y1 - b.y0) * share, b.x1, b.y1, on ? kBlue : ink);
        } else {
            p.t.box(b.x0, b.y0, b.x1, b.y1, on ? kWash : alpha(kInk, over(b) ? 0.12f : 0.06f)), p.t.frame(b.x0, b.y0, b.x1, b.y1, l, alpha(kInk, 0.4f));
            p.sign(b.x0 + 5 * s, b.y0 + (b.y1 - b.y0) * 0.56f, fits(p, name, 12, b.x1 - b.x0 - 10 * s), 12, on ? kBlue : kInk);
            p.t.box(b.x0 + 5 * s, b.y1 - 6 * s, b.x1 - 5 * s, b.y1 - 3 * s, alpha(kInk, 0.15f)), p.t.box(b.x0 + 5 * s, b.y1 - 6 * s, b.x0 + 5 * s + (b.x1 - b.x0 - 10 * s) * share, b.y1 - 3 * s, ink);
        }
        if (over(b)) { const auto& f = q.ahead[at]; hint_ = name + ", " + kKind[k->kind] + (k->stopped ? ": work has stopped" : f.done >= 0 ? ": ready in " + month(f.done) : ""); }
        hots_.push_back({b, choose(name), {}, "yard:ship:" + name});
    };
    for (int i : mine) {
        const auto& Y = D.yards[size_t(i)];
        const bool held = c.yardHeld(g.nation, i);
        const float base = y + row / 2 + 4 * s;
        p.sign(r.x0, row > 26 * s ? base - 6 * s : base, fits(p, row > 26 * s || Y.name.size() + Y.town.size() > 21 ? Y.name : Y.name + ", " + Y.town, 13, 150 * s), 13, held ? kInk : kRed);
        if (row > 26 * s) p.sign(r.x0, base + 7 * s, held ? Y.town : Y.town + ", not in our hands", 11, held ? kFaint : kRed);
        float x = r.x0 + 158 * s;
        for (int size = 0; size < 3; ++size) {
            std::vector<size_t> here;
            for (size_t k = 0; k < q.docks.keels.size(); ++k) if (const Keel& w = q.docks.keels[k]; w.yard == i && w.size == size && w.state == Keel::OnSlip) here.push_back(k);
            const int slips = std::max<int>(int(here.size()), D.slips(i, size, today));
            // A yard with forty small slips has narrow ones here: every boat keeps her line.
            const float each = size == 0 ? 109 * s : size == 1 ? 87 * s : std::clamp((wide - 74 * s - x) / float(std::max(1, slips)), 3.5f * s, 14 * s), cw = each - (size < 2 ? 5 * s : each < 8 * s ? 1 * s : 3 * s);
            for (int k = 0; k < slips; ++k) {
                if (x + cw > wide - 62 * s) break;
                cell({x, y + 2 * s, x + cw, y + row - 4 * s}, size_t(k) < here.size() ? &q.docks.keels[here[size_t(k)]] : nullptr, size_t(k) < here.size() ? here[size_t(k)] : 0, size == 2), x += each;
            }
            if (slips) x += 5 * s;
        }
        // At the quay: from the right.
        std::vector<size_t> quay;
        for (size_t k = 0; k < q.docks.keels.size(); ++k) if (const Keel& w = q.docks.keels[k]; w.yard == i && w.state == Keel::Afloat) quay.push_back(k);
        std::stable_sort(quay.begin(), quay.end(), [&](size_t a, size_t b) { return q.docks.keels[a].size < q.docks.keels[b].size; });
        float e = wide;
        for (size_t k : quay) { const bool small = q.docks.keels[k].size == 2; const float cw = small ? 11 * s : 78 * s; if (e - cw < x + 4 * s) break; cell({e - cw, y + 2 * s, e, y + row - 4 * s}, &q.docks.keels[k], k, small), e -= cw + 4 * s; }
        p.t.box(r.x0, y + row - 2 * s, wide, y + row - 2 * s + l, alpha(kRule, 0.5f));
        y += row;
    }

    // ---- The hands, and what he has signed ----
    float fy = foot + 6 * s;
    p.sign(r.x0, fy + 12 * s, "Work in the yards", 13.5f);
    const Rect bar{r.x0 + 158 * s, fy + 3 * s, wide - 150 * s, fy + 13 * s};
    const double most = double(std::max(q.pot, q.ask)) * 1.06;
    auto along = [&](int64_t v) { return bar.x0 + (bar.x1 - bar.x0) * float(double(v) / std::max(1.0, most)); };
    p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, along(std::min(q.ask, q.pot)), bar.y1, alpha(kInk, 0.65f));
    if (q.ask > q.pot) p.t.box(along(q.pot), bar.y0, along(q.ask), bar.y1, kRed);
    p.t.box(along(q.pot) - l, bar.y0 - 3 * s, along(q.pot) + l, bar.y1 + 3 * s, kInk);
    const int over_ = q.pot > 0 ? int(q.ask * 100 / q.pot) : 0;
    p.sign(wide, fy + 12 * s, over_ > 102 ? say("%d %% too much for the hands", over_ - 100) : !q.ask ? "nothing is being built" : over_ < 92 ? say("room for %d %% more", 100 - over_) : "all hands are at work", 12.5f, over_ > 102 ? kRed : over_ < 92 ? kWell : kInk, Right);
    fy += 21 * s;
    const Rect tick{r.x0, fy, r.x0 + 13 * s, fy + 13 * s};
    p.t.frame(tick.x0, tick.y0, tick.x1, tick.y1, l, kInk);
    if (q.docks.repairs) p.t.line(tick.x0 + 3 * s, tick.y0 + 6 * s, tick.x0 + 6 * s, tick.y1 - 3 * s, 1.8f * s, kBlue), p.t.line(tick.x0 + 6 * s, tick.y1 - 3 * s, tick.x1 - 2 * s, tick.y0 + 2 * s, 1.8f * s, kBlue);
    p.sign(tick.x1 + 7 * s, tick.y1 - 2 * s, "Damaged ships before new ones", 13);
    if (over({tick.x0, tick.y0 - 3 * s, tick.x1 + 200 * s, tick.y1 + 3 * s})) hint_ = "Ships in dock are mended half as fast again; everything on the slips takes a sixth longer";
    hots_.push_back({{tick.x0, tick.y0 - 3 * s, tick.x1 + 200 * s, tick.y1 + 3 * s}, [this, &g, yes = !q.docks.repairs] { g.war->repairsFirst(g.nation, yes), yards_.dirty = true, did("yards"), sound::play(sound::Cue::Pencil), g.report(yes ? "yards: repairs first" : "yards: new ships first"); }, {}, "yard:repairs"});
    // The treaty that binds the whole of its fleet, or the ones that bind each ship.
    std::string bound;
    for (auto& t : D.treaties) if (t.nation == id && t.share && today >= t.from && today < t.until) for (size_t o = 1; o < c.nations.size(); ++o) if (c.landId(uint8_t(o)) == t.of) bound = say("By tonnage our fleet is %d %% of the British. The agreement of 1935 allows %d %%.", c.shareOf(g.nation, uint8_t(o)), t.share);
    if (bound.empty()) for (auto& t : D.treaties) if (t.nation == id && t.kind == arsenal::Battleship && today >= t.from && today < t.until) {
        const std::string much = ": battleships up to " + thousands(t.tons / 100 * 100) + " tonnes.", until = today + 400 < t.until ? "" : ", until " + month(t.until - 1);
        bound = t.name + until + much;
        if (p.t.width(bound, {12.5f * s, 0, 0, 0.012f, Text::Sign}) > wide - tick.x1 - 224 * s) bound = t.name + much;
        break;
    }
    if (bound.empty()) bound = "No treaty limits our ships.";
    p.sign(wide, tick.y1 - 2 * s, fits(p, bound, 12.5f, wide - tick.x1 - 224 * s), 12.5f, kFaint, Right);
    fy += 20 * s;
    int waits = 0, next = -1;
    for (size_t k = 0; k < q.docks.keels.size(); ++k) if (q.docks.keels[k].state == Keel::Waits) { ++waits; if (next < 0 || q.docks.keels[k].laid < q.docks.keels[size_t(next)].laid) next = int(k); }
    if (next >= 0) {
        const std::string text = say("Next: %s, %s, to be laid down in %s", keelName(g, q.docks.keels[size_t(next)]).c_str(), kKind[q.docks.keels[size_t(next)].kind], month(std::max(today, q.docks.keels[size_t(next)].laid)).c_str()) + (waits > 1 && std::none_of(q.docks.rows.begin(), q.docks.rows.end(), [](auto& w) { return w.left; }) ? say("; %d more are ordered.", waits - 1) : ".");
        const Rect at{r.x0, fy, r.x0 + p.t.width(text, {12.5f * s, 0, 0, 0.012f, Text::Sign}), fy + 16 * s};
        p.sign(r.x0, fy + 11 * s, fits(p, text, 12.5f, wide - r.x0 - (std::any_of(q.docks.rows.begin(), q.docks.rows.end(), [](auto& w) { return w.left; }) ? 330 * s : 0)), 12.5f, over(at) ? kBlue : kInk);
        hots_.push_back({at, choose(keelName(g, q.docks.keels[size_t(next)])), {}, "yard:next"});
    }
    // What is being built in rows, at the end of that line.
    float at_ = wide;
    for (size_t i = q.docks.rows.size(); i-- > 0;) if (const auto& w = q.docks.rows[i]; w.left) {
        const auto& k = D.small[w.kind];
        const std::string text = say("%s: %d ready, %d to come", capital(k.many).c_str(), w.built, w.left);
        const Rect b{at_ - p.t.width(text, {12.5f * s, 0, 0, 0.012f, Text::Sign}), fy, at_, fy + 16 * s};
        p.sign(at_, fy + 11 * s, text, 12.5f, w.stopped ? kRed : over(b) ? kBlue : kInk, Right);
        hots_.push_back({b, [this, kind = arsenal::kShipKinds + w.kind] { yards_.lays = true, yards_.kind = kind, sound::play(sound::Cue::Paper); }, {}, say("yard:row:%d", int(w.kind))});
        at_ = b.x0 - 18 * s;
    }

    // ---- Beside it: the ship he looks at, or what he could lay down ----
    p.t.box(mid - 6 * s, r.y0, mid - 6 * s + l, r.y1, alpha(kInk, 0.25f));
    const float x = mid + 10 * s, e = r.x1;
    int at = -1;
    for (size_t k = 0; k < q.docks.keels.size(); ++k) if (keelName(g, q.docks.keels[k]) == q.chosen) at = int(k);
    if (at < 0 && !q.lays) {                                    // the greatest there is
        for (size_t k = 0; k < q.docks.keels.size(); ++k) if (q.docks.keels[k].state != Keel::Waits && (at < 0 || q.docks.keels[k].tons > q.docks.keels[size_t(at)].tons)) at = int(k);
        if (at >= 0) q.chosen = keelName(g, q.docks.keels[size_t(at)]); else q.lays = true;
    }
    const float tw = (e - x - 6 * s) / 2;
    chip(p, {x, r.y0, x + tw, r.y0 + 24 * s}, "In the yards", "", !q.lays, 0, [this] { yards_.lays = false, sound::play(sound::Cue::Paper); }, "yard:look");
    chip(p, {x + tw + 6 * s, r.y0, e, r.y0 + 24 * s}, "Lay down a ship", "", q.lays, 0, [this] { yards_.lays = true, sound::play(sound::Cue::Paper); }, "yard:lay");
    const Rect side{x, r.y0 + 32 * s, e, r.y1};
    if (q.lays) return yardLay(p, g, side);
    if (at < 0) { p.sign(x, side.y0 + 20 * s, "Nothing lies in our yards.", 14, kFaint); return; }
    const Keel k = q.docks.keels[size_t(at)];
    const auto& f = q.ahead[size_t(at)];
    arsenal::Vessel v;
    std::string cls;
    if (k.ship >= 0) { const auto& a = c.sea.ships[size_t(k.ship)]; const auto& w = c.sea.book->classes[size_t(a.type)]; v = vesselOf(w, k.kind, k.tons), cls = w.name; }
    else {
        cls = D.laid[size_t(k.row)].cls;
        for (auto& w : c.sea.book->classes) if (w.name == cls) v = vesselOf(w, k.kind, k.tons);
        if (auto* m = D.meantBy(id, cls)) v = m->v;
        if (!v.length) v = arsenal::vessel(D, id, arsenal::usual(D, id, k.kind)), v.tons = k.tons;
    }
    blueprint(p, {x, side.y0, e, side.y0 + 118 * s}, outlineOf(v), kDraft, true);
    y = side.y0 + 138 * s;
    p.sign(x, y, fits(p, q.chosen, 19, e - x - 104 * s), 19), p.sign(e, y, thousands(k.tons) + " tonnes", 13.5f, kInk, Right), y += 17 * s;
    p.sign(x, y, fits(p, kKindTab[k.kind] + (cls.empty() || cls == q.chosen ? "" : ", " + classed(cls)), 12.5f, e - x), 12.5f, kFaint), y += 20 * s;
    auto line = [&](const char* what, const std::string& text, uint32_t ink = kInk) { p.sign(x, y, what, 12.5f, kFaint), p.sign(e, y, text, 13, ink, Right), y += 17 * s; };
    const auto& Y = D.yards[size_t(k.yard)];
    line("Yard", Y.name + ", " + Y.town);
    line(k.state == Keel::Waits ? "To be laid down" : "Laid down", month(k.state == Keel::Waits ? f.laid >= 0 ? f.laid : std::max(today, k.laid) : k.laid));
    if (k.state != Keel::Afloat) line("Leaves the slip", k.stopped ? "work has stopped" : f.launched >= 0 ? month(f.launched) : "not within ten years", k.stopped ? kRed : kInk);
    line("Ready", k.stopped ? "work has stopped" : f.done >= 0 ? month(f.done) : "not within ten years", k.stopped ? kRed : kBlue);
    line("Speed, armour", say("%d knots", v.knots) + (v.belt ? say(", %d mm", v.belt) : ""));
    if (v.guns) line("Guns", say("%d of %.1f cm", v.guns, v.calibre / 10.0) + (v.tubes ? say(", %d tubes", v.tubes) : "")); else if (v.tubes) line("Torpedo tubes", std::to_string(v.tubes));
    if (k.state != Keel::Waits && !k.stopped && q.touched) line("Pace", say("%d %% of the usual", k.given / 10), k.given < 850 ? kRed : k.given > 1050 ? kWell : kInk);
    // What the admirals would lay down.
    if (int kind = -1; y < r.y1 - 150 * s) if (const std::string why = yardIdea(g, kind); kind >= 0) {
        const auto w = p.lines(why, 12.5f, e - x - 22 * s);
        const float high = 26 * s + 15 * s * float(w.size()), top = r.y1 - 72 * s - high;
        if (top > y + 2 * s) {
            const Rect b{x, top, e, top + high};
            p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kDraft, over(b) ? 0.16f : 0.09f)), p.t.box(b.x0, b.y0, b.x0 + 3 * s, b.y1, kDraft), p.sign(x + 12 * s, top + 16 * s, std::string("Your admirals propose ") + (kind == arsenal::Escort ? "escorts" : kind == arsenal::Submarine ? "submarines" : "destroyers"), 13, kDraft);
            for (size_t i = 0; i < w.size(); ++i) p.sign(x + 12 * s, top + 32 * s + 15 * s * float(i), w[i], 12.5f);
            hots_.push_back({b, [this, kind] { auto& d = yards_; d.lays = true, d.kind = kind, d.plan = 0, d.many = 4, d.name.clear(), d.naming = false, sound::play(sound::Cue::Paper); }, {}, "yard:idea"});
        }
    }
    // What can be done with her.
    const float bw = (e - x - 8 * s) / 2, by = r.y1 - 58 * s;
    auto press = [&](int i, const char* word, uint32_t ink, const char* hint, const std::string& name, std::function<void(int)> what, bool can = true) {
        const Rect b{x + (bw + 8 * s) * float(i % 2), by + 30 * s * float(i / 2), x + (bw + 8 * s) * float(i % 2) + bw, by + 30 * s * float(i / 2) + 25 * s};
        button(p, b, word, 0, false, can ? std::function<void()>([this, &g, k, what, name] { yardDo(g, k, what), g.report("yards: " + name); }) : nullptr, ink, "yard:" + name);
        if (over(b)) hint_ = hint;
    };
    if (k.state == Keel::Waits) press(0, "Strike her off", kRed, "She is not laid down: her slip and her hands are free for others", "strike", [&g](int n) { g.war->scrapShip(g.nation, n); });
    else {
        press(0, k.first ? "In her turn" : "Before all others", kBlue, k.first ? "She takes her turn again" : "She gets a quarter more hands than usual, and the others what is left", "first", [&g, yes = !k.first](int n) { g.war->hastenShip(g.nation, n, yes); });
        press(1, k.stopped ? "Resume work" : "Stop work", k.stopped ? kBlue : kInk, k.stopped ? "Work on her begins again" : "Her hands go to the others. She stays where she lies", "stop", [&g, yes = !k.stopped](int n) { g.war->stopShip(g.nation, n, yes); });
        press(2, "Break her up", kRed, "What was done is lost, and the slip is free", "scrap", [&g](int n) { g.war->scrapShip(g.nation, n); });
        press(3, "As a carrier", kInk, c.canCarry(k) ? "The hull stays, what stands on it does not: half a carrier's time from here on" : "Only a hull over 9,000 tonnes that is not nearly finished", "carrier", [&g](int n) { g.war->toCarrier(g.nation, n); }, c.canCarry(k));
    }
}

// What can be laid down: a kind, a class of it, her name, and when she would be ready.
void Ui::yardLay(Paint& p, app::Game& g, Rect r) {
    auto& q = yards_;
    const float s = p.s, l = std::max(1.0f, s), x = r.x0, e = r.x1;
    const auto& c = *g.war;
    const auto& D = *c.drafting;
    float y = r.y0;
    const float kw = (e - x - 6 * s) / 2;
    for (int i = 0; i < arsenal::kShipKinds; ++i) chip(p, {x + (kw + 6 * s) * float(i % 2), y + 24 * s * float(i / 2), x + (kw + 6 * s) * float(i % 2) + kw, y + 24 * s * float(i / 2) + 21 * s}, kKindTab[i], "", q.kind == i, 0, [this, i] { yards_.kind = i, yards_.plan = 0, yards_.many = 1, yards_.name.clear(), yards_.naming = false, sound::play(sound::Cue::Paper); }, say("yard:kind:%d", i));
    const Rect own{x + kw + 6 * s, y + 72 * s, e, y + 93 * s};
    p.t.box(own.x0, own.y0, own.x1, own.y1, alpha(kDraft, over(own) ? 0.22f : 0.12f)), p.t.frame(own.x0, own.y0, own.x1, own.y1, l, alpha(kDraft, 0.7f)), p.sign((own.x0 + own.x1) / 2, own.y1 - 6 * s, "Design one", 12.5f, kDraft, Centre);
    hots_.push_back({own, [this, &g] { const int kind = yards_.kind; seaPage_ = false, draftOpen(g, 2), draft_.ship = arsenal::usual(*g.war->drafting, g.war->landId(g.nation), kind); if (!draft_.own) draft_.name.clear(); }, {}, "yard:design"});
    y += 98 * s;
    for (int i = 0; i < int(D.small.size()) && i < 2; ++i) chip(p, {x + (kw + 6 * s) * float(i), y, x + (kw + 6 * s) * float(i) + kw, y + 21 * s}, capital(D.small[size_t(i)].many), "", q.kind == arsenal::kShipKinds + i, 0, [this, i] { yards_.kind = arsenal::kShipKinds + i, yards_.name.clear(), yards_.naming = false, sound::play(sound::Cue::Paper); }, say("yard:kind:%d", arsenal::kShipKinds + i));
    y += 30 * s;
    if (q.kind >= arsenal::kShipKinds) return yardRow(p, g, {x, y, e, r.y1}, q.kind - arsenal::kShipKinds);
    std::vector<const campaign::ShipPlan*> all;
    for (auto& o : q.plans) if (o.kind == q.kind) all.push_back(&o);
    if (all.empty()) { for (auto& t : p.lines(std::string("Our navy has never built ") + (q.kind == arsenal::Carrier ? "an aircraft carrier" : std::string("a ") + kKind[q.kind]) + ". Design one, and our yards will.", 13, e - x)) p.sign(x, y + 8 * s, t, 13, kFaint), y += 16 * s; return; }
    q.plan = std::clamp(q.plan, 0, int(all.size()) - 1);
    for (size_t i = 0; i < all.size() && i < 6; ++i) {
        const auto& o = *all[i];
        const Rect b{x - 4 * s, y, e, y + 20 * s};
        if (int(i) == q.plan) p.t.box(b.x0, b.y0, b.x1, b.y1, kWash); else if (over(b)) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kInk, 0.08f));
        p.sign(x, y + 14.5f * s, fits(p, classed(o.name, o.arm >= 0), 13.5f, e - x - 156 * s), 13.5f, o.arm >= 0 ? kBlue : kInk), p.sign(e - 66 * s, y + 14.5f * s, thousands(o.tons) + " tonnes", 12.5f, kInk, Right), p.sign(e - 2 * s, y + 14.5f * s, months(o.days), 12.5f, kInk, Right);
        hots_.push_back({b, [this, i] { yards_.plan = int(i), sound::play(sound::Cue::Paper); }, {}, say("yard:plan:%zu", i)});
        y += 21 * s;
    }
    const auto& o = *all[size_t(q.plan)];
    y += 4 * s;
    const float low = r.y1 - 128 * s;
    if (low - y > 60 * s) blueprint(p, {x, y, e, std::min(low, y + 120 * s)}, outlineOf(o.floats), kDraft, true);
    y = r.y1 - 116 * s;
    if (q.name.empty() && !q.naming) q.name = c.shipName(g.nation, o.kind);
    // Small ships in a row: the others take the next names.
    const bool series = arsenal::slipOf(o.kind, o.tons) == 2;
    if (!series) q.many = 1;
    const Rect field{x, y, series ? e - 104 * s : e, y + 24 * s};
    if (series) {
        nib(p, {e - 96 * s, y, e - 74 * s, y + 24 * s}, 2, q.many > 1 ? std::function<void()>([this] { --yards_.many, sound::play(sound::Cue::Pencil); }) : nullptr, "yard:fewer", "Fewer of them");
        p.sign(e - 48 * s, y + 18 * s, q.many == 1 ? "one" : std::to_string(q.many), 15, q.many > 1 ? kBlue : kInk, Centre);
        nib(p, {e - 22 * s, y, e, y + 24 * s}, 3, q.many < 12 ? std::function<void()>([this] { ++yards_.many, sound::play(sound::Cue::Pencil); }) : nullptr, "yard:more", "More of them, one after the other as slips are free");
    }
    if (q.naming || over(field)) p.t.box(field.x0, field.y0, field.x1, field.y1, alpha(kBlue, q.naming ? 0.12f : 0.06f));
    p.t.box(field.x0, field.y1, field.x1, field.y1 + l, q.naming ? kBlue : alpha(kInk, 0.5f)), p.sign(x + 4 * s, field.y1 - 6 * s, q.name, 17, q.naming ? kBlue : kInk), p.sign(field.x1 - 4 * s, field.y1 - 6 * s, q.naming ? "Enter" : "Rename", 11.5f, kFaint, Right);
    if (q.naming && std::fmod(time_, 1.0) < 0.55) { const float cx = x + 6 * s + p.t.width(q.name, {17 * s, 0, 0, 0.012f, Text::Sign}); p.t.box(cx, field.y0 + 4 * s, cx + 1.5f * l, field.y1 - 3 * s, kBlue); }
    hots_.push_back({field, [this] { auto& w = yards_; w.naming = !w.naming; if (w.naming) w.name.clear(); sound::play(sound::Cue::Pencil); }, {}, "yard:name"});
    y = field.y1 + 17 * s;
    // When she would be ready, and whom she makes wait: run ahead with her and without.
    const std::string key = o.name + std::to_string(q.many) + ":" + std::to_string(q.foreseen) + ":" + std::to_string(q.docks.keels.size());
    if (q.asked != key) {
        q.asked = key, q.ready = -1, q.later.clear();
        const int size = arsenal::slipOf(o.kind, o.tons), today = c.hour / 24;
        campaign::Docks with = q.docks;
        std::map<int, int> busy;
        for (auto& k : with.keels) if (k.size == size && k.state != Keel::Afloat) ++busy[k.yard];
        double least = 1e9;
        Keel k;
        k.yard = -1;
        for (size_t i = 0; i < D.yards.size(); ++i) if (D.yards[i].nation == c.landId(g.nation) && c.yardHeld(g.nation, int(i))) if (const int n = D.slips(int(i), size, today)) if (const double v = double(busy[int(i)] + 1) / n; v < least) least = v, k.yard = int16_t(i);
        if (k.yard >= 0) {
            k.size = uint8_t(size), k.kind = uint8_t(o.kind), k.laid = today, k.cost = o.cost, k.tons = o.tons, k.need = o.days * 1000ll, k.slip = o.slip * 1000ll;
            for (int i = 0; i < q.many; ++i) with.keels.push_back(k);
            const auto then = c.yardsAhead(with);
            q.ready = then[then.size() - size_t(q.many)].done, q.last = then.back().done;
            int most = 13, who = -1;
            for (size_t i = 0; i + size_t(q.many) < then.size() && i < q.ahead.size(); ++i) if (then[i].done >= 0 && q.ahead[i].done >= 0 && then[i].done < today + 1500 && then[i].done - q.ahead[i].done > most) most = then[i].done - q.ahead[i].done, who = int(i);
            if (who >= 0) q.later = "The " + keelName(g, q.docks.keels[size_t(who)]) + " comes " + months(most) + " later.";
        }
    }
    const auto broken = arsenal::breaks(D, c.landId(g.nation), [&] { auto v = o.floats; v.kind = o.kind, v.tons = o.tons; return v; }(), c.hour / 24);
    p.sign(x, y, q.ready >= 0 ? q.many > 1 ? "The first in " + month(q.ready) + ", the last in " + (q.last >= 0 ? month(q.last) : "ten years") + "." : "Ready in " + month(q.ready) + "." : "No slip of ours is long enough for her.", 13, q.ready >= 0 ? kBlue : kRed), y += 15 * s;
    const std::string under = !broken.empty() ? "She breaks " + (broken[0]->name[0] == 'T' ? "t" + broken[0]->name.substr(1) : broken[0]->name) + ", and the others will know." : q.later.empty() ? say("%s tonnes of steel, %d men to sail her.", thousands(o.floats.steel ? o.floats.steel : o.tons * 3 / 4).c_str(), o.floats.men) : q.later;
    for (auto& t : p.lines(under, 12, e - x)) if (y < r.y1 - 34 * s) p.sign(x, y, t, 12, broken.empty() ? kFaint : kRed), y += 13.5f * s;
    if (q.ready >= 0 && !q.name.empty()) ticket(p, {x, r.y1 - 32 * s, e, r.y1 - 2 * s}, q.many > 1 ? "Lay them down" : "Lay her down", s, [this, &g, o] {
        const std::string name = yards_.name;
        const int first = g.war->layDown(g.nation, o, name);
        for (int i = 1; i < yards_.many && first >= 0; ++i) if (g.war->layDown(g.nation, o, g.war->shipName(g.nation, o.kind)) < 0) break;
        if (first >= 0) yards_.many = 1, yards_.dirty = true, yards_.chosen = name, yards_.lays = false, yards_.name.clear(), yards_.naming = false, did("yards"), sound::play(sound::Cue::Stamp), g.report("laid down: " + name);
    }, "yard:go");
}

// Landing craft and transports: how many more, how much of the work, and when they are there. They have no names and no slip of the navy's.
void Ui::yardRow(Paint& p, app::Game& g, Rect r, int kind) {
    auto& q = yards_;
    const float s = p.s, x = r.x0, e = r.x1;
    const auto& c = *g.war;
    const auto& k = c.drafting->small[size_t(kind)];
    static const int counts[2][6] = {{10, 25, 50, 100, 200, 400}, {1, 2, 4, 6, 10, 20}};
    int& many = q.order[kind];
    int step = 0;
    for (int i = 0; i < 6; ++i) if (counts[kind][i] <= many) step = i;
    const campaign::Row* on = nullptr;
    for (auto& w : q.docks.rows) if (w.kind == kind) on = &w;
    const bool runs = on && on->left;
    const int share = runs ? on->share : q.share, today = c.hour / 24;
    // From the bottom up: the order, when it is done, how much, how many; the drawing takes what is left.
    float y = r.y1 - (runs ? 204 : 160) * s;
    if (y - r.y0 > 84 * s) {
        Outline o;
        o.kind = Outline::Ship, o.v = {float(k.length), float(k.beam), float(k.tonnes), float(kind ? Outline::Steamer : Outline::Craft)};
        blueprint(p, {x, r.y0, e, std::min(y - 46 * s, r.y0 + 170 * s)}, o, kDraft, true);
    }
    const std::string what = k.men ? say("Each puts %d men with their guns, or three tanks, on an open beach.", k.men) : say("Each takes %s men from harbour to harbour.", thousands(k.lift * 2 / 5).c_str());
    const int trials = runs ? 0 : c.rowTrials(g.nation, kind);
    auto w = p.lines(what + (trials > 60 ? " " + capital(months(trials)) + " of trials come first." : ""), 12.5f, e - x);
    for (size_t i = 0; i < w.size() && i < 2; ++i) p.sign(x, y - 30 * s + 15 * s * float(i), w[i], 12.5f);
    y += 4 * s;
    auto line = [&](const char* word, const std::string& text, uint32_t ink = kInk) { p.sign(x, y + 11 * s, word, 12.5f, kFaint), p.sign(e, y + 11 * s, text, 13, ink, Right), y += 18 * s; };
    const int built = on ? on->built : 0;
    if (k.men) line("Built so far", built ? say("%d, for %s men", built, thousands(built * k.men - on->lost).c_str()) : "none");
    else line("At a time our shipping takes", thousands(c.sea.shipping(g.nation) / 5 * 2 / 100 * 100) + " men");
    if (runs) {
        const auto& f = q.rows[size_t(on - q.docks.rows.data())];
        line("Still to come", say("%d", on->left) + (on->stopped ? ", work has stopped" : f.second >= 0 ? ", the last in " + month(f.second) : ""), on->stopped ? kRed : kBlue);
    }
    p.sign(x, y + 16 * s, runs ? "More of them" : "How many", 13.5f);
    nib(p, {e - 96 * s, y, e - 74 * s, y + 22 * s}, 2, step > 0 ? std::function<void()>([&many, n = counts[kind][std::max(0, step - 1)]] { many = n, sound::play(sound::Cue::Pencil); }) : nullptr, "yard:fewer", "Fewer of them");
    p.sign(e - 48 * s, y + 17 * s, std::to_string(many), 15, kBlue, Centre);
    nib(p, {e - 22 * s, y, e, y + 22 * s}, 3, step < 5 ? std::function<void()>([&many, n = counts[kind][std::min(5, step + 1)]] { many = n, sound::play(sound::Cue::Pencil); }) : nullptr, "yard:more", "More of them");
    y += 28 * s;
    p.sign(x, y + 15 * s, "Of the work", 13.5f);
    const float cw = (e - x - 84 * s - 10 * s) / 3;
    static const std::pair<int, const char*> shares[] = {{10, "a tenth"}, {25, "a quarter"}, {50, "half"}};
    for (int i = 0; i < 3; ++i) {
        const float x0 = x + 84 * s + (cw + 5 * s) * float(i);
        chip(p, {x0, y, x0 + cw, y + 21 * s}, shares[i].second, "", share == shares[i].first, 0, [this, &g, kind, runs, on_ = runs ? *on : campaign::Row{}, to = shares[i].first] {
            yards_.share = to, sound::play(sound::Cue::Pencil);
            if (runs) g.war->setRow(g.nation, kind, on_.left, to, on_.stopped), yards_.dirty = true;
        }, say("yard:share:%d", shares[i].first), "So much of the work in all yards goes into them; the ships get the rest");
    }
    y += 27 * s;
    if (runs) {
        const float bw = (e - x - 8 * s) / 2;
        button(p, {x, y, x + bw, y + 23 * s}, on->stopped ? "Resume work" : "Stop work", 0, false, [this, &g, kind, w = *on] { g.war->setRow(g.nation, kind, w.left, w.share, !w.stopped), yards_.dirty = true, sound::play(sound::Cue::Pencil); }, on->stopped ? kBlue : kInk, "yard:row:stop");
        button(p, {x + bw + 8 * s, y, e, y + 23 * s}, "No more of them", 0, false, [this, &g, kind, w = *on] { g.war->setRow(g.nation, kind, 0, w.share), yards_.dirty = true, sound::play(sound::Cue::Pencil); }, kRed, "yard:row:end");
        y += 29 * s;
    }
    // When they are there, and whom they make wait.
    const std::string key = k.id + std::to_string(many) + "+" + std::to_string(on ? on->left : 0) + ":" + std::to_string(share) + ":" + std::to_string(q.foreseen) + ":" + std::to_string(q.docks.keels.size());
    if (q.asked != key) {
        q.asked = key, q.ready = q.last = -1, q.later.clear();
        campaign::Docks with = q.docks;
        size_t at = 0;
        while (at < with.rows.size() && with.rows[at].kind != kind) ++at;
        if (at == with.rows.size()) with.rows.push_back({}), with.rows[at].kind = uint8_t(kind);
        auto& n = with.rows[at];
        if (!n.left) n.begins = today + c.rowTrials(g.nation, kind);
        n.left += many, n.share = uint8_t(share), n.stopped = 0;
        std::vector<std::pair<int, int>> rows;
        const auto then = c.yardsAhead(with, &rows);
        q.ready = rows[at].first, q.last = rows[at].second;
        int most = 13, who = -1;
        for (size_t i = 0; i < then.size() && i < q.ahead.size(); ++i) if (then[i].done >= 0 && q.ahead[i].done >= 0 && then[i].done < today + 1500 && then[i].done - q.ahead[i].done > most) most = then[i].done - q.ahead[i].done, who = int(i);
        if (who >= 0) q.later = "The " + keelName(g, q.docks.keels[size_t(who)]) + " comes " + months(most) + " later.";
    }
    const std::string when = q.last < 0 ? "Not within ten years: they need more of the work." : runs || many == 1 ? "With these the last is ready in " + month(q.last) + "." : "The first in " + month(q.ready) + ", the last in " + month(q.last) + ".";
    p.sign(x, y + 9 * s, fits(p, when, 13, e - x), 13, q.last < 0 ? kRed : kBlue), y += 15 * s;
    p.sign(x, y + 9 * s, fits(p, !q.later.empty() ? q.later : "No ship has to wait for them.", 12, e - x), 12, kFaint);
    ticket(p, {x, r.y1 - 32 * s, e, r.y1 - 2 * s}, runs ? "Order more" : "Build them", s, [this, &g, kind, many = many, share, left = runs ? on->left : 0] {
        if (!g.war->setRow(g.nation, kind, left + many, share)) return;
        yards_.dirty = true, did("yards"), sound::play(sound::Cue::Stamp), g.report(say("ordered: %d ", many) + g.war->drafting->small[size_t(kind)].many);
    }, "yard:go");
}

// ---- A ship on the drawing board ------------------------------------------------------------------------------
void Ui::draftShip(Paint& p, app::Game& g, Rect b) {
    auto& q = draft_;
    auto& t = q.ship;
    const auto& c = *g.war;
    const auto& D = *c.drafting;
    const std::string id = c.landId(g.nation);
    if (t.gun.empty()) t = arsenal::usual(D, id, t.kind);
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(b.x0 + 392 * s), wide = mid - 24 * s;
    const arsenal::Bounds lim = arsenal::bounds(t.kind);
    auto pick = [this](auto what) { return [this, what] { what(draft_.ship), sound::play(sound::Cue::Pencil); }; };
    float y = b.y0;
    auto head = [&](const char* word) { p.sign(b.x0, y + 9 * s, word, 12, kFaint); const float w = p.t.width(word, {12 * s, 0, 0, 0.012f, Text::Sign}); p.t.box(b.x0 + w + 8 * s, y + 5 * s, wide, y + 5 * s + l, alpha(kRule, 0.8f)), y += 16 * s; };
    head("Kind");
    const float kw = (wide - b.x0 - 18 * s) / 4;
    for (int i = 0; i < arsenal::kShipKinds; ++i) chip(p, {b.x0 + (kw + 6 * s) * float(i % 4), y + 26 * s * float(i / 4), b.x0 + (kw + 6 * s) * float(i % 4) + kw, y + 26 * s * float(i / 4) + 22 * s}, i == 2 ? "Heavy cruiser" : i == 3 ? "Light cruiser" : kKindTab[i], "", t.kind == i, 0, [this, &D, id, i] { auto& d = draft_; d.ship = arsenal::usual(D, id, i); if (!d.own) d.name.clear(); sound::play(sound::Cue::Paper); }, say("ship:kind:%d", i));
    y += 57 * s;
    head("Main guns");
    const auto guns = arsenal::guns(D, id, t.kind);
    const float gw = (wide - b.x0 - 6 * s) / 2;
    for (size_t i = 0; i < guns.size(); ++i) { const auto& o = *guns[i]; const float x0 = b.x0 + (gw + 6 * s) * float(i % 2), y0 = y + 26 * s * float(i / 2); chip(p, {x0, y0, x0 + gw, y0 + 22 * s}, o.name, say("%d km", o.range / 1000), o.name == t.gun, 0, pick([&o](auto& d) { d.gun = o.name; }), say("ship:gun:%zu", i), say("%d tonnes for each, with its armour and shells", o.tonnes)); }
    y += 26 * s * float((guns.size() + 1) / 2) + 4 * s;
    // A number that goes up and down: where it stands between its bounds.
    auto dial = [&](const char* word, int now, int less, int more, const int (&range)[2], const std::string& text, const std::string& name, auto put) {
        if (range[0] == range[1]) return;
        p.sign(b.x0, y + 16 * s, word, 13.5f);
        nib(p, {b.x0 + 118 * s, y, b.x0 + 140 * s, y + 22 * s}, 2, less >= range[0] && less != now ? std::function<void()>(pick([put, less](auto& d) { put(d, less); })) : nullptr, "ship:" + name + ":less", "Less");
        const Rect bar{b.x0 + 148 * s, y + 8 * s, wide - 106 * s, y + 14 * s};
        p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(now - range[0]) / float(range[1] - range[0]), bar.y1, alpha(kInk, 0.7f));
        nib(p, {wide - 98 * s, y, wide - 76 * s, y + 22 * s}, 3, more <= range[1] && more != now ? std::function<void()>(pick([put, more](auto& d) { put(d, more); })) : nullptr, "ship:" + name + ":more", "More");
        p.sign(wide, y + 16 * s, text, 14, kInk, Right);
        y += 25 * s;
    };
    head("Built for");
    const int step = t.kind == arsenal::Battleship ? 20 : 15;
    dial("Turrets", t.turrets, t.turrets - 1, t.turrets + 1, lim.turrets, std::to_string(t.turrets), "turrets", [](auto& d, int v) { d.turrets = uint8_t(v); });
    dial("Armour", t.belt, std::max(lim.belt[0], t.belt - step), std::min(lim.belt[1], t.belt + step), lim.belt, say("%d mm", int(t.belt)), "belt", [](auto& d, int v) { d.belt = int16_t(v); });
    dial("Speed", t.knots, t.knots - 1, t.knots + 1, lim.knots, say("%d knots", int(t.knots)), "knots", [](auto& d, int v) { d.knots = int16_t(v); });
    dial("Torpedo tubes", t.tubes, std::max(lim.tubes[0], t.tubes - (t.kind == arsenal::Submarine ? 1 : 2)), t.tubes + (t.kind == arsenal::Submarine ? 1 : 2), lim.tubes, std::to_string(t.tubes), "tubes", [](auto& d, int v) { d.tubes = uint8_t(v); });
    dial("Aircraft", t.planes, t.planes - 1, t.planes + 1, lim.planes, std::to_string(t.planes * 10), "planes", [](auto& d, int v) { d.planes = uint8_t(v); });
    y += 4 * s;
    auto three = [&](const char* word, const char* const (&says)[3], int now, const std::string& name, auto put) {
        p.sign(b.x0, y + 15 * s, word, 13.5f);
        const float w = (wide - b.x0 - 118 * s - 10 * s) / 3;
        for (int i = 0; i < 3; ++i) { const float x0 = b.x0 + 118 * s + (w + 5 * s) * float(i); chip(p, {x0, y, x0 + w, y + 21 * s}, says[i], "", now == i, 0, pick([put, i](auto& d) { put(d, i); }), "ship:" + name + say(":%d", i)); }
        y += 25 * s;
    };
    three("Range", {"Home seas", "Usual", "Ocean"}, t.reach, "reach", [](auto& d, int v) { d.reach = uint8_t(v); });
    three("Against aircraft", {"Few guns", "Usual", "Many"}, t.flak, "flak", [](auto& d, int v) { d.flak = uint8_t(v); });
    if (t.kind >= arsenal::HeavyCruiser && t.kind != arsenal::Submarine) three("Submarines", {"Hardly", "Usual", "A hunter"}, t.asw, "asw", [](auto& d, int v) { d.asw = uint8_t(v); });

    // Whom she would meet: the greatest of their class that others have in service.
    if (y + 60 * s < b.y1) {
        y += 6 * s;
        struct Met { const navy::Ship* ship; const navy::Class* w; int more; };
        std::vector<Met> met;
        const navy::Kind sort = t.kind == arsenal::Battleship ? navy::Kind::Battleship : t.kind == arsenal::Carrier ? navy::Kind::Carrier : t.kind <= arsenal::LightCruiser ? navy::Kind::Cruiser : t.kind == arsenal::Submarine ? navy::Kind::Destroyer : navy::Kind::Destroyer;
        for (auto& o : c.sea.ships) if (o.kind == sort && o.nation != g.nation && !c.friends(g.nation, o.nation) && (o.state == navy::State::Ready || o.state == navy::State::Refit || o.state == navy::State::Reserve)) {
            const auto* w = &c.sea.book->classes[size_t(o.type)];
            const auto same = std::find_if(met.begin(), met.end(), [&](auto& q2) { return q2.w == w; });
            if (same != met.end()) ++same->more; else met.push_back({&o, w, 0});
        }
        auto force = [](const Met& q2) { return double(q2.w->guns.number) * std::pow(q2.w->guns.calibre, 2.2) * (q2.w->knots + 10); };
        std::stable_sort(met.begin(), met.end(), [&](auto& a, auto& z) { return force(a) > force(z); });
        const arsenal::Vessel mine = arsenal::vessel(D, id, t);
        head(t.kind == arsenal::Submarine ? "Who would hunt her" : "Whom she would meet");
        for (auto& q2 : met) {
            if (y + 17 * s > b.y1) break;
            const std::string kind = q2.more ? say(" and %d more", q2.more) : "";
            p.sign(b.x0, y + 12 * s, fits(p, q2.ship->name + kind, 12.5f, 168 * s), 12.5f), p.sign(b.x0 + 176 * s, y + 12 * s, people(c.nations[q2.ship->nation].name), 11.5f, kFaint);
            p.sign(b.x0 + 278 * s, y + 12 * s, say("%d knots", q2.w->knots), 12, q2.w->knots > mine.knots ? kRed : q2.w->knots < mine.knots ? kBlue : kInk, Right);
            const double his = q2.w->guns.number * std::pow(q2.w->guns.calibre, 3), ours = mine.guns * std::pow(mine.calibre, 3);
            p.sign(wide, y + 12 * s, q2.w->guns.number ? say("%d of %.1f cm", q2.w->guns.number, q2.w->guns.calibre / 10.0) : "", 12, his > ours * 1.05 ? kRed : his * 1.05 < ours ? kBlue : kInk, Right);
            y += 17 * s;
        }
    }

    // ---- What comes of it ----
    p.t.box(mid - 10 * s, b.y0, mid - 10 * s + l, b.y1, alpha(kInk, 0.25f));
    const float x = mid + 6 * s, e = b.x1, foot = b.y1 - 66 * s;
    const arsenal::Vessel v = arsenal::vessel(D, id, t);
    const arsenal::ShipGun* gun = D.turret(id, t.gun);
    // The nearest thing we have: the newest class of the kind.
    yardsNow(g, false);
    const campaign::ShipPlan* was = nullptr;
    for (auto& o : yards_.plans) if (o.kind == t.kind && o.arm < 0) { was = &o; break; }
    const float low = foot - 176 * s;
    const Rect sheet{x, b.y0, e, low};
    const Outline to = outlineOf(v, t.turrets, gun ? gun->barrels : 1);
    q.shown.follow(to, q.fresh || !moves_ ? 1 : std::min(1.0f, p.v.dt * 9)), q.fresh = false;
    q.shown.v[Outline::What] = to.v[Outline::What], q.shown.v[Outline::Turrets] = to.v[Outline::Turrets], q.shown.v[Outline::PerTurret] = to.v[Outline::PerTurret], q.shown.v[Outline::Funnels] = to.v[Outline::Funnels];
    blueprint(p, sheet, q.shown, kDraft, true);
    if (q.name.empty() && !q.naming) {                          // years in Germany, elsewhere the first ship of the class, or her letter
        std::string first = c.shipName(g.nation, t.kind);
        if (const size_t n = first.find_last_not_of("0123456789"); n != std::string::npos && n + 1 < first.size()) { first.resize(n + 1); while (!first.empty() && (first.back() == '-' || first.back() == ' ')) first.pop_back(); }
        q.name = c.named(g.nation, id == "DE" ? say("Type %d", calendar::dateOf(c.hour / 24).year) : first + " class");
    }
    p.sign(sheet.x0 + 12 * s, sheet.y0 + 20 * s, q.name, 16, kDraft), p.sign(sheet.x0 + 12 * s, sheet.y0 + 36 * s, kKind[t.kind], 12, alpha(kDraft, 0.8f));
    p.sign(sheet.x1 - 12 * s, sheet.y0 + 20 * s, thousands(v.tons) + " tonnes", 16, kDraft, Right), p.sign(sheet.x1 - 12 * s, sheet.y0 + 36 * s, thousands(v.shaft) + " hp, " + thousands(v.men) + " men", 12, alpha(kDraft, 0.8f), Right);
    // Who could catch her, and what they carry: of all foreign ships of her sort or greater that are in service.
    int great = 0, fast = 0, strong = 0;
    std::string who;
    int64_t top = 0;
    for (auto& o : c.sea.ships) if (o.nation != g.nation && !c.friends(g.nation, o.nation) && !o.gone() && o.state != navy::State::Building && (o.kind == navy::Kind::Battleship || o.kind == navy::Kind::Cruiser || (t.kind >= arsenal::Destroyer && o.kind == navy::Kind::Destroyer))) {
        const auto& w = c.sea.book->classes[size_t(o.type)];
        ++great;
        if (w.knots < v.knots) continue;
        ++fast;
        if (w.guns.calibre > v.calibre + 10) { ++strong; if (const int64_t k = int64_t(w.guns.calibre) * w.guns.number * 100 + w.knots; k > top) top = k, who = o.name; }
    }
    y = low + 20 * s;
    const float c1 = x + 330 * s, c2 = x + 480 * s;
    p.sign(c1, y, fits(p, q.name, 13, 150 * s), 13, kBlue, Right);
    if (was) p.sign(c2, y, fits(p, classed(was->name), 13, 140 * s), 13, kInk, Right);
    p.t.box(x, y + 5 * s, e, y + 5 * s + l, alpha(kInk, 0.45f)), y += 5 * s;
    auto row = [&](const char* what, const std::string& a, const std::string& o, int better, const std::string& note = "") { y += 17.5f * s, p.sign(x, y - 2 * s, what, 13), p.sign(c1, y - 2 * s, a, 13.5f, better > 0 ? kBlue : better < 0 ? kRed : kInk, Right), p.sign(c2, y - 2 * s, o, 13, kInk, Right), p.sign(e, y - 2 * s, note, 12, kFaint, Right), p.t.box(x, y + 2 * s, e, y + 2 * s + l, alpha(kRule, 0.45f)); };
    const auto* w = was ? &was->floats : nullptr;
    const auto broken = arsenal::breaks(D, id, v, c.hour / 24);
    auto kg = [](int n, int mm) { return std::lround(n * 800.0 * std::pow(mm / 380.0, 3)); };
    row("Tonnes", thousands(v.tons), w ? thousands(w->tons) : "", 0);
    if (!broken.empty()) p.sign(e, y - 2 * s, fits(p, "beyond " + (broken[0]->name[0] == 'T' ? "t" + broken[0]->name.substr(1) : broken[0]->name), 12, e - c2 - 10 * s), 12, kRed, Right);
    row("Speed, and how far she goes", say("%d knots, %s miles", v.knots, thousands(v.range).c_str()), w ? say("%d, %s", w->knots, thousands(w->range).c_str()) : "", w ? v.knots > w->knots ? 1 : v.knots < w->knots ? -1 : 0 : 0);
    if (v.guns) row("One broadside", thousands(kg(v.guns, v.calibre)) + " kg", w && w->guns ? thousands(kg(w->guns, w->calibre)) + " kg" : "", w ? kg(v.guns, v.calibre) > kg(w->guns, w->calibre) * 1.03 ? 1 : kg(v.guns, v.calibre) * 1.03 < kg(w->guns, w->calibre) ? -1 : 0 : 0, say("%d guns of %.1f cm", v.guns, v.calibre / 10.0));
    if (v.belt) row("Armour, side and deck", say("%d and %d mm", v.belt, v.deck), w ? say("%d and %d", w->belt, w->deck) : "", w ? v.belt > w->belt ? 1 : v.belt < w->belt ? -1 : 0 : 0);
    row("Steel, and hours of work", thousands(v.steel) + " tonnes, " + say("%.1f million", v.hours / 1000.0), "", 0);
    row("Time in the yard", months(v.days), was ? months(was->days) : "", was ? v.days < was->days - 20 ? 1 : v.days > was->days + 20 ? -1 : 0 : 0, say("%d of them on a %s slip", (v.slip + 15) / 30, arsenal::slipOf(t.kind, v.tons) == 0 ? "great" : arsenal::slipOf(t.kind, v.tons) == 1 ? "middle" : "small"));
    y += 20 * s;
    const std::string sums = t.kind == arsenal::Submarine ? say("On the surface she outruns a convoy of 9 knots by %d. Below it nobody sees her, and she makes 7 for an hour.", std::max(0, v.knots - 9)) : t.kind == arsenal::Carrier ? "Her aircraft reach farther than any gun. A cruiser that comes within sight of her sinks her." :
        say("Of %d foreign warships that could fight her %d are as fast", great, fast) + (strong ? say("; %d of these carry heavier guns, the %s the heaviest.", strong, who.c_str()) : std::string(", and none of these carries heavier guns."));
    for (auto& u : p.lines(sums, 12.5f, e - x)) if (y < foot - 2 * s) p.sign(x, y, u, 12.5f), y += 15 * s;

    // Her name, and the signature: a class can be laid down at once, for as many slips as there are.
    p.t.box(x, foot, e, foot + l, alpha(kInk, 0.4f));
    const Rect field{x, foot + 8 * s, x + 236 * s, foot + 34 * s};
    if (q.naming || over(field)) p.t.box(field.x0, field.y0, field.x1, field.y1, alpha(kBlue, q.naming ? 0.12f : 0.06f));
    p.t.box(field.x0, field.y1, field.x1, field.y1 + l, q.naming ? kBlue : alpha(kInk, 0.5f)), p.sign(field.x0 + 4 * s, field.y1 - 7 * s, fits(p, q.name, 18, 180 * s), 18, q.naming ? kBlue : kInk), p.sign(field.x1 - 4 * s, field.y1 - 7 * s, q.naming ? "Enter" : "Rename", 11.5f, kFaint, Right);
    hots_.push_back({field, [this] { auto& d = draft_; d.naming = !d.naming; if (d.naming) d.name.clear(), d.own = true; sound::play(sound::Cue::Pencil); }, {}, "draft:name"});
    const std::string says = broken.empty() ? "The class goes to the yards. You lay down her ships there, one by one, with a name each." : "Laying her down breaks " + (broken[0]->name[0] == 'T' ? "t" + broken[0]->name.substr(1) : broken[0]->name) + ". A slip is hard to hide: the governments we gave our word to will be alarmed.";
    float ty = foot + 21 * s;
    for (auto& u : p.lines(says, 13, e - field.x1 - 18 * s - 176 * s)) p.sign(field.x1 + 18 * s, ty, u, 13, broken.empty() ? kInk : kRed), ty += 16 * s;
    ticket(p, {e - 158 * s, foot + 10 * s, e, foot + 46 * s}, "Sign", s, [this, &g, t, v] {
        Drawing a;
        a.sort = Drawing::Ship, a.nation = g.nation, a.name = draft_.name.empty() ? "New class" : draft_.name, a.waits = a.instead = 0, a.ship = t, a.floats = v, a.line = say("%s of %s tonnes.", kKindTab[t.kind], thousands(v.tons).c_str());
        const int n = g.war->sign(std::move(a));
        if (n < 0) return;
        draft_.open = draft_.naming = draft_.own = lab_.open = false, draft_.name.clear(), seaPage_ = true, seaTab_ = 4, yards_.dirty = true, yards_.lays = true, yards_.kind = v.kind, yards_.plan = 0, sound::play(sound::Cue::Stamp), g.report("signed: " + g.war->arms[size_t(n)].name);
    }, "draft:sign");
}
}  // namespace ui
