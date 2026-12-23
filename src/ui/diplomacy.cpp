// The other countries: the list, the page of one of them, and the map as a picture of who stands how to it. What there is to say is worked out in
// src/campaign/diplomacy.cpp and src/states/dealings.cpp; here it is laid on the table.
#include "calendar.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
using states::Bond;
// One colour for each bond, on the map and in the list: blue for whoever is with it, red for whoever is against it, and nothing in between. The country itself is dark.
static constexpr uint32_t kBond[] = {rgb(0xb9b3a2), rgb(0x2456b8), rgb(0x6fa3dc), rgb(0x79b08a), rgb(0xe0b84a), rgb(0xd9772b), rgb(0xa92a22)};
static constexpr uint32_t kSelf = rgb(0x35302a);
constexpr float kEdge = 12;

int Ui::landOf(const app::Game& g) const { return countries_ && papers_ && g.war ? land_ : 0; }
bool Ui::landAt(app::View& v, app::Game& g, float x, float y, int& country) const {
    Spot at;
    if (!g.war || !v.pick(x, y, at.x, at.y)) return false;
    const auto& c = *g.war;
    const int cell = c.ground->cellAt(at.x, at.y);
    if (cell < 0 || !c.ground->land[size_t(cell)]) return false;
    country = c.law[size_t(cell)];                              // whose it is by right: a lost country still has its place
    if (c.nations[size_t(country)].fallen) country = c.owner[size_t(cell)];
    return country > 0 && !c.nations[size_t(country)].name.empty();
}
void Ui::openLand(app::Game& g, int country) {
    if (!g.war || country < 0 || size_t(country) >= g.war->nations.size()) return;
    if (!countries_) countries_ = true, skies_ = waters_ = false;
    land_ = country, landTop_ = 0, landsAt_ = -1, sound::play(sound::Cue::Paper);
    g.report("country " + (country ? g.war->nations[size_t(country)].name : std::string("none")));
}

// Once in a picture: how the lands are coloured. Made anew every hour and when another country is chosen.
void Ui::landsTell(app::Game& g) {
    const bool on = countries_ && papers_ && aloft_ && g.war && g.nation;
    if (on != (landHands_ >= 0)) {
        if (on) {                                               // all of Europe, between the two papers
            landBack_[0] = lookX_, landBack_[1] = lookY_, landBack_[2] = lookDist_;
            double x, y;
            map::project(15, 50, x, y);
            if (lookDist_ < 3.6e6) g.lookAt(x, y, 4.4e6);
            landHands_ = g.look.hands;
        } else {
            if (landHands_ == g.look.hands && landBack_[2] < 3.6e6 && aloft_) g.lookAt(landBack_[0], landBack_[1], landBack_[2]);     // back, if he has not gone anywhere himself
            landHands_ = -1, land_ = 0, landsAt_ = -1;
        }
    }
    if (!on) { g.lands.clear(); return; }
    const Campaign& c = *g.war;
    const int who = land_ ? land_ : g.nation;
    if (landsAt_ == c.hour && landsFor_ == who) return;
    landsAt_ = c.hour, landsFor_ = who, ties_ = ties(c, uint8_t(who));
    if (land_) landPage_ = country(c, uint8_t(land_));
    g.lands.assign(c.nations.size(), rgb(0xb9b3a2));
    for (size_t i = 0; i < ties_.size(); ++i) if (!c.nations[i].name.empty()) g.lands[i] = int(i) == who ? kSelf : kBond[int(ties_[i].bond)];
}

