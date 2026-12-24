// Armies of his own (src/campaign/groups.cpp): J, or the button on the strip, with divisions or corps in hand lays a slip there: a new army, or one of the armies near them,
// or back to where they came from, and what comes along and what stays. On the map: the colour of each of his armies, a pin on whoever stands where he was put by hand, and
// a hollow counter at the post he left. On the paper of the armies: who stands idle.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 300, kEdge = 12;
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }
static std::string plural(int n, const char* one) { return say("%d %s%s", n, one, n == 1 ? "" : "s"); }
static std::string list(const std::vector<std::string>& v) { std::string s; for (size_t i = 0; i < v.size(); ++i) s += (i ? i + 1 == v.size() ? " and " : ", " : "") + v[i]; return s; }

// Its colour, from its number: nothing to save. No red, that is the enemy, and no blue, that is the pencil.
uint32_t Ui::hue(const Hq& q) {
    static const uint32_t inks[] = {rgb(0x2c7a4b), rgb(0xb27712), rgb(0x6d3f95), rgb(0x12808c), rgb(0x7d4a22), rgb(0xa6387a)};
    const size_t colon = q.id.find(':');
    return inks[size_t(std::max(1, q.own && colon != std::string::npos ? atoi(q.id.c_str() + colon + 1) : 1) - 1) % 6];
}

// The divisions in hand, by themselves or by their corps. Of whole armies there is nothing to form.
std::vector<int> Ui::bandOf(const app::Game& g) const {
    std::vector<int> out;
    if (!g.war || !aloft_) return out;
    const Campaign& c = *g.war;
    for (int k : g.formations) {
        if (!commanded(g, k) || (k >= kStaff && c.hqs[size_t(k - kStaff)].level > 1)) continue;
        for (int i : k < kStaff ? std::vector<int>{k} : under(g, k - kStaff)) if (std::find(out.begin(), out.end(), i) == out.end()) out.push_back(i);
    }
    return out;
}

// Names it might have: after the towns it stands at, after what it is, after its number. As each country's army spoke of such a thing.
std::vector<std::string> Ui::bandNames(const app::Game& g, const std::vector<int>& all) const {
    const Campaign& c = *g.war;
    const std::string id = idOf(c, g.nation);
    const char* kind = id == "DE" ? "Group %s" : id == "PL" ? "Operational Group %s" : id == "FR" ? "Army Detachment %s" : id == "GB" ? "Force %s" : id == "SU" ? "Operational Group %s" : "Group %s";
    std::vector<std::string> out;
    auto add = [&](std::string s) { s = c.unusedName(s); if (std::find(out.begin(), out.end(), s) == out.end()) out.push_back(s); };
    int fast = 0, horse = 0;
    for (int i : all) { const Type& t = c.types[size_t(c.units[size_t(i)].type)]; fast += t.motorised, horse += t.kind == Type::Cavalry && !t.motorised; }
    const Spot m = middle(g, all);
    std::vector<std::pair<double, const City*>> near;
    for (auto& t : c.ground->cities) if (t.people >= 40 && c.passes(g.nation, c.owner[size_t(t.cell)])) near.push_back({std::hypot(c.ground->mapX(t.cell) - m.x, c.ground->mapY(t.cell) - m.y) * std::clamp(250.0 / double(t.people), 1.0, 5.0), &t});      // rather by a place everybody knows
    std::sort(near.begin(), near.end(), [](auto& a, auto& b) { return a.first < b.first; });
    if (!near.empty()) add(say(kind, near[0].second->name.c_str()));
    const int n = int(all.size());
    if (fast * 2 > n) add(id == "DE" ? "Panzer Group" : id == "FR" ? "Mechanised Group" : "Mobile Group");
    if ((fast + horse) * 2 > n && horse) add("Cavalry Group");
    if (near.size() > 1) add(say(kind, near[1].second->name.c_str()));
    add("Reserve Army");
    return out;
}

void Ui::bandOpen(app::Game& g, int to) {
    const Campaign& c = *g.war;
    std::vector<int> all;
    if (to == Band::Dissolve) {
        if (g.formations.size() != 1 || !commanded(g, g.formations[0]) || g.formations[0] < kStaff || !c.hqs[size_t(g.formations[0] - kStaff)].own) return;
        all = under(g, g.formations[0] - kStaff);
    } else {
        all = bandOf(g);
        const bool any = !all.empty();
        if (std::none_of(all.begin(), all.end(), [&](int i) { return c.movable(c.units[size_t(i)]); })) all.clear();
        if (any && all.empty()) { refusal_ = "Fortress and frontier troops stay in their district", refusedAt_ = -1; return; }
        if (all.empty()) { refusal_ = "Select divisions or corps, not a whole army", refusedAt_ = -1; return; }
    }
    tool_ = Tool::None;
    // It lies there as long as somebody is left of those it is about.
    slips_.lay({.which = kGroup, .his = true, .hand = g.formations, .about = [this, &g] { return g.war && std::any_of(band_.all.begin(), band_.all.end(), [&](int i) { return size_t(i) < g.war->units.size() && g.war->movable(g.war->units[size_t(i)]); }); }, .gone = [this] { band_ = {}; }}, around(g));
    band_ = {}, band_.open = true, band_.hand = g.formations, band_.all = all, band_.to = to;
    if (to != Band::Dissolve) band_.names = bandNames(g, all);
    bandChoices(g);
    sound::play(sound::Cue::Paper);
    g.report("group: " + plural(int(all.size()), "division") + (to >= 0 ? " to " + c.hqs[size_t(to)].name : ""));
}
// Whom they could join: the nearest armies, those of his own first among equals. Anew each hour, if he lets the clock run.
void Ui::bandChoices(const app::Game& g) {
    const Campaign& c = *g.war;
    band_.hour = c.hour, band_.near.clear(), band_.back = false;
    if (band_.to == Band::Dissolve) return;
    std::vector<std::pair<double, int>> near;
    const Spot m = middle(g, band_.all);
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level <= 2 && c.ends(int(h)) == int(h) && !c.empty(int(h)) && c.considerGroup(band_.all, int(h))) {
        const Base b = base(g, int(h));
        if (b.divisions) near.push_back({std::hypot(b.at.x - m.x, b.at.y - m.y) * (q.own ? 0.5 : 1), int(h)});
    }
    std::sort(near.begin(), near.end());
    band_.back = bool(c.considerBack(band_.all));
    if ((band_.to >= 0 && std::none_of(near.begin(), near.end(), [&](auto& k) { return k.second == band_.to; })) || (band_.to == Band::Home && !band_.back)) band_.to = Band::New;       // that army is no more, or has nobody
    for (auto& [d, h] : near) if (band_.near.size() < 3) band_.near.push_back(h);
    if (band_.to >= 0 && std::find(band_.near.begin(), band_.near.end(), band_.to) == band_.near.end()) band_.near.insert(band_.near.begin(), band_.to);
}
void Ui::bandClose(app::Game& g) { slips_.close(kGroup, around(g)); }
// What comes along and what stays: true whatever he has in hand.
std::vector<std::string> Ui::bandWords(const app::Game& g) const {
    const Campaign& c = *g.war;
    std::vector<std::string> out;
    if (band_.to == Band::Dissolve) {
        const int h = band_.hand[0] - kStaff;
        int n = 0, later = 0;                                   // later: whom the general staff has sent to it, or whose staff is no more
        for (int i : under(g, h)) if (const Unit& u = c.units[size_t(i)]; c.movable(u)) ++n, later += u.hq == h && c.homeOf(u) != u.origin;
        out.push_back("Its " + plural(n, "division") + (n == 1 ? " returns to the army it came from" : " return to the armies they came from") + (later ? ", or to the nearest army" : "") + ". " + (c.hqs[size_t(h)].held || c.hqs[size_t(h)].prepared ? "Your orders to it end." : n == 1 ? "It comes under that army's current orders." : "They come under those armies' current orders."));
        return out;
    }
    if (band_.to == Band::Home) {
        std::vector<std::string> who;
        size_t more = 0;
        auto name = [&](int h) { const std::string n = bare(c.hqs[size_t(h)].name); if (std::find(who.begin(), who.end(), n) == who.end()) { if (who.size() < 3) who.push_back(n); else ++more; } };
        const auto r = c.considerBack(band_.all);
        for (int i : r.divisions) name(c.homeOf(c.units[size_t(i)]));
        for (int h : r.corps) if (c.hqs[size_t(h)].was >= 0) name(c.hqs[size_t(h)].was);
        const size_t go = r.divisions.size() + r.whole.size();
        out.push_back((go < band_.all.size() ? plural(int(go), "division") + (go == 1 ? " returns to " : " return to ") : std::string("Back to ")) + (who.empty() ? "the General Staff" : more ? list(who) + say(" and %zu more", more) : list(who)) + ", under their current orders.");
        return out;
    }
    const auto r = c.considerGroup(band_.all, band_.to);
    if (!r) { out.push_back(r.answer == Answer::Fortress ? "Fortress and frontier troops stay in their district." : "They belong to it already."); return out; }
    std::vector<std::string> whole, part;
    int guns = 0;
    for (int h : r.corps) whole.push_back(bare(c.hqs[size_t(h)].name));
    for (auto& k : r.left) if (k.guns && c.hqs[size_t(k.hq)].level == 1) guns += k.guns, part.push_back(bare(c.hqs[size_t(k.hq)].name));
    std::string s;
    if (!whole.empty()) s = list(whole) + (whole.size() == 1 ? " joins as a whole" : " join as a whole") + (r.brings ? std::string(", with ") + (whole.size() == 1 ? "its " : "their ") + plural(r.brings, "battalion") + " of artillery, tanks or engineers" : "") + ".";
    if (guns) s += (s.empty() ? "" : " ") + (part.size() > 2 ? say("%zu corps keep their ", part.size()) : list(part) + (part.size() == 1 ? " keeps its " : " keep their ")) + (r.brings ? std::to_string(guns) : plural(guns, "battalion") + " of artillery, tanks or engineers") + ".";
    if (!s.empty()) out.push_back(s);
    if (band_.to < 0) out.push_back("Its staff is new: for five days its orders take twice as long.");
    else if (const Hq& q = c.hqs[size_t(band_.to)]; c.striking(q) && q.phase != Hq::Signed) {
        const bool still = q.phase == Hq::Halted || q.phase == Hq::Stands;
        out.push_back(q.running.against ? std::string("They join the front it holds. ") + (still ? "Its attack is at a halt." : "Its attack continues with the divisions already on their way.") : still ? "They join it where it stands, and move with it when it continues." : "They follow it as part of its attack.");
    }
    else if (c.war(g.nation) && r.far > 55) out.push_back("Divisions far from it travel by rail where they can.");
    else if (std::any_of(band_.all.begin(), band_.all.end(), [&](int i) { return c.cadre(c.units[size_t(i)]) && c.units[size_t(i)].home; }) && !c.painted(c.hqs[size_t(band_.to)])) out.push_back("They stay in their garrisons until it has a front.");
    return out;
}
bool Ui::bandSign(app::Game& g) {
    if (!slips_.signs(kGroup, frame_)) return false;
    Campaign& c = *g.war;
    // Armies that will be empty by this: what was in pencil for them is wiped out.
    std::vector<int> full;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == g.nation && !c.empty(int(h))) full.push_back(int(h));
    const auto wipe = [&] { for (int h : full) if (c.empty(h)) { if (pencils_.erase(h)) undo_.clear(); joins_.erase(h); } };
    std::string said;
    int go = -1;
    if (band_.to == Band::Dissolve) {
        const int h = band_.hand[0] - kStaff;
        said = c.hqs[size_t(h)].name + " has been dissolved.";
        c.dissolve(h), g.formations.clear();
    } else if (band_.to == Band::Home) {
        const int n = c.sendBack(band_.all);
        said = plural(n, "division") + (n == 1 ? " is" : " are") + " back with " + (n == 1 ? "its old army." : "their old armies.");
    } else if (band_.to < 0) {
        go = c.found(band_.all, band_.names[size_t(band_.name) % band_.names.size()]);
        if (go < 0) return true;
        said = c.hqs[size_t(go)].name + " has been formed with " + plural(int(under(g, go).size()), "division") + ".";
    } else {
        const int n = c.join(band_.all, go = band_.to);
        said = plural(n, "division") + (n == 1 ? " joins " : " join ") + c.hqs[size_t(go)].name + ".";
        if (!n) go = -1;
    }
    wipe(), fronts_.clear(), courses_.clear(), weighedFor_ = -1, thinFor_.clear(), stoodAt_ = -1;
    if (go >= 0) g.formations = {kStaff + go};
    sound::play(sound::Cue::Stamp), g.report("grouped: " + said);
    bandClose(g);
    return true;
}