bool Ui::landTag(Paint& p, app::Game& g) {
    int n = 0;
    if (!inside_ || hot(mx_, my_) || !landAt(p.v, g, mx_, my_, n) || size_t(n) >= ties_.size()) return false;
    const float s = p.s;
    const bool self = n == landsFor_;
    const std::string name = g.war->nations[size_t(n)].name;
    const auto lines = self ? std::vector<std::string>{} : p.wrap(ties_[size_t(n)].why + ".", 12.5f, 290 * s);
    float wide = p.t.width(name, {14 * s, 0, 0, 0, Text::Typewriter}) + (self ? 0 : p.t.width(words(ties_[size_t(n)].bond), {13 * s, 0, 0, 0.012f, Text::Sign}) + 34 * s);
    for (auto& t : lines) wide = std::max(wide, p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter}));
    const float w = wide + 18 * s, h = (24 + 16 * float(lines.size())) * s, edge = landOf(g) ? p.v.w - 442 * s : p.v.w - 6 * s, x = std::floor(mx_ + 16 * s + w < edge ? mx_ + 16 * s : std::max(6 * s, mx_ - 12 * s - w)), y = std::floor(std::min(my_ + 18 * s, p.v.h - h - 6 * s));
    p.t.paper(x, y, x + w, y + h, kPaper, 8 * s, s, 7);
    const float e = p.type(x + 9 * s, y + 17 * s, name, 14);
    if (!self) p.t.box(x + 9 * s + e + 10 * s, y + 7 * s, x + 9 * s + e + 20 * s, y + 17 * s, kBond[int(ties_[size_t(n)].bond)]), p.sign(x + 9 * s + e + 25 * s, y + 17 * s, words(ties_[size_t(n)].bond), 13, kFaint);
    for (size_t i = 0; i < lines.size(); ++i) p.type(x + 9 * s, y + (34 + 16 * float(i)) * s, lines[i], 12.5f);
    return true;
}

// The list: how each of them stands to the one that is chosen, or to us.
void Ui::countriesPage(Paint& p, app::Game& g, Rect r) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), x = r.x0 + 12 * s;
    const int who = landsFor_ > 0 ? landsFor_ : g.nation;
    std::vector<std::pair<int, int>> rows;                      // order, country
    static const int order[] = {6, 2, 3, 4, 5, 1, 0};           // of the bonds: war first, then who is against it, who is with it, the rest
    for (size_t i = 1; i < c.nations.size(); ++i) {
        if (int(i) == who || c.nations[i].name.empty() || c.nations[i].start <= 0) continue;
        rows.push_back({order[size_t(i) < ties_.size() ? int(ties_[i].bond) : 0], int(i)});
    }
    std::stable_sort(rows.begin(), rows.end(), [&](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : c.nations[size_t(a.second)].start > c.nations[size_t(b.second)].start; });
    rows.insert(rows.begin(), {-1, who});
    float y = r.y0 + 38 * s;
    const int room = std::max(1, int((r.y1 - 4 * s - y) / (22 * s) + 0.01f));
    countryTop_ = std::clamp(countryTop_, 0, std::max(0, int(rows.size()) - room));
    hots_.push_back({r, {}, [this](int d) { countryTop_ -= d * 3; }});
    if (int(rows.size()) > room) {                              // where in the list one is
        const float a = r.y0 + 40 * s, b = r.y1 - 6 * s, k = (b - a) / float(rows.size());
        p.t.box(r.x1 - 5 * s, a + k * float(countryTop_), r.x1 - 3 * s, a + k * float(countryTop_ + room), alpha(kInk, 0.35f));
    }
    rows.erase(rows.begin(), rows.begin() + countryTop_);
    for (auto [kind, i] : rows) {
        if (y + 22 * s > r.y1 - 3 * s) break;
        const Nation& n = c.nations[size_t(i)];
        const Rect row{r.x0 + 5 * s, y, r.x1 - 5 * s, y + 22 * s};
        if (i == land_) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        const Bond bond = size_t(i) < ties_.size() ? ties_[size_t(i)].bond : Bond::None;
        p.t.box(x, y + 6 * s, x + 10 * s, y + 16 * s, i == who ? kSelf : kBond[int(bond)]);
        p.sign(x + 17 * s, y + 15.5f * s, n.name, 13.5f), p.type(r.x1 - 12 * s, y + 15.5f * s, i == who ? "" : n.fallen ? "beaten" : bond == Bond::None ? "" : words(bond), 12, kFaint, Right);
        hots_.push_back({row, [this, &g, i = i] { openLand(g, i == land_ ? 0 : i); }, [this](int d) { countryTop_ -= d * 3; }, "country:" + n.name});
        y += 22 * s;
        p.t.box(x, y - l, r.x1 - 12 * s, y, alpha(kRule, 0.6f));
    }
}