void Ui::bandSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    if (!slips_.shows(kGroup, frame_)) return;
    if (band_.hour != c.hour) bandChoices(g);
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, inner = w - 24 * s;
    const bool dissolve = band_.to == Band::Dissolve;
    std::vector<std::vector<std::string>> words;
    size_t lines = 0;
    for (auto& t : bandWords(g)) words.push_back(p.wrap(t, 13.5f, inner)), lines += words.back().size();
    // Whom they leave, and what those keep.
    std::vector<std::pair<std::string, std::string>> rows;
    if (!dissolve && band_.to != Band::Home) {
        const auto r = c.considerGroup(band_.all, band_.to);
        for (auto& k : r.left) if (c.ends(k.hq) == k.hq) {
            const Hq& q = c.hqs[size_t(k.hq)];
            rows.push_back({bare(q.name) + " keeps", k.has ? plural(k.has, "division") : q.held || q.prepared ? "none, and its order ends" : "none"});
        }
        if (rows.size() > 4) { const size_t more = rows.size() - 3; rows.resize(3), rows.push_back({"And", say("%zu more armies give up divisions", more)}); }
        for (int h : r.corps) if (rows.size() < 5 && (c.hqs[size_t(h)].held || c.hqs[size_t(h)].prepared)) rows.push_back({"The order of " + bare(c.hqs[size_t(h)].name), "ends"});
        if (r.lined) rows.push_back({"From a front you hold", r.lined == 1 ? "1 division leaves" : say("%d divisions leave", r.lined)});
        if (r.goes) rows.push_back({"From an attack", r.goes == 1 ? "1 division leaves" : say("%d divisions leave", r.goes)});
        if (!r.stay.empty()) rows.push_back({"Stay behind", say("%zu fortress and frontier units", r.stay.size())});
        if (r.apart > 100) rows.push_back({"From end to end", say("%d km", (r.apart + 5) / 10 * 10)});
    }
    const size_t choices = dissolve ? 0 : 1 + band_.near.size() + band_.back;
    const float h = (46 + float(choices) * 25 + (choices ? 8 : 0) + float(rows.size()) * 21 + (rows.empty() ? 0 : 6) + float(lines) * 16 + float(words.size()) * 5 + 50) * s;
    slip_ = {x1 - w, y1 - h, x1, y1};
    const Laid laid = lay(p, 44);
    p.sheet(slip_, 44);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    std::string title = dissolve ? "Dissolve " + bare(c.hqs[size_t(band_.hand[0] - kStaff)].name) : plural(int(std::count_if(band_.all.begin(), band_.all.end(), [&](int i) { return c.movable(c.units[size_t(i)]); })), "division") + ": whose?";
    while (title.size() > 4 && p.t.width(title, {16 * s, 0, 0, 0, Text::Typewriter}) > r - x) chop(title);
    p.type(x, slip_.y0 + 26 * s, title, 16);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = slip_.y0 + 40 * s;
    auto choice = [&](int to, const std::string& text, const std::string& small, const std::string& name, uint32_t ink, float room = 0) {
        const Rect k{slip_.x0 + 7 * s, y, x1 - 7 * s, y + 23 * s};
        if (band_.to == to) p.t.box(k.x0, k.y0, k.x1, k.y1, kWash); else if (over(k)) p.t.box(k.x0, k.y0, k.x1, k.y1, alpha(kInk, 0.07f));
        p.t.frame(x, y + 6 * s, x + 11 * s, y + 17 * s, 1.3f * s, ink);
        if (band_.to == to) p.t.box(x + 3 * s, y + 9 * s, x + 8 * s, y + 14 * s, ink);
        std::string t = text;
        while (t.size() > 4 && p.t.width(t, {13.5f * s, 0, 0, 0, Text::Typewriter}) > r - x - 24 * s - room - p.t.width(small, {12 * s, 0, 0, 0.012f, Text::Sign})) chop(t);
        p.type(x + 18 * s, y + 16 * s, t, 13.5f, kBlue), p.sign(r, y + 15.5f * s, small, 12, kFaint, Right);
        hots_.push_back({k, [this, to] { band_.to = to, sound::play(sound::Cue::Pencil); }, {}, name});
        y += 25 * s;
    };
    if (!dissolve) {
        const std::string name = band_.names[size_t(band_.name) % band_.names.size()];
        choice(Band::New, name, "", "group:new", kBlue, 46 * s);
        const Rect other{r - 44 * s, y - 23 * s, r, y - 4 * s};    // on that line, over it
        button(p, other, "other", 0, false, [this] { ++band_.name, band_.to = Band::New, sound::play(sound::Cue::Typewriter); }, kFaint, "group:name");
        if (over(other)) hint_ = "Choose another name for the new army";
        for (int k : band_.near) choice(k, "To " + bare(c.hqs[size_t(k)].name), plural(int(std::ranges::count_if(under(g, k), [&](int i) { return c.movable(c.units[size_t(i)]); })), "division"), "group:to:" + c.hqs[size_t(k)].name, c.hqs[size_t(k)].own ? hue(c.hqs[size_t(k)]) : kInk);
        if (band_.back) choice(Band::Home, "Back to the old armies", "", "group:back", kInk);
        y += 8 * s;
    }
    y += 12 * s;
    for (auto& [a, b] : rows) p.t.box(x, y - 14 * s, r, y - 14 * s + l, kRule), p.sign(x, y + 1 * s, a, 13, kFaint), p.type(r, y + 1 * s, b, 12.5f, kInk, Right), y += 21 * s;
    y += rows.empty() ? 2 * s : 6 * s;
    for (auto& t : words) { for (auto& q : t) p.type(x, y, q, 13.5f, kBlue), y += 16 * s; y += 5 * s; }
    y = y1 - 40 * s;
    const bool can = dissolve || band_.to == Band::Home || bool(c.considerGroup(band_.all, band_.to));
    const Rect ok{x, y, x + 160 * s, y + 28 * s};
    const uint32_t ink = can ? kRed : alpha(kFaint, 0.4f);
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(ink, over(ok) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, ink), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(ink, 0.7f));
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 19 * s, dissolve ? "Dissolve" : band_.to == Band::Home ? "Send back" : band_.to < 0 ? "Form it" : "Add to it", 16, ink, Centre);
    if (can) hots_.push_back({ok, [this, &g] { bandSign(g); }, {}, "button:Group"});
    button(p, {r - 52 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this, &g] { bandClose(g), sound::play(sound::Cue::Slide); }, kBlue, "button:Cancel");
}