// The page of one country, at the place of the diary.
void Ui::landSheet(Paint& p, app::Game& g) {
    if (!landOf(g) || landPage_.nation != land_) return;
    const CountryPage& page = landPage_;
    const float s = p.s, l = std::max(1.0f, s), w = 424 * s, x1 = p.v.w - kEdge * s, x0 = std::floor(x1 - w), y0 = (x0 < p.v.w / 2 + 325 * s ? 70 : 6) * s, x = x0 + 18 * s, e = x1 - 18 * s, col = x + 74 * s;
    struct Row { std::string head, text; int tone; float high; };
    std::vector<Row> rows;
    for (auto& part : page.parts) {
        bool first = true;
        for (auto& line : part.lines) { bool lead = true; for (auto& t : p.wrap(line.text, 13, e - col - 10 * s)) rows.push_back({first ? part.head : "", t, lead ? line.tone : 0, 16 * s}), first = lead = false; }
        if (!rows.empty()) rows.back().high += 8 * s;
    }
    const bool own = land_ == g.nation;
    const auto tie = own ? std::vector<std::string>{"So the others see us."} : p.wrap(page.tie.why + ".", 13, e - x);
    const auto who = page.leader.empty() ? std::vector<std::string>{} : p.wrap(page.leader, 12, e - x);
    const float head = (46 + 15 * float(who.size()) + 17 * float(tie.size())) * s, foot = 46 * s;
    float body = 0;
    for (auto& r : rows) body += r.high;
    const float h = std::min(p.v.h - 62 * s - y0, head + body + foot + 10 * s), bottom = y0 + h - foot;
    const Laid laid = lay(p, 32);
    p.sheet({x0, y0, x1, y0 + h}, 32);
    hots_.push_back({{x0, y0, x1, y0 + h}, {}, [this](int d) { landTop_ -= d * 2; }, "land:page"});
    p.type(x, y0 + 28 * s, page.name, 19);
    if (!own) {
        const float a = p.sign(e, y0 + 27 * s, words(page.tie.bond), 13.5f, kInk, Right);
        p.t.box(e - a - 17 * s, y0 + 17 * s, e - a - 6 * s, y0 + 28 * s, kBond[int(page.tie.bond)]);
    }
    float y = y0 + 44 * s;
    for (auto& t : who) p.sign(x, y, t, 12, kFaint), y += 15 * s;
    y += 2 * s;
    for (auto& t : tie) p.type(x, y, t, 13, kBlue), y += 17 * s;
    y -= 8 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.6f)), y += 8 * s;
    int last = int(rows.size());
    for (float f = 0; last > 0 && (f += rows[size_t(last) - 1].high) <= bottom - y + 1;) --last;
    landTop_ = std::clamp(landTop_, 0, last);
    for (size_t i = size_t(landTop_); i < rows.size() && y + rows[i].high <= bottom + 9 * s; y += rows[i].high, ++i) {
        const Row& r = rows[i];
        if (!r.head.empty()) p.sign(x, y + 13 * s, r.head, 12, kFaint);
        if (r.tone) p.t.box(col, y + 5 * s, col + 4 * s, y + 12 * s, r.tone > 0 ? kBlue : kRed);
        p.type(col + 10 * s, y + 13 * s, r.text, 13);
    }
    if (landTop_ < last) p.sign(x, bottom + 10 * s, "more below", 12, kFaint);
    const float by = y0 + h - 34 * s;
    if (!own && page.power >= 0 && !g.war->enemies(g.nation, uint8_t(land_)) && !g.war->friends(g.nation, uint8_t(land_)) && !g.war->nations[size_t(land_)].fallen)
        button(p, {x, by, x + 110 * s, by + 24 * s}, "Declare war", 0, false, !decides() ? std::function<void()>{} : [this] { attack_ = land_; }, kRed, "land:war");
    button(p, {e - 90 * s, by, e, by + 24 * s}, "Put away", 0, false, [this] { land_ = 0, landsAt_ = -1, sound::play(sound::Cue::Slide); }, kInk, "land:away");
}
}  // namespace ui