// ---- On the map --------------------------------------------------------------------------------------------------------
// Over the counters as they were just drawn: the colour of his army under each of its own, and a pin on whoever he has put somewhere himself.
void Ui::groupMarks(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s;
    if (skies_ || waters_ || g.veiled) return;
    for (auto& k : g.counters) {
        int army = -1;
        bool pin = false;
        if (k.key >= kStaff) { if (commanded(g, k.key)) army = c.ends(k.key - kStaff); }
        else for (int i : k.units) if (commanded(g, i)) {
            const Unit& u = c.units[size_t(i)];
            if (const int a = c.ends(u.hq); a >= 0 && c.hqs[size_t(a)].own) army = a;
            pin |= u.held && u.fresh < 0;
        }
        if (army >= 0 && c.hqs[size_t(army)].own) p.t.box(k.x0 + 1 * s, k.y1 - 1 * s, k.x1 - 1 * s, k.y1 + 3 * s, hue(c.hqs[size_t(army)]));
        if (pin) p.t.line(k.x1 - 3 * s, k.y0 + 5 * s, k.x1 - 0 * s, k.y0 - 3 * s, 1.6f * s, 1.6f * s, {kInk}), p.t.disc(k.x1 + 1 * s, k.y0 - 5 * s, 4 * s, kBlue, kPaper);
    }
}
// He has taken it out of a front that is still held: its place there is kept.
bool Ui::hollow(const app::Game& g, const Unit& u) const {
    const Campaign& c = *g.war;
    if (u.nation != g.nation || u.gone_() || !u.held || u.post < 0 || c.ground->apart(u.cell, u.post) <= 1) return false;
    for (int h = u.hq, n = 0; h >= 0 && n < 8; h = c.hqs[size_t(h)].parent, ++n) if (c.painted(c.hqs[size_t(h)])) return true;
    return false;
}
// The posts of those he has taken out of a front: hollow, until they come back or somebody else has them.
void Ui::drawPosts(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s;
    posts_.clear();
    if (p.v.camera.dist > 1.6e6 || plans_ == 2) return;
    for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; hollow(g, u)) {
        const Spot at = spot(g, u.post);
        const Pixel q = p.at(at);
        if (!q.ok) continue;
        if (u.inField()) { Text::Pen pen{alpha(kBlue, 0.45f), alpha(kHalo, 0.4f), 1.0f * s, 6 * s, true}; pen.dash = 7 * s; p.stroke(p.path({at, spot(g, u.cell)}), 1.3f * s, 1.3f * s, pen); }
        const float a = 11 * s, b = 7.5f * s;
        p.t.box(q.x - a, q.y - b, q.x + a, q.y + b, alpha(kPaper, 0.55f)), p.t.frame(q.x - a, q.y - b, q.x + a, q.y + b, 1.6f * s, kBlue);
        posts_.push_back({{q.x - a, q.y - b, q.x + a, q.y + b}, int(i)});
        if (p.v.camera.dist < 500e3) label(p, {{q.x, q.y + 19 * s, true}}, bare(u.name), kBlue, false);
    }
}

// ---- Who stands idle, for the paper of the armies ------------------------------------------------------------------------------
// Divisions he has sent somewhere, dug in there for a day and with nothing to do; those that stand together in one line. Asked by the picture: once an hour.
const std::vector<Ui::Stood>& Ui::stoodIdle(const app::Game& g) {
    const Campaign& c = *g.war;
    if (stoodAt_ == c.hour && stoodOf_ == c.version) return stoodThere_;
    stoodAt_ = c.hour, stoodOf_ = c.version, stoodThere_.clear();
    for (int i : forgotten(g)) {
        const Unit& u = c.units[size_t(i)];
        if (c.hostileNear(u.cell, u.nation) || std::any_of(clashes_.begin(), clashes_.end(), [&](auto& k) { return std::find(k.defenders.begin(), k.defenders.end(), i) != k.defenders.end(); })) continue;       // he holds: that is not idle
        auto it = std::find_if(stoodThere_.begin(), stoodThere_.end(), [&](auto& k) { return c.ground->apart(k.cell, u.cell) <= 3; });
        if (it == stoodThere_.end()) stoodThere_.push_back({u.cell, {i}}); else it->units.push_back(i);
    }
    return stoodThere_;
}
// An army that has no word of his: one that waits, in a war; and one of his own that he has told nothing yet, also in peace.
bool Ui::noOrder(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    if (q.nation != g.nation || c.ends(h) != h || q.held || q.prepared || pencils_.count(h) || c.empty(h)) return false;
    if (q.leave == Hq::ByStaff || q.leave == Hq::ByCourse) return false;
    return q.own ? q.leave != Hq::Stays : c.idles(h) && q.leave != Hq::Stays && c.war(g.nation) && c.nears(h);
}
}  // namespace ui
